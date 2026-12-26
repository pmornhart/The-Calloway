// Prueft Szenen der Geschichte in den echten Haeusern: freie Plaetze, Wege zur Tuer, Kamera, Tueren zu Buero und Schlafzimmer.
#include "CallowayHausraum.h"
#include <cstdio>
#include <set>
using namespace calloway; namespace R = calloway::hausraum;
static int Fehler = 0;
static void Pruefe(bool bGut, const std::string& Was) { if (!bGut) { ++Fehler; std::printf("FEHLER: %s\n", Was.c_str()); } }
int main()
{
	std::set<std::string> Da; int Szenen = 0;
	for (const FMission& M : Missions()) for (const FStep& S : M.Steps) if (S.Kind == EStep::Enter && S.Location >= 0) for (const int Art : {0, 2}) for (const std::string& Wer : {std::string(), std::string("Mara Voss")})
	{
		const std::string Ort = Locations()[static_cast<size_t>(S.Location)].Id, N = R::Fuer(Ort, Wer, Art); if (!Da.insert(N + static_cast<char>('0' + Art)).second) continue;
		Pruefe(!N.empty(), "kein Platz fuer eine Szene in " + Ort); if (N.empty()) continue;
		++Szenen; const auto K = R::Hindernisse(N, Art); const R::FPlatz E = R::Eingang(N), G = R::Gastgeber(N, Art), L = R::Lucian(N, Art), Z = R::Sitzplatz(N, Art); const std::string W = N + " Art " + std::to_string(Art) + ": ";
		Pruefe(!R::Weg(N, K, E.Ort, L.Vor).empty(), W + "kein Weg zum Gespraech"); Pruefe(!R::Weg(N, K, E.Ort, Z.Vor).empty(), W + "kein Weg zum Sitzplatz"); Pruefe(!R::Weg(N, K, L.Vor, E.Ort).empty(), W + "kein Weg hinaus");
		Pruefe(!R::InTuer(N, E.Ort) && R::AnTuer(N, E.Ort, 300.f), W + "Eingang falsch"); const float D = R::Weite(G.Ort, L.Ort); Pruefe(D > 115.f && D < 215.f, W + "Abstand beim Reden");
		Pruefe(std::abs(R::Drehung(L.Blick, R::Richtung(L.Ort, G.Ort))) < 25.f && std::abs(R::Drehung(G.Blick, R::Richtung(G.Ort, L.Ort))) < 25.f, W + "sie schauen aneinander vorbei");
		int Gut = 0; for (const R::FPlatz& X : R::Gaeste(N, Art)) { Gut += !R::Weg(N, K, E.Ort, X.Vor).empty(); Pruefe(R::Weite(X.Ort, L.Ort) > 60.f && R::Weite(X.Ort, G.Ort) > 60.f, W + "Gast steht in der Szene"); } Pruefe(Gut >= 4, W + "zu wenig Plaetze fuer Gaeste");
		const auto H = R::Hohes(N); int Sicht = 0; for (int A = 0; A < 12; ++A) { const R::FPunkt Q = R::Halte(H, N, {std::cos(static_cast<float>(A) * .5236f) * 260.f, std::sin(static_cast<float>(A) * .5236f) * 260.f, 150.f}); Sicht += hausraum::Sichtbar(H, N, Q); } Pruefe(Sicht >= 8, W + "Kamera hat keinen Platz");
		if (Ort == "reiher") for (const bool bBuero : {false, true}) { const R::FPlatz P = R::VorTreppe(N, bBuero); Pruefe(bBuero ? R::AnBuero(N, P.Ort) : R::AnTreppe(N, P.Ort), W + "Tuer nach hinten"); Pruefe(!R::Weg(N, K, E.Ort, P.Ort).empty(), W + "kein Weg nach hinten"); }
	}
	std::printf("hausraum: %d Szenenplaetze, %d Fehler\n", Szenen, Fehler); return Fehler ? 1 : 0;
}
