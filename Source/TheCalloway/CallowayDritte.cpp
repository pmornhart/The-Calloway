// Wer zu zweit redet und einen Dritten dabeihat, der auch etwas sagt: Der Dritte dreht sich um, steht auf, kommt herueber und steht sichtbar daneben. Dazu die freie Sicht der Filmkamera.
#include "CallowayMode.h"
#include "CallowayFighter.h"
#include "CallowayInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Core/CallowayBlick.h"
#include "Core/CallowayHausraum.h"

namespace Rm = calloway::hausraum;
namespace { constexpr float kStand = 92.f, kGang = 118.f; } // Mitte einer stehenden Figur ueber dem Boden, Schritt in Zentimetern je Sekunde

std::vector<std::string> ACallowayMode::ThirdNames() const
{
	std::vector<std::string> R; const calloway::FStep& S = Game().Step(); const std::string Host = Partner ? std::string(TCHAR_TO_UTF8(*Partner->DisplayName)) : S.Who;
	const auto Put = [&R, &Host](const std::vector<calloway::FLine>& All) { for (const calloway::FLine& L : All) { bool bNew = L.Who != "Lucian" && L.Who != "Erz\xC3\xA4hler" && L.Who != Host; for (const std::string& X : R) bNew = bNew && X != L.Who; if (bNew) R.push_back(L.Who); } };
	Put(S.Lines); for (const calloway::FChoice& C : S.Choices) Put(C.Reply); return R;
}
bool ACallowayMode::ThirdOutside() const
{
	if (bStay) return false;
	for (const std::string& N : ThirdNames()) { const FString Name = UStr(N); if (Rider && !Rider->bDown && Rider->DisplayName == Name) return true; for (const ACallowayFighter* G : Guards) if (G && !G->bDown && G->DisplayName == Name) return true; }
	return false;
}
bool ACallowayMode::IsThird(const ACallowayFighter* Who) const { for (const FThird& T : Thirds) if (Who && T.Who.Get() == Who) return true; return false; }

