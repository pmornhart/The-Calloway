// Beobachten mit Blickfeldern und Verdacht, Auftritte der Gegner ausser Sicht, und wie Leute einen Ort wieder verlassen. Gerechnet in Core/CallowaySpaeh.h.
#include "CallowayMode.h"
#include "CallowayCar.h"
#include "CallowayCity.h"
#include "CallowayFighter.h"
#include "CallowayInstance.h"
#include "Camera/PlayerCameraManager.h"
#include "Core/CallowayAnleitung.h"
#include "Core/CallowayDeckung.h"
#include "Core/CallowayFluss.h"
#include "Core/CallowayVorgang.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Components/AudioComponent.h"
#include "Engine/HitResult.h"
#include "CollisionQueryParams.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace Spaeh = calloway::spaeh;
namespace
{
	/** Halbe Masse eines Wagens fuer die Sichtlinie. */
	constexpr double SpaehLang = 235., SpaehBreit = 92.;
	bool Zieht(calloway::EStep K) { return K == calloway::EStep::Goto || K == calloway::EStep::Race || K == calloway::EStep::Ride || K == calloway::EStep::Chase || K == calloway::EStep::Watch || K == calloway::EStep::Film; }
	/** Diese Stimmen gehoeren nie zur Bande, die er belauscht. */
	bool Eigene(const FString& Name) { for (const TCHAR* N : {TEXT("Lucian"), TEXT("Erzähler"), TEXT("Mara Voss"), TEXT("Isaak Brandt"), TEXT("Noor Adler"), TEXT("Vivienne Morel"), TEXT("Helene Falk")}) if (Name == N) return true; return false; }
}

FLinearColor ACallowayMode::GangSuit(int32 Gang)
{
	static const FLinearColor Suits[] = {FLinearColor(.035f, .02f, .06f), FLinearColor(.07f, .075f, .08f), FLinearColor(.1f, .008f, .012f)};
	// Jede Bezirksbande traegt ihre eigene, gedeckte Farbe.
	return Gang < 0 ? Suits[2] : Gang < 3 ? Suits[Gang] : FLinearColor::MakeFromHSV8(static_cast<uint8>(Gang * 47 % 256), 150, 60);
}

// ---------------------------------------------------------------- Auftritte
bool ACallowayMode::InSight(const FVector& At) const
{
	const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0); if (!Cam) return false;
	const FVector Eye = Cam->GetCameraLocation(), Body(At.X, At.Y, FMath::Max(At.Z, 90.)); if (FVector::DotProduct((Body - Eye).GetSafeNormal(), Cam->GetCameraRotation().Vector()) < .55) return false;
	FHitResult Hit; FCollisionQueryParams Q; Q.AddIgnoredActor(Boss); if (Car) Q.AddIgnoredActor(Car);
	return !GetWorld()->LineTraceSingleByObjectType(Hit, Eye, Body + FVector(0, 0, 60), FCollisionObjectQueryParams(ECC_WorldStatic), Q);
}
FVector ACallowayMode::HiddenEntry(const FVector& Around, FVector& Via, bool& bVia) const
{
	// Auf einem Gehweg in der Naehe, den Lucian nicht sieht, und von dort zu Fuss um die Ecke. Ohne freien Weg vom Ende der Strasse her.
	const FVector B = View()->GetActorLocation(); FVector Out = Around; Via = Around; bVia = false; double Best = 1e6; FCollisionQueryParams Q; Q.AddIgnoredActor(Boss); if (Car) Q.AddIgnoredActor(Car); int32 Ways = 0;
	const auto Free = [&](const FVector& X, const FVector& Y) { FHitResult Hit; return !GetWorld()->LineTraceSingleByObjectType(Hit, X + FVector(0, 0, 110), Y + FVector(0, 0, 110), FCollisionObjectQueryParams(ECC_WorldStatic), Q); };
	for (int32 I = 0; I < 28 && Ways < 7; ++I)
	{
		const float A = FMath::FRandRange(0.f, 6.283f), R = FMath::FRandRange(15.f, I < 14 ? 34.f : 60.f); float Ab = 0.f;
		const calloway::fluss::FGang G = calloway::fluss::NaheZuFuss({static_cast<float>(Around.X) / 100.f + FMath::Cos(A) * R, static_cast<float>(Around.Y) / 100.f + FMath::Sin(A) * R}, I % 2 == 0, Ab, 30.f); if (G.Strasse < 0) continue;
		const std::vector<calloway::FPoint> Walk = calloway::fluss::Gehweg(G, Ab); if (Walk.empty()) continue;
		const FVector At(Walk[0].X * 100., Walk[0].Y * 100., Around.Z); const double Far = FVector::Dist2D(At, B); if (Far < 1200. || InSight(At)) continue;
		const bool bStraight = Free(At, Around); double Score = FMath::Abs(Far - 2200.) + (bStraight ? 900. : 0.); if (Score >= Best) continue;
		if (bStraight) { Best = Score; Out = At; bVia = false; continue; }
		++Ways; const calloway::netz::FWeg W = calloway::netz::Weg(Walk[0], {static_cast<float>(Around.X) / 100.f, static_cast<float>(Around.Y) / 100.f}); if (W.Meter > 95.f) continue;
		for (const calloway::FPoint& P : W.P) { const FVector Ecke(P.X * 100., P.Y * 100., Around.Z); if (!Free(Ecke, Around)) continue; if (Free(At, Ecke)) { Best = Score; Out = At; Via = Ecke; bVia = true; } break; }
	}
	if (Best > 9e5)
	{	// kein Gehweg passt: irgendwo in der Naehe, wo er nicht hinsieht, sonst hinter seinem Ruecken
		const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0); const float Back = Cam ? Cam->GetCameraRotation().Yaw + 180.f : 0.f;
		for (int32 I = 0; I < 14; ++I)
		{
			const float Turn = Back + (I % 2 ? -1.f : 1.f) * 25.f * static_cast<float>((I + 1) / 2); Out = ACallowayCity::Clearing(B + FRotator(0, Turn, 0).Vector() * (I < 7 ? 2300. : 3600.)); Out.Z = Around.Z;
			if (!InSight(Out)) break;
		}
	}
	return Out;
}
void ACallowayMode::Callout(const ACallowayFighter& Who, const TCHAR* Text)
{
	const float Now = GetWorld()->GetTimeSeconds(); if (Now < ChatUntil || (VoicePlayer && VoicePlayer->IsPlaying())) return;
	ChatWho = Who.DisplayName; ChatText = Text; ChatUntil = Now + 2.2f;
}
bool ACallowayMode::Entering(const ACallowayFighter* E) const { for (const FAuftritt& A : Entrants) if (A.Who.Get() == E) return true; return false; }
bool ACallowayMode::Enters(ACallowayFighter& E)
{
	const float Now = GetWorld()->GetTimeSeconds(); const FVector B = View()->GetActorLocation();
	for (int32 I = Entrants.Num() - 1; I >= 0; --I)
	{
		FAuftritt& A = Entrants[I]; if (!A.Who.IsValid()) { Entrants.RemoveAt(I); continue; } if (A.Who.Get() != &E) continue;
		const bool bHit = E.Health < E.Stats.Health; E.bWalks = true;
		if (A.bVia && !bHit)
		{
			if (Now < A.Until && FVector::Dist2D(E.GetActorLocation(), A.Via) > 130.0) { E.EndWait(); E.FollowTarget = A.Via; E.WalkPace = 540.f; return true; }
			A.bVia = false; A.Until = Now + A.Aim;
		}
		// Erst rufen und zielen, dann schiessen
		if (Now < A.Until && !bHit) { if (!bCalled) { bCalled = true; if (Game().Step().Lines.empty()) Callout(E, TEXT("Da drüben! Das ist er!")); } E.Greet(B, .3f, false); E.AimAt(B + FVector(0, 0, 30)); return true; }
		E.bWalks = false; E.EndWait(); Entrants.RemoveAt(I); return false;
	}
	return false;
}

