// Was mit den Leuten in den Wagen passiert, dazu die Werkstatt fuer den eigenen Wagen.
#include "CallowayMode.h"
#include "CallowayCar.h"
#include "CallowayCity.h"
#include "CallowayFighter.h"
#include "CallowayInstance.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"

void ACallowayMode::UpdateInsassen(float DeltaSeconds)
{
	if (!Car) return;
	Car->Wet = static_cast<float>(Heaven.Nass);
	// Eigener Wagen: Beim Haendler, in der Werkstatt und im Versteck wird alles gerichtet, auch die Reifen
	const bool bAtShop = Ui == ECallowayUi::Place && !bTest && FVector::Dist2D(Car->GetActorLocation(), Boss->GetActorLocation()) < 7000. && (PlaceHideout >= 0 || PlaceEstate >= 0 || (PlaceShop >= 0 && calloway::Shops()[static_cast<size_t>(PlaceShop)].Kind == calloway::EShop::Auto));
	if (bAtShop && !bMended) Car->Repair();
	bMended = bAtShop;
	const int32 Flat = Car->Flats(); if (bDriving && Flat > FlatsWas) Say(Flat == 1 ? TEXT("Reifen geplatzt. Er zieht zur Seite.\nWerkstatt, Versteck oder neu rufen macht ihn heil.") : TEXT("Noch ein Reifen hin."), 3.5f);
	FlatsWas = Flat;
	UpdateDrivers(); UpdateBlackout();
}

// ---------------------------------------------------------------- Fahrer im Verkehr
void ACallowayMode::SendOff(ACallowayFighter& Who)
{
	const FVector Spot = ACallowayCity::ToPlan(Who.GetActorLocation()); const float S = ACallowayCity::CellSize; Who.bWalks = true; Walkers.Add(&Who); WalkerSide.Add(0.f);
	WalkerGoals.Add(FIntVector(FMath::Clamp(FMath::FloorToInt32(Spot.X / S + ACallowayCity::CellsX * .5f), 0, ACallowayCity::CellsX - 1), FMath::Clamp(FMath::FloorToInt32(Spot.Y / S + ACallowayCity::CellsY * .5f), 0, ACallowayCity::CellsY - 1), FMath::RandRange(0, 3)));
}
ACallowayFighter* ACallowayMode::PullOut(ACallowayCar& From)
{
	for (int32 I = 0; I < Insassen.Num(); ++I)
	{
		if (Insassen[I].In.Get() != &From) continue;
		ACallowayFighter* W = Insassen[I].Who.Get(); Insassen.RemoveAt(I); From.SwingDoor(0.f); if (!W) return nullptr;
		const FVector At = From.GetActorLocation(); W->Ride(nullptr); W->TeleportTo(FVector(At.X, At.Y, 112) - From.GetActorRightVector() * 185.f - From.GetActorForwardVector() * 20.f, FRotator(0, From.GetActorRotation().Yaw - 90.f, 0)); return W;
	}
	return nullptr;
}
void ACallowayMode::UpdateDrivers()
{
	const float Now = GetWorld()->GetTimeSeconds(); const FVector Eye = View()->GetActorLocation(); constexpr double Near = 6500.; constexpr int32 Most = 4;
	// Wagen weg: Die Figur geht mit
	for (int32 I = Insassen.Num() - 1; I >= 0; --I) if (!Insassen[I].In.IsValid() || !Insassen[I].Who.IsValid()) { if (ACallowayFighter* W = Insassen[I].Who.Get()) W->Destroy(); Insassen.RemoveAt(I); }
	TArray<ACallowayCar*> All; for (ACallowayCar* C : Traffic) if (C) All.Add(C); if (Runner) All.Add(Runner);
	for (ACallowayCar* C : All)
	{
		if (C->bShot)
		{	// Zeugen rennen weg. Im Feuergefecht zaehlt ein Querschlaeger nicht extra fuer die Fahndung.
			PanicUntil = FMath::Max(PanicUntil, Now + 6.f); if (C != Runner && !InCombat()) Game().OnCrime(calloway::ECrime::Angefahren);
		}
		FInsasse* Has = Insassen.FindByPredicate([C](const FInsasse& X) { return X.In.Get() == C; });
		if (!C->IsOut() && !Has) { C->bShot = false; continue; }
		if (!Has && Insassen.Num() < Most && C->Cabin() && FVector::Dist2D(C->GetActorLocation(), Eye) < Near)
		{	// Statt der festen Figur sitzt jetzt eine bewegliche dort, in derselben Haltung
			const FVector At = C->GetActorLocation(); ACallowayFighter* W = SpawnFighter(FVector(At.X, At.Y, 0) - C->GetActorRightVector() * 185.f); W->Setup(ECallowayRole::Civilian, {100.f, 0.f, 1.f}, FLinearColor(.03f, .03f, .035f), false, C->Seated().StartsWith(TEXT("Frau")), C->Seated());
			if (W->HasFigure()) { W->SitInCar(C->Cabin(), C->Place(true)); W->bBreathes = !C->IsDead(); W->Slump(true, FMath::RandBool() ? 1.f : -1.f); C->HideDriver(); FInsasse New; New.In = C; New.Who = W; Insassen.Add(New); Has = &Insassen.Last(); }
			else W->Destroy();
		}
		if (C->bShot) { C->bShot = false; if (Has && Has->Who.IsValid()) { Has->Who->ShowHit(C->ShotWay); Has->Who->bBreathes = !C->IsDead(); } }
		if (C->IsDead()) { if (Has && Has->Stage == 1) { Has->Stage = 0; Has->Who->Slump(true); } if (!Has || Has->Stage < 2) continue; }
		if (C->IsOut() && C->OutFor() > 0.f && (!Has || Has->Stage == 0)) continue;
		if (!Has) { if (C == Runner || C->CanGoOn()) { C->WakeUp(); C->Seat(C->Seated()); } else C->Abandon(); continue; } // weit weg sieht das niemand
		ACallowayFighter& W = *Has->Who;
		if (Has->Stage == 0) { if (FMath::Abs(C->Speed) > 20.f) continue; Has->Stage = 1; Has->bGoesOn = C == Runner || (C->CanGoOn() && FMath::FRand() < .45f); W.Slump(false); continue; } // erst wenn der Wagen steht
		if (Has->Stage == 1)
		{
			if (W.Slumped() > .001f) continue;
			if (Has->bGoesOn) { C->WakeUp(); C->Seat(C->Seated()); const TWeakObjectPtr<ACallowayFighter> Old = Has->Who; Insassen.RemoveAll([C](const FInsasse& X) { return X.In.Get() == C; }); if (Old.IsValid()) Old->Destroy(); continue; }
			if (!C->DoorFree()) continue; // eingeklemmt: bleibt sitzen, bis Platz ist
			C->Abandon(); W.LeaveCar(3.f); Has->Stage = 2; continue;
		}
		const float Open = W.DoorOpen(); C->SwingDoor(Open); if ((Open > .04f) != (Has->DoorWas > .04f)) UCallowayInstance::SoundAt(this, TEXT("Wagentuer"), C->GetActorLocation(), Open > .04f ? .5f : .9f, 3000.f, Open > .04f ? 1.25f : 1.f);
		Has->DoorWas = Open; if (W.RideStage() != ECallowayRide::None) continue;
		// Draussen: noch benommen, geht langsam und haelt sich die Seite
		C->SwingDoor(0.f); W.Revive(true); W.WalkPace = 95.f; W.Greet(C->GetActorLocation(), 3.f, false); SendOff(W); if (FVector::Dist2D(Eye, W.GetActorLocation()) < 1800.) Shout(W, calloway::ERuf::Schlag);
		Insassen.RemoveAll([C](const FInsasse& X) { return X.In.Get() == C; });
	}
}

