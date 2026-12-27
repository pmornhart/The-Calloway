// Ruhige Schritte der Geschichte: durch eine Tuer gehen, sich hinsetzen, jemanden mitnehmen. Dazu Zeitspruenge, Kassen und kleine Geschichten von der Strasse.
#include "CallowayMode.h"
#include "Core/CallowayRunde.h"
#include "Core/CallowayFluss.h"
#include "CallowayCar.h"
#include "CallowayCity.h"
#include "CallowayFighter.h"
#include "CallowayInstance.h"
#include "CallowayUi.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"

// ---------------------------------------------------------------- Zimmer
/** Das passende Zimmer: aus Story/szenen.txt, sonst nach der Art des Hauses. */
const calloway::szene::FRaum& ACallowayMode::RoomFor() const
{
	const calloway::FGame& G = Game(); const std::string Who = G.RoomPerson(); if (!Who.empty()) if (const calloway::szene::FRaum* R = calloway::szene::Raum(G.Mission().Id, Who)) return *R;
	static const calloway::szene::FRaum Bar = {"", "", "Bar", 0}, Salon = {"", "", "Salon", 0}, Halle = {"", "", "Halle", 0};
	const int32 L = LastDoor; if (L < 0 || L >= calloway::kLocations) return Salon; const std::string& Id = calloway::Locations()[static_cast<size_t>(L)].Id;
	for (const char* X : {"reiher", "club", "casino", "spielhalle", "weinkeller", "fischmarkt"}) if (Id == X) return Bar;
	for (const char* X : {"hafen", "werft", "kuehlhaus", "depot", "lagerhaus", "stahlwerk", "schrottplatz", "werkstatt", "tankstelle", "kraftwerk", "garage", "druckerei", "boxhalle", "taxi", "schleuse", "bootsverleih", "gestuet"}) if (Id == X) return Halle;
	return Salon;
}
/** Im Dunkeln durch die Tuer: Lucian steht danach drinnen und laeuft frei herum, wer dort wartet, sitzt oder steht schon. */
void ACallowayMode::WalkIn()
{
	CloseRoom(); LastDoor = Game().Step().Location; if (Game().OnEnter(LastDoor)) { LastKey.Reset(); SyncStep(); }
}
/** Baut das Zimmer auf, sobald die Geschichte drinnen spielt. Auch nach dem Laden mitten im Gespraech. */
void ACallowayMode::SettleIn()
{
	const calloway::FGame& G = Game(); if (bStay || bInRoom || !InStory() || !Boss || bPhotos) return;
	if (LastDoor < 0) LastDoor = FMath::Max(0, G.MissionLocation());
	OutOfCar();
	const FString Host = UStr(G.RoomPerson()); if (!Host.IsEmpty()) Invite(Host, ACallowayCity::Off(ACallowayCity::LocationPoint(LastDoor), FVector(0, 160, 0)));
	if (OpenRoom(RoomFor()) && Widget.IsValid()) Widget->Refresh();
}
void ACallowayMode::WalkOut()
{
	if (!bStay) return;
	if (bOwnRoom)
	{	// zurueck in den begehbaren Reiher, vor die Tuer, durch die er gerade kommt
		const bool bBed = bUp; FTransform At = BossBack; if (!HomeDoor(bBed, At)) At = BossBack; CloseRoom(); Boss->TeleportTo(At.GetLocation(), At.GetRotation().Rotator());
		if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) { PC->SetControlRotation(FRotator(-8, At.GetRotation().Rotator().Yaw, 0)); PC->SetViewTarget(View()); } return;
	}
	const calloway::FStep& S = Game().Step(); const int32 L = FMath::Max(0, LastDoor);
	if (Partner && !bVisit && !bPartnerIsGuard && UStr(S.Who) != Partner->DisplayName) { Partner->Destroy(); Partner = nullptr; } // bleibt drinnen
	CloseRoom(); UCallowayInstance::SoundAt(this, TEXT("Ladentuer"), Boss->GetActorLocation(), .7f, 3000.f);
	const FVector Door = ACallowayCity::HouseDoor(L), P = ACallowayCity::Off(Door, FVector(0, -150, 110)); const FRotator Look = ACallowayCity::Facing(Door, -90.f); Boss->TeleportTo(P, Look); PlaceTeam(P, ACallowayCity::Facing(Door, 0.f).Yaw); // die anderen warten neben der Tuer, nicht in der Wand
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) { PC->SetControlRotation(FRotator(-6, Look.Yaw, 0)); PC->SetViewTarget(View()); }
}
/** Jemand gehoert zur Szene: ein Bodyguard, wenn er so heisst, sonst eine neue Figur. */
void ACallowayMode::Invite(const FString& Name, const FVector& At, bool bAtOnce)
{
	if (Partner) return;
	for (ACallowayFighter* X : Guards) if (X && X->DisplayName == Name) { Partner = X; bPartnerIsGuard = true; }
	// Wer mit im Wagen sitzt, steigt am Ziel selbst aus und geht das letzte Stueck, siehe UpdateRiders
	const bool bWalksUp = !bAtOnce && !bPhotos && Car && FVector::Dist2D(Car->GetActorLocation(), At) < 4500.0; PartnerUntil = GetWorld()->GetTimeSeconds() + 25.f;
	if (bPartnerIsGuard && bWalksUp && (Partner->IsRiding() || Partner->IsBoarding())) { Partner->FollowTarget = At; return; }
	if (bPartnerIsGuard) { Partner->Ride(nullptr); Partner->TeleportTo(ACallowayCity::Stand(GetWorld(), At), Partner->GetActorRotation()); Partner->FollowTarget = At; return; }
	if (Rider && Rider->DisplayName == Name)
	{
		Partner = Rider; Rider = nullptr; if (bWalksUp && (Partner->IsRiding() || Partner->IsBoarding())) { Partner->bWalks = true; Partner->WalkPace = 200.f; Partner->FollowTarget = At; return; }
		Partner->bWalks = false; const bool bFar = Partner->IsRiding() || FVector::Dist2D(Partner->GetActorLocation(), At) > 1500.0;
		Partner->Ride(nullptr); if (bFar) Partner->TeleportTo(ACallowayCity::Stand(GetWorld(), At), Partner->GetActorRotation()); return;
	}
	Partner = SpawnNamed(Name, At);
}
/** Kamera im Zimmer, solange niemand spricht: ein ruhiges Bild, das man mit der Maus ein Stueck drehen kann. */
void ACallowayMode::FrameRoom(float DeltaSeconds)
{
	const bool bTable = Room && Room->Art < 2; const FVector Mid = RoomAt + FVector(0, 0, bTable ? 104 : 122); const float Now = GetWorld()->GetTimeSeconds();
	RoomYaw = FMath::FInterpTo(RoomYaw, RoomLook, DeltaSeconds, 4.f); const float A = FMath::DegreesToRadians(-90.f + RoomYaw + 3.f * FMath::Sin(Now * .13f));
	const FVector Eye = Mid + FVector(FMath::Cos(A) * 285.f, FMath::Sin(A) * 262.f, 26.f + 4.f * FMath::Sin(Now * .19f)); Shot(Eye, Mid, 60.f, Boss, true);
}
void ACallowayMode::LookAround(float Yaw) { RoomLook = FMath::Clamp(RoomLook + Yaw, -52.f, 52.f); }

