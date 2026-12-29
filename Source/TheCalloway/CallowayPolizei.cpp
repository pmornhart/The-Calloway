// Polizei und Zeugen: wer etwas sieht, wer anruft, was die Streifen wissen. Dazu das Autoknacken. Gerechnet wird in Core/CallowayPolizei.h.
#include "CallowayMode.h"
#include "CallowayCar.h"
#include "CallowayFighter.h"
#include "CallowayInstance.h"
#include "CollisionQueryParams.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

namespace { calloway::polizei::V2 Flat2(const FVector& P) { return {P.X * .01, P.Y * .01}; } }

// ---------------------------------------------------------------- Wer sieht etwas
calloway::polizei::FAuge ACallowayMode::EyeOn(const AActor& Who, const FVector& To, double Reach) const
{
	calloway::polizei::FAuge A; const FVector Eye = Who.GetActorLocation() + FVector(0, 0, 62), Way = To - Eye; A.Meter = Way.Size2D() * .01; if (A.Meter > Reach) return A;
	A.Winkel = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Way.GetSafeNormal2D(), Who.GetActorForwardVector().GetSafeNormal2D()), -1.0, 1.0)));
	FHitResult Wall; FCollisionQueryParams Q; Q.AddIgnoredActor(&Who); Q.AddIgnoredActor(Boss.Get()); Q.AddIgnoredActor(Car.Get());
	A.bFrei = !GetWorld()->LineTraceSingleByObjectType(Wall, Eye, To, FCollisionObjectQueryParams(ECC_WorldStatic), Q); return A;
}
bool ACallowayMode::CopNotices(const FVector& At, bool bLoud) const
{
	namespace Po = calloway::polizei; const FVector To = At + FVector(0, 0, 40);
	const auto Notes = [&](const AActor& X, double Hears) { const Po::FAuge A = EyeOn(X, To, bLoud ? Hears : Po::kWeit); return bLoud ? A.Meter < Hears : Po::Sieht(A, false, false, false); };
	for (const ACallowayCar* C : Traffic) if (C && C->IsPolice() && (C->bCopDrives || C->bCopRides) && Notes(*C, 80.)) return true;
	for (const ACallowayFighter* O : Officers) if (O && !O->bDown && !O->IsKnockedDown() && Notes(*O, 45.)) return true;
	return false;
}
/** Sieht ihn gerade irgendein Polizist? In einem Wagen, den sie nicht kennen, faellt er kaum auf. */
bool ACallowayMode::CopSees() const
{
	namespace Po = calloway::polizei; const FVector To = View()->GetActorLocation() + FVector(0, 0, 40); const bool bHunt = Law.Phase == Po::EPhase::Jagd, bStrange = bDriving && KnownCar.Get() != Car;
	const auto Sees = [&](const AActor& X) { return Po::Sieht(EyeOn(X, To, Po::kJagdweit), bHunt, bDuck && !bDriving, bStrange); };
	for (const ACallowayCar* C : Traffic) if (C && C->IsPolice() && (C->bCopDrives || C->bCopRides) && Sees(*C)) return true;
	for (const ACallowayFighter* O : Officers) if (O && !O->bDown && !O->IsKnockedDown() && !O->IsRiding() && Sees(*O)) return true;
	return false;
}

