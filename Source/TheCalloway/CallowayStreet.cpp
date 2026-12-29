// Alles, was auf der Strasse zwischen Lucian und den Leuten passiert: ansprechen, umfahren, Polizisten zu Fuss, Markierungen, Navi-Text, Festhaengen.
#include "CallowayMode.h"
#include "CallowayCar.h"
#include "CallowayCity.h"
#include "CallowayFighter.h"
#include "CallowayInstance.h"
#include "Engine/StaticMeshActor.h"
#include "Core/CallowayBecken.h"
#include "Core/CallowayNavi.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Components/AudioComponent.h"
#include "Engine/HitResult.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"

// ---------------------------------------------------------------- Markierungen und Navi
void ACallowayMode::Marks(TArray<FCallowayMark>& Out) const
{
	if (!Boss || (Ui != ECallowayUi::Play && !OnPhoneCall()) || Bars() > .05f || Sits()) return;
	if (bStay) { RoomMarks(Out); return; }
	const calloway::FGame& G = Game(); const calloway::EStep K = G.Step().Kind; const int32 L = G.MissionLocation(); const FVector Me = View()->GetActorLocation();
	const auto Head = [](const ACallowayFighter& F) { return F.GetActorLocation() + FVector(0, 0, 122); };
	for (const ACallowayFighter* E : Enemies) if (E && !E->bDown) Out.Add({Head(*E), ECallowayMark::Enemy});
	// Von weitem zeigt ein einziges Zeichen, wohin es geht. Erst vor Ort steht eines ueber jedem, um den es geht.
	const bool bThere = L < 0 || TargetMeters() < 75.f;
	if ((K == calloway::EStep::Watch || Sneaks()) && bThere) { for (const ACallowayFighter* X : Suspects) if (X) Out.Add({Head(*X), ECallowayMark::Person}); if (Subject) Out.Add({Head(*Subject), ECallowayMark::Thing, Subject->DisplayName}); }
	if (bThere) for (const AStaticMeshActor* C : Crates) if (C) Out.Add({C->GetActorLocation() + FVector(0, 0, 90), ECallowayMark::Thing});
	if (const ACallowayFighter* W = Witness.Get()) Out.Add({Head(*W), ECallowayMark::Thing, TEXT("Ruft die Polizei")});
	if (Runner) Out.Add({Runner->GetActorLocation() + FVector(0, 0, 190), ECallowayMark::Enemy});
	if (Teller && FVector::Dist2D(Teller->GetActorLocation(), Me) < 9000.0) Out.Add({Head(*Teller), ECallowayMark::Person});
	if (Partner && bThere && !Ringing()) Out.Add({Head(*Partner), ECallowayMark::Person});
	if (bSwims) { const calloway::wasser::FLeiter& Way = calloway::wasser::Leitern()[static_cast<size_t>(calloway::wasser::Naechste({static_cast<float>(Me.X / 100.0), static_cast<float>(Me.Y / 100.0)}))]; Out.Add({FVector(Way.Wasser.X * 100.0, Way.Wasser.Y * 100.0, Way.Hoch * 100.0 + 130.0), ECallowayMark::Thing}); }
	if (bWaypoint) Out.Add({Waypoint + FVector(0, 0, 230), ECallowayMark::Goal});
	else if (L >= 0 && !G.Inside() && Enemies.Num() == 0 && (!bThere || (!Partner && K != calloway::EStep::Watch && Crates.Num() == 0)) && K != calloway::EStep::Call && K != calloway::EStep::Free && K != calloway::EStep::Chase) Out.Add({GoalPoint(L) + FVector(0, 0, 230), ECallowayMark::Goal});
	if (!bDriving && Car) { const double D = FVector::Dist2D(Car->GetActorLocation(), Me); if (D > 700.0 && D < 9000.0) Out.Add({Car->GetActorLocation() + FVector(0, 0, 190), ECallowayMark::MyCar}); }
}
FString ACallowayMode::FarText() const { const std::string T = calloway::navi::Text(FarShown); return T.empty() ? FString(TEXT("Gleich da")) : UStr(T); }
FString ACallowayMode::TurnText() const
{
	if (Road.empty()) return PlanNow >= 0 && bPlanThere ? TEXT("Du bist da") : bWaypoint ? TEXT("Gleich da") : TEXT("Such dir ein Ziel auf der Karte");
	if (bExit) return TurnShown <= 0 ? TEXT("Ausfahrt ") + ExitName : TEXT("In ") + UStr(calloway::navi::Text(TurnShown)) + TEXT(" Ausfahrt ") + ExitName;
	if (TurnWay == 0) return FarShown == 0 ? TEXT("Gleich da") : TEXT("Geradeaus bis zum Ziel");
	const FString Way = TurnWay > 0 ? TEXT("rechts") : TEXT("links");
	return TurnShown == 0 ? TEXT("Jetzt ") + Way : TEXT("In ") + UStr(calloway::navi::Text(TurnShown)) + TEXT(" ") + Way;
}
void ACallowayMode::UpdateNaviText()
{
	const float D = TargetMeters(), W = RouteMeters(), Far = W >= 0.f ? W : bWaypoint ? static_cast<float>(FVector::Dist2D(Boss->GetActorLocation(), Waypoint)) / 100.f : D;
	FarShown = Far < 0.f ? -1 : calloway::navi::Ruhig(Far, FarShown);
	calloway::navi::FAnsage A = calloway::navi::Ansage(Road); const bool bOff = !ExitName.IsEmpty() && (A.Art == 0 || A.Nach >= ExitAt - 1.f); if (bOff) { A.Art = 1; A.Nach = ExitAt; } // Ausfahrten liegen immer rechts
	if (A.Art != TurnWay || bOff != bExit) TurnShown = -1;
	bExit = bOff;
	TurnWay = A.Art; TurnShown = A.Art == 0 ? -1 : calloway::navi::Ruhig(A.Nach, TurnShown);
}