// ---------------------------------------------------------------- Hinsetzen
bool ACallowayMode::CanRest() const { return Ui == ECallowayUi::Play && !bDriving && !bInRoom && !bBench && Game().Step().Kind == calloway::EStep::Sit && !Boss->bDown && (Game().MissionLocation() < 0 || TargetMeters() < 2.6f); }
/** Lucian setzt sich auf die Bank, die dort immer schon steht. Nur wenn sie jemand umgefahren hat, bringt er eine eigene mit. */
void ACallowayMode::SitDown()
{
	if (!CanRest()) return;
	const int32 L = Game().MissionLocation(); FTransform Seat(FRotator(0, Boss->GetActorRotation().Yaw, 0), Boss->GetActorLocation()); bOwnBench = L < 0 || !City || !City->BenchAt(L, Seat);
	const FRotator Look = Seat.GetRotation().Rotator(); const FVector Way = Look.Vector(), P = Seat.GetLocation() + (L < 0 ? FVector::ZeroVector : Way * calloway::griff::kBankVorn);
	bBench = true; bHatDown = false; Boss->GetCharacterMovement()->StopMovementImmediately(); Boss->GetCharacterMovement()->DisableMovement(); Boss->SetActorLocationAndRotation(FVector(P.X, P.Y, Boss->GetActorLocation().Z), Look); Boss->Stage(true); if (bOwnBench) Boss->TakeSeat(false, true); Boss->Act("setzen"); RoomYaw = RoomLook = 0.f;
	if (Partner) { const FVector By = P + FRotator(0, Look.Yaw + 90.f, 0).Vector() * 150.f + Way * 15.f; Partner->SetActorLocationAndRotation(FVector(By.X, By.Y, Partner->GetActorLocation().Z), FRotator(0, Look.Yaw - 25.f, 0)); }
}
void ACallowayMode::GetUp()
{
	if (Game().Step().Kind == calloway::EStep::Sit) Game().SkipSit();
	LeaveBench();
}
void ACallowayMode::LeaveBench()
{
	if (!bBench) return;
	bBench = false; Boss->Stage(false); Boss->CutScene(); Boss->SetActorLocation(Boss->GetActorLocation() + Boss->GetActorForwardVector() * (bOwnBench ? 0.f : 60.f)); Boss->GetCharacterMovement()->SetMovementMode(MOVE_Walking); FilmLight(false); // einen Schritt vor die Bank
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) { PC->SetControlRotation(FRotator(-8, Boss->GetActorRotation().Yaw, 0)); PC->SetViewTargetWithBlend(View(), .8f); }
}
/** Auf der Bank: Die Kamera steht vor Lucian und wandert ganz langsam. */
void ACallowayMode::FrameBench(float DeltaSeconds)
{
	if (FrameTalker()) return;
	// Am Grab nimmt er aus Respekt den Hut ab und haelt ihn auf dem Schoss
	if (!bHatDown && Boss->Seated() >= 1.f && !bOwnBench) { const int32 L = Game().MissionLocation(); bHatDown = true; if (L >= 0 && calloway::Locations()[static_cast<size_t>(L)].Id == "friedhof") { Boss->Act("traurig"); Boss->Act("hut_schoss"); } }
	RoomYaw = FMath::FInterpTo(RoomYaw, RoomLook, DeltaSeconds, 4.f); const float Now = GetWorld()->GetTimeSeconds(); const FVector Head = Boss->HeadPoint(), Way = FRotator(0, Boss->GetActorRotation().Yaw + 34.f + RoomYaw * 1.6f + 5.f * FMath::Sin(Now * .09f), 0).Vector();
	Shot(Head + Way * 330.f + FVector(0, 0, 18), Head - FVector(0, 0, 26), 46.f, Boss);
}