// ---------------------------------------------------------------- Lucian selbst
float ACallowayMode::Fade() const { return bBlacked ? FMath::Max(FadeAlpha, static_cast<float>(calloway::fahrt::Schwarz(GetWorld()->GetTimeSeconds() - BlackAt))) : FadeAlpha; }
/** Sehr harter Unfall: Ein paar Sekunden wird es schwarz, der Wagen rollt aus. Nie im Rennen, im Kampf oder auf der Flucht, hoechstens alle vier Minuten. */
void ACallowayMode::UpdateBlackout()
{
	const float Now = GetWorld()->GetTimeSeconds(), Hard = Car->HardHit; Car->HardHit = 0.f; FPostProcessSettings& P = Car->Camera->PostProcessSettings;
	if (bBlacked)
	{
		const float T = Now - BlackAt, Rest = 1.f - T / static_cast<float>(calloway::fahrt::SchwarzZeit); const bool bEnds = Rest <= 0.f || !bDriving || Boss->bDown;
		if (T > 2.2f || bEnds) Boss->Slump(false);
		P.bOverride_DepthOfFieldFstop = P.bOverride_DepthOfFieldFocalDistance = !bEnds; P.DepthOfFieldFstop = FMath::Lerp(6.f, .9f, FMath::Clamp(Rest, 0.f, 1.f)); P.DepthOfFieldFocalDistance = 45.f; // alles verschwommen, wird langsam klar
		if (bEnds) { bBlacked = false; Car->WakeUp(); }
		return;
	}
	const calloway::EStep K = Game().Step().Kind; const bool bCalm = K != calloway::EStep::Race && K != calloway::EStep::Defend && K != calloway::EStep::Chase && K != calloway::EStep::Fight && K != calloway::EStep::Watch;
	if (Hard < 1500.f || !bDriving || !bCalm || bTest || bFadeOut || bCall || Ui != ECallowayUi::Play || Now < NextBlack || InCombat() || Game().Heat > 0.f || Boss->bDown) return;
	bBlacked = true; BlackAt = Now; NextBlack = Now + 240.f; Car->KnockOut(60.f); Boss->Phone = ECallowayPhone::Away; Boss->Slump(true, 1.f, .5f); // mit Hut nur halb, sonst stiesse die Krempe ans Lenkrad
}
