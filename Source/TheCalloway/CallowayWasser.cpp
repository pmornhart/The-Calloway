// Im Hafenbecken: Lucian schwimmt und klettert an einer Leiter wieder heraus, Wagen treiben kurz und gehen dann unter. Gerechnet wird in Core/CallowayBecken.h.
#include "CallowayMode.h"
#include "CallowayCar.h"
#include "CallowayCity.h"
#include "CallowayFighter.h"
#include "CallowayInstance.h"
#include "Core/CallowayBecken.h"
#include "Core/CallowayBruecke.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Engine/World.h"

namespace
{
	namespace Wa = calloway::wasser;
	constexpr double Mirror = Wa::kSpiegel * 100.0, Floats = Mirror - 10.0; // Wasserspiegel und Mitte des Schwimmers
	calloway::FPoint Here(const FVector& P) { return {static_cast<float>(P.X / 100.0), static_cast<float>(P.Y / 100.0)}; }
	FVector There(const calloway::FPoint& P, double Z) { return FVector(P.X * 100.0, P.Y * 100.0, Z); }
	const Wa::FLeiter& LadderNear(const FVector& P, float* Far = nullptr) { return Wa::Leitern()[static_cast<size_t>(Wa::Naechste(Here(P), Far))]; }
	FVector Ashore(const Wa::FLeiter& L) { return There(L.Land, L.Hoch * 100.0 + 112.0); }
}

/** Liegt hier Wasser unter den Fuessen? Auf der Bruecke nicht, darunter schon. */
bool ACallowayMode::InSea(const FVector& P)
{
	float High = 0.f; return Wa::ImWasser(Here(P)) && !(calloway::bruecke::Boden(Here(P), High) && P.Z > High * 100.f - 150.f);
}
/** Wo Lucian an Land waere: er selbst oder, solange er schwimmt, die naechste Leiter. Dort warten seine Leute. */
FVector ACallowayMode::Shore() const { return bSwims ? Ashore(LadderNear(Boss->GetActorLocation())) : Boss->GetActorLocation(); }
FString ACallowayMode::WaterHint() const
{
	const FString Key = TEXT("[") + UCallowayInstance::Options().KeyName(ECallowayKey::Interact) + TEXT("] ");
	if (ClimbAt >= 0.f) return FString();
	float Far = 0.f; LadderNear(Boss->GetActorLocation(), &Far); if (Far < Wa::kGreifen) return Key + TEXT("Die Leiter hinauf");
	return FString::Printf(TEXT("Zur nächsten Leiter sind es noch %d Meter. Rennen: schneller schwimmen."), FMath::CeilToInt32(Far));
}