// ---------------------------------------------------------------- Leute ansprechen
ACallowayFighter* ACallowayMode::Chatter() const
{
	if (Ui != ECallowayUi::Play || bDriving || !Boss || Boss->bDown || InCombat() || Sits() || bStay) return nullptr;
	const FVector B = Boss->GetActorLocation(), F = Boss->GetActorForwardVector(); ACallowayFighter* Best = nullptr; double Far = 340.0;
	for (const TArray<TObjectPtr<ACallowayFighter>>* List : {&Walkers, &Guards}) for (ACallowayFighter* W : *List)
	{
		if (!W || W == Partner || W->bPanic || W->IsKnockedDown() || W->bDown || W->IsRiding()) continue;
		const FVector To = W->GetActorLocation() - B; const double D = To.Size2D(); if (D < Far && (D < 130.0 || FVector::DotProduct(To.GetSafeNormal2D(), F) > .1)) { Far = D; Best = W; }
	}
	return Best;
}
void ACallowayMode::Chat(ACallowayFighter& With)
{
	const FVector B = Boss->GetActorLocation(), W = With.GetActorLocation(); const float Now = GetWorld()->GetTimeSeconds();
	Boss->SetActorRotation((W - B).GetSafeNormal2D().Rotation()); With.bGreeted = true; With.bTalksWalking = false; With.Phone = ECallowayPhone::Away; With.Greet(B, 5.f, FMath::FRand() < .4f);
	// Wer gerade Schuesse gehoert hat oder Lucians Ruf kennt, hat Angst
	const int32 Mood = Guards.Contains(&With) ? 0 : Now < PanicUntil + 40.f || Game().Wanted() > 0 ? 1 : FMath::RandRange(0, 2);
	ChatUntil = 0.f; Hello(With, Mood);
}
/** Gruss, Bemerkung oder Angst, je nach Laune. Gesprochen wird nur, was zur Stimme der Figur passt. Wer er ist, wissen die Leute erst, wenn es in der Zeitung steht. */
bool ACallowayMode::Hello(ACallowayFighter& Who, int32 Mood)
{
	const std::vector<calloway::FGruss>& List = calloway::Greetings(Mood); TArray<int32> Fit, Any;
	for (int32 I = 0; I < static_cast<int32>(List.size()); ++I) { const calloway::FGruss& G = List[static_cast<size_t>(I)]; if (G.Who / 2 != Who.VoiceKind / 2 || (G.bKnown && !Game().KnownInTown())) continue; Any.Add(I); if (UCallowayInstance::Voice(G.Voice)) Fit.Add(I); }
	const TArray<int32>& Take = Fit.Num() > 0 ? Fit : Any; if (Take.Num() == 0 || GetWorld()->GetTimeSeconds() < ChatUntil) return false;
	const calloway::FGruss& G = List[static_cast<size_t>(Take[FMath::RandRange(0, Take.Num() - 1)])]; Say3D(Who, G.Text, G.Voice); return true;
}
bool ACallowayMode::Shout(ACallowayFighter& Who, calloway::ERuf Why, bool bSure)
{
	const float Now = GetWorld()->GetTimeSeconds(); const std::vector<calloway::FRuf>& List = calloway::Shouts(Why);
	if (List.empty() || Who.bLimp || Ui != ECallowayUi::Play || Now < Who.NextWord || (!bSure && Now < NextRuf) || Now < ChatUntil - (bSure ? 1.2f : 0.f) || (VoicePlayer && VoicePlayer->IsPlaying()) || Bars() > .05f) return false;
	int32 I = FMath::RandRange(0, static_cast<int32>(List.size()) - 1); if (static_cast<int32>(Why) * 100 + I == LastRuf) I = (I + 1) % static_cast<int32>(List.size()); LastRuf = static_cast<int32>(Why) * 100 + I;
	// Gibt es die Aufnahme dieser Stimme noch nicht, spricht die andere Stimme desselben Geschlechts
	const calloway::FRuf& L = List[static_cast<size_t>(I)]; const int32 K = FMath::Clamp(Who.VoiceKind, 0, calloway::kVoices - 1); const std::string& Id = UCallowayInstance::Voice(L.Voice[K]) ? L.Voice[K] : L.Voice[K ^ 1];
	NextRuf = Now + 3.5f; Say3D(Who, L.Text, Id); return true;
}
void ACallowayMode::Say3D(ACallowayFighter& Who, const std::string& Text, const std::string& VoiceId)
{
	const float Now = GetWorld()->GetTimeSeconds(), Spoken = UCallowayInstance::VoiceAt(&Who, VoiceId, 2200.f, Who.VoicePitch), Long = Spoken > 0.f ? Spoken : 1.2f + .055f * static_cast<float>(Text.size());
	Who.Talk(VoiceId, Text, Long); Who.NextWord = Now + Long + 1.6f; ChatWho = Guards.Contains(&Who) ? Who.DisplayName : FString(Who.VoiceKind < 2 ? TEXT("Passant") : TEXT("Passantin")); ChatText = UStr(Text); ChatUntil = Now + Long + .5f;
}

