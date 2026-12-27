// Ducken, Deckung hinter Wagen und Mauern, angeschossene Leute, Zeugen, die die Polizei rufen, und die Festnahme.
#include "CallowayMode.h"
#include "CallowayCar.h"
#include "CallowayCity.h"
#include "CallowayFighter.h"
#include "CallowayInstance.h"
#include "Core/CallowayDeckung.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/StaticMesh.h"
#include "Engine/HitResult.h"
#include "CollisionQueryParams.h"

namespace Deck = calloway::deckung;
namespace { constexpr double HalfCar = 235., HalfWide = 92.; }

// ---------------------------------------------------------------- Deckung
/** Alle Wagen in der Naehe, auch die geparkten, die bis zum ersten Treffer nur Bilder sind. */
void ACallowayMode::CarsAround(const FVector& At, double Far, TArray<FTransform>& Out) const
{
	const auto Add = [&](const ACallowayCar* C) { if (C && FMath::Abs(C->Speed) < 60.f && FVector::Dist2D(C->GetActorLocation(), At) < Far + HalfCar) Out.Add(C->GetActorTransform()); };
	for (const ACallowayCar* C : Traffic) Add(C);
	for (const ACallowayCar* C : Parked) Add(C);
	for (const ACallowayCar* C : Show) Add(C);
	if (OwnCar && OwnCar != Car) Add(OwnCar);
	Add(Car);
	if (!City || bInRoom) return;
	for (int32 I = 0; I < 9; ++I)
	{
		const float A = I * UE_PI / 4.f; FTransform T; if (!City->ParkedAt(At + (I == 8 ? FVector::ZeroVector : FVector(FMath::Cos(A), FMath::Sin(A), 0) * Far * .8), T)) continue;
		bool bNew = true; for (const FTransform& X : Out) if (FVector::Dist2D(X.GetLocation(), T.GetLocation()) < 60.0) bNew = false;
		if (bNew && FVector::Dist2D(T.GetLocation(), At) < Far + HalfCar) Out.Add(T);
	}
}
bool ACallowayMode::FindCover(const FVector& From, FVector& Spot, FVector& Outward, double Reach) const
{
	double Best = 1e9; TArray<FTransform> Cars; CarsAround(From, Reach, Cars);
	for (const FTransform& T : Cars)
	{
		const FVector L = T.InverseTransformPosition(From); const Deck::FPlatz P = Deck::AnKasten(L.X, L.Y, HalfCar, HalfWide, Reach); if (!P.bDa || P.Weg >= Best) continue;
		Best = P.Weg; Spot = T.TransformPosition(FVector(P.X, P.Y, 0)); Outward = T.GetRotation().RotateVector(FVector(P.NX, P.NY, 0)).GetSafeNormal2D();
	}
	// Mauern und alles andere, das fest steht: rundherum in Huefthoehe tasten
	FCollisionQueryParams Q; Q.AddIgnoredActor(Boss); FHitResult Hit;
	for (int32 I = 0; I < 16; ++I)
	{
		const float A = I * UE_PI / 8.f; const FVector Way(FMath::Cos(A), FMath::Sin(A), 0);
		if (!GetWorld()->LineTraceSingleByObjectType(Hit, From - FVector(0, 0, 35), From - FVector(0, 0, 35) + Way * (Reach * .8 + Deck::Abstand), FCollisionObjectQueryParams(ECC_WorldStatic), Q) || FMath::Abs(Hit.ImpactNormal.Z) > .4) continue;
		const FVector N = Hit.ImpactNormal.GetSafeNormal2D(), S = Hit.ImpactPoint + N * Deck::Abstand; const double Far = FVector::Dist2D(S, From); if (Far >= Best) continue;
		Best = Far; Spot = S; Outward = N;
	}
	Spot.Z = From.Z; return Best < 1e8;
}
void ACallowayMode::ToggleDuck() { if (bCover) { bCover = false; bDuck = false; return; } bDuck = !bDuck; }
void ACallowayMode::ToggleCover()
{
	if (bCover) { LeaveCover(); return; }
	if (!FindCover(Boss->GetActorLocation(), CoverSpot, CoverOut, Deck::Reichweite)) { Say(TEXT("Hier ist keine Deckung. Geh an einen Wagen oder eine Wand."), 1.8f); return; }
	bCover = true; bDuck = false; CoverLeave = 0.f; CoverSide = FVector::DotProduct(FVector::CrossProduct(FVector::UpVector, CoverOut), Boss->GetActorForwardVector()) >= 0. ? 1.f : -1.f;
}
void ACallowayMode::LeaveCover() { bCover = false; bDuck = false; }
/** In der Deckung geht es nur an der Kante entlang. Von ihr weg oder rennen: aufstehen. Gibt die Richtung zurueck, in die er laufen soll. */
FVector ACallowayMode::CoverWalk(const FVector& Wish, bool bRun, bool bAim, float DeltaSeconds)
{
	FVector Spot, Outward; const FVector P = Boss->GetActorLocation();
	if (!FindCover(P, Spot, Outward, 130.) || FVector::Dist2D(P, CoverSpot) > 420.0) { LeaveCover(); return Wish; }
	CoverSpot = Spot; CoverOut = Outward; const FVector Along = FVector::CrossProduct(FVector::UpVector, Outward); const double Out = FVector::DotProduct(Wish, Outward), Side = FVector::DotProduct(Wish, Along);
	CoverLeave = !bAim && Out > .6 ? CoverLeave + DeltaSeconds : 0.f; if (CoverLeave > .28f || (bRun && Wish.Size() > .3)) { LeaveCover(); return Wish; }
	if (FMath::Abs(Side) > .2) CoverSide = Side > 0. ? 1.f : -1.f;
	const FVector Back = FVector(Spot.X - P.X, Spot.Y - P.Y, 0); if (!bAim) Boss->SetActorRotation(FMath::RInterpTo(Boss->GetActorRotation(), (Along * CoverSide - Outward * .25).Rotation(), DeltaSeconds, 10.f));
	return (Along * Side + Back.GetClampedToMaxSize(60.) * (1. / 60.)).GetClampedToMaxSize(1.);
}
void ACallowayMode::UpdateCover()
{
	const bool bCan = !bDriving && !Boss->IsRiding() && !Boss->bDown && !Boss->IsKnockedDown() && !Sits() && !bInRoom && ArrestStep == 0 && (Ui == ECallowayUi::Play || Ui == ECallowayUi::Phone);
	if (!bCan) bDuck = bCover = false;
	// Zum Zielen kommt er so weit hoch, dass er ueber die Motorhaube schaut
	const bool bBend = !bDriving && GetWorld()->GetTimeSeconds() < BendUntil;
	Boss->DuckWish = bBend ? .85f : bCover ? (Aims() || GetWorld()->GetTimeSeconds() < PeekUntil ? .2f : 1.f) : bDuck ? .42f : 0.f;
}
bool ACallowayMode::Shielded(const FVector& Shooter, const ACallowayFighter& Who) const
{
	if (&Who != Boss || Boss->Ducked() < .6f || Boss->DuckWish < .3f) return false;
	const FVector P = Boss->GetActorLocation(); if (bCover && FVector::DotProduct((Shooter - P).GetSafeNormal2D(), CoverOut) < -.05) return true;
	TArray<FTransform> Cars; CarsAround(P, 320., Cars);
	for (const FTransform& T : Cars) { const FVector A = T.InverseTransformPosition(Shooter), E = T.InverseTransformPosition(P); if (Deck::Schneidet(A.X, A.Y, E.X, E.Y, HalfCar, HalfWide)) return true; }
	return false;
}