void ACallowayMode::Swim(const FVector& Wish, bool bFast, float DT)
{
	if (ClimbAt >= 0.f) return;
	UCharacterMovementComponent* Move = Boss->GetCharacterMovement(); Move->MaxFlySpeed = (bFast ? Wa::kKraul : Wa::kSchwimm) * 100.f; Move->bOrientRotationToMovement = true;
	Boss->Arm->TargetArmLength = FMath::FInterpTo(Boss->Arm->TargetArmLength, 400.f, DT, 4.f); Boss->Camera->SetFieldOfView(80.f);
	// Wer auf die Leiter zuhaelt, greift von selbst zu
	const Wa::FLeiter& L = LadderNear(Boss->GetActorLocation()); const FVector To = There(L.Land, 0.) - FVector(Boss->GetActorLocation().X, Boss->GetActorLocation().Y, 0);
	if (Wish.Size() > .3 && To.Size2D() < 340.0 && FVector::DotProduct(To.GetSafeNormal2D(), Wish.GetSafeNormal2D()) > .4) ClimbOut();
}
void ACallowayMode::ClimbOut()
{
	if (!bSwims || ClimbAt >= 0.f || bFadeOut) return;
	float Far = 0.f; const FVector P = Boss->GetActorLocation(); Ladder = Wa::Naechste(Here(P), &Far); if (Far > Wa::kGreifen + .8f) return;
	ClimbAt = 0.f; ClimbFrom = P; Boss->SetActorEnableCollision(false); Boss->GetCharacterMovement()->StopMovementImmediately(); Boss->GetCharacterMovement()->DisableMovement();
}
void ACallowayMode::EnterWater()
{
	bSwims = true; SwimTime = 0.f; NextStroke = 0.f; SwimRise = static_cast<float>(FMath::Max(Boss->GetVelocity().Z, -900.0)) * .55f; const FVector P = Boss->GetActorLocation();
	Boss->GetCharacterMovement()->SetMovementMode(MOVE_Flying); Boss->GetCharacterMovement()->BrakingDecelerationFlying = 260.f; Boss->SetSwim(true);
	if (Ui == ECallowayUi::Phone || Ui == ECallowayUi::Place) SetUi(ECallowayUi::Play);
	City->Splash(FVector(P.X, P.Y, Mirror), .7f); UCallowayInstance::SoundAt(this, TEXT("Platsch"), P, .9f, 5000.f, 1.1f);
}
void ACallowayMode::LeaveWater()
{
	bSwims = false; ClimbAt = -1.f; Boss->SetSwim(false);
	if (!Boss->bDown && !Boss->IsRiding()) { Boss->SetActorEnableCollision(true); Boss->GetCharacterMovement()->SetMovementMode(MOVE_Walking); }
}
/** Das Hafenboot hat ihn aufgesammelt und setzt ihn an der naechsten Leiter ab. */
void ACallowayMode::BoatHome()
{
	const Wa::FLeiter& L = LadderNear(Boss->GetActorLocation()); LeaveWater(); const FRotator Yaw(0, L.Blick, 0);
	if (!Boss->TeleportTo(Ashore(L), Yaw)) SetOnStreet(Ashore(L));
	PlaceTeam(Boss->GetActorLocation(), Yaw.Yaw); LastGood.Reset(); if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) PC->SetControlRotation(FRotator(-8, Yaw.Yaw, 0));
	Say(TEXT("Das Hafenboot hat dich an Land gebracht."), 3.5f);
}