// ---------------------------------------------------------------- Angefahren
void ACallowayMode::UpdateStruck()
{
	const float Now = GetWorld()->GetTimeSeconds();
	const auto Clear = [this, Now](ACallowayCar& By, bool bMine)
	{
		for (const ACallowayCar::FStruck& S : By.Struck)
		{
			ACallowayFighter* F = Cast<ACallowayFighter>(S.Who.Get()); if (!F || F->IsRiding()) continue;
			if (F == Boss) { if (S.Pace > 300.f) Mund.Melde(calloway::EAnlass::Sturz, Now, .8, 6.); continue; }
			if (Enemies.Contains(F)) { if (S.Pace > 450.f) F->Hurt(F->Stats.Health * 2.f); continue; }
			if (S.Pace < 170.f || F->bDown || Guards.Contains(F) || F == Partner || F == Keeper || F == Subject || Suspects.Contains(F)) continue;
			F->KnockDown(S.Way, FMath::Clamp(S.Pace / 550.f, 1.f, 3.f)); UCallowayInstance::SoundAt(this, TEXT("Schlag"), F->GetActorLocation(), FMath::Clamp(S.Pace / 900.f, .4f, 1.f), 5000.f, .82f); if (Walkers.Contains(F)) Shout(*F, calloway::ERuf::Schlag);
			if (!bMine) continue;
			PanicUntil = FMath::Max(PanicUntil, Now + 5.f); Crime(calloway::ECrime::Angefahren, F->GetActorLocation(), S.Pace > 700.f, F);
		}
		By.Struck.Reset();
	};
	if (Car) Clear(*Car, bDriving);
	for (ACallowayCar* C : Traffic) if (C && C->Struck.Num() > 0) Clear(*C, false);
}

