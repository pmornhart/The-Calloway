// Lucian redet zwischendurch: am Steuer, im Regen, nach dem Aerger. Wann und was, entscheidet Core/CallowaySpruch.h, die Saetze stehen in Story/sprueche.txt.
#include "CallowayMode.h"
#include "CallowayCar.h"
#include "CallowayCity.h"
#include "CallowayFighter.h"
#include "CallowayInstance.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

/** Ist es wirklich still? Nie in Gespraechen, Filmen, Anrufen, Kaempfen, beim Beobachten oder wenn Mitfahrer reden. */
bool ACallowayMode::MaySpeak() const
{
	const float Now = GetWorld()->GetTimeSeconds(); const calloway::EStep K = Game().Step().Kind; calloway::spruch::FLage L;
	L.bSpielt = Ui == ECallowayUi::Play && !Reel && Now >= CardUntil && !bPause && !bPhotos && !bInRoom && !bStay && !bBench && !bTest && !bShopIn;
	L.bRedet = Now < ChatUntil || (VoicePlayer && VoicePlayer->IsPlaying()) || Bars() > .05f;
	L.bKlingelt = Ringing() || Dialing() || K == calloway::EStep::Call;
	L.bKampf = InCombat() || K == calloway::EStep::Fight || K == calloway::EStep::Defend || K == calloway::EStep::Chase;
	L.bLauert = K == calloway::EStep::Watch || Watching() || Ducks();
	L.bMitfahrer = RideAt < static_cast<int32>(RideLines.size()) || bTalksBeside;
	L.bWeg = !Boss || Boss->bDown || Boss->IsKnockedDown() || bSwims || bBlacked || bFadeOut || ArrestStep > 0;
	L.Still = Now - StillFrom; return calloway::spruch::Darf(L);
}
void ACallowayMode::Quip(const calloway::FSpruch& X)
{
	const calloway::FLine L = {"", "Lucian", X.Text, X.Voice}; float Long = 1.4f + .06f * UStr(X.Text).Len();
	if (USoundBase* V = UCallowayInstance::Voice(X.Voice)) { VoicePlayer = UGameplayStatics::SpawnSound2D(this, V, UCallowayInstance::Options().VoiceLevel()); Long = V->GetDuration() + .4f; }
	Voiced(L, Long - .3f); ChatWho = TEXT("Lucian"); ChatText = UStr(X.Text); ChatUntil = GetWorld()->GetTimeSeconds() + Long;
}
void ACallowayMode::UpdateQuips(float DeltaSeconds)
{
	using EA = calloway::EAnlass; const float Now = GetWorld()->GetTimeSeconds(); const calloway::FGame& G = Game(); if (!Boss || !Car || bPhotos) return;
	// Nach einem Gespraech oder Film faengt die Stille von vorn an, und was vorher war, zaehlt nicht mehr
	if (Now - QuipAt > .6f) { StillFrom = Now; bFoughtWas = InCombat(); bSwamWas = bSwims; bDownWas = Boss->bDown; WantedWas = G.Wanted(); FallWas = 0.f; }
	QuipAt = Now; if (Now < ChatUntil || (VoicePlayer && VoicePlayer->IsPlaying())) StillFrom = Now;
	const bool bOnFoot = !bDriving && !bSwims && !Boss->IsRiding() && !Boss->bDown && !bInRoom && !bStay && !bShopIn, bCalm = Ui == ECallowayUi::Play && !bFadeOut && ArrestStep == 0 && G.Wanted() == 0;

	// Gerade passiert
	if (bSwamWas && !bSwims && !bFadeOut) Mund.Melde(EA::Nass, Now, 2.2, 9.);
	if (bFoughtWas && !InCombat() && !Boss->bDown) Mund.Melde(EA::Kampf, Now, 1.8, 9.);
	if (bDownWas && !Boss->bDown && ArrestStep == 0 && Now >= AngryUntil) Mund.Melde(EA::Sturz, Now, 3.5, 9.);
	const int32 Stars = G.Wanted(); bSeenByLaw = Stars > 0 && (bSeenByLaw || G.Seen());
	if (WantedWas > 0 && bChased && bCalm && !Boss->bDown) Mund.Melde(EA::Entkommen, Now, 1.4, 9.);
	bChased = Stars > 0 && bSeenByLaw; WantedWas = Stars; bSwamWas = bSwims; bFoughtWas = InCombat(); bDownWas = Boss->bDown;
	const bool bFalls = bOnFoot && Boss->GetCharacterMovement()->IsFalling(); if (!bFalls && FallWas < -850.f && bOnFoot) Mund.Melde(EA::Sturz, Now, .9, 6.);
	FallWas = bFalls ? FMath::Min(FallWas, static_cast<float>(Boss->GetVelocity().Z)) : 0.f;

	// Nach und nach: Fahren, Regen, Nacht, Herumstehen, Geld
	const auto Wait = [this, Now, DeltaSeconds](float& Clock, bool bRuns, float After, float Again, EA Why) { if (!bRuns) { Clock = FMath::Min(Clock, 0.f); return; } Clock += DeltaSeconds; if (Clock < After || Mund.Will()) return; Clock = -Again; Mund.Melde(Why, Now, 0., 25.); };
	const double Hour = FMath::Fmod(Hours, 24.0); const bool bMoves = bDriving && FMath::Abs(Car->Speed) > 400.f;
	if ((bMoves && Stars == 0) || !bDriving) Wait(WheelTime, bDriving, 420.f, 500.f, EA::Lange); // an der Ampel steht die Uhr
	Wait(RainTime, bOnFoot && bCalm && Heaven.Regen > .35f, 28.f, 500.f, EA::Regen);
	Wait(NightTime, bCalm && Hour > .5 && Hour < 4.5, 80.f, 600.f, EA::Nacht);
	Wait(IdleTime, bOnFoot && bCalm && Boss->GetVelocity().Size2D() < 10.0, 50.f, 300.f, EA::Herum);
	Wait(PoorTime, bCalm && G.Money < 150, 90.f, 900.f, EA::Arm); Wait(RichTime, bCalm && G.Money > 250000, 150.f, 1500.f, EA::Reich);
	if (Now > NextSight) { NextSight = Now + 1.f; UpdateSights(); }
	if (const calloway::FSpruch* X = Mund.Sag(Now, MaySpeak(), G.InPast(), static_cast<unsigned>(FMath::RandRange(0, 9999)))) Quip(*X);
}
/** Kommt er an einem Wahrzeichen oder an einem alten Ort vorbei? Je Besuch einmal, zum selben Ort sagt er nie zweimal dasselbe. */
void ACallowayMode::UpdateSights()
{
	const FVector At = View()->GetActorLocation(); const std::vector<calloway::FLocation>& All = calloway::Locations(); const float Now = GetWorld()->GetTimeSeconds();
	if (SightAt >= 0) { if (FVector::Dist2D(ACallowayCity::LocationPoint(SightAt), At) < 20000.0) return; SightAt = -1; }
	if (Mund.Will()) return;
	for (const calloway::EAnlass Why : {calloway::EAnlass::Rueckkehr, calloway::EAnlass::Wahrzeichen})
	{
		if (!Mund.Bereit(Why, Now)) continue;
		for (const calloway::FSpruch& X : calloway::Quips(Why)) for (size_t I = 0; I < All.size(); ++I)
		{
			if (All[I].Id != X.Place || FVector::Dist2D(ACallowayCity::LocationPoint(static_cast<int32>(I)), At) > (Why == calloway::EAnlass::Rueckkehr ? 5500.0 : 11000.0)) continue;
			SightAt = static_cast<int32>(I); Mund.Melde(Why, Now, .5, 10., X.Place); return;
		}
	}
}