void ACallowayMode::SinkCar(ACallowayCar& C)
{
	FSunk S; S.Car = &C; S.At = C.GetActorLocation(); S.Yaw = static_cast<float>(C.GetActorRotation().Yaw); S.Speed = C.GetActorForwardVector() * C.Speed; C.StopRoaming(); C.Halt(); C.bAfloat = true; Sunk.Add(S);
	if (&C == Car && !bDriving) Mund.Melde(calloway::EAnlass::Weg, GetWorld()->GetTimeSeconds(), 1.5, 9.);
}
/** Raus aus dem Wagen, der gerade voll Wasser laeuft. */
void ACallowayMode::BailOut()
{
	if (!bDriving || !Car) return;
	const FVector C = Car->GetActorLocation(), F = Car->GetActorForwardVector(), R = Car->GetActorRightVector(); FVector To = C - R * 200.f;
	for (const FVector& Way : {R * -200.f, R * 200.f, F * -380.f, F * 380.f}) if (InSea(FVector(C.X, C.Y, Floats) + Way)) { To = C + Way; break; }
	bDriving = false; bBoards = false; SeatDriver(); Car->Drive(0, 0, true); Boss->Ride(nullptr); Boss->SetActorLocation(FVector(To.X, To.Y, Floats)); Boss->SetActorRotation(FRotator(0, Car->GetActorRotation().Yaw, 0)); Blip(TEXT("Wagentuer"));
	const Wa::FLeiter& L = LadderNear(To); PlaceTeam(Ashore(L), L.Blick); if (Rider && Rider->IsRiding()) { Rider->Ride(nullptr); Rider->TeleportTo(Ashore(L) + FVector(80, 80, 0), FRotator(0, L.Blick, 0)); }
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) PC->SetViewTargetWithBlend(View(), .5f);
	EnterWater();
}
/** Der Wagen ist weg. Der eigene steht wieder an der Strasse, ein fremder bleibt im Hafen. */
void ACallowayMode::CarGone(ACallowayCar& C)
{
	if (&C == Car && bDriving) BailOut();
	const FVector Land = Ashore(LadderNear(C.GetActorLocation()));
	if (&C == Car && OwnCar) { Mund.Melde(calloway::EAnlass::Weg, GetWorld()->GetTimeSeconds(), 1.5, 40.); TWeakObjectPtr<ACallowayCar> Old = &C; DropStolen(); if (Old.IsValid()) { Parked.Remove(Old.Get()); Old->Destroy(); } return; }
	if (&C != Car && &C != OwnCar)
	{
		// Wer darin sass, ist laengst an Land geschwommen
		if (!C.Seated().IsEmpty() && !C.IsPolice())
		{
			ACallowayFighter* W = SpawnFighter(Land); W->Setup(ECallowayRole::Civilian, {100.f, 0.f, 1.f}, FLinearColor(.03f, .03f, .035f), false, C.Seated().StartsWith(TEXT("Frau")), C.Seated()); W->bWalks = true; const FVector Spot = ACallowayCity::ToPlan(Land);
			WalkerSide.Add(0.f); Walkers.Add(W); WalkerGoals.Add(FIntVector(FMath::Clamp(FMath::FloorToInt32(Spot.X / ACallowayCity::CellSize + ACallowayCity::CellsX * .5f), 0, ACallowayCity::CellsX - 1), FMath::Clamp(FMath::FloorToInt32(Spot.Y / ACallowayCity::CellSize + ACallowayCity::CellsY * .5f), 0, ACallowayCity::CellsY - 1), FMath::RandRange(0, 3)));
		}
		Traffic.Remove(&C); Parked.Remove(&C); C.Destroy(); return;
	}
	FTransform T = ACallowayCity::Parking(Land); T.AddToTranslation(FVector(0, 0, 75)); C.bAfloat = false; C.Halt(); C.Repair(); C.SetActorTransform(T); Say(TEXT("Dein Wagen steht wieder an der Straße."), 3.5f);
}
void ACallowayMode::UpdateSunk(float DT)
{
	const auto Look = [this](ACallowayCar* C) { if (C && !C->bAfloat && InSea(C->GetActorLocation())) SinkCar(*C); };
	Look(Car); Look(OwnCar); for (ACallowayCar* C : Traffic) Look(C);
	for (ACallowayCar* C : Parked) if (C && FMath::Abs(C->Speed) > 1.f) Look(C);
	for (int32 I = Sunk.Num() - 1; I >= 0; --I)
	{
		FSunk& S = Sunk[I]; ACallowayCar* C = S.Car.Get(); if (!C || !C->bAfloat) { Sunk.RemoveAt(I); continue; }
		const FVector Next = S.At + S.Speed * DT; if (InSea(FVector(Next.X, Next.Y, Floats))) S.At = Next; else S.Speed = FVector(S.Speed.X * -.2, S.Speed.Y * -.2, S.Speed.Z); // gegen die Kaimauer
		if (S.Time < 0.f)
		{	// Er fliegt noch, die Nase senkt sich
			S.Speed.Z -= 980.0 * DT; S.Nose = FMath::Max(-24.f, S.Nose - 24.f * DT); if (S.At.Z > Mirror + 40.0) { C->SetActorLocationAndRotation(S.At, FRotator(S.Nose, S.Yaw, 0)); continue; }
			S.Time = 0.f; S.Speed = FVector(S.Speed.X * .45, S.Speed.Y * .45, 0); City->Splash(FVector(S.At.X, S.At.Y, Mirror), 2.2f); UCallowayInstance::SoundAt(this, TEXT("Platsch"), S.At, 1.2f, 9000.f, .72f); UCallowayInstance::SoundAt(this, TEXT("Blech"), S.At, .6f, 6000.f, .7f);
		}
		S.Time += DT; const float Drag = FMath::Exp(-DT * .9f); S.Speed.X *= Drag; S.Speed.Y *= Drag;
		const Wa::FSinken Now = Wa::Sinken(S.Time); const float In = FMath::Clamp(S.Time / .9f, 0.f, 1.f);
		C->SetActorLocationAndRotation(FVector(S.At.X, S.At.Y, FMath::Lerp(S.At.Z, Mirror + 75.0 - Now.Tiefe * 100.0, FMath::Clamp(S.Time / .35f, 0.f, 1.f))), FRotator(FMath::Lerp(S.Nose, Now.Nase, In), S.Yaw, Now.Schlag * In));
		if (C == Car && bDriving && S.Time > 3.2f) BailOut();
		if (Now.bWeg) { Sunk.RemoveAt(I); CarGone(*C); }
	}
}
void ACallowayMode::UpdateWater(float DT)
{
	if (!Boss || !City || bInRoom) return;
	DT = FMath::Min(DT, .05f); UpdateSunk(DT);
	// Alle anderen klettern gleich wieder heraus
	for (const TArray<TObjectPtr<ACallowayFighter>>* List : {&Guards, &Enemies, &Walkers, &Suspects, &Officers}) for (ACallowayFighter* X : *List)
		if (X && !X->bDown && !X->IsRiding() && !X->IsKnockedDown() && X->GetActorLocation().Z < Mirror + 60.0 && InSea(X->GetActorLocation())) { const Wa::FLeiter& L = LadderNear(X->GetActorLocation()); City->Splash(FVector(X->GetActorLocation().X, X->GetActorLocation().Y, Mirror), .6f); X->TeleportTo(Ashore(L), FRotator(0, L.Blick, 0)); }
	const FVector P = Boss->GetActorLocation();
	if (ClimbAt >= 0.f)
	{
		if (Boss->bDown) { LeaveWater(); return; }
		const Wa::FLeiter& L = Wa::Leitern()[static_cast<size_t>(Ladder)]; ClimbAt += DT; const Wa::FKlettern K = Wa::Klettern(ClimbAt); const FVector Foot = FMath::Lerp(ClimbFrom, There(L.Wasser, Floats), FMath::Clamp(ClimbAt / .3f, 0.f, 1.f)), Top = Ashore(L);
		Boss->SetActorLocation(FVector(FMath::Lerp(Foot.X, Top.X, static_cast<double>(K.Vor)), FMath::Lerp(Foot.Y, Top.Y, static_cast<double>(K.Vor)), FMath::Lerp(Foot.Z, Top.Z - 14.0, static_cast<double>(K.Hoch)))); Boss->SetActorRotation(FMath::RInterpTo(Boss->GetActorRotation(), FRotator(0, L.Blick, 0), DT, 10.f));
		Boss->SetSwim(true, ClimbAt / Wa::kKlettern); if (ClimbAt < Wa::kKlettern) return;
		LeaveWater(); if (!Boss->TeleportTo(Top, FRotator(0, L.Blick, 0))) SetOnStreet(Top);
		return;
	}
	const bool bWet = !bDriving && !Boss->IsRiding() && !Boss->bDown && !bBench && !bStay && P.Z < Mirror + (bSwims ? 160.0 : 90.0) && InSea(P);
	if (!bWet) { if (bSwims) LeaveWater(); return; }
	if (!bSwims) { if (!Boss->IsKnockedDown()) EnterWater(); return; }
	// An der Oberflaeche halten: taucht nach dem Sprung ein und kommt federnd wieder hoch
	SwimTime += DT; const double Level = Floats + 3.0 * FMath::Sin(SwimTime * 1.9f); SwimRise += (static_cast<float>(Level - P.Z) * 16.f - SwimRise * 5.f) * DT; Boss->GetCharacterMovement()->Velocity.Z = SwimRise;
	const float Pace = static_cast<float>(Boss->GetVelocity().Size2D()); NextStroke -= DT * FMath::Max(.35f, Pace / 170.f); if (NextStroke < 0.f) { NextStroke = 1.15f; UCallowayInstance::SoundAt(this, TEXT("Schwimmzug"), P, Pace > 40.f ? .5f : .2f, 2500.f, FMath::FRandRange(.9f, 1.15f)); if (Pace > 60.f) City->Splash(FVector(P.X, P.Y, Mirror) + Boss->GetActorForwardVector() * 60.f, .18f); }
	float Far = 0.f; LadderNear(P, &Far); if ((Far > Wa::kZuWeit || SwimTime > Wa::kZuLang) && !bFadeOut) { FadeRide = FadeBoat; bFadeOut = true; }
}