// ---------------------------------------------------------------- Einen Ort verlassen
void ACallowayMode::WalkOff(ACallowayFighter& X, bool bFlees)
{
	X.Stage(false); X.Carry(calloway::vorgang::EDing::Nichts); X.Phone = ECallowayPhone::Away; X.DuckWish = 0.f; X.Kind = ECallowayRole::Civilian; X.Target = nullptr; X.bGreeted = true; X.Rush = 1.f; X.WalkPace = FMath::FRandRange(150.f, 185.f); X.EndWait();
	if (bFlees) X.FearUntil = GetWorld()->GetTimeSeconds() + 12.f;
	SendOff(X);
}
bool ACallowayMode::NeedsSubject() const
{
	if (!Subject) return false;
	const calloway::FGame& G = Game(); const auto& Steps = G.Mission().Steps; const size_t From = static_cast<size_t>(FMath::Max(0, G.StepIndex));
	for (size_t I = From; I < Steps.size(); ++I)
	{
		const calloway::FStep& S = Steps[I]; if (!G.Holds(S.Cond)) continue;
		if (S.Kind == calloway::EStep::Talk && UStr(S.Who) == Subject->DisplayName) return true;
		if (S.Kind == calloway::EStep::Enter) return I > From; // hinein geht er selbst
		if (I > From && Zieht(S.Kind)) return false;
	}
	return false;
}
bool ACallowayMode::TakeSubject(const FString& Name)
{
	if (!Subject || Subject->DisplayName != Name) return false;
	Partner = Subject; Subject = nullptr; bPartnerIsGuard = false; Partner->Stage(false); Partner->EndWait(); Partner->bWalks = false; Partner->DuckWish = 0.f; TurnUntil = GetWorld()->GetTimeSeconds() + 2.5f; return true;
}
void ACallowayMode::LeaveScene()
{
	const bool bDark = Ui == ECallowayUi::Menu || bPhotos || FadeAlpha > .85f; // dann sieht es niemand
	for (AStaticMeshActor* C : Crates) if (C) { if (bDark) C->Destroy(); else Leftover.Add(C); }
	Crates.Reset(); Entrants.Reset();
	for (ACallowayFighter* E : Enemies) if (E && !E->bDown) { if (bDark) E->Destroy(); else WalkOff(*E, true); } // Rest einer Belagerung nimmt Reissaus
	Enemies.Reset();
	// Kommt hier gleich der Kampf oder faengt das Beobachten erst an, bleiben alle, wo sie sind
	const calloway::FGame& G = Game(); const calloway::EStep K = G.Step().Kind; const auto KeyAt = [&G](int32 Step) { return FString::Printf(TEXT("%d/%d/%d/%d"), G.Active, G.MissionIndex, G.SideJobs, Step); };
	bool bStays = false; if (!bDark && WatchKey == KeyAt(WatchStep())) bStays = true;
	if (!bDark && (K == calloway::EStep::Fight || K == calloway::EStep::Defend)) for (int32 I = G.StepIndex - 1; I >= 0 && !bStays; --I) { if (WatchKey == KeyAt(I)) bStays = true; else if (Zieht(G.Mission().Steps[static_cast<size_t>(I)].Kind)) break; }
	if (!bStays)
	{
		for (ACallowayFighter* X : Suspects) if (X) { if (bDark) X->Destroy(); else WalkOff(*X, false); }
		Suspects.Reset(); Posts.Reset(); WatchKey.Reset(); Event = nullptr;
	}
	if (K != calloway::EStep::Watch && WatchStep() < 0)
	{	// Was sie abgelegt haben, holt er sich gleich: Dann liegt an derselben Stelle die Beute. Ihr Wagen faehrt gleich los oder bleibt einfach stehen.
		for (AStaticMeshActor* C : EventProps) if (C) { if (bDark || K == calloway::EStep::Collect) C->Destroy(); else Leftover.Add(C); }
		EventProps.Reset(); if (EventCar && K != calloway::EStep::Chase) { if (bDark) EventCar->Destroy(); else KeepParked(EventCar); EventCar = nullptr; }
	}
	if (Subject && (bDark || !NeedsSubject())) { ACallowayFighter* X = Subject; Subject = nullptr; if (bDark) X->Destroy(); else WalkOff(*X, false); }
}

