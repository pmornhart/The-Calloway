// Zwischen den Missionen: Vorschlaege statt "Freie Fahrt", und wer neben ihm steht, redet mit ihm, statt anzurufen.
#include "CallowayMode.h"
#include "CallowayCar.h"
#include "CallowayCity.h"
#include "CallowayFighter.h"
#include "CallowayInstance.h"
#include "Engine/World.h"

// ---------------------------------------------------------------- Vorschlaege
namespace
{
	struct FVorschlag { const char* Laden; const TCHAR* Text; const TCHAR* Da; bool bSchauen = false; }; // bSchauen: Umsehen genuegt, sonst muss man etwas kaufen oder probieren
	const FVorschlag GPlans[] = {
		{"roesterei", TEXT("Nutz die Zeit: Hol dir einen Kaffee bei Röster Matteo"), TEXT("Der Kaffee riecht bis auf die Straße.")},
		{"hutsalon", TEXT("Gerade ist nichts los: Sieh dir im Hutsalon Krempe die neuen Hüte an"), TEXT("Such dir einen aus. Die Hüte stehen im Regal."), true},
		{"barbier", TEXT("Mach dich frisch: Fahr zum Barbier Schaum"), TEXT("Setz dich, der Barbier wartet schon.")},
		{"fischbude", TEXT("Hunger? Hedwigs Fischbude hat noch offen"), TEXT("Heute ist der Fisch wirklich frisch.")},
		{"autohaus", TEXT("Sieh dir im Autohaus Halden die neuen Wagen an"), TEXT("Probefahren kostet nichts."), true},
		{"schneiderei", TEXT("Schau bei Meister Falter vorbei: Er hat neue Anzüge"), TEXT("Ein guter Anzug öffnet Türen."), true},
		{"konditorei", TEXT("Gönn dir ein Stück Torte in der Konditorei Amsel"), TEXT("Die mit den Kirschen ist die beste.")},
		{"schuhhaus", TEXT("Deine Schuhe haben viel mitgemacht: Fahr zum Schuhhaus Leisten"), TEXT("Probier in Ruhe an."), true},
		{"weinprobe", TEXT("Fahr zu Winzer Albrecht und probier seinen Wein"), TEXT("Ein Glas. Du musst noch fahren.")},
		{"buechsenmacher", TEXT("Sieh dir bei Büchsenmacher Korn an, was es Neues gibt"), TEXT("Alles liegt auf der Theke."), true},
		{"blumen", TEXT("Kauf bei Moritz ein paar Blumen fürs Grab"), TEXT("Weiße Rosen mochte Elias am liebsten.")},
		{"werkstatt", TEXT("Lass Jo einen Blick auf deinen Wagen werfen"), TEXT("Jo lackiert auch um."), true},
		{"tresen", TEXT("Iss etwas Warmes an Maras Tresen"), TEXT("Mara hat dir etwas aufgehoben.")}};
	constexpr int32 PlanCount = static_cast<int32>(sizeof(GPlans) / sizeof(GPlans[0]));
}
/** Was gerade vorgeschlagen wird. Leer, wenn die Geschichte laeuft. */
/** Ueber dem Ziel: der Name der Mission. Ein Vorschlag sagt gleich dazu, dass er keiner ist. */
FString ACallowayMode::GoalTitle() const { return PlanText().IsEmpty() ? UStr(Game().Mission().Title) : FString(PlanOver > 0.f ? TEXT("Freizeit: erledigt") : TEXT("Freizeit: nur ein Vorschlag, kein Auftrag")); }
/** Er hat gekauft, probiert oder sich umgesehen: Der Vorschlag ist erledigt und verschwindet gleich. */
void ACallowayMode::PlanDone(int32 Shop)
{
	if (PlanNow < 0 || bPlanWaits || PlanOver > 0.f || Shop != PlanShop) return;
	PlansDone |= 1u << PlanNow; bPlanThere = true; PlanOver = static_cast<float>(GetWorld()->GetTimeSeconds()) + 4.5f; if (bWaypoint && WaypointName == PlanMark) bWaypoint = false;
}
FString ACallowayMode::PlanText() const { return PlanNow < 0 || bPlanWaits ? FString() : PlanOver > 0.f ? FString(TEXT("Das war gut. Die Geschichte geht weiter, sobald du draußen bist.")) : FString(GPlans[PlanNow].Text); }
/** In ruhigen Zeiten: ein naher Ort als Ziel. Wer hingeht oder lieber etwas anderes macht, spielt frei weiter. */
void ACallowayMode::UpdatePlan()
{
	calloway::FGame& G = Game(); const bool bFree = G.Step().Kind == calloway::EStep::Free && !G.InPast() && G.Wanted() == 0 && Ui != ECallowayUi::Menu && ArrestStep == 0; const float Now = GetWorld()->GetTimeSeconds();
	if (!bFree)
	{
		// Erst wenn die Geschichte selbst weitergeht, ist der Vorschlag vom Tisch. Kommt nur etwas dazwischen (Polizei, Auftrag, Menue), gilt danach noch derselbe.
		G.bErrand = false; const bool bStory = G.Active == -1 && G.Step().Kind != calloway::EStep::Free, bOther = G.Active != -1; if ((bStory || bOther) && bWaypoint && WaypointName == PlanMark) bWaypoint = false;
		PlanOver = 0.f; if (bStory) { PlanNow = -1; bPlanThere = bPlanWaits = bPlanLeave = false; PlanFrom = Now + 6.f; } else if (bOther && PlanNow >= 0) bPlanWaits = true;
		return;
	}
	if (bPlanLeave && FVector::Dist2D(PlanAt, Boss->GetActorLocation()) > 2200. && Ui == ECallowayUi::Play) { bPlanLeave = false; G.EndRest(); return; }
	if (PlanOver > 0.f) { if (Now > PlanOver) { PlanOver = 0.f; PlanNow = -1; bPlanThere = false; PlanFrom = Now + 180.f; G.bErrand = false; bPlanLeave = true; PlanAt = ACallowayCity::ShopPoint(PlanShop); } return; }
	if (bPlanWaits) { bPlanWaits = false; if (!G.ShopOpen(PlanShop)) { PlanNow = -1; bPlanThere = false; } else if (!bWaypoint) SetWaypoint(ACallowayCity::ShopPoint(PlanShop), PlanMark); }
	if (PlanNow < 0)
	{
		G.bErrand = false;
		if (Now < PlanFrom || bWaypoint || bTest || Ui != ECallowayUi::Play || InCombat()) return;
		const FVector B = Boss->GetActorLocation(); double Best = 1e12; PlanFrom = Now + 5.f;
		for (int32 I = 0; I < PlanCount; ++I)
		{
			if (PlansDone & (1u << I)) continue;
			const std::vector<calloway::FShop>& Every = calloway::Shops();
			for (size_t K = 0; K < Every.size(); ++K) if (Every[K].Id == GPlans[I].Laden && G.ShopOpen(static_cast<int>(K))) { const double D = FVector::Dist2D(ACallowayCity::ShopPoint(static_cast<int32>(K)), B); if (D > 4500. && D < Best) { Best = D; PlanNow = I; PlanShop = static_cast<int32>(K); } }
		}
		if (PlanNow < 0) { PlansDone = 0; return; }
		PlanMark = UStr(calloway::Shops()[static_cast<size_t>(PlanShop)].Name); SetWaypoint(ACallowayCity::ShopPoint(PlanShop), PlanMark); PlanWay = Best; bPlanThere = false; Say(PlanText(), 5.f); return;
	}
	// Angekommen: kurzer Satz. Wer wieder herauskommt, bei dem geht die Geschichte weiter.
	const double D = FVector::Dist2D(ACallowayCity::ShopPoint(PlanShop), Boss->GetActorLocation()); const bool bThere = D < 1500.;
	G.bErrand = bPlanThere || D < PlanWay - 4000.; // er ist wirklich auf dem Weg: Dann wartet das Telefon
	if (D > PlanWay) PlanWay = D;
	if (!bPlanThere) { if (bThere) { bPlanThere = true; PlanStay = Now + 12.f; Say(GPlans[PlanNow].Da, 4.f); } else if (!bWaypoint || WaypointName != PlanMark) { PlansDone |= 1u << PlanNow; PlanNow = -1; G.bErrand = false; PlanFrom = Now + 600.f; } return; }
	if (GPlans[PlanNow].bSchauen && Now > PlanStay + 10.f && Ui == ECallowayUi::Play && ((bShopIn && ShopNow == PlanShop) || D < 600.)) { PlanDone(PlanShop); return; }
	if (D > 2200. && Now > PlanStay && Ui == ECallowayUi::Play) { PlansDone |= 1u << PlanNow; PlanNow = -1; bPlanThere = false; PlanFrom = Now + 180.f; G.bErrand = false; G.EndRest(); }
}