/** Vor dem Menue, dem Laden und einem Neustart: alles Ruhige beenden, ohne dass es zaehlt. */
void ACallowayMode::ResetCalm()
{
	LeaveBench(); CloseRoom();
	if (Rider) { Rider->Destroy(); Rider = nullptr; } if (Goes) { Goes->Destroy(); Goes = nullptr; } if (MaraWalk) { MaraWalk->Destroy(); MaraWalk = nullptr; } if (Waiting) { Waiting->Destroy(); Waiting = nullptr; } if (Teller) { Teller->Destroy(); Teller = nullptr; } RideLines.clear(); RideAt = 0; ChatUntil = CardUntil = 0.f; LastDoor = -1;
	Mund.Vergiss(); QuipAt = -9.f; bChased = bSeenByLaw = false;
}

// ---------------------------------------------------------------- Mitfahrer
void ACallowayMode::StartRide()
{
	if (bPhotos) return;
	const calloway::FStep& S = Game().Step(); const FString Name = UStr(S.Who); RideLines = Game().VisibleLines(S.Lines); RideAt = 0; RideNext = -1.f;
	bool bGuard = false; for (const ACallowayFighter* X : Guards) bGuard = bGuard || (X && X->DisplayName == Name);
	if (bGuard || (Rider && Rider->DisplayName == Name)) return;
	if (Goes && Goes->DisplayName == Name) { Rider = Goes; Goes = nullptr; return; } // sitzt noch da: Er bleibt einfach
	DropRider();
	for (int32 I = Walkers.Num() - 1; I >= 0; --I) if (Walkers[I] && Walkers[I]->DisplayName == Name && !Walkers[I]->bDown) { Rider = Walkers[I]; DropWalker(I); Rider->EndWait(); Rider->bWalks = true; if (bDriving) WaitForTeam(12.f); return; } // laeuft noch hier herum und kommt einfach zurueck
	const FVector B = View()->GetActorLocation(), F = View()->GetActorForwardVector(), R = View()->GetActorRightVector(); FVector At = B - F * 160.f + R * 120.f;
	// Sitzt Lucian schon am Steuer, haelt er an. Der andere kommt vom Rand herbei, moeglichst von dort, wo die Kamera nicht hinsieht.
	const bool bStops = bDriving && !Rushed() && FMath::Abs(Car->Speed) < 1400.f;
	if (bStops) { At = B - F * 1150.f + R * 360.f; for (const FVector& X : {At, B - F * 1150.f - R * 360.f, B - F * 1700.f + R * 380.f, B + F * 1500.f + R * 420.f}) if (!InSight(X)) { At = X; break; } }
	Rider = SpawnNamed(Name, At); Rider->bWalks = true; Rider->WalkPace = 330.f; if (bStops) WaitForTeam(12.f); else if (bDriving) SeatNext(*Rider);
}
/** Wer mitgefahren ist und nicht mehr gebraucht wird, geht als Fussgaenger seiner Wege. */
void ACallowayMode::DropRider(bool bAtOnce)
{
	if (!Rider) return;
	ACallowayFighter* W = Rider; Rider = nullptr; W->DuckWish = 0.f;
	if (!W->IsRiding() && W->IsBoarding()) W->LeaveCar(); // war erst auf dem Weg zur Tuer
	if (W->IsRiding() && !bAtOnce && !bPhotos) { if (Goes) { if (Goes->IsRiding()) PutBeside(*Goes); AddWalker(Goes); } Goes = W; return; } // steigt beim naechsten Halt aus
	if (W->IsRiding()) PutBeside(*W);
	W->WalkPace = 150.f; AddWalker(W);
}
void ACallowayMode::Voiced(const calloway::FLine& L, float Seconds)
{
	const FString Name = UStr(L.Who); TArray<ACallowayFighter*> All; All.Add(Boss); All.Add(Rider); All.Add(Partner); All.Add(Keeper); for (ACallowayFighter* G : Guards) All.Add(G); for (const FRoomGuest& X : RoomGuests) All.Add(X.Who.Get());
	ACallowayFighter* Who = nullptr; for (ACallowayFighter* F : All) if (F && !Who && (F == Boss ? Name == TEXT("Lucian") : F->DisplayName == Name)) Who = F;
	if (!Who) { Who = WatchedFor(Name); if (Who) All.Add(Who); else return; } // auch wer gerade beobachtet wird
	Who->Talk(L.Voice, L.Text, Seconds); for (ACallowayFighter* F : All) if (F && F != Who) { F->Hush(); F->Listen(Seconds + 1.f); }
}
/** Saetze ueber etwas auf der Strasse warten, bis der Wagen nah genug ist (Regiewort erst_dort). */
bool ACallowayMode::HoldsLine(const calloway::FLine& L) const
{
	const calloway::szene::FRegie* R = calloway::szene::Regie(L.Voice); return R && Game().Step().Kind == calloway::EStep::Ride && std::string(R->Worte).find("erst_dort") != std::string::npos && TargetMeters() > (bDriving ? 95.f + .02f * FMath::Abs(Car->Speed) : 45.f);
}
/** Wer am Ziel gleich redet, steht schon da, bevor man ihn sehen kann. Der Mann aus dem Regen hat bis zu seinem Satz einen Schirm. */
void ACallowayMode::MeetAhead()
{
	const calloway::FGame& G = Game(); if (Waiting || Partner || bPhotos || bStay || G.Inside() || G.MissionLocation() < 0) return;
	const std::string Next = calloway::runde::Voraus(G); if (Next.empty() || TargetMeters() > 330.f) return;
	const FString Name = UStr(Next); for (const ACallowayFighter* X : Guards) if (X && X->DisplayName == Name) return;
	for (const ACallowayFighter* X : {Rider.Get(), Goes.Get(), Keeper.Get(), Subject.Get(), Mourner(Name)}) if (X && X->DisplayName == Name) return;
	for (const ACallowayFighter* X : Shopmen) if (X && X->DisplayName == Name) return;
	const FVector P = ACallowayCity::StepPoint(G.MissionLocation(), calloway::EStep::Talk), At = ACallowayCity::Off(P, FVector(0, 160, 0)); if (TargetMeters() < 120.f && InSight(At)) return; // nie vor seinen Augen
	bool bWind = false; if (G.Step().Kind == calloway::EStep::Ride) for (const calloway::FLine& L : G.Step().Lines) if (const calloway::szene::FRegie* R = calloway::szene::Regie(L.Voice)) bWind = bWind || std::string(R->Worte).find("erst_dort") != std::string::npos;
	Waiting = SpawnNamed(Name, At); if (Waiting) { Waiting->SetActorRotation(ACallowayCity::Facing(P, -90.f)); Waiting->bBrolly = bWind; }
}
/** Eine Boe reisst ihm den Schirm aus der Hand. Er fliegt taumelnd die Strasse hinunter. */
void ACallowayMode::LoseBrolly(ACallowayFighter& Who)
{
	if (!Who.bBrolly) return; const FTransform At = Who.BrollyAt(); Who.bBrolly = false; if (FlyingBrolly) return; Who.Act("staunen"); UStaticMesh* M = UCallowayInstance::Model(TEXT("SM_Schirm")); if (!M) return;
	FlyingBrolly = GetWorld()->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), At.GetLocation(), At.Rotator()); if (!FlyingBrolly) return; FlyingBrolly->SetMobility(EComponentMobility::Movable); FlyingBrolly->GetStaticMeshComponent()->SetStaticMesh(M); FlyingBrolly->SetActorEnableCollision(false);
	const FVector Side = Who.GetActorRightVector(); BrollyWay = Side * 330.f + Who.GetActorForwardVector() * 120.f + FVector(0, 0, 300.f); BrollyFor = 0.f; UCallowayInstance::SoundAt(this, TEXT("Tuer_zu"), At.GetLocation(), .3f, 3500.f, 1.7f);
}
void ACallowayMode::StepBrolly(float DeltaSeconds)
{
	if (!FlyingBrolly) return; BrollyFor += DeltaSeconds; const FVector Flat = BrollyWay.GetSafeNormal2D();
	// Der Wind schiebt immer weiter, dazwischen sackt er ab und wird wieder hochgerissen
	BrollyWay += (Flat * 260.f + FVector(0, 0, 230.f * FMath::Sin(BrollyFor * 2.3f) - 45.f)) * DeltaSeconds; FVector At = FlyingBrolly->GetActorLocation() + BrollyWay * DeltaSeconds; if (At.Z < 55.f) { At.Z = 55.f; BrollyWay.Z = FMath::Abs(BrollyWay.Z) * .55f + 60.f; }
	const float Slow = FMath::Min(1.f, BrollyFor * 1.6f); FlyingBrolly->SetActorLocation(At); FlyingBrolly->AddActorWorldRotation(FQuat(FVector::CrossProduct(FVector::UpVector, Flat).GetSafeNormal(), 2.1f * Slow * DeltaSeconds)); FlyingBrolly->AddActorLocalRotation(FRotator(0, 95.f * Slow * DeltaSeconds, 0));
	if (BrollyFor > 60.f || (BrollyFor > 5.f && !InSight(At))) { FlyingBrolly->Destroy(); FlyingBrolly = nullptr; }
}
void ACallowayMode::UpdateRide()
{
	MeetAhead(); StepBrolly(GetWorld()->GetDeltaSeconds());
	const float Now = GetWorld()->GetTimeSeconds(); const bool bStep = Game().Step().Kind == calloway::EStep::Ride;
	if (Rider && bStay) Rider->bWalks = false; // wartet draussen
	else if (Rider)
	{
		// Ein- und Aussteigen: UpdateRiders
		const FVector B = Boss->GetActorLocation(); const double D = FVector::Dist2D(Rider->GetActorLocation(), B); Rider->bWalks = !Rider->IsRiding() && !Rider->IsBoarding() && D > 210.0; Rider->WalkPace = D > 600.0 ? 640.f : 330.f; Rider->FollowTarget = ShopWay(Rider->GetActorLocation(), B);
		if (!Rider->IsRiding() && !bDriving && D > 4000.0) Rider->TeleportTo(ACallowayCity::BehindView(GetWorld(), B), Boss->GetActorRotation());
		const bool bHides = InCombat() && !Rider->IsRiding() && !Rider->IsBoarding() && !bDriving && D < 2500.0; Rider->DuckWish = bHides ? .8f : 0.f; if (bHides) Rider->bWalks = false; // geht in Deckung, bis es vorbei ist
	}
	// Unterwegs reden: erst wenn der Wagen rollt, mit Pausen. Wer frueher ankommt, hoert den Rest noch zu Ende.
	if ((bStay && !(bAside && Game().Step().Kind == calloway::EStep::Sit)) || Ui == ECallowayUi::Talk) RideLines.clear();
	if (Event && RideAt == 0 && Game().Step().Kind == calloway::EStep::Watch && WatchShare() < Event->RedeAb) { RideNext = Now + .3f; return; } // erst muss etwas passiert sein
	if (LinesWait()) { RideNext = Now + .9f; return; } // erst sitzen, dann reden
	if (!AsideWho.IsEmpty() && ((RideAt >= static_cast<int32>(RideLines.size()) && Now > ChatUntil + .4f) || Ui == ECallowayUi::Talk || InCombat() || Boss->bDown)) { AsideWho.Reset(); AsideRing = 0.f; }
	if (RideAt >= static_cast<int32>(RideLines.size()) || Ui == ECallowayUi::Talk || InCombat()) return;
	if (RideNext < 0.f) { if (!bStep && !bTalksBeside && !bAside) { RideLines.clear(); return; } if ((bDriving && FMath::Abs(Car->Speed) > 350.f && (!Rider || Rider->IsRiding())) || (!bDriving && Boss->GetVelocity().Size2D() > 200.0 && TargetMeters() < 220.f)) RideNext = Now + 2.f; return; }
	if (Now < RideNext) return;
	if (HoldsLine(RideLines[static_cast<size_t>(RideAt)])) { RideNext = Now + .25f; return; } // erst wenn man es auch sieht
	if (CallsAside()) return;
	const calloway::FLine& L = RideLines[static_cast<size_t>(RideAt++)]; float Long = 1.6f + .06f * UStr(L.Text).Len(); if (VoicePlayer) VoicePlayer->Stop();
	if (USoundBase* V = UCallowayInstance::Voice(L.Voice)) { VoicePlayer = UGameplayStatics::SpawnSound2D(this, V, UCallowayInstance::Options().VoiceLevel()); Long = V->GetDuration() + .4f; }
	if (const calloway::szene::FRegie* R = Waiting ? calloway::szene::Regie(L.Voice) : nullptr; R && std::string(R->Worte).find("wind") != std::string::npos) LoseBrolly(*Waiting);
	Voiced(L, Long - .3f); ChatWho = L.Who == "Erz\303\244hler" ? FString(TEXT("Lucian")) : UStr(L.Who); ChatText = UStr(L.Text); ChatUntil = Now + Long; RideNext = Now + Long + .55f;
}