// ---------------------------------------------------------------- Einsammeln
void ACallowayMode::LayLoot(const FVector& At, int32 Kind, int32 Count)
{
	const FString Name = UTF8_TO_TCHAR(calloway::kBeute[FMath::Clamp(Kind, 0, calloway::kBeuten - 1)]);
	for (int32 I = 0; I < Count; ++I)
	{
		// Zur Eulenmaske gehoert der Brief
		const FString One = Name == TEXT("Eulenmaske") && I == 1 ? FString(TEXT("Einladungen")) : Name;
		AStaticMeshActor* A = SpawnProp(TEXT("Cube"), TEXT("M_Kiste"), ACallowayCity::Clearing(ACallowayCity::Off(At, FVector((I - (Count - 1) * .5f) * 650.f, Count == 1 ? 0.f : I % 2 ? 230.f : -230.f, 45))), FVector(.9f, .7f, .7f)); if (!A) continue;
		UStaticMeshComponent* C = A->GetStaticMeshComponent();
		if (UStaticMesh* Thing = UCallowayInstance::Model(TEXT("SM_Beute_") + One))
		{
			FHitResult Hit; FVector P = A->GetActorLocation(); FCollisionQueryParams Q; Q.AddIgnoredActor(Boss); Q.AddIgnoredActor(A);
			P.Z = GetWorld()->LineTraceSingleByObjectType(Hit, P + FVector(0, 0, 120), P - FVector(0, 0, 200), FCollisionObjectQueryParams(ECC_WorldStatic), Q) ? Hit.ImpactPoint.Z + .5f : P.Z - 45.f;
			C->SetStaticMesh(Thing); for (int32 K = 0; K < C->GetNumMaterials(); ++K) C->SetMaterial(K, Thing->GetMaterial(K)); C->SetCastShadow(true); A->SetActorScale3D(FVector(1.15)); A->SetActorLocationAndRotation(P, FRotator(0, I * 77.f + 25.f, 0));
		}
		UPointLightComponent* L = NewObject<UPointLightComponent>(A); L->SetMobility(EComponentMobility::Movable); L->SetupAttachment(C); L->SetRelativeLocation(FVector(20, 0, 95)); L->IntensityUnits = ELightUnits::Candelas; L->Intensity = 5.f; L->LightColor = FLinearColor(1.f, .74f, .42f).ToFColor(true); L->AttenuationRadius = 330.f; L->SetCastShadows(false); L->RegisterComponent();
		Crates.Add(A);
	}
}