/** Beim ersten Satz: Wer spaeter mitredet, macht sich auf den Weg. */
void ACallowayMode::CallThirds()
{
	Thirds.Reset(); if (bCall || bDriving || !Boss || !Partner) return;
	if (bInRoom && !bStay) return; // nach dem Schnitt ins Zimmer sind sie zu zweit
	const float Now = GetWorld()->GetTimeSeconds();
	for (const std::string& N : ThirdNames())
	{
		const FString Name = UStr(N); FThird T; T.Since = Now; T.bRoom = bStay;
		if (bStay) { for (const FRoomGuest& X : RoomGuests) if (X.Who.IsValid() && X.Who->DisplayName == Name) T.Who = X.Who; }
		else
		{
			if (Rider && !Rider->bDown && Rider->DisplayName == Name) T.Who = Rider.Get();
			for (ACallowayFighter* G : Guards) if (G && !G->bDown && !G->IsRiding() && G->DisplayName == Name) T.Who = G;
		}
		ACallowayFighter* W = T.Who.Get(); if (!W || W == Boss || W == Partner || !W->HasFigure()) continue;
		if (!bStay) { if (Guards.Contains(W)) T.Stage = 2; Thirds.Add(T); if (T.Stage == 2) W->Stage(true); continue; } // Leibwaechter stehen ohnehin dabei
		// Im Raum: freier Platz neben den beiden, lieber auf der Seite, von der er kommt
		const FRoomGuest* His = nullptr; for (const FRoomGuest& X : RoomGuests) if (X.Who.Get() == W) His = &X;
		std::vector<Rm::FKasten> K = Rm::Hindernisse(RoomName(), RoomArt()); for (const FRoomGuest& X : RoomGuests) if (X.Who.IsValid() && X.Who.Get() != W) K.push_back(Rm::Mensch(X.At.Ort));
		const Rm::FOrt Me = RoomSpot(*Boss), Other = RoomSpot(*Partner), From = Rm::Fussstelle(His->At); K.push_back(Rm::Mensch(Me)); K.push_back(Rm::Mensch(Other));
		const float Cross = (Other.X - Me.X) * (From.Y - Me.Y) - (Other.Y - Me.Y) * (From.X - Me.X); Rm::FOrt Goal;
		W->Stage(true);
		if (Rm::Daneben(RoomName(), K, Me, Other, Cross >= 0.f ? 1.f : -1.f, From, Goal))
		{
			for (const Rm::FOrt& P : Rm::Weg(RoomName(), K, From, Goal)) T.Way.push_back(RoomPoint(P, kStand)); T.Goal = RoomPoint(Goal, kStand);
			if (His->At.Halt != Rm::EHalt::Steht) W->Act("aufstehen");
		}
		else T.Stage = 2; // kein Platz: Er bleibt, wo er ist, und dreht sich nur zu ihnen
		Thirds.Add(T);
	}
}
void ACallowayMode::StepThirds(float DeltaSeconds)
{
	const float Now = GetWorld()->GetTimeSeconds(); const bool bTalk = Ui == ECallowayUi::Talk && !bCall;
	for (int32 I = Thirds.Num() - 1; I >= 0; --I)
	{
		FThird& T = Thirds[I]; ACallowayFighter* W = T.Who.Get(); FRoomGuest* His = nullptr; if (T.bRoom) for (FRoomGuest& X : RoomGuests) if (W && X.Who.Get() == W) His = &X;
		if (!W || W->bDown || !Boss || W == Partner || T.bRoom != bStay || (T.bRoom && !His) || (!bTalk && (!T.bRoom || T.Stage == 2))) { if (W && !W->bDown && W != Partner) { W->LookTo(nullptr); W->Stage(false); if (!T.bRoom && !Guards.Contains(W)) W->bWalks = false; } Thirds.RemoveAt(I); continue; }
		const FVector Me = Boss->GetActorLocation(), Mid = Partner ? (Me + Partner->GetActorLocation()) * .5 : Me, At = W->GetActorLocation(); UCharacterMovementComponent* Move = W->GetCharacterMovement();
		// Er sieht den an, der gerade redet
		if (bTalk) { const ACallowayFighter* Now1 = SpeakerHere(); if (!Now1 || Now1 == W) Now1 = Partner && LineIndex % 2 ? Partner.Get() : Boss.Get(); const FVector Eyes = Now1->HeadPoint(); W->LookTo(&Eyes); }
		const auto Face = [&](const FVector& To, float Speed) { const FVector D = (To - At).GetSafeNormal2D(); if (!D.IsNearlyZero()) W->SetActorRotation(FMath::RInterpTo(W->GetActorRotation(), D.Rotation(), DeltaSeconds, Speed)); };
		if (T.Stage == 0)
		{
			if (T.bRoom)
			{
				if (Move->MovementMode != MOVE_None) Move->DisableMovement();
				const float Sits = W->Seated(); FVector P = RoomPoint(His->At.Halt == Rm::EHalt::Sitz ? Rm::Voran(His->At.Ort, His->At.Blick, Rm::kVorSitz * (1.f - Sits)) : His->At.Ort, kStand);
				if (His->At.Halt == Rm::EHalt::Hocker) P.Z += Rm::kHocker * Sits;
				W->SetActorLocation(P); if (Sits > .03f && Now - T.Since < 4.f) continue;
				// Sein Stuhl bleibt stehen, wo er sass
				if (His->At.Halt == Rm::EHalt::Stuhl) { W->HideSeat(); RoomProp(UCallowayInstance::Model(TEXT("SM_Stuhl")), RoomPoint(His->At.Ort, 0.f), His->At.Blick); }
				T.Stage = 1; T.Pace = 0.f; T.Since = Now; continue;
			}
			if (W->IsRiding() || W->IsBoarding()) continue; // erst aussteigen
			const FVector Line = Partner ? (Partner->GetActorLocation() - Me).GetSafeNormal2D() : Boss->GetActorForwardVector(); FVector Side(-Line.Y, Line.X, 0); if (FVector::DotProduct(Side, At - Mid) < 0.) Side = -Side;
			FVector Goal = Mid + Side * 122.f; Goal.Z = At.Z; const bool bNear = FVector::Dist2D(At, Mid) < 210. && FVector::Dist2D(At, Me) > 80. && (!Partner || FVector::Dist2D(At, Partner->GetActorLocation()) > 80.);
			T.Goal = bNear ? At : StandAt(*W, Goal, At); W->EndWait(); T.Stage = bNear ? 2 : 1; T.Since = Now; if (bNear) { W->bWalks = false; W->Stage(true); } continue;
		}
		if (T.Stage == 1 && !T.bRoom)
		{
			if (FVector::Dist2D(At, T.Goal) < 32. || Now - T.Since > 12.f) { W->bWalks = false; Move->StopMovementImmediately(); W->Stage(true); T.Stage = 2; }
			else { W->bWalks = true; W->FollowTarget = T.Goal; W->WalkPace = FVector::Dist2D(At, T.Goal) > 700. ? 300.f : 165.f; }
			continue;
		}
		if (T.Stage == 1)
		{
			while (!T.Way.empty() && FVector::Dist2D(At, T.Way.front()) < (T.Way.size() > 1 ? 14. : 2.5)) T.Way.erase(T.Way.begin());
			if (T.Way.empty()) { T.Stage = 2; Move->Velocity = FVector::ZeroVector; const Rm::FOrt Here = RoomSpot(*W); His->At.Ort = His->At.Vor = Here; His->At.Halt = Rm::EHalt::Steht; const FVector D = Mid - At; His->At.Blick = static_cast<float>(D.Rotation().Yaw); continue; }
			const FVector To = T.Way.front(), Dir = (To - At).GetSafeNormal2D(); Face(To, 6.f); double Left = 0.; FVector From = At; for (const FVector& P : T.Way) { Left += FVector::Dist2D(From, P); From = P; }
			// Erst umdrehen, dann losgehen. Am Ende wird er langsamer, statt stehenzubleiben wie eine Puppe
			const bool bTurned = FVector::DotProduct(W->GetActorForwardVector(), Dir) > .55; T.Pace = FMath::FInterpTo(T.Pace, bTurned ? FMath::Min(kGang, 34.f + static_cast<float>(Left) * 1.7f) : 0.f, DeltaSeconds, 5.f);
			const FVector Step = Dir * FMath::Min(static_cast<double>(T.Pace) * DeltaSeconds, FVector::Dist2D(At, To)); W->SetActorLocation(FVector(At.X + Step.X, At.Y + Step.Y, To.Z)); Move->Velocity = Dir * T.Pace; continue;
		}
		if (T.bRoom && His->At.Halt != Rm::EHalt::Steht) { if (His->At.Halt == Rm::EHalt::Hocker) { const float Want = His->At.Blick + FMath::Clamp(Rm::Drehung(His->At.Blick, static_cast<float>((Mid - At).Rotation().Yaw)), -75.f, 75.f); TurnTo(*W, Want, DeltaSeconds); } }
		else Face(Mid, 3.5f);
	}
}
/** Das Gespraech ist vorbei. Wer im Raum noch unterwegs ist, geht seinen Weg zu Ende. */
void ACallowayMode::DropThirds() { for (FThird& T : Thirds) if (ACallowayFighter* W = T.Who.Get(); W && !(T.bRoom && T.Stage < 2)) { W->LookTo(nullptr); W->Stage(false); if (!T.bRoom && !Guards.Contains(W)) W->bWalks = false; } }