// ---------------------------------------------------------------- Direkt reden statt anrufen
/** Wer laut Geschichte anruft, aber laengst neben ihm steht oder sitzt. */
ACallowayFighter* ACallowayMode::Beside() const
{
	if (Game().Offered() || Game().Step().Kind != calloway::EStep::Call || !Boss || bStay) return nullptr;
	const FString Name = UStr(Game().Step().Who); const auto Near = [&](const ACallowayFighter* X) { return X && !X->bDown && X->DisplayName == Name && (X->IsRiding() || FVector::Dist2D(X->GetActorLocation(), Boss->GetActorLocation()) < 6000.0); };
	if (Near(Rider)) return Rider;
	for (ACallowayFighter* X : Guards) if (Near(X)) return X;
	return nullptr;
}
void ACallowayMode::StartBeside()
{
	bTalksBeside = Beside() != nullptr; if (!bTalksBeside) return;
	RideLines = Game().VisibleLines(Game().Step().Lines); RideAt = 0; RideNext = static_cast<float>(GetWorld()->GetTimeSeconds()) + 1.4f;
}
/** Alles gesagt: Der Schritt ist fertig, wie nach dem Auflegen. */
void ACallowayMode::UpdateBeside()
{
	if (!bTalksBeside) return;
	if (Game().Step().Kind != calloway::EStep::Call) { bTalksBeside = false; return; }
	if (!Beside()) { bTalksBeside = false; RideLines.clear(); LastKey.Reset(); return; } // er ist weg: dann klingelt es doch
	if (RideAt < static_cast<int32>(RideLines.size()) || GetWorld()->GetTimeSeconds() < ChatUntil + .5f) return;
	bTalksBeside = false; RideLines.clear(); Game().OnTalkDone(-1);
}