// ---------------------------------------------------------------- Anruf unterwegs
bool ACallowayMode::IsNear(const FString& Name) const
{
	const FVector B = View()->GetActorLocation(); for (TActorIterator<ACallowayFighter> It(GetWorld()); It; ++It) if (!It->bDown && It->DisplayName == Name && (It->IsRiding() || FVector::Dist2D(It->GetActorLocation(), B) < 1600.0)) return true;
	return false;
}
bool ACallowayMode::AsideRings() const { return AsideCall() && GetWorld()->GetTimeSeconds() < AsideRing; }
/** Ist jemand, der unterwegs mitreden soll, gar nicht da, klingelt erst das Telefon. true: noch warten. */
bool ACallowayMode::CallsAside()
{
	const float Now = GetWorld()->GetTimeSeconds(); const calloway::EStep K = Game().Step().Kind; if (!AsideWho.IsEmpty() || !bAside || bInRoom || bStay || (K != calloway::EStep::Goto && K != calloway::EStep::Race)) return false;
	for (size_t I = static_cast<size_t>(RideAt); I < RideLines.size(); ++I)
	{
		const std::string& Who = RideLines[I].Who; if (Who == "Lucian" || Who == "Erz\303\244hler" || IsNear(UStr(Who))) continue;
		if (Boss->IsBoarding()) { RideNext = Now + .5f; return true; } // erst ganz einsteigen
		AsideWho = UStr(Who); AsideRing = Now + 2.6f; RideNext = AsideRing + .5f; Blip(TEXT("Klingeln")); return true;
	}
	return false;
}