/** Steht jemand im Bild oder haelt er etwas davor, geht die Kamera daran vorbei. Sie bleibt, wo sie ist, solange das Gesicht frei ist. */
FVector ACallowayMode::ClearSight(const FVector& Eye, const FVector& Target, const ACallowayFighter& Who)
{
	namespace Bl = calloway::blick; if (Ui != ECallowayUi::Talk || !Boss || bDriving || Boss->IsRiding() || Reel) return Eye;
	const float Now = GetWorld()->GetTimeSeconds(); const auto To = [](const FVector& V) { return Bl::P3{V.X, V.Y, V.Z}; };
	const bool bCut = Now - SightSeen > .2f || FVector::Dist(Eye, SightEye) > 40. || FVector::Dist(Target, SightOn) > 40.; SightSeen = Now; SightEye = Eye; SightOn = Target;
	if (bCut || Now >= SightNext)
	{
		SightNext = Now + .2f; std::vector<Bl::FStab> All; TArray<const ACallowayFighter*> Near; const auto Put = [&](const ACallowayFighter* X) { if (X && !X->bDown && !X->IsRiding() && !Near.Contains(X) && FVector::Dist(X->GetActorLocation(), Target) < 500.) { Near.Add(X); X->Sticks(All, X == &Who); } };
		Put(Boss); Put(Partner); Put(Rider); Put(Keeper); for (const ACallowayFighter* G : Guards) Put(G); for (const FRoomGuest& X : RoomGuests) Put(X.Who.Get());
		SightWant = Bl::Suche(To(Eye), To(Target), All, true, bCut ? Bl::FWahl() : SightWant); if (bCut) SightNow = SightWant;
	}
	const double K = 1. - FMath::Exp(-4. * GetWorld()->GetDeltaSeconds()); SightNow.Grad += (SightWant.Grad - SightNow.Grad) * K; SightNow.Hoch += (SightWant.Hoch - SightNow.Hoch) * K; SightNow.Nah += (SightWant.Nah - SightNow.Nah) * K;
	const Bl::P3 P = Bl::Stelle(To(Eye), To(Target), SightNow); return FVector(P.X, P.Y, P.Z);
}