// ---------------------------------------------------------------- Polizisten zu Fuss
/** Steigen aus der Streife, laufen hinterher und nehmen fest. Schiessen nur, wenn er sich wehrt. true: Einer hat Lucian am Kragen. */
bool ACallowayMode::UpdateOfficers(const TArray<ACallowayCar*>& Patrols, int32 Hunters)
{
	const float Now = GetWorld()->GetTimeSeconds(); const FVector B = View()->GetActorLocation(); const double Pace = bDriving ? FMath::Abs(Car->Speed) : Boss->GetVelocity().Size2D(); bool bHeld = false;
	const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0);
	for (int32 I = Officers.Num() - 1; I >= 0; --I)
	{
		ACallowayFighter* O = Officers[I]; if (!O || O->bDown) { Officers.RemoveAt(I); continue; }
		const FVector P = O->GetActorLocation(); const double D = FVector::Dist2D(P, B); const bool bChase = Hunters > 0 && (ArrestStep > 0 || Law.Phase == calloway::polizei::EPhase::Jagd) && D < 7000.0, bSearch = Hunters > 0 && !bChase && Law.Phase == calloway::polizei::EPhase::Suche && FVector::Dist2D(P, LawPlace()) < 6000.0;
		ACallowayCar* Own = O->OwnCar.Get();
		if (O->IsRiding())
		{	// steigt gerade aus: Tuer auf, hinaus, Tuer zu
			if (!Own) { O->Destroy(); Officers.RemoveAt(I); continue; }
			Own->SwingDoor(O->DoorOpen(), O->bDrivesOwn); if (O->RideStage() == ECallowayRide::None) Own->SwingDoor(0.f, O->bDrivesOwn);
			continue;
		}
		if (O->IsKnockedDown()) continue;
		if (bChase)
		{
			O->bPanic = D > 260.0; O->FollowTarget = bDriving ? B - View()->GetActorRightVector() * 170.f : ShopWay(O->GetActorLocation(), B); // rennt, bis er da ist
			if (D < (bDriving ? 330.0 : 185.0) && Pace < 260.0) { bHeld = true; O->Greet(B, .4f, false); }
			continue;
		}
		if (bSearch)
		{	// Er ist weg: Sie laufen die Gegend ab, jeder in seine Richtung
			const calloway::polizei::V2 To = Law.Fussziel(I); O->bPanic = false; O->FollowTarget = FVector(To.X * 100.0, To.Y * 100.0, P.Z); continue;
		}
		// Vorbei: zurueck zum Wagen. Verschwindet erst, wenn niemand hinsieht oder er eingestiegen ist.
		O->bPanic = false; ACallowayCar* Near = Own; double Far = Own ? FVector::Dist2D(Own->GetActorLocation(), P) : 1e12; if (!Own) for (ACallowayCar* C : Patrols) { const double X = FVector::Dist2D(C->GetActorLocation(), P); if (X < Far) { Far = X; Near = C; } }
		O->FollowTarget = Near ? Near->GetActorLocation() - Near->GetActorRightVector() * 150.f : P + (P - B);
		const bool bSeen = Cam && D < 9000.0 && FVector::DotProduct((P - Cam->GetCameraLocation()).GetSafeNormal(), Cam->GetCameraRotation().Vector()) > .5;
		if (Far < 260.0 || (!bSeen && D > 2500.0))
		{
			if (Own) { Own->SwingDoor(0.f, O->bDrivesOwn); (O->bDrivesOwn ? Own->bCopDrives : Own->bCopRides) = true; if (O->bDrivesOwn) Own->Seat(Own->Seated().IsEmpty() ? FString(TEXT("Mann3")) : Own->Seated()); if (Far < 260.0) UCallowayInstance::SoundAt(this, TEXT("Wagentuer"), P, .8f, 4000.f); }
			O->Destroy(); Officers.RemoveAt(I);
		}
	}
	const FVector Scene = Law.Phase == calloway::polizei::EPhase::Jagd ? B : LawPlace(); const bool bOnFoot = Law.Phase == calloway::polizei::EPhase::Jagd ? Pace <= 900.0 : Law.Phase == calloway::polizei::EPhase::Suche;
	if (Hunters <= 0 || Now < NextOfficer || Officers.Num() >= FMath::Min(6, Hunters * 2) || !bOnFoot) return bHeld;
	for (ACallowayCar* C : Patrols)
	{
		// In jeder Streife sitzen zwei: erst der Beifahrer, dann der Fahrer. Danach ist sie leer, Verstaerkung kommt mit dem naechsten Wagen
		const bool bDriver = !C->bCopRides; if ((bDriver && !C->bCopDrives) || C->IsOut() || FVector::Dist2D(C->GetActorLocation(), Scene) > 2600.0 || FMath::Abs(C->Speed) > 25.f) continue;
		if (Officers.ContainsByPredicate([C](const TObjectPtr<ACallowayFighter>& X) { return X && X->OwnCar.Get() == C && X->IsRiding(); })) continue; // einer nach dem anderen
		const FVector Side = C->GetActorRightVector() * (bDriver ? -175.f : 175.f), At = C->GetActorLocation() + Side;
		ACallowayFighter* O = SpawnFighter(At); O->Setup(ECallowayRole::Civilian, {100.f, 0.f, 1.f}, FLinearColor(.008f, .012f, .03f), false, Officers.Num() % 3 == 2, FString::Printf(TEXT("Polizist %d"), Officers.Num() + 1));
		O->Dye(FLinearColor(.006f, .011f, .032f), .94f); O->bWalks = true; O->bGreeted = true; O->Frail = .34f; O->SetActorRotation((Scene - At).GetSafeNormal2D().Rotation()); Officers.Add(O); NextOfficer = Now + .9f;
		O->OwnCar = C; O->bDrivesOwn = bDriver; (bDriver ? C->bCopDrives : C->bCopRides) = false; if (bDriver) { if (ACallowayFighter* Old = PullOut(*C)) Old->Destroy(); C->HideDriver(); }
		if (O->HasFigure() && C->Cabin() && C->DoorFree(bDriver)) { O->SitInCar(C->Cabin(), C->Place(bDriver)); O->LeaveCar(1.5f); }
		UCallowayInstance::SoundAt(this, TEXT("Wagentuer"), At, .8f, 4000.f); break;
	}
	return bHeld;
}
/** Ab Stufe 3 stellt die Polizei weiter vorn zwei Wagen quer. Man kann drumherum fahren oder hindurch. */
void ACallowayMode::Roadblock()
{
	const float Now = GetWorld()->GetTimeSeconds(); if (!bDriving || Game().Wanted() < 3 || Law.Phase != calloway::polizei::EPhase::Jagd || Car->Speed < 900.f || Now < NextBlock) return;
	NextBlock = Now + 32.f; const FTransform T = ACallowayCity::Parking(Car->GetActorLocation() + Car->GetActorForwardVector() * 13000.f); const FVector Dir = T.GetRotation().RotateVector(FVector(1, 0, 0)), Side(-Dir.Y, Dir.X, 0), Mid = T.GetLocation() - Side * 560.f;
	if (FVector::Dist2D(Mid, Car->GetActorLocation()) < 8000.0) return;
	if (InSight(Mid + FVector(0, 0, 90))) { NextBlock = Now + 1.5f; return; } // erst hinter der naechsten Kurve
	for (int32 I = 0; I < 2; ++I)
	{
		ACallowayCar* C = ACallowayCar::Make(GetWorld()); if (!C) return; C->Paint(FLinearColor(.008f, .008f, .01f), false, 0, true); C->Seat(TEXT(""));
		C->SetActorTransform(FTransform((Side * (I ? 1.f : -1.f) + Dir * .35f).Rotation(), Mid + Side * (I ? 330.f : -330.f) + Dir * (I ? 120.f : -120.f) + FVector(0, 0, 75))); C->Hunt(View()); Parked.Add(C);
	}
	Say(TEXT("Straßensperre voraus!"), 2.5f);
}