// ---------------------------------------------------------------- Zeitsprung
/** Neue Mission mit eigenem Anfang: erst schwarz, dann Titel, dann steht Lucian dort. true: Der Schnitt laeuft, bitte warten. */
bool ACallowayMode::CutTo()
{
	const calloway::FGame& G = Game(); if (bFadeOut && FadeRide == FadeCut) return true;
	if (G.Active != -1 || G.StepIndex != 0 || G.Mission().Start < 0 || G.Resting() || CutDone == G.MissionIndex || bPhotos) return false;
	FadeRide = FadeCut; bFadeOut = true; return true;
}
void ACallowayMode::FinishCut()
{
	const calloway::FGame& G = Game(); CutDone = G.MissionIndex; const int32 L = G.Mission().Start; if (L < 0) return;
	if (G.Mission().Clock >= 0) { Hours = G.Mission().Clock / 60.0; UpdateWorld(0.f, true); } // drei Tage oder zwoelf Jahre spaeter: neue Uhrzeit, solange das Bild schwarz ist
	if (Boss->bDown) { Boss->Revive(); DownSince = -1.f; } LeaveBench(); WalkOut(); DropRider(true); OutOfCar();
	const FVector Door = ACallowayCity::LocationPoint(L), P = ACallowayCity::Off(Door, FVector(-120, -80, 110)); const FRotator Look = ACallowayCity::Facing(Door, -90.f);
	Boss->TeleportTo(P, Look); PlaceTeam(P, Look.Yaw); CallCar(); Trail.Reset(); LastGood.Reset(); LastKey.Reset(); if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) PC->SetControlRotation(FRotator(-7, Look.Yaw, 0));
	FadeAlpha = 1.f; bCardLater = G.Step().Kind == calloway::EStep::Film; if (!bCardLater) ShowCard(UStr(G.Mission().Title), UStr(G.Mission().Brief)); // beginnt sie mit einem Film, kommt der Titel danach
}
void ACallowayMode::ShowCard(const FString& Title, const FString& Text) { CardTitle = Title; CardText = Text; CardUntil = GetWorld()->GetTimeSeconds() + 3.2f + .035f * Text.Len(); FadeAlpha = 1.f; }