// ---------------------------------------------------------------- Beobachten: aufstellen
int32 ACallowayMode::WatchStep() const
{
	const calloway::FGame& G = Game(); if (G.Resting() || G.Inside()) return -1;
	const calloway::EStep K = G.Step().Kind; if (K == calloway::EStep::Watch) return G.StepIndex;
	if (K != calloway::EStep::Goto && K != calloway::EStep::Race && K != calloway::EStep::Ride) return -1;
	const auto& Steps = G.Mission().Steps;
	for (size_t I = static_cast<size_t>(G.StepIndex) + 1; I < Steps.size(); ++I) if (G.Holds(Steps[I].Cond)) return Steps[I].Kind == calloway::EStep::Watch && (Steps[I].Location < 0 || Steps[I].Location == G.MissionLocation()) ? static_cast<int32>(I) : -1;
	return -1;
}
float ACallowayMode::ArriveAt() const { return WatchStep() >= 0 ? 4500.f : bDriving ? 1300.f : 700.f; }
void ACallowayMode::PrepareWatch()
{
	const calloway::FGame& G = Game(); const int32 W = WatchStep(), L = G.MissionLocation(); if (W < 0 || L < 0) return;
	const FString Key = FString::Printf(TEXT("%d/%d/%d/%d"), G.Active, G.MissionIndex, G.SideJobs, W); if (WatchKey == Key && (Suspects.Num() > 0 || (Event && WatchShare() > .6f))) return; // sind am Ende alle gegangen, kommt niemand neu
	const auto& Steps = G.Mission().Steps; const calloway::FStep& S = Steps[static_cast<size_t>(W)]; const FVector P = GoalPoint(L);
	Plausch.Beginne(FMath::RandRange(0, 1000), GetWorld()->GetTimeSeconds() + 1.f); WatchKey = Key; WatchGang = S.Gang; Distrust = Spaeh::FVerdacht(); WatchShown = 0.f; NearPost = -1; Stimulus = 0.;
	// Wer spricht hier? Und wer davon wird spaeter noch gebraucht? Der gehoert nicht zur Bande.
	TArray<FString> Names; for (const calloway::FLine& X : G.VisibleLines(S.Lines)) if (const FString Name = UStr(X.Who); !Names.Contains(Name)) Names.Add(Name);
	FString Lead; bool bHere = true, bGang = false, bLater = false; int32 Most = 4;
	for (size_t I = static_cast<size_t>(W) + 1; I < Steps.size() && (bHere || !bGang); ++I)
	{
		const calloway::FStep& X = Steps[I]; if (!G.Holds(X.Cond)) continue;
		if (!bGang && (X.Kind == calloway::EStep::Fight || X.Kind == calloway::EStep::Defend || X.Kind == calloway::EStep::Chase)) { bGang = true; WatchGang = X.Gang; if (bHere && X.Kind == calloway::EStep::Fight) Most = FMath::Clamp(static_cast<int32>(G.EnemyCount(X.Amount)), 1, 4); }
		if (Zieht(X.Kind) || (X.Location >= 0 && X.Location != L)) bHere = false;
		// Wer hier schon redet oder gleich nach dem Beobachten dran ist, steht von Anfang an da. Wer erst nach dem Einsammeln oder drinnen dran ist, nicht.
		if (bHere && Lead.IsEmpty() && X.Kind == calloway::EStep::Talk) if (const FString Who = UStr(X.Who); Names.Contains(Who) || (!bLater && !Eigene(Who))) Lead = Who;
		if (X.Kind != calloway::EStep::Fight && X.Kind != calloway::EStep::Defend) bLater = true;
	}
	for (const ACallowayFighter* X : Guards) if (X && X->DisplayName == Lead) Lead.Reset();
	if ((Rider && Rider->DisplayName == Lead) || (Partner && Partner->DisplayName == Lead)) Lead.Reset();
	const bool bDark = Ui == ECallowayUi::Menu || bPhotos || FadeAlpha > .85f; const double Far = FVector::Dist2D(P, View()->GetActorLocation()); const bool bSeen = !bDark && (Far < 2500. || (Far < 12000. && InSight(P)));
	// Steht er schon da und schaut hin, kommen sie zu Fuss dazu statt aus dem Nichts
	const auto Place = [&](FPosten& J, float X, float Y, float LookX, float LookY) { J.Spot = ACallowayCity::Clearing(ACallowayCity::Off(P, FVector(X, Y, 0))); J.Look = ACallowayCity::Off(P, FVector(LookX, LookY, 0)); FVector At = J.Spot; if (bSeen) { At = HiddenEntry(P, J.Via, J.bVia); J.bVia = true; } return At; };
	if (!Lead.IsEmpty() && Lead != TEXT("Lucian") && (!Subject || Subject->DisplayName != Lead))
	{
		if (Subject) WalkOff(*Subject, false);
		SubjectPost = FPosten(); const FVector At = Place(SubjectPost, 40.f, 610.f, -150.f, 300.f); Subject = SpawnNamed(Lead, At); Subject->SetActorRotation((SubjectPost.Look - SubjectPost.Spot).Rotation()); Subject->bGreeted = true;
	}
	TArray<FString> Actors; for (const FString& X : Names) if (X != Lead && !Eigene(X)) Actors.Add(X); bFoes = bGang || Actors.Num() > 0;
	const std::vector<calloway::FLocation>& Places = calloway::Locations(); Event = calloway::vorgang::Fuer(Places[static_cast<size_t>(FMath::Clamp(L, 0, static_cast<int32>(Places.size()) - 1))].Id, S.Amount);
	for (AStaticMeshActor* C : EventProps) if (C) { if (bDark) C->Destroy(); else Leftover.Add(C); } EventProps.Reset(); // was vom letzten Mal liegt, bleibt, bis keiner hinsieht
	const auto Assign = [this](FPosten& J, int32 Who) { J.Who = Who; const calloway::vorgang::FAkt* A = calloway::vorgang::Jetzt(*Event, Who, 0.); if (!A) return false; J.Spot = EventPoint(*A); return true; };
	if (Event)
	{
		// Wer erst spaeter herauskommt und hier noch kein Gespraech hat, bekommt trotzdem ein Gesicht
		if (!Subject && calloway::vorgang::Jetzt(*Event, calloway::vorgang::Gast, 0.)) { SubjectPost = FPosten(); FString Who = TEXT("Herr Pfennig"); for (size_t I = static_cast<size_t>(W) + 1; I < Steps.size(); ++I) if (G.Holds(Steps[I].Cond) && Steps[I].Kind == calloway::EStep::Talk) { Who = UStr(Steps[I].Who); break; } if (Assign(SubjectPost, calloway::vorgang::Gast)) { Subject = SpawnNamed(Who, SubjectPost.Spot); Subject->bGreeted = true; } }
		else if (Subject && Assign(SubjectPost, calloway::vorgang::Gast) && !bSeen) Subject->TeleportTo(ACallowayCity::Stand(GetWorld(), SubjectPost.Spot), Subject->GetActorRotation());
		if (Event->bWagen && !EventCar)
		{
			FTransform T = ACallowayCity::Parking(P); int32 Form = 0, Number = 0; FLinearColor Color(.25f, .006f, .01f);
			// Schaut er hin, nehmen sie den Wagen, der dort schon parkt. Steht keiner da, gehen sie zu Fuss.
			const bool bThere = bSeen && InSight(T.GetLocation()), bParked = bThere && City && City->TakeParked(T.GetLocation(), T, Form, Color, Number);
			if (!bThere) { ClearSlot(T.GetLocation()); T.AddToTranslation(FVector(0, 0, 75)); }
			if (!bThere || bParked) EventCar = ACallowayCar::Make(GetWorld());
			if (EventCar) { EventCar->Paint(Color, false, Form); if (bParked) EventCar->Plate(Number); EventCar->SetActorTransform(T); }
		}
		if (calloway::vorgang::Jetzt(*Event, 0, 0.) && bFoes == false && WatchGang < 0) WatchGang = 2;
	}
	const int32 Count = Event ? Event->Leute : FMath::Min(Most, Subject ? 3 : 4);
	for (int32 I = 0; I < Count; ++I)
	{
		FPosten J; J.Art = I; const FVector At = I == 0 ? Place(J, -275.f, 300.f, -145.f, 300.f) : I == 1 ? Place(J, -145.f, 300.f, -275.f, 300.f) : I == 2 ? Place(J, 780.f, 105.f, 780.f, -1500.f) : Place(J, 620.f, 640.f, 500.f, -1500.f);
		FVector From = At; if (Event && Assign(J, I)) { From = J.Spot; if (bSeen && calloway::vorgang::Jetzt(*Event, I, 0.)->Tat != calloway::vorgang::ETat::Drinnen) { From = HiddenEntry(J.Spot, J.Via, J.bVia); J.bVia = true; } }
		ACallowayFighter* X = SpawnFighter(From); X->Setup(ECallowayRole::Enemy, G.EnemyStats(), GangSuit(WatchGang), false, false, Actors.IsValidIndex(I) ? Actors[I] : Event && Event->Rolle[0] ? UStr(Event->Rolle) : UStr(calloway::GangName(WatchGang)));
		X->Kind = ECallowayRole::Civilian; X->bGreeted = true; X->SetActorRotation(FRotator(0, (J.Look - J.Spot).Rotation().Yaw, 0)); Suspects.Add(X); Posts.Add(J); // bewaffnet und angezogen wie die Bande, aber noch friedlich
	}
}
void ACallowayMode::NewStep()
{
	const calloway::FGame& G = Game(); const calloway::EStep K = G.Step().Kind;
	bCalled = false; NewsLeft = bPhotos || G.Resting() || G.Inside() || K == calloway::EStep::Free || K == calloway::EStep::Film ? 0.f : 7.f;
}

