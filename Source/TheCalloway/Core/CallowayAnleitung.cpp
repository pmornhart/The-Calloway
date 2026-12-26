// Erklaert jeden Schritt einer Mission in ein, zwei Saetzen: was genau zu tun ist und wann er geschafft ist. Ohne Unreal, geprueft in Tests/anleitung_test.cpp.
#include "CallowayAnleitung.h"
#include "CallowayCore.h"

namespace calloway::anleitung
{
namespace
{
std::string Wo(int L)
{
	if (L < 0 || L >= kLocations) return {};
	const FLocation& O = Locations()[static_cast<size_t>(L)]; const std::string& B = Districts()[static_cast<size_t>(O.District)].Name; return O.Name + " (" + B + ")";
}
std::string Mal(int N, const char* Eins, const char* Viele) { return N == 1 ? std::string(Eins) : std::to_string(N) + " " + Viele; }
}
std::string Text(const FStep& S, int Ort, int Feinde, bool bDrin, bool bFaehrt)
{
	const std::string Ziel = Wo(Ort), Hin = Ziel.empty() ? std::string("ans Ziel") : "zum Ziel: " + Ziel;
	switch (S.Kind)
	{
	case EStep::Goto: return "Folge den Pfeilen auf der Stra\303\237e " + Hin + ". Zu Fu\303\237 oder mit dem Wagen. Geschafft, sobald du im leuchtenden Ring stehst.";
	case EStep::Race: return "Folge den Pfeilen " + Hin + ", bevor die Uhr oben abl\303\244uft. Zu sp\303\244t ist nicht schlimm, dann beginnt sie von vorn.";
	case EStep::Ride: return S.Who + " f\303\244hrt mit. " + (bFaehrt ? "Warte, bis die T\303\274r zu ist, und folge den Pfeilen " : "Steig mit {wagen} in deinen Wagen und folge den Pfeilen ") + Hin + ".";
	case EStep::Enter: return std::string(bFaehrt ? "Steig mit {wagen} aus und geh" : "Geh") + " zu Fu\303\237 durch die T\303\274r am leuchtenden Ring. Ort: " + (Ziel.empty() ? std::string("direkt vor dir") : Ziel) + ".";
	case EStep::Talk: return bDrin ? "Geh zu " + S.Who + " und dr\303\274ck {tun}. Danach l\303\244uft das Gespr\303\244ch, mit 1 bis 3 antwortest du." : "Such " + S.Who + (Ziel.empty() ? std::string() : " am Ziel: " + Ziel) + ". Geh zu Fu\303\237 ganz nah hin und dr\303\274ck {tun}.";
	case EStep::Call: return S.Gang == static_cast<int>(ECall::Waehlt) ? "Dr\303\274ck {tun}, dann rufst du " + S.Who + " an. Beim Telefonieren kannst du weiterlaufen." : S.Gang == static_cast<int>(ECall::Kommt) ? S.Who + " kommt zu dir. Bleib in der N\303\244he und dr\303\274ck {tun}." : "Dein Telefon klingelt. Dr\303\274ck {tun}, dann nimmst du ab. Beim Telefonieren kannst du weiterlaufen.";
	case EStep::Fight: return "Schalte " + Mal(Feinde, "den Gegner", "Gegner") + " aus. {zielen} zielt, {schuss} schie\303\237t, {deckung} geht hinter Autos und Mauern in Deckung. Der Z\303\244hler zeigt, wie viele es schon sind.";
	case EStep::Defend: return "Bleib in der N\303\244he und wehr dich, bis die Uhr oben bei 0 ist. Gehst du zu weit weg, bleibt sie stehen. Mit {deckung} gehst du in Deckung.";
	case EStep::Collect: return std::string(bDrin ? "Such im Raum " : "Such rund ums Ziel ") + Mal(S.Amount, "die eine markierte Stelle", "markierte Stellen") + " und lauf direkt darauf zu. Aufgehoben wird von selbst.";
	case EStep::Watch: return "Bleib in der N\303\244he, ohne dass sie dich bemerken. {ducken} duckt, {deckung} versteckt dich hinter einem Auto. Geschafft, wenn der Balken voll ist.";
	case EStep::Chase: return "Steig ein und bleib 6 Sekunden dicht hinter dem markierten Wagen, dann h\303\244lt er an. Du musst ihn nicht rammen.";
	case EStep::Sit: return S.Gang == 1 ? "Geh die Treppe hoch in dein Zimmer und setz dich mit {tun} in den Sessel. Die Zeit l\303\244uft, solange du sitzt." : "Geh zum freien Platz und setz dich mit {tun}. Die Zeit l\303\244uft, solange du sitzt. Danach geht es weiter.";
	case EStep::Film: case EStep::Free: break;
	}
	return {};
}
}