// ---------------------------------------------------------------- Leute anschiessen
ACallowayFighter* ACallowayMode::PersonInLine(const FVector& Eye, const FVector& Dir, double Far) const
{
	ACallowayFighter* Best = nullptr;
	for (const TArray<TObjectPtr<ACallowayFighter>>* List : {&Officers, &Walkers, &ShopGuests}) for (ACallowayFighter* W : *List)
	{
		if (!W || W->bDown || W->IsRiding() || W->Frail <= 0.f || W == Partner) continue;
		const FVector To = W->GetActorLocation() - Eye; const double Along = FVector::DotProduct(To, Dir); if (Along < 60. || Along > Far) continue;
		const FVector Off = To - Dir * Along; if (!Deck::TrifftMensch(Off.Size2D(), 92. - Off.Z, W->IsKnockedDown())) continue;
		Far = Along; Best = W;
	}
	return Best;
}
void ACallowayMode::PersonShot(ACallowayFighter& Who)
{
	const float Now = GetWorld()->GetTimeSeconds(); PanicUntil = FMath::Max(PanicUntil, Now + 9.f); FleeUntil = PanicUntil + 2.f; Who.FearUntil = Now + 30.f; Who.EndWait();
	if (!Who.bDown && !Officers.Contains(&Who)) Shout(Who, calloway::ERuf::Schlag, true);
	if (Officers.Contains(&Who)) { Resist(); Game().OnCrime(calloway::ECrime::Angeschossen); return; }
	if (bPoliceNear) { Game().OnCrime(calloway::ECrime::Angeschossen); return; }
	CallWitness(Who);
}
/** Wer es aus sicherer Entfernung gesehen hat, bleibt stehen und ruft an. Erst danach kommt die Polizei. */
void ACallowayMode::CallWitness(const ACallowayFighter& Who)
{
	if (Witness.IsValid() || Game().InPast() || !Game().PoliceOn()) return;
	const FVector At = Who.GetActorLocation(); double Best = 3800.; ACallowayFighter* W = nullptr;
	for (ACallowayFighter* X : Walkers) { if (!X || X == &Who || X->bDown || X->IsKnockedDown() || X->IsRiding()) continue; const double Far = FVector::Dist2D(X->GetActorLocation(), At); if (Far > 650. && Far < Best) { Best = Far; W = X; } }
	if (!W) return;
	const float Now = GetWorld()->GetTimeSeconds(); Witness = W; WitnessUntil = Now + 5.5f; WitnessSaid = false; W->bPanic = false; W->bTalksWalking = false; W->FearUntil = 0.f; W->Greet(At, 5.5f, false); W->Phone = ECallowayPhone::Ear;
	Say(TEXT("Jemand ruft die Polizei!"), 3.f);
}
void ACallowayMode::UpdateWitness()
{
	ACallowayFighter* W = Witness.Get(); if (!W) return;
	const float Now = GetWorld()->GetTimeSeconds();
	if (W->bDown || W->IsKnockedDown() || W->IsRiding()) { Witness = nullptr; W->Phone = ECallowayPhone::Away; Say(TEXT("Der Anruf kam nicht durch."), 2.5f); return; }
	W->Phone = ECallowayPhone::Ear; if (!WitnessSaid && Now > WitnessUntil - 4.4f) WitnessSaid = Shout(*W, calloway::ERuf::Zeuge, true);
	if (Now < WitnessUntil) return;
	Witness = nullptr; W->Phone = ECallowayPhone::Away; W->FearUntil = Now + 20.f; Game().OnCrime(calloway::ECrime::Angeschossen); Say(TEXT("Die Polizei ist unterwegs."), 3.f);
}