// ---------------------------------------------------------------- Beobachten: Alltag, Verdacht, Alarm
bool ACallowayMode::GoTo(ACallowayFighter& X, FPosten& J, const FVector& To, float Pace, float DeltaSeconds) const
{
	if (FVector::Dist2D(X.GetActorLocation(), To) < 65.0) { J.Slow = 0.f; return true; }
	X.EndWait(); X.FollowTarget = To; X.WalkPace = Pace; X.Rush = 1.f;
	J.Slow = X.GetVelocity().Size2D() < 25.0 ? J.Slow + DeltaSeconds : 0.f; if (J.Slow < 1.6f) return false;
	J.Slow = 0.f; return true; // etwas steht im Weg: dann eben hier
}
void ACallowayMode::Patrol(ACallowayFighter& X, FPosten& J, bool bAlarm, float DeltaSeconds)
{
	const float Now = GetWorld()->GetTimeSeconds(); const FVector Me = X.GetActorLocation(); X.bWalks = true;
	if (J.bVia) { if (GoTo(X, J, J.Via, 330.f, DeltaSeconds)) J.bVia = false; return; }
	const auto Calm = [&X]() { X.Act("arme_runter"); X.Act("mitte"); X.Phone = ECallowayPhone::Away; };
	if (bAlarm)
	{
		// Ein paar Schritte auf ihn zu, dann stehen bleiben und schauen
		const FVector To = SeenAt - J.Spot; const double Way = FMath::Clamp(To.Size2D() - 350.0, 0.0, 380.0);
		if (Now - AlarmAt > .5f && Now - AlarmAt < 4.f && Way > 80.0 && !GoTo(X, J, J.Spot + To.GetSafeNormal2D() * Way, 135.f, DeltaSeconds)) return;
		X.Greet(SeenAt, .4f, false); return;
	}
	if (Event && Game().Step().Kind != calloway::EStep::Fight && PlayEvent(X, J, DeltaSeconds)) return;
	if (J.Art == 2)
	{
		// Streife: langsam auf und ab, an jedem Ende stehen bleiben und umsehen
		if (Now < J.Pause) { X.Greet(J.Look, .4f, false); return; }
		if (!GoTo(X, J, J.Spot, 88.f, DeltaSeconds)) return;
		if (J.Pause > 0.f) { const FVector P = GoalPoint(Game().MissionLocation()); J.Leg = -J.Leg; J.Spot = ACallowayCity::Off(P, FVector(J.Leg * 780.f, 105.f, 0)); J.Look = ACallowayCity::Off(P, FVector(J.Leg * 900.f, J.Leg > 0 ? -1500.f : 900.f, 0)); J.Pause = 0.f; }
		else J.Pause = Now + FMath::FRandRange(2.6f, 4.6f);
		return;
	}
	if (FVector::Dist2D(Me, J.Spot) > 90.0) { if (GoTo(X, J, J.Spot, 125.f, DeltaSeconds)) J.Spot = Me; return; }
	X.Greet(J.Look, .4f, false); if (Now < J.Next) return;
	if (J.Art == 3)
	{
		// Steht herum: mal das Telefon, mal die Haende gefaltet, mal die Manschette
		J.Next = Now + FMath::FRandRange(5.f, 9.f); const int32 Dice = FMath::RandRange(0, 5); Calm(); X.Hush();
		if (Dice > 3) { X.Phone = ECallowayPhone::Ear; X.Talk("", "Ja, hier ist alles ruhig. Nein. Ja. Ich melde mich, wenn sich was tut.", 4.6f); return; } // er ruft jemanden an
		if (Dice == 0) X.Phone = ECallowayPhone::Look; else X.Act(Dice == 1 ? "gefaltet" : Dice == 2 ? "manschette" : "arme_runter");
		J.Look = ACallowayCity::Off(J.Spot, FVector(FMath::FRandRange(-1400.f, 1400.f), -1500.f, 0)); return;
	}
	if (bPlausch) return; // Chatter fuehrt sie
	// Reden miteinander: Haende, Achseln, ein Nicken nach vorn, nie zweimal schnell hintereinander
	static const char* const Talks[] = {"hand", "beide", "achseln", "arme_runter", "zeig", "kinn", "arme_runter"}; static const char* const Moods[] = {"ruhig", "ernst", "schmunzeln", "ruhig"};
	J.Next = Now + FMath::FRandRange(2.4f, 4.8f); X.Act(Talks[FMath::RandRange(0, 6)]); X.Act(Moods[FMath::RandRange(0, 3)]); X.Act(FMath::FRand() < .3f ? "schraeg" : "gerade");
}
/** Was sie von ihm mitbekommen, wenige Male je Sekunde. */
void ACallowayMode::Notice(float DeltaSeconds)
{
	const float Now = GetWorld()->GetTimeSeconds(); const FVector Me = View()->GetActorLocation();
	if (Now > NextLook)
	{
		NextLook = Now + .22f; Stimulus = 0.; double Closest = 1e12; int32 Near = -1; TArray<FTransform> Cars;
		Spaeh::FTun Does; Does.bGeduckt = !bDriving && Boss->DuckWish > .3f; Does.bWagen = bDriving; Does.Tempo = bDriving ? 0. : Boss->GetVelocity().Size2D() / 100.; Does.bLaut = PanicUntil > LoudFrom + .1f && PanicUntil > Now + 2.f; LoudFrom = PanicUntil;
		if (Does.bGeduckt) CarsAround(Me, 420., Cars);
		for (int32 I = 0; I < Suspects.Num(); ++I)
		{
			const ACallowayFighter* X = Suspects[I]; if (!X) continue;
			const FVector Eye = X->GetActorLocation(), To = Me - Eye; const double Far = To.Size2D(); if (Far < Closest) { Closest = Far; Near = I; }
			Spaeh::FBlick See; See.Meter = Far / 100.; See.Winkel = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(To.GetSafeNormal2D(), X->GetActorForwardVector()), -1., 1.))); See.bFrei = true;
			if (Spaeh::Sieht(See, Does) > 0.)
			{
				// Mauern halten den Blick immer auf, Wagen nur, wenn er sich dahinter duckt
				FHitResult Hit; FCollisionQueryParams Q; Q.AddIgnoredActor(X); Q.AddIgnoredActor(Boss); if (Car) Q.AddIgnoredActor(Car);
				See.bFrei = !(bCover && FVector::DotProduct((Eye - Me).GetSafeNormal2D(), CoverOut) < -.05) && !GetWorld()->LineTraceSingleByObjectType(Hit, Eye + FVector(0, 0, 65), Me + FVector(0, 0, Does.bGeduckt ? -10 : 50), FCollisionObjectQueryParams(ECC_WorldStatic), Q);
				for (const FTransform& T : Cars) if (See.bFrei) { const FVector A = T.InverseTransformPosition(Eye), E = T.InverseTransformPosition(Me); See.bFrei = !calloway::deckung::Schneidet(A.X, A.Y, E.X, E.Y, SpaehLang, SpaehBreit); }
			}
			else See.bFrei = false;
			Stimulus = FMath::Max(Stimulus, Spaeh::Reiz(See, Does));
		}
		if (!Distrust.bEntdeckt) NearPost = Near;
		if (Stimulus > 0.) SeenAt = Me;
	}
	const bool bWas = Distrust.bEntdeckt;
	if (Distrust.Weiter(DeltaSeconds, Stimulus))
	{
		AlarmAt = Now; Blip(TEXT("Tippen")); for (int32 I = 0; I < Suspects.Num(); ++I) if (ACallowayFighter* X = Suspects[I]) { X->Stage(false, false); X->Phone = ECallowayPhone::Away; X->Act("ernst"); if (Posts.IsValidIndex(I) && Posts[I].Art == 2) Posts[I].Spot = X->GetActorLocation(); }
		if (!Sneaks() && Suspects.IsValidIndex(NearPost) && Suspects[NearPost]) Callout(*Suspects[NearPost], TEXT("Wer ist da?"));
	}
	else if (bWas && !Distrust.bEntdeckt)
	{
		for (FPosten& J : Posts) { J.Next = Now + 1.5f; J.Pause = 0.f; }
		if (Suspects.IsValidIndex(NearPost) && Suspects[NearPost]) Callout(*Suspects[NearPost], TEXT("Da war nichts."));
	}
}
void ACallowayMode::WatchTalk()
{
	const float Now = GetWorld()->GetTimeSeconds(); bPlausch = false; ACallowayFighter* Two[2] = {nullptr, nullptr}; FPosten* At[2] = {nullptr, nullptr};
	for (int32 I = 0; I < Suspects.Num() && I < Posts.Num(); ++I) if (Posts[I].Art < 2 && Suspects[I]) { Two[Posts[I].Art] = Suspects[I]; At[Posts[I].Art] = &Posts[I]; }
	if (!Two[1] && Subject && (!Event || SubjectPost.Art == 1)) { Two[1] = Subject; At[1] = &SubjectPost; }
	if (!Two[0] || (Event && !Two[1])) return;
	const auto Quiet = [this, Now, &Two]() { Plausch.Stoere(Now); for (ACallowayFighter* X : Two) if (X) X->Hush(); };
	if (Distrust.bEntdeckt || Distrust.Stufe() >= Spaeh::Gehoert || Boss->bDown) { Quiet(); return; }
	if (!Two[1])
	{	// Allein: Er telefoniert, und das sieht man
		bPlausch = true; ACallowayFighter& X = *Two[0]; X.Phone = ECallowayPhone::Ear; if (Now < NextHand) return;
		NextHand = Now + FMath::FRandRange(3.6f, 6.5f); if (FMath::FRand() < .7f) X.Talk("", "Ja. Nein. Das hab ich ihm auch gesagt, aber er will es ja nicht wissen.", 3.2f); X.Act(FMath::FRand() < .5f ? "ernst" : "schmunzeln"); return;
	}
	for (int32 K = 0; K < 2; ++K) { const ACallowayFighter& X = *Two[K]; if (At[K]->bVia || FVector::Dist2D(X.GetActorLocation(), At[K]->Spot) > 95.0) { Plausch.Stoere(Now); return; } }
	if (FVector::Dist2D(Two[0]->GetActorLocation(), Two[1]->GetActorLocation()) > 700.0) return;
	bPlausch = true; for (int32 K = 0; K < 2; ++K) { At[K]->Look = Two[1 - K]->GetActorLocation(); Two[K]->Phone = ECallowayPhone::Away; } // sie schauen sich an, egal wo sie gerade stehen
	const auto Moves = [this, Now](ACallowayFighter& Says, ACallowayFighter& Hears, const char* Hand)
	{
		static const char* const Moods[] = {"ruhig", "ernst", "schmunzeln", "laecheln"}, * const Ears[] = {"arme_runter", "gefaltet", "kinn", "achseln"};
		Says.Act(Hand); Says.Act(Moods[FMath::RandRange(0, 3)]); Says.Act("gerade"); Hears.Act(Ears[FMath::RandRange(0, 3)]); Hears.Act(FMath::FRand() < .5f ? "schraeg" : "gerade"); if (FMath::FRand() < .4f) Hears.Act("schmunzeln");
		NextHand = Now + FMath::FRandRange(1.5f, 2.4f);
	};
	static const char* const Hands[] = {"hand", "beide", "zeig", "achseln", "arme_runter"};
	// Saetze der Geschichte gehen vor. Dazu bewegt sich, wer gerade spricht
	const bool bStory = Game().Step().Kind == calloway::EStep::Watch && RideAt < static_cast<int32>(RideLines.size());
	if (Now < ChatUntil || bStory)
	{
		ACallowayFighter* Says = Now < ChatUntil ? WatchedFor(ChatWho) : nullptr; if (Says && (Says == Two[0] || Says == Two[1]) && Now > NextHand) Moves(*Says, Says == Two[0] ? *Two[1] : *Two[0], Hands[FMath::RandRange(0, 4)]);
		if (bStory || !Says) { if (Plausch.Naechster < Now + 1.f) Plausch.Naechster = Now + 1.f; return; }
	}
	if (const calloway::plausch::FSatz* S = Plausch.Weiter(Now))
	{
		ACallowayFighter &Says = *Two[S->Wer], &Hears = *Two[1 - S->Wer]; const float Long = calloway::plausch::Dauer(S->Text); Says.Talk("", S->Text, Long); Hears.Hush(); Hears.Listen(Long + .8f); Moves(Says, Hears, S->Geste);
		if (Watching() && InEarshot() && Now >= ChatUntil) { ChatWho = Says.DisplayName; ChatText = UStr(S->Text); ChatUntil = Now + Long; }
	}
}
void ACallowayMode::UpdateWatch(float DeltaSeconds)
{
	const float Now = GetWorld()->GetTimeSeconds(); const calloway::FGame& G = Game(); const calloway::FStep& S = G.Step(); const bool bWatch = S.Kind == calloway::EStep::Watch;
	if (NewsLeft > 0.f && Ui == ECallowayUi::Play && FadeAlpha < .3f && Bars() < .05f) NewsLeft -= DeltaSeconds;
	for (int32 I = Leftover.Num() - 1; I >= 0; --I) if (AStaticMeshActor* X = Leftover[I]; !X || FVector::Dist2D(X->GetActorLocation(), Boss->GetActorLocation()) > 12000.0 || !InSight(X->GetActorLocation())) { if (X) X->Destroy(); Leftover.RemoveAt(I); }
	if (Partner && Now < TurnUntil && Ui == ECallowayUi::Play) Partner->SetActorRotation(FMath::RInterpTo(Partner->GetActorRotation(), FRotator(0, (Boss->GetActorLocation() - Partner->GetActorLocation()).Rotation().Yaw, 0), DeltaSeconds, 5.f));
	if (Subject)
	{
		if (Enemies.Num() > 0)
		{
			// Es wird geschossen: ans Haus und klein machen, bis es vorbei ist
			ACallowayFighter& X = *Subject; const int32 L = G.MissionLocation(); X.Phone = ECallowayPhone::Away; X.bWalks = true; if (L >= 0 && SubjectPost.Leg > 0) { SubjectPost.Leg = 0; SubjectPost.bVia = false; X.Stage(false); X.Act("angst"); SubjectPost.Spot = ACallowayCity::Off(GoalPoint(L), FVector(60, 940, 0)); }
			if (GoTo(X, SubjectPost, SubjectPost.Spot, 330.f, DeltaSeconds)) { if (FVector::Dist2D(X.GetActorLocation(), SubjectPost.Spot) > 65.0) SubjectPost.Spot = X.GetActorLocation(); X.DuckWish = .9f; if (Enemies[0]) X.Greet(Enemies[0]->GetActorLocation(), .4f, false); }
		}
		else { Subject->DuckWish = 0.f; Patrol(*Subject, SubjectPost, false, DeltaSeconds); }
	}
	if (bWatch && Suspects.Num() == 0) WatchShown = static_cast<float>(Spaeh::Balken(WatchShown, WatchShare(), false, DeltaSeconds));
	if (Suspects.Num() == 0) { Distrust = Spaeh::FVerdacht(); return; }
	if ((bWatch || Sneaks()) && !Boss->bDown) Notice(DeltaSeconds); else Distrust = Spaeh::FVerdacht();
	WatchTalk();
	for (int32 I = 0; I < Suspects.Num() && I < Posts.Num(); ++I) if (ACallowayFighter* X = Suspects[I])
	{
		const bool bAlarm = Distrust.bEntdeckt; if (!bAlarm && I == NearPost && Distrust.Stufe() >= Spaeh::Gehoert && !Posts[I].bVia) { X->bWalks = true; X->Greet(SeenAt, .6f, false); continue; } // einer horcht auf
		if (bAlarm && I != NearPost && I != (NearPost == 0 ? 1 : 0)) { X->bWalks = true; if (!Posts[I].bVia) { X->Greet(SeenAt, .4f, false); continue; } } // zwei gehen nachsehen, die anderen schauen nur
		Patrol(*X, Posts[I], bAlarm, DeltaSeconds);
	}
	// Wer gegangen oder eingestiegen ist, gehoert nicht mehr dazu
	for (int32 I = Suspects.Num() - 1; I >= 0; --I) if (Posts.IsValidIndex(I) && Posts[I].bGone) { ACallowayFighter* X = Suspects[I]; const bool bIn = Posts[I].Akt && Posts[I].Akt->Tat == calloway::vorgang::ETat::Einsteigen; Suspects.RemoveAt(I); Posts.RemoveAt(I); NearPost = -1; if (X) { if (bIn) X->Destroy(); else WalkOff(*X, false); } }
	if (Subject && SubjectPost.bGone) { Subject->Destroy(); Subject = nullptr; }
	if (bWatch) WatchShown = static_cast<float>(Spaeh::Balken(WatchShown, WatchShare(), Distrust.bEntdeckt, DeltaSeconds));
}
// ---------------------------------------------------------------- Beobachten: was wirklich passiert
float ACallowayMode::WatchShare() const
{
	const calloway::FGame& G = Game(); const calloway::FStep& S = G.Step(); if (S.Kind != calloway::EStep::Watch) return 0.f;
	return FMath::Clamp(1.f - G.TimeLeft / FMath::Max(1.f, static_cast<float>(S.Amount)), 0.f, 1.f);
}
FString ACallowayMode::WatchNote() const { return Event && Watching() ? UStr(calloway::vorgang::Notiz(*Event, WatchShown)) : FString(); }
FVector ACallowayMode::EventPoint(const calloway::vorgang::FAkt& A, bool bSecond) const
{
	using ET = calloway::vorgang::ETat; const int32 L = Game().MissionLocation(); const FVector P = GoalPoint(L);
	if (A.Tat == ET::Drinnen || A.Tat == ET::Hinein) return ACallowayCity::Off(ACallowayCity::HouseDoor(L), FVector(A.Wer == calloway::vorgang::Gast ? 60 : A.Wer * 70 - 105, A.Tat == ET::Hinein ? 430 : 330, 0));
	return ACallowayCity::Clearing(ACallowayCity::Off(P, bSecond ? FVector(A.X2, A.Y2, 0) : FVector(A.X, A.Y, 0)));
}
ACallowayFighter* ACallowayMode::EventActor(int32 Who) const
{
	if (Who == calloway::vorgang::Gast) return Subject; if (Who == calloway::vorgang::Lucian) return Boss;
	for (int32 I = 0; I < Posts.Num() && I < Suspects.Num(); ++I) if (Posts[I].Who == Who) return Suspects[I];
	return nullptr;
}
void ACallowayMode::PutDown(calloway::vorgang::EDing What, const FVector& At, float Yaw)
{
	const char* Name = calloway::vorgang::Liegt(What); UStaticMesh* M = Name[0] ? UCallowayInstance::Model(UTF8_TO_TCHAR(Name)) : nullptr; if (!M) return;
	if (EventProps.Num() >= 9) { if (EventProps[0]) Leftover.Add(EventProps[0]); EventProps.RemoveAt(0); }
	const FVector G(At.X, At.Y, ACallowayCity::GroundAt(GetWorld(), At, nullptr) + .4f); AStaticMeshActor* A = SpawnProp(TEXT("Cube"), TEXT("M_Kiste"), G, FVector(1.f)); if (!A) return;
	UStaticMeshComponent* C = A->GetStaticMeshComponent(); C->SetStaticMesh(M); for (int32 I = 0; I < C->GetNumMaterials(); ++I) C->SetMaterial(I, M->GetMaterial(I)); C->SetCastShadow(true); A->SetActorRotation(FRotator(0, Yaw, 0)); EventProps.Add(A);
	UCallowayInstance::SoundAt(this, TEXT("Tuer_zu"), G, What == calloway::vorgang::EDing::Kiste ? .55f : .2f, 2200.f);
}
bool ACallowayMode::PlayEvent(ACallowayFighter& X, FPosten& J, float DeltaSeconds)
{
	using ET = calloway::vorgang::ETat; using ED = calloway::vorgang::EDing; const float Now = GetWorld()->GetTimeSeconds();
	const calloway::vorgang::FAkt* A = calloway::vorgang::Jetzt(*Event, J.Who, WatchShare()); if (!A) return false;
	if (A != J.Akt)
	{	// Neuer Abschnitt: erst die alte Haltung loslassen
		J.Akt = A; J.bThere = false; J.Pause = J.Next = 0.f; J.Slow = 0.f; J.Leg = 1; J.Art = A->Tat == ET::Redet ? (A->Zu == 1 || J.Who == 0 ? 0 : 1) : A->Tat == ET::Streife ? 2 : 4; J.Spot = EventPoint(*A);
		if (A->Tat == ET::Redet && J.Who == 0 && A->Zu == calloway::vorgang::Gast) J.Art = 0;
		X.Phone = ECallowayPhone::Away; X.DuckWish = 0.f; X.Act("arme_runter"); X.Act("mitte"); X.Act("ernst"); if (A->Tat != ET::Schleppt) X.Carry(A->Ding, A->Tat == ET::Reicht, A->Tat == ET::Notiert); else X.Carry(ED::Nichts);
		if (A->Ding == ED::Eule) X.WearHat(4, FLinearColor(.42f, .36f, .27f));
	}
	if (A->Tat == ET::Streife) return false;
	if (J.bVia) { if (GoTo(X, J, J.Via, 330.f, DeltaSeconds)) J.bVia = false; return true; }
	const int32 L = Game().MissionLocation(); const ACallowayFighter* To = EventActor(A->Zu); const FVector Ahead = ACallowayCity::Off(X.GetActorLocation(), FVector(0, -1500, 0));
	const FVector Look = To ? To->GetActorLocation() : A->Zu == calloway::vorgang::Tuer ? ACallowayCity::HouseDoor(L) : Ahead;
	switch (A->Tat)
	{
	case ET::Redet: J.Look = Look; return false; // Gehen und Reden wie im Alltag
	case ET::Weg: X.Stage(false); J.bGone = true; return true;
	case ET::Schleppt:
	{	// hin, buecken, aufheben, tragen, buecken, abstellen
		const FVector From = EventPoint(*A), Dest = EventPoint(*A, true), Goal = J.Leg > 0 ? From : Dest + (Dest - From).GetSafeNormal2D() * (-70.0 * (J.Loads % 3));
		if (J.Pause > 0.f)
		{
			const float Left = J.Pause - Now; X.DuckWish = Left > .45f ? .62f : 0.f; X.Greet(Goal + (Dest - From).GetSafeNormal2D() * (J.Leg > 0 ? -90.0 : 90.0), .3f, false);
			if (Left < .5f && !J.bThere) { J.bThere = true; if (J.Leg > 0) X.Carry(ED::Kiste); else { X.Carry(ED::Nichts); PutDown(ED::Kiste, X.GetActorLocation() + X.GetActorForwardVector() * 52.0, X.GetActorRotation().Yaw); ++J.Loads; } }
			if (Left <= 0.f) { J.Pause = 0.f; J.bThere = false; J.Leg = -J.Leg; } return true;
		}
		if (GoTo(X, J, Goal, J.Leg > 0 ? 150.f : 112.f, DeltaSeconds)) J.Pause = Now + 1.25f; return true;
	}
	case ET::Legt:
		if (J.Pause > 0.f) { const float Left = J.Pause - Now; X.DuckWish = Left > .45f ? .7f : 0.f; if (Left < .55f && !J.bThere) { J.bThere = true; X.Carry(ED::Nichts); PutDown(A->Ding, J.Spot, J.Who * 77.f + 25.f); } return true; }
		if (!J.bThere && GoTo(X, J, J.Spot, 165.f, DeltaSeconds)) J.Pause = Now + 1.3f; return true;
	case ET::Hinein: case ET::Drinnen:
		if (!J.bThere)
		{	// erst vor die Tuer, dann gerade hindurch
			const FVector Door = ACallowayCity::HouseDoor(L); if (J.Leg > 0 && A->Tat == ET::Hinein) { if (GoTo(X, J, Door, 140.f, DeltaSeconds)) J.Leg = -1; return true; }
			J.bThere = GoTo(X, J, J.Spot, 120.f, DeltaSeconds); return true;
		}
		X.Greet(A->Tat == ET::Drinnen ? ACallowayCity::HouseDoor(L) : ACallowayCity::Off(X.GetActorLocation(), FVector(0, 500, 0)), .4f, false); return true;
	case ET::Einsteigen:
	{
		if (!EventCar) { X.Greet(Look, .4f, false); return true; }
		const FVector C = EventCar->GetActorLocation(), Side = EventCar->GetActorRightVector(); const FVector Door = C + Side * (FVector::DotProduct(ACallowayCity::HouseDoor(L) - C, Side) > 0. ? 135.0 : -135.0) - EventCar->GetActorForwardVector() * (J.Who == calloway::vorgang::Gast ? 60.0 : J.Who == 1 ? 60.0 : -20.0);
		X.Act(J.Who == calloway::vorgang::Gast ? "angst" : "ernst"); if (GoTo(X, J, Door, J.Who == calloway::vorgang::Gast ? 105.f : 190.f, DeltaSeconds)) { UCallowayInstance::SoundAt(this, TEXT("Wagentuer"), C, .9f, 4000.f); J.bGone = true; }
		return true;
	}
	case ET::Packt:
		if (!To) return true;
		{	// neben ihn treten, die Hand an seinen Oberarm
			const FVector T = To->GetActorLocation(); FVector Away = X.GetActorLocation() - T; Away.Z = 0; Away = Away.GetSafeNormal2D(); if (Away.IsZero()) Away = FVector(1, 0, 0);
			if (FVector::Dist2D(X.GetActorLocation(), T) > 82.0) { X.EndWait(); X.FollowTarget = T + Away * 58.0; X.WalkPace = 230.f; X.Rush = 1.f; if (FVector::Dist2D(X.GetActorLocation(), T) > 105.0) return true; }
			else X.Greet(T, .3f, false);
			if (!J.bThere) { J.bThere = true; X.Act("zorn"); if (ACallowayFighter* V = EventActor(A->Zu)) { V->Flinch(.7f, J.Who % 2 ? 1.f : -1.f); V->Act("angst"); } UCallowayInstance::SoundAt(this, TEXT("Schlag"), T, .25f, 1800.f); }
			X.PushDoor(T + Away * 17.0 + FVector(0, 0, 32), Away * -1.0); return true;
		}
	default: break;
	}
	// Stehen, zeigen, schreiben, telefonieren, etwas hinhalten: erst hingehen
	if (!J.bThere) { if (!GoTo(X, J, J.Spot, A->Ab > .5 ? 185.f : 140.f, DeltaSeconds)) return true; J.bThere = true; J.Spot = X.GetActorLocation(); }
	X.Greet(Look, .4f, false); if (Now < J.Next) return true; J.Next = Now + FMath::FRandRange(1.8f, 3.2f);
	if (A->Tat == ET::Telefon) { X.Phone = ECallowayPhone::Ear; X.Talk("", "Ja. Nein, hier ist alles ruhig. Gut. Dann machen wir es so.", 2.6f); }
	else if (A->Tat == ET::Foto) X.Phone = ECallowayPhone::Look;
	else if (A->Tat == ET::Zeigt) { X.Act(FMath::RandBool() ? "zeig" : "beide"); X.Act("zorn"); }
	else if (A->Tat == ET::Wehrt) { X.Act("haende_hoch"); X.Act("angst"); X.Act("schraeg"); }
	else if (A->Tat == ET::Steht && FMath::FRand() < .35f) X.Act(FMath::RandBool() ? "manschette" : "gefaltet");
	return true;
}
/** Nach dem Belauschen ahnen sie noch nichts. Er kann sich von hinten anschleichen und einen nach dem anderen ausschalten. */
bool ACallowayMode::Sneaks() const
{
	const calloway::FGame& G = Game(); if (bPhotos || bStay || Suspects.Num() == 0 || G.Step().Kind != calloway::EStep::Fight) return false;
	const std::string& Id = G.Mission().Id; return Id == "schatten" || Id == "buergermeister"; // sonst passt der Auftrag nicht dazu: Dort hat ihn schon jemand verraten
}
void ACallowayMode::Unhush()
{
	if (!bHushed) return;
	bHushed = false; StartAside(); if (RideAt == 0) RideNext = static_cast<float>(GetWorld()->GetTimeSeconds()) + .35f;
}
bool ACallowayMode::TakeDown(ACallowayFighter& X)
{
	const FVector At = X.GetActorLocation(), To = (Boss->GetActorLocation() - At).GetSafeNormal2D(); const bool bSaw = FVector::DotProduct(To, X.GetActorForwardVector()) > .35;
	if (bSaw || Distrust.bEntdeckt) { TurnOnHim(); return false; }
	int32 I = Suspects.Num() - 1; while (I >= 0 && Suspects[I] != &X) --I; if (I < 0) return false;
	Suspects.RemoveAt(I); if (Posts.IsValidIndex(I)) Posts.RemoveAt(I); NearPost = -1; Plausch.Stoere(GetWorld()->GetTimeSeconds());
	X.Hush(); X.Stage(false, false); X.Carry(calloway::vorgang::EDing::Nichts); X.Phone = ECallowayPhone::Away; X.Kind = ECallowayRole::Enemy; X.Hurt(X.Health + 1.f);
	// Wer in der Naehe steht und hinschaut, sieht ihn fallen
	for (const ACallowayFighter* O : Suspects) if (O) { const FVector Off = At - O->GetActorLocation(); if (Off.Size2D() < 1300. && FVector::DotProduct(Off.GetSafeNormal2D(), O->GetActorForwardVector()) > .55) Distrust.Wert = FMath::Min(1., Distrust.Wert + .6); }
	Game().OnKill(); SyncStep(); return true;
}
void ACallowayMode::TurnOnHim()
{
	const calloway::FGame& G = Game(); const calloway::FStep& S = G.Step(); const float Now = GetWorld()->GetTimeSeconds(); const bool bFight = S.Kind == calloway::EStep::Fight;
	int32 Free = FMath::Min(static_cast<int32>(G.EnemyCount(bFight ? S.Amount : 3)) - (bFight ? G.Progress : 0) - Enemies.Num(), 5 + Guards.Num() - Enemies.Num()), Nth = 0;
	for (ACallowayFighter* X : Suspects) if (X)
	{
		if (Free-- <= 0) { WalkOff(*X, false); continue; }
		X->Stage(false, false); X->Carry(calloway::vorgang::EDing::Nichts); X->Phone = ECallowayPhone::Away; X->Kind = ECallowayRole::Enemy; X->SetStats(G.EnemyStats()); X->Health = X->Stats.Health; Enemies.Add(X);
		if (Nth == 0 && S.Lines.empty()) Callout(*X, TEXT("Das ist er!"));
		FAuftritt A; A.Who = X; A.Aim = 1.1f + .25f * Nth++; A.Until = Now + A.Aim; Entrants.Add(A);
	}
	bCalled = true; Suspects.Reset(); Posts.Reset(); WatchKey.Reset(); Event = nullptr; NextSpawn = Now + 1.1f; if (Subject) { Subject->Carry(calloway::vorgang::EDing::Nichts); SubjectPost.Akt = nullptr; }
}

