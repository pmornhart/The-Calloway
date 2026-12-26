// Was mit den Leuten in den Wagen passiert, dazu die Werkstatt fuer den eigenen Wagen.
#include "CallowayMode.h"
#include "CallowayCar.h"
#include "CallowayCity.h"
#include "CallowayFighter.h"
#include "CallowayInstance.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "Components/AudioComponent.h"

void ACallowayMode::UpdateInsassen(float DeltaSeconds)
{
	if (!Car) return;
	Car->Wet = static_cast<float>(Heaven.Nass);
	// Eigener Wagen: Beim Haendler, in der Werkstatt und im Versteck wird alles gerichtet, auch die Reifen
	const bool bAtShop = Ui == ECallowayUi::Place && !bTest && FVector::Dist2D(Car->GetActorLocation(), Boss->GetActorLocation()) < 7000. && (PlaceHideout >= 0 || PlaceEstate >= 0 || (PlaceShop >= 0 && calloway::Shops()[static_cast<size_t>(PlaceShop)].Kind == calloway::EShop::Auto));
	if (bAtShop && !bMended) Car->Repair();
	bMended = bAtShop;
	const int32 Flat = Car->Flats(); if (bDriving && Flat > FlatsWas) Say(Flat == 1 ? TEXT("Reifen geplatzt. Er zieht zur Seite.\nWerkstatt, Versteck oder neu rufen macht ihn heil.") : TEXT("Noch ein Reifen hin."), 3.5f);
	if (bDriving && Flat > FlatsWas) Mund.Melde(calloway::EAnlass::Platt, GetWorld()->GetTimeSeconds(), 1.6, 9.);
	FlatsWas = Flat;
	UpdateDrivers(); UpdateTempers(); UpdateBlackout();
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
		if (!Has && !bNoFigures && Insassen.Num() < Most && C->Cabin() && FVector::Dist2D(C->GetActorLocation(), Eye) < Near)
		{	// Statt der festen Figur sitzt jetzt eine bewegliche dort, in derselben Haltung
			const FVector At = C->GetActorLocation(); ACallowayFighter* W = SpawnFighter(FVector(At.X, At.Y, 0) - C->GetActorRightVector() * 185.f); W->Setup(ECallowayRole::Civilian, {100.f, 0.f, 1.f}, FLinearColor(.03f, .03f, .035f), false, C->Seated().StartsWith(TEXT("Frau")), C->Seated());
			if (W->HasFigure()) { W->SitInCar(C->Cabin(), C->Place(true)); W->bBreathes = !C->IsDead(); W->Slump(true, FMath::RandBool() ? 1.f : -1.f); C->HideDriver(); FInsasse New; New.In = C; New.Who = W; Insassen.Add(New); Has = &Insassen.Last(); }
			else { W->Destroy(); bNoFigures = true; } // Modelle fehlen: Dann bleibt der feste Fahrer sitzen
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

// ---------------------------------------------------------------- Aerger am Steuer
/** Ruft aus dem Fenster, mit denselben Aufnahmen wie die Leute auf dem Gehweg. */
bool ACallowayMode::CarShout(ACallowayCar& Who, calloway::ERuf Why, bool bSure)
{
	const float Now = GetWorld()->GetTimeSeconds(); if (Ui != ECallowayUi::Play || Now < Who.NextWord || (!bSure && Now < NextRuf) || Now < ChatUntil || (VoicePlayer && VoicePlayer->IsPlaying()) || Bars() > .05f) return false;
	TArray<const calloway::FRuf*> List; for (const calloway::FRuf& X : calloway::Shouts(Why)) if (calloway::passant::AusDemWagen(X.Text)) List.Add(&X);
	if (List.Num() == 0) return false;
	int32 I = FMath::RandRange(0, List.Num() - 1); const int32 Key = 5000 + static_cast<int32>(Why) * 100; if (Key + I == LastRuf) I = (I + 1) % List.Num(); LastRuf = Key + I;
	const bool bWoman = Who.Seated().StartsWith(TEXT("Frau")); const int32 K = (bWoman ? 2 : 0) + static_cast<int32>(Who.GetUniqueID() % 2); const calloway::FRuf& L = *List[I]; const std::string& Id = UCallowayInstance::Voice(L.Voice[K]) ? L.Voice[K] : L.Voice[K ^ 1];
	const float Spoken = UCallowayInstance::VoiceAt(&Who, Id, 2600.f, .95f + .01f * static_cast<float>(Who.GetUniqueID() % 11)), Long = Spoken > 0.f ? Spoken : 1.2f + .055f * static_cast<float>(L.Text.size());
	Who.NextWord = Now + 14.f; NextRuf = Now + 3.5f; ChatWho = bWoman ? TEXT("Fahrerin") : TEXT("Fahrer"); ChatText = UStr(L.Text); ChatUntil = Now + Long + .5f; return true;
}
void ACallowayMode::UpdateTempers()
{
	const float Now = GetWorld()->GetTimeSeconds(); const AActor* Me = View(); const FVector At = Me->GetActorLocation(); if (Boss->bDown || bFadeOut || bInRoom || Now < FleeUntil) return; // wer flieht, schimpft nicht
	// Gerammt: erst der Schreck, dann das Fluchen
	if (ACallowayCar* Hit = Car->Rammed.Get(); Hit && Hit->AngryAt <= 0.f) Hit->AngryAt = Now + 1.4f;
	const bool bHonks = bDriving && Car->Honks(), bFresh = bHonks && !bHonkedWas; bHonkedWas = bHonks;
	for (ACallowayCar* C : Traffic)
	{
		if (!C || C->IsPolice() || C->IsOut() || C->Seated().IsEmpty()) continue;
		const FVector To = At - C->GetActorLocation(); const double Far = To.Size2D(); if (Far > 2600.) { C->AngryAt = 0.f; continue; }
		if (C->AngryAt > 0.f && Now > C->AngryAt) { C->AngryAt = 0.f; C->Beep(.35f); CarShout(*C, FMath::RandBool() ? calloway::ERuf::Rempler : calloway::ERuf::Hupe, true); continue; }
		const double Ahead = FVector::DotProduct(To, C->GetActorForwardVector()), Side = FMath::Abs(FVector::DotProduct(To, C->GetActorRightVector()));
		// Lucian steht im Weg: erst hupen sie (ACallowayCar::Hear), dann geht das Fenster herunter
		if (C->bBlocked && C->StuckTime > 4.5f && Ahead > 0. && Ahead < 1000. && Side < 260.) { if (CarShout(*C, FMath::FRand() < .4f ? calloway::ERuf::Hupe : calloway::ERuf::Rempler, false)) C->Beep(.5f); continue; }
		// Lucian hupt von hinten: Nicht jeder laesst sich das gefallen
		if (bFresh && Ahead < 0. && Ahead > -1500. && Side < 260. && Now > C->NextWord && FMath::FRand() < .3f) C->AngryAt = Now + .7f;
	}
}

// ---------------------------------------------------------------- Lucian selbst
float ACallowayMode::Fade() const { return bBlacked ? FMath::Max(FadeAlpha, static_cast<float>(calloway::fahrt::Schwarz(GetWorld()->GetTimeSeconds() - BlackAt))) : FadeAlpha; }
/** Sehr harter Unfall: Ein paar Sekunden wird es schwarz, der Wagen rollt aus. Nie im Rennen, im Kampf oder auf der Flucht, hoechstens alle vier Minuten. */
void ACallowayMode::UpdateBlackout()
{
	const float Now = GetWorld()->GetTimeSeconds(), Hard = Car->HardHit; Car->HardHit = 0.f; FPostProcessSettings& P = Car->Camera->PostProcessSettings;
	if (bDriving && Hard > 320.f) Mund.Melde(Hard > 1000.f ? calloway::EAnlass::Unfall : calloway::EAnlass::Kratzer, Now, 1.1, Hard < 1900.f ? 9. : 25.); // wird ihm schwarz vor Augen, flucht er danach
	if (bBlacked)
	{
		const float T = Now - BlackAt, Rest = 1.f - T / static_cast<float>(calloway::fahrt::SchwarzZeit); const bool bEnds = Rest <= 0.f || !bDriving || Boss->bDown;
		if (T > 2.2f || bEnds) Boss->Slump(false);
		P.bOverride_DepthOfFieldFstop = P.bOverride_DepthOfFieldFocalDistance = !bEnds; P.DepthOfFieldFstop = FMath::Lerp(6.f, .9f, FMath::Clamp(Rest, 0.f, 1.f)); P.DepthOfFieldFocalDistance = 45.f; // alles verschwommen, wird langsam klar
		if (bEnds) { bBlacked = false; Car->WakeUp(); }
		return;
	}
	const calloway::EStep K = Game().Step().Kind; const bool bCalm = K != calloway::EStep::Race && K != calloway::EStep::Defend && K != calloway::EStep::Chase && K != calloway::EStep::Fight && K != calloway::EStep::Watch;
	if (Hard < 1900.f || !bDriving || !bCalm || bTest || bFadeOut || bCall || Ui != ECallowayUi::Play || Now < NextBlack || InCombat() || Game().Heat > 0.f || Boss->bDown) return;
	bBlacked = true; BlackAt = Now; NextBlack = Now + 240.f; Car->KnockOut(60.f); Boss->Phone = ECallowayPhone::Away; Boss->Slump(true, 1.f, .5f); // mit Hut nur halb, sonst stiesse die Krempe ans Lenkrad
}
