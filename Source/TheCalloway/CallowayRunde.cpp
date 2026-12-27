// Zusammensitzen: Saetze am Tisch, Blicke und Gesten, und das naechste Gespraech beginnt gleich im Sitzen. Gilt in Zimmern, im begehbaren Haus und auf der Bank. Regeln: Core/CallowayRunde.h
#include "CallowayMode.h"
#include "CallowayFighter.h"
#include "CallowayInstance.h"
#include "Components/AudioComponent.h"
#include "Core/CallowayRunde.h"
#include "Engine/World.h"

namespace Ru = calloway::runde;

/** Alle, die beim laufenden Schritt bei Lucian sind. */
TArray<ACallowayFighter*> ACallowayMode::Company() const
{
	TArray<ACallowayFighter*> All; if (Away()) return All; // oben ist er allein
	const auto Put = [this, &All](ACallowayFighter* X) { if (X && X != Boss && !X->bDown && !All.Contains(X)) All.Add(X); };
	if (!bStay || !bVisit) Put(Partner);
	if (bStay && !bVisit) for (const FRoomGuest& X : RoomGuests) if (X.Who.IsValid() && !X.Who->DisplayName.StartsWith(TEXT("Passant"))) Put(X.Who.Get()); // Fremde im Lokal reden nicht mit
	return All;
}
std::vector<std::string> ACallowayMode::CompanyNames() const { std::vector<std::string> R; for (const ACallowayFighter* X : Company()) R.push_back(TCHAR_TO_UTF8(*X->DisplayName)); return R; }
/** Kommt von den Saetzen dieses Schritts noch etwas? */
bool ACallowayMode::LinesLeft() const { return GetWorld()->GetTimeSeconds() < ChatUntil || (bAside && RideAt < static_cast<int32>(RideLines.size())); }
/** Beim Hinsetzen reden sie erst, wenn er sitzt. Geht es nach oben, faellt der erste Satz schon unterwegs. */
bool ACallowayMode::LinesWait() const
{
	const calloway::FStep& S = Game().Step(); if (!bAside || S.Kind != calloway::EStep::Sit || (S.Gang == 1 && RideAt == 0)) return false;
	return !Sits() || RoomGo > 0 || Boss->Seated() < .9f || (bStay && (S.Gang == 1) != bUp);
}
FString ACallowayMode::SitHint(bool bSitting) const
{
	const FString Key = TEXT("[") + UCallowayInstance::Options().KeyName(ECallowayKey::Interact) + TEXT("] "); const std::vector<std::string> Here = CompanyNames(); if (!bSitting) return Key + UStr(Ru::Einladung(Game(), Here));
	const Ru::FHinweis H = Ru::ImSitzen(Game(), Ru::Lage(Game(), Here, LinesLeft())); return UStr(H.Vorweg) + Key + UStr(H.Tut);
}
/** Taste E im Sitzen. false: Es gibt nichts mehr zu sagen, dann steht er auf. */
bool ACallowayMode::SitAct()
{
	if (!Ru::Sitzt(Game())) return false;
	const float Now = GetWorld()->GetTimeSeconds();
	switch (Ru::Lage(Game(), CompanyNames(), LinesLeft()))
	{
	case Ru::ELage::Spricht: if (VoicePlayer) { VoicePlayer->Stop(); VoicePlayer = nullptr; } ChatUntil = Now; RideNext = Now; return true;
	case Ru::ELage::Gleich: bSeatTalk = true; Game().SkipSit(); return true;
	default: return false;
	}
}
void ACallowayMode::SitByItself()
{
	if (Ui != ECallowayUi::Play || bFadeOut || bDriving || Sits() || RoomGo > 0 || Boss->bDown || InCombat()) return;
	if (!bStay) { if (CanRest()) SitDown(); return; }
	const ECallowayRoomAct Do = RoomPick(); const bool bSeat = Do == ECallowayRoomAct::Setzen && RoomStory() && Game().Step().Kind == calloway::EStep::Sit && ((!bVisit && !Away()) || (Game().Step().Gang == 1) == bUp), bBed = Do == ECallowayRoomAct::Bett;
	if (!bSeat && !bBed) { bNearSeat = false; return; }
	if (bBed && bNearSeat) return; // gerade erst aufgestanden
	bNearSeat = true; RoomAct();
}
void ACallowayMode::UpdateCompany()
{
	if (Boss && Ui != ECallowayUi::Menu) SitByItself();
	const float Now = GetWorld()->GetTimeSeconds(); const calloway::EStep K = Game().Step().Kind; if (!Boss || Ui == ECallowayUi::Menu) return;
	// Auf der Bank steht er fuers Gespraech auf, aber niemand muss ihn noch einmal ansprechen
	if (bSeatTalk && K != calloway::EStep::Sit) { if (K != calloway::EStep::Talk || Ui == ECallowayUi::Talk) bSeatTalk = false; else if (!bStay && !bFadeOut && CanTalk()) { bSeatTalk = false; BeginTalk(false); return; } }
	if (K != calloway::EStep::Sit || !Sits() || RoomGo > 0 || Ui != ECallowayUi::Play || bFadeOut || Boss->Seated() < .97f || LinesLeft()) { SitSince = -1.f; return; }
	if (bStay && (!RoomStory() || ((bVisit || Away()) && (Game().Step().Gang == 1) != bUp))) { SitSince = -1.f; return; } // er sitzt anderswo zu Hause, das zaehlt nicht fuer die Geschichte
	if (SitSince < 0.f) { SitSince = Now; NextNod = Now + .8f; }
	const TArray<ACallowayFighter*> Here = Company();
	if (Here.Num() == 0 || Game().Step().Gang == 1)
	{	// Allein: Oben fallen ihm die Augen zu, dann ist die Zeit um. Niemand muss eine Taste druecken.
		const float Since = Now - SitSince; const bool bSleeps = Game().Step().Gang == 1; if (bSleeps) Boss->Act(Since > 3.4f ? "schlaeft" : Since > 1.2f ? "muede" : "ruhig");
		if (Since > (bSleeps ? 7.f : 9.f)) { SitSince = -1.f; Game().SkipSit(); } return;
	}
	if (Now > NextNod)
	{
		static const char* const Mienen[] = {"laecheln", "schmunzeln", "ruhig"}; static const char* const Gesten[] = {"hand", "achseln", "kinn", "gefaltet", "arme_runter"};
		NextNod = Now + FMath::FRandRange(5.f, 9.f); ACallowayFighter* W = Here[FMath::RandRange(0, Here.Num() - 1)]; W->Act(Mienen[FMath::RandRange(0, 2)]); W->Act(Gesten[FMath::RandRange(0, 4)]); W->Listen(3.f); Boss->Listen(2.5f); Boss->Act(FMath::RandBool() ? "schmunzeln" : "ruhig");
	}
	if (Now - SitSince > Ru::kBisGespraech && Ru::Lage(Game(), CompanyNames(), false) == Ru::ELage::Gleich) SitAct();
}
/** Im Sitzen schaut die Kamera zu dem, der gerade spricht, ueber die Schulter des anderen. */
bool ACallowayMode::FrameTalker()
{
	if (Ui != ECallowayUi::Play || Game().Step().Kind != calloway::EStep::Sit || GetWorld()->GetTimeSeconds() > ChatUntil) return false;
	const TArray<ACallowayFighter*> Here = Company(); ACallowayFighter* Who = nullptr; for (ACallowayFighter* X : Here) if (X->DisplayName == ChatWho) Who = X;
	if (!Who && ChatWho == TEXT("Lucian") && Here.Num() > 0) Who = Boss;
	if (!Who) return false;
	const ACallowayFighter* To = Who == Boss ? Here[0] : Boss.Get(); ShotKey = 40 + RideAt;
	const FVector Head = Who->HeadPoint(), Way = (To->GetActorLocation() - Who->GetActorLocation()).GetSafeNormal2D(), Side(-Way.Y, Way.X, 0); Shot(Head + Way * 128.f + Side * 58.f + FVector(0, 0, 5), Head - FVector(0, 0, 10), 36.f, Who); return true;
}