// ---------------------------------------------------------------- Fuer Anzeige und Stimmen
ACallowayFighter* ACallowayMode::WatchedFor(const FString& Name) const
{
	if (Subject && Subject->DisplayName == Name) return Subject;
	for (const TArray<TObjectPtr<ACallowayFighter>>* List : {&Suspects, &Enemies}) for (ACallowayFighter* X : *List) if (X && !X->bDown && X->DisplayName == Name) return X;
	return nullptr;
}
bool ACallowayMode::InEarshot() const
{
	const FVector B = View()->GetActorLocation(); for (const ACallowayFighter* X : Suspects) if (X && FVector::Dist2D(X->GetActorLocation(), B) < 2500.0) return true; return false;
}
bool ACallowayMode::Watching() const { return Boss && Ui == ECallowayUi::Play && Game().Step().Kind == calloway::EStep::Watch && TargetMeters() <= Spaeh::Fern; }
FString ACallowayMode::SuspicionText() const
{
	switch (Distrust.Stufe())
	{
	case Spaeh::Entdeckt: return TEXT("Sie suchen dich. Versteck dich!");
	case Spaeh::Gleich: return TEXT("Sie sehen dich gleich");
	case Spaeh::Gehoert: return TEXT("Sie haben etwas gehört");
	default: return FString();
	}
}
FString ACallowayMode::GoalLine() const
{
	if (Sneaks()) return TEXT("Sie ahnen nichts. Schleich dich von hinten an und schalte sie aus");
	const calloway::FStep& S = Game().Step(); return S.Kind == calloway::EStep::Watch && !S.Goal.empty() ? UStr(S.Goal) : UStr(Game().Objective());
}
FString ACallowayMode::HowTo() const
{
	const calloway::FGame& G = Game(); const calloway::FStep& S = G.Step(); if (!PlanText().IsEmpty() || Beside()) return FString();
	const FCallowayOptions& O = UCallowayInstance::Options(); using EK = ECallowayKey;
	if (Sneaks()) return TEXT("[") + O.KeyName(EK::Duck) + TEXT("] duckt dich, dann hören sie dich nicht. Ein Schlag von hinten mit [") + O.KeyName(EK::Strike) + TEXT("] genügt. Sehen sie dich oder fällt ein Schuss, greifen alle an.");
	FString Out = UStr(calloway::anleitung::Text(S, G.MissionLocation(), G.EnemyCount(S.Amount), G.Inside() || bStay, bDriving));
	static const TPair<const TCHAR*, ECallowayKey> Keys[] = {{TEXT("{tun}"), EK::Interact}, {TEXT("{wagen}"), EK::Car}, {TEXT("{zielen}"), EK::Aim}, {TEXT("{schuss}"), EK::Fire}, {TEXT("{deckung}"), EK::Cover}, {TEXT("{ducken}"), EK::Duck}};
	for (const TPair<const TCHAR*, ECallowayKey>& K : Keys) Out.ReplaceInline(K.Key, *(TEXT("[") + O.KeyName(K.Value) + TEXT("]")));
	return Out;
}
FString ACallowayMode::GoalWay() const
{
	const calloway::EStep K = Game().Step().Kind; if (Game().MissionLocation() < 0 || Game().Inside() || K == calloway::EStep::Call || K == calloway::EStep::Free || K == calloway::EStep::Chase || FarShown < 0 || bWaypoint) return FString();
	return FarShown == 0 ? FString(TEXT("Gleich hier")) : FarText() + TEXT(" entfernt");
}
FString ACallowayMode::SceneHint() const
{
	const FCallowayOptions& O = UCallowayInstance::Options(); const auto Tag = [&O](ECallowayKey A, const TCHAR* Text) { return TEXT("[") + O.KeyName(A) + TEXT("] ") + Text; }; using EK = ECallowayKey;
	const calloway::FStep& S = Game().Step();
	if (Watching())
	{
		const FString Hide = bDriving ? FString() : bCover ? Tag(EK::Cover, TEXT("Deckung verlassen")) : bDuck ? Tag(EK::Cover, TEXT("Hinter einem Auto verstecken")) : Tag(EK::Duck, TEXT("Ducken  ")) + Tag(EK::Cover, TEXT("Verstecken"));
		if (Distrust.bEntdeckt) return TEXT("Halb so schlimm: Geh hinter ein Auto oder eine Mauer, dann beruhigen sie sich.  ") + Hide;
		if (bCover) return TEXT("Gut versteckt. Hier siehst du sie, aber sie sehen dich nicht.  ") + Hide;
		if (Suspicion() > .1f) return TEXT("Duck dich oder geh weiter weg.  ") + Hide;
		return (bFoes ? TEXT("Das sind sie: ") + UStr(calloway::GangName(WatchGang)) + TEXT(". ") : FString()) + TEXT("Behalte sie im Auge, bis der Balken voll ist, und bleib hinter Autos oder Mauern.  ") + Hide;
	}
	if ((S.Kind == calloway::EStep::Fight || S.Kind == calloway::EStep::Defend) && !bCover && (Enemies.Num() > 0 || TargetMeters() < 32.f))
		return TEXT("Gegner: ") + UStr(calloway::GangName(S.Gang)) + (Enemies.Num() > 0 ? TEXT(". Sie greifen dich an.  ") : TEXT(". Gleich sind sie da.  ")) + (bDriving ? Tag(EK::Car, TEXT("Aussteigen")) : Tag(EK::Cover, TEXT("In Deckung  ")) + Tag(EK::Aim, TEXT("Zielen")));
	return FString();
}