// ---------------------------------------------------------------- Nie festhaengen
void ACallowayMode::UpdateStuck(float DeltaSeconds)
{
	if (bDriving || bSwims || Boss->bDown || bInRoom || bBench || Boss->IsRiding() || Boss->IsKnockedDown()) { InWall = 0.f; return; }
	const FVector P = Boss->GetActorLocation(); FCollisionQueryParams Q; Q.AddIgnoredActor(Boss);
	const bool bInside = GetWorld()->OverlapBlockingTestByChannel(P + FVector(0, 0, 8), FQuat(FVector(0, 0, 1), 0.0), ECC_Pawn, FCollisionShape::MakeBox(FVector(17, 17, 62)), Q), bLost = P.Z < ACallowayCity::GroundAt(GetWorld(), P, Boss) - 60.0 && !InSea(P);
	if (!bInside && !bLost)
	{
		InWall = 0.f; const float Now = GetWorld()->GetTimeSeconds();
		if (Now > NextGood && !Boss->GetCharacterMovement()->IsFalling()) { NextGood = Now + .5f; if (LastGood.Num() >= 6) LastGood.RemoveAt(0); LastGood.Add(P); }
		return;
	}
	InWall += DeltaSeconds; if (InWall < .7f && !bLost) return;
	InWall = 0.f; const FRotator Yaw(0, Boss->GetActorRotation().Yaw, 0);
	while (LastGood.Num() > 0) if (const FVector To = LastGood.Pop(); Boss->TeleportTo(To, Yaw)) return;
	SetOnStreet(P);
}
/** Stellt Lucian auf den naechsten Gehweg. */
void ACallowayMode::SetOnStreet(const FVector& Near)
{
	const FTransform T = ACallowayCity::Parking(Near); const FVector Dir = T.GetRotation().RotateVector(FVector(1, 0, 0)), Side(-Dir.Y, Dir.X, 0); const FRotator Yaw = Dir.Rotation();
	for (const float Out : {330.f, 420.f, 240.f, -300.f}) if (Boss->TeleportTo(T.GetLocation() + Side * Out + FVector(0, 0, 112), Yaw)) return;
}