// ---------------------------------------------------------------- Festnahme
/** Kennt sie seinen Namen noch nicht, ruft ihn auch keiner. */
void ACallowayMode::PoliceSay(const std::vector<calloway::FLine>& Pool)
{
	std::vector<const calloway::FLine*> Fit; for (const calloway::FLine& L : Pool) if (Game().KnownToPolice() || L.Text.find("Calloway") == std::string::npos) Fit.push_back(&L);
	if (!Fit.empty()) Mutter(*Fit[static_cast<size_t>(Shouts++) % Fit.size()]);
}
/** Lucian wehrt sich: Die Polizisten ziehen die Waffe. */
void ACallowayMode::Resist()
{
	const float Now = GetWorld()->GetTimeSeconds(); if (Now > AngryUntil) { NextShout = Now + 9.f; PoliceSay(calloway::PoliceTalk().Warn); }
	AngryUntil = Now + 25.f; if (ArrestStep > 0 && !bFadeOut) { ArrestStep = 0; Boss->bCuffed = false; }
}
void ACallowayMode::BeginArrest()
{
	if (ArrestStep > 0) return;
	ArrestStep = 1; ArrestAt = GetWorld()->GetTimeSeconds(); SetUi(ECallowayUi::Play); if (bDriving) EnterOrLeaveCar(false);
	Boss->GetCharacterMovement()->StopMovementImmediately(); PoliceSay(calloway::PoliceTalk().Cuffs);
}
/** Aussteigen, Haende auf den Ruecken, der Polizist fuehrt ihn zum Wagen, dann erst wird es dunkel. */
void ACallowayMode::UpdateArrest(float DeltaSeconds)
{
	if (ArrestStep == 0) return;
	const float Now = GetWorld()->GetTimeSeconds(), T = Now - ArrestAt; const FVector B = Boss->GetActorLocation(), F = Boss->GetActorForwardVector();
	if (Boss->bDown || Ui == ECallowayUi::Menu) { ArrestStep = 0; Boss->bCuffed = false; return; }
	if (ArrestStep == 1)
	{
		if (Boss->IsRiding() && T < 5.f) { if (T > 3.5f) OutOfCar(); return; }
		ArrestStep = 2; ArrestAt = Now; return;
	}
	ACallowayFighter* By = nullptr; double Best = 900.; for (ACallowayFighter* O : Officers) if (O && !O->IsKnockedDown() && !O->bDown) { const double Far = FVector::Dist2D(O->GetActorLocation(), B); if (Far < Best) { Best = Far; By = O; } }
	if (By) { By->Target = nullptr; By->bPistol = false; By->bPanic = false; By->FollowTarget = B - F * 78.f + Boss->GetActorRightVector() * 18.f; if (FVector::Dist2D(By->GetActorLocation(), By->FollowTarget) < 70.0) By->Greet(B, .3f, false); }
	Boss->bCuffed = T > .5f || (By && Best < 120.);
	if (ArrestStep == 2) { if (T > 2.6f) { ArrestStep = 3; ArrestAt = Now; } return; }
	// Zum naechsten Streifenwagen gehen, solange einer nah genug steht
	const ACallowayCar* C = nullptr; double Near = 2600.; for (const TArray<TObjectPtr<ACallowayCar>>* List : {&Traffic, &Parked}) for (const ACallowayCar* X : *List) if (X && X->IsPolice()) { const double Far = FVector::Dist2D(X->GetActorLocation(), B); if (Far < Near) { Near = Far; C = X; } }
	if (C && Near > 260.) { Boss->GetCharacterMovement()->MaxWalkSpeed = 150.f; Boss->GetCharacterMovement()->bOrientRotationToMovement = true; Boss->AddMovementInput((C->GetActorLocation() - B).GetSafeNormal2D()); }
	if (bFadeOut || (T < 4.2f && C && Near > 260.) || T < 1.f) return;
	UCallowayInstance::SoundAt(this, TEXT("Wagentuer"), C ? C->GetActorLocation() : B, .8f, 4000.f); FadeRide = FadeArrest; bFadeOut = true;
}
/** Die Polizisten schiessen nur, wenn er sich wehrt, und genauso schlecht wie jeder Gegner. */
void ACallowayMode::ArmOfficers()
{
	const float Now = GetWorld()->GetTimeSeconds(); const bool bAngry = Now < AngryUntil && Game().Wanted() > 0 && ArrestStep == 0 && !Boss->bDown;
	for (ACallowayFighter* O : Officers)
	{
		if (!O || O->bDown) continue;
		const bool bShoots = bAngry && !bDriving && FVector::Dist2D(O->GetActorLocation(), Boss->GetActorLocation()) < 2600.0;
		if (bShoots && !O->bPistol) { calloway::FFighterStats St = Game().EnemyStats(); O->bPistol = true; O->SetStats({O->Stats.Health, St.Damage, St.Interval}); }
		O->Target = bShoots ? Boss.Get() : nullptr; if (!bAngry) O->bPistol = false;
	}
}