// ---------------------------------------------------------------- Kassen
int32 ACallowayMode::TillHere() const
{
	if (Ui != ECallowayUi::Play || bDriving || bInRoom || !Boss || InCombat()) return 0;
	const calloway::FGame& G = Game(); const int32 L = NearestLocation(); if (!G.Businesses.count(L) || FVector::Dist2D(ACallowayCity::LocationPoint(L), Boss->GetActorLocation()) > 420.0) return 0;
	const int32 D = calloway::Locations()[static_cast<size_t>(L)].District; if (!G.OwnsDistrict(D)) return G.TillAt(L);
	int32 Sum = 0; for (int32 I = 0; I < calloway::kLocations; ++I) if (calloway::Locations()[static_cast<size_t>(I)].District == D) Sum += G.TillAt(I);
	return Sum;
}
void ACallowayMode::TakeTill() { if (Game().Collect(NearestLocation()) > 0) { Blip(TEXT("Kasse")); Save(); } }

// ---------------------------------------------------------------- Geschichten von der Strasse
void ACallowayMode::UpdateStreetStory()
{
	const float Now = GetWorld()->GetTimeSeconds(); if (Now < NextStreet) return;
	NextStreet = Now + 1.f; calloway::FGame& G = Game(); const FVector B = View()->GetActorLocation();
	if (Teller)
	{
		const double D = FVector::Dist2D(Teller->GetActorLocation(), B); if (D > 17000.0 || !G.StreetOpen(TellerStory) || Teller->bPanic || (!G.CanStreet() && D > 2500.0)) { if (D < 17000.0 && InSight(Teller->GetActorLocation())) WalkOff(*Teller, Teller->bPanic); else Teller->Destroy(); Teller = nullptr; NextStreet = Now + 20.f; }
		else if (D < 1200.0 && !bDriving && G.CanStreet()) Teller->Greet(B, 1.4f, D > 500.0);
		return;
	}
	if (!G.CanStreet() || InCombat() || Now < TellerFrom) return;
	const int32 Here = BossDistrict(); TArray<int32> Open;
	const std::vector<calloway::FStreet>& All = calloway::Streets(); for (int32 I = 0; I < static_cast<int32>(All.size()); ++I) { const int32 D = All[static_cast<size_t>(I)].District; if (G.StreetOpen(I) && (D < 0 || D == Here) && (G.KnownInTown() || !calloway::passant::KenntIhn(All[static_cast<size_t>(I)]))) Open.Add(I); }
	if (Open.Num() == 0) { NextStreet = Now + 8.f; return; }
	// Auf dem naechsten Gehweg vorn, nah genug zum Entdecken, weit genug, um nicht aus dem Nichts zu erscheinen
	const FVector F = View()->GetActorForwardVector(); const float Side0 = FMath::FRandRange(-1.4f, 1.4f), Far = FMath::FRandRange(6500.f, 9500.f); const FVector P = B + (F + View()->GetActorRightVector() * Side0).GetSafeNormal2D() * Far;
	float Ab = 0.f; const calloway::fluss::FGang G0 = calloway::fluss::NaheZuFuss({static_cast<float>(P.X) / 100.f, static_cast<float>(P.Y) / 100.f}, FMath::RandBool(), Ab, 60.f); if (G0.Strasse < 0) return;
	const std::vector<calloway::FPoint> Walk = calloway::fluss::Gehweg(G0, Ab); if (Walk.size() < 2) return;
	const FVector Dir = FVector(Walk[1].X - Walk[0].X, Walk[1].Y - Walk[0].Y, 0).GetSafeNormal2D(), Side = FVector(-Dir.Y, Dir.X, 0) * (G0.bRechts ? 1. : -1.), At(Walk[0].X * 100., Walk[0].Y * 100., 0); if (FVector::Dist2D(At, B) < 4500.0 || InSight(At)) return; // Side zeigt zur Hauswand
	TellerStory = Open[FMath::RandRange(0, Open.Num() - 1)]; const calloway::FStreet& S = All[static_cast<size_t>(TellerStory)];
	Teller = SpawnFighter(At); Teller->Setup(ECallowayRole::Civilian, {100.f, 0.f, 1.f}, FLinearColor(.05f, .05f, .055f), false, S.bWoman, UStr(S.Look)); Teller->DisplayName = UStr(S.Who); Teller->SetActorRotation((-Side).Rotation());
}
bool ACallowayMode::MeetTeller()
{
	if (!Teller || bDriving || Ui != ECallowayUi::Play || FVector::Dist2D(Teller->GetActorLocation(), Boss->GetActorLocation()) > 420.0 || !Game().StartStreet(TellerStory)) return false;
	ACallowayFighter* Who = Teller; Teller = nullptr; TellerFrom = GetWorld()->GetTimeSeconds() + 150.f; LastKey.Reset(); SyncStep();
	// Wer da steht, bleibt da stehen
	if (Partner && Partner != Who && !bPartnerIsGuard) { if (InSight(Partner->GetActorLocation())) WalkOff(*Partner, false); else Partner->Destroy(); }
	Partner = Who; bPartnerIsGuard = false; if (Game().Step().Kind == calloway::EStep::Talk) BeginTalk(false); return true;
}