// ---------------------------------------------------------------- Schuesse durch und aus Wagen
void ACallowayMode::Bullet(const FVector& From, const FVector& To, ACallowayFighter* Shooter)
{
	if (bInRoom) return;
	const FVector End = To + (To - From).GetSafeNormal() * 40.;
	// Geparkte Wagen am Strassenrand sind nur Bilder, bis sie jemand trifft. Hoechstens einer je Schuss.
	if (Parked.Num() < 24 && FVector::Dist2D(From, View()->GetActorLocation()) < 4000.0)
	{	// Lueckenlos entlang des Schusses. Er endet vorn am unsichtbaren Kasten des Wagens, darum zaehlt auch, wer knapp dahinter steht.
		const double Far = FMath::Min(FVector::Dist(From, End), 4500.0); const FVector Dir = (End - From).GetSafeNormal();
		for (double D = 30.0; D < Far + 60.0; D += 55.0)
		{
			const FVector P = From + Dir * D; FTransform T; if (!City->ParkedAt(P, T)) continue;
			const FVector In = T.InverseTransformPosition(P); if (FMath::Abs(In.X) > 275.0 || FMath::Abs(In.Y) > 125.0 || In.Z > 95.0 || In.Z < -70.0) continue;
			int32 Form = 0; FLinearColor Color; int32 Plate = 0; if (!City->TakeParked(P, T, Form, Color, Plate)) break;
			ACallowayCar* C = ACallowayCar::Make(GetWorld()); if (!C) break; C->Paint(Color, false, Form); C->Plate(Plate); C->SetActorTransform(T); KeepParked(C); break;
		}
	}
	// Die eigenen Reifen platzen in Rennen und Verfolgungen nur, wenn Lucian selbst hineinschiesst: Da waere es sonst reines Pech
	const calloway::EStep K = Game().Step().Kind; const bool bHeld = Shooter != Boss && (K == calloway::EStep::Race || K == calloway::EStep::Chase || K == calloway::EStep::Ride);
	// Endet der Schuss an einem Wagen, geht er dort noch durch die Fahrgastzelle: Die Scheiben sitzen ein gutes Stueck hinter dem Kasten, an dem die Kugel haengen bleibt
	const FVector Flight = (To - From).GetSafeNormal();
	const auto Through = [&](ACallowayCar* C)
	{
		if (!C) return; const FVector In = C->GetActorTransform().InverseTransformPosition(To); const bool bStuck = FMath::Abs(In.X) < C->HalfSize().X + 40. && FMath::Abs(In.Y) < C->HalfSize().Y + 40. && In.Z > -80. && In.Z < 120.;
		C->Pierce(From, bStuck ? To + Flight * 560. : End, !(bHeld && (C == Car || C == OwnCar)), Shooter == Boss);
	};
	const bool bInside = Shooter && Shooter->IsRiding(); TArray<ACallowayCar*> Cars; for (TActorIterator<ACallowayCar> It(GetWorld()); It; ++It) if (!It->IsHidden() && !(bInside && *It == Car)) Cars.Add(*It); for (ACallowayCar* C : Cars) Through(C); // jeder Wagen, egal wem er gehoert. Von innen schlaegt SmashOut die Scheibe ein
}
void ACallowayMode::SmashOut(const FVector& Target)
{
	const FVector To = Car->GetActorTransform().InverseTransformPosition(Target); const double Angle = FMath::RadiansToDegrees(FMath::Atan2(To.Y, To.X));
	Car->BreakPane(FMath::Abs(Angle) < 38.0 ? 0 : FMath::Abs(Angle) > 145.0 ? 1 : Angle < 0.0 ? 2 : 3, (Target - Car->GetActorLocation()).GetSafeNormal());
}
void ACallowayMode::ShootFromCar()
{
	// Gleiche Trefferquote und gleiches Tempo wie zu Fuss, damit die Schwierigkeit gleich bleibt
	for (ACallowayFighter* G : Guards)
	{
		if (!G || !G->IsRiding() || G->bDown) continue;
		ACallowayFighter* Best = nullptr; double Near = 1900.0; const FVector C = Car->GetActorLocation() + FVector(0, 0, 60);
		for (ACallowayFighter* E : Enemies) if (E && !E->bDown) if (const double D = FVector::Dist2D(E->GetActorLocation(), C); D < Near) { Near = D; Best = E; }
		if (!Best) continue;
		FHitResult Hit; if (GetWorld()->LineTraceSingleByObjectType(Hit, C, Best->GetActorLocation() + FVector(0, 0, 40), FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionQueryParams())) continue;
		const bool bHit = FMath::FRand() < .5f; const FVector Aim = Best->GetActorLocation() + (bHit ? FVector(0, 0, 30) : FVector(FMath::FRandRange(-90.f, 90.f), FMath::FRandRange(-90.f, 90.f), 95));
		if (G->Shoot(Aim, bHit ? Best : nullptr)) SmashOut(Aim);
	}
}