// ---------------------------------------------------------------- Wer ruft an
void ACallowayMode::Report(calloway::ECrime What, const FVector& At) { calloway::FGame& G = Game(); G.OnCrime(What); if (G.Wanted() > 0) Law.Meldung(Flat2(At)); }
bool ACallowayMode::Crime(calloway::ECrime What, const FVector& At, bool bLoud, ACallowayFighter* Victim)
{
	if (Game().InPast() || !Game().PoliceOn() || bStay || ArrestStep > 0) return false;
	CrimeCar = bDriving || What == calloway::ECrime::Diebstahl ? Car.Get() : nullptr;
	if (CopNotices(At, bLoud)) { if (CrimeCar.IsValid()) KnownCar = CrimeCar; Report(What, At); return true; }
	if (Victim && !Victim->bDown && !Guards.Contains(Victim)) { Sufferer = Victim; SuffererCrime = What; SuffererAt = At; SuffererUntil = GetWorld()->GetTimeSeconds() + 25.f; } // er ruft selbst an, sobald er wieder steht
	return CallWitness(At, What, bLoud, Victim) || Sufferer.IsValid();
}
/** Wer es aus sicherer Entfernung mitbekommen hat, bleibt stehen und ruft an. Erst danach kommt die Polizei. */
bool ACallowayMode::CallWitness(const FVector& At, calloway::ECrime What, bool bLoud, const ACallowayFighter* Not)
{
	namespace Po = calloway::polizei;
	if (Witness.IsValid()) { if (calloway::CrimeHeat(What) > calloway::CrimeHeat(WitnessCrime)) { WitnessCrime = What; WitnessAt = At; } return true; } // es telefoniert schon jemand
	double Best = 1e9; ACallowayFighter* W = nullptr;
	for (ACallowayFighter* X : Walkers)
	{
		if (!X || X == Not || X == Partner || X->bDown || X->IsKnockedDown() || X->IsRiding()) continue;
		const Po::FAuge A = EyeOn(*X, At + FVector(0, 0, 40), bLoud ? Po::kZeugeLaut : Po::kZeugeLeise); if (A.Meter < Best && Po::Bemerkt(A, bLoud)) { Best = A.Meter; W = X; }
	}
	if (!W) return false;
	StartCall(*W, At, What); return true;
}
void ACallowayMode::StartCall(ACallowayFighter& Who, const FVector& At, calloway::ECrime What)
{
	Witness = &Who; WitnessCrime = What; WitnessAt = At; WitnessUntil = GetWorld()->GetTimeSeconds() + 5.5f; WitnessSaid = false;
	Who.bPanic = false; Who.bTalksWalking = false; Who.FearUntil = 0.f; Who.Greet(At, 5.5f, false); Who.Phone = ECallowayPhone::Ear; Say(TEXT("Jemand ruft die Polizei!"), 3.f);
}
void ACallowayMode::UpdateWitness()
{
	const float Now = GetWorld()->GetTimeSeconds();
	if (ACallowayFighter* V = Sufferer.Get())
	{
		if (Now > SuffererUntil || V->bDown || Game().InPast()) Sufferer = nullptr;
		else if (!V->IsKnockedDown() && !V->IsRiding() && !Witness.IsValid()) { Sufferer = nullptr; StartCall(*V, SuffererAt, SuffererCrime); }
	}
	ACallowayFighter* W = Witness.Get(); if (!W) return;
	if (W->bDown || W->IsKnockedDown() || W->IsRiding()) { Witness = nullptr; W->Phone = ECallowayPhone::Away; Say(TEXT("Der Anruf kam nicht durch."), 2.5f); return; }
	W->Phone = ECallowayPhone::Ear; if (!WitnessSaid && Now > WitnessUntil - 4.4f) WitnessSaid = Shout(*W, calloway::ERuf::Zeuge, true);
	if (Now < WitnessUntil) return;
	Witness = nullptr; if (Sufferer.IsValid() && SuffererCrime == WitnessCrime) Sufferer = nullptr; // einer reicht
	W->Phone = ECallowayPhone::Away; W->FearUntil = Now + 20.f; if (CrimeCar.IsValid()) KnownCar = CrimeCar; Report(WitnessCrime, WitnessAt); Say(TEXT("Die Polizei ist unterwegs."), 3.f);
}
FString ACallowayMode::LawText() const
{
	using EP = calloway::polizei::EPhase;
	if (bPoliceSees) return TEXT("GESUCHT. Sie sehen dich.");
	return Law.Phase == EP::Anfahrt ? TEXT("GESUCHT. Eine Streife ist unterwegs.") : Law.Phase == EP::Suche ? TEXT("GESUCHT. Sie suchen dich.") : Law.Phase == EP::Jagd ? TEXT("GESUCHT. Sie sind dicht hinter dir.") : TEXT("GESUCHT. Außer Sicht.");
}

// ---------------------------------------------------------------- Autos knacken
void ACallowayMode::UpdateTheft()
{
	calloway::polizei::FKnacken& K = Car->Lock; const float Now = GetWorld()->GetTimeSeconds();
	const bool bAtLock = K.bZu && bBoards && Boss->RideStage() == ECallowayRide::In, bWires = !K.bZu && K.bAus && bDriving && Boss->RideStage() != ECallowayRide::Out;
	Boss->HoldRide(K.bZu ? .118f + .007f * FMath::Abs(FMath::Sin(Now * 7.3f) * FMath::Sin(Now * 2.1f)) : 1.f); // die Hand arbeitet am Griff, die Tuer bleibt zu
	Boss->bHotwires = bWires; if (Now < Car->AlarmUntil && FMath::Fmod(Now, .8f) < .4f) Car->PressHorn();
	if (!bAtLock && !bWires) { K.Abbruch(); return; }
	if (!Car->bReported && Now > NextNotice)
	{	// Solange er daran arbeitet, kann jederzeit einer vorbeikommen
		NextNotice = Now + .6f; const bool bAlarm = Car->PlateNo >= 0 && calloway::polizei::Alarm(Car->PlateNo); if (bAlarm && Car->AlarmUntil < 0.f) { Car->AlarmUntil = Now + 20.f; Say(TEXT("Alarmanlage! Beeil dich."), 2.5f); }
		Car->bReported = Crime(calloway::ECrime::Diebstahl, Car->GetActorLocation(), bAlarm);
	}
	if (Now > NextPick) { NextPick = Now + FMath::FRandRange(.35f, .8f); UCallowayInstance::SoundAt(this, TEXT("Tippen"), Boss->GetActorLocation(), .35f, 900.f, bAtLock ? FMath::FRandRange(.55f, .7f) : FMath::FRandRange(1.5f, 1.9f)); }
	if (!K.Weiter(GetWorld()->GetDeltaSeconds())) return;
	if (bAtLock) { UCallowayInstance::SoundAt(this, TEXT("Tuer_zu"), Boss->GetActorLocation(), .4f, 1200.f, 1.6f); return; }
	Car->Started(); if (!Car->bReported) Say(TEXT("Läuft. Niemand hat etwas gesehen."), 2.5f); Mund.Melde(calloway::EAnlass::Geklaut, Now, .6, 9.);
}
FString ACallowayMode::TheftHint() const
{
	if (!Car || !Car->Lock.Braucht()) return FString();
	const int32 Part = FMath::RoundToInt(100.f * static_cast<float>(Car->Lock.Teil())); const bool bLock = Car->Lock.bZu;
	if (bLock ? !(bBoards && Boss->RideStage() == ECallowayRide::In) : !bDriving) return FString();
	return (bLock ? FString::Printf(TEXT("Schloss knacken: %d %%  ["), Part) : FString::Printf(TEXT("Kurzschließen: %d %%  ["), Part)) + UCallowayInstance::Options().KeyName(ECallowayKey::Car) + (bLock ? TEXT("] Aufhören") : TEXT("] Aussteigen"));
}
