// Prueft Szenen der Geschichte in den echten Haeusern: freie Plaetze, Wege zur Tuer, Kamera, Tueren zu Buero und Schlafzimmer.
#include <array>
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
		// Am Tresen: Jede Einstellung sieht das Gesicht, die Kamera steckt nie im Tresen
		if (Art == 2) for (const bool bEr : {false, true}) for (const float Seite : {-1.f, 1.f}) for (const auto& T : {std::array<float, 4>{152.f, 58.f, 52.f, 140.f}, {138.f, 58.f, 60.f, 146.f}, {268.f, 62.f, 171.f, 154.f}, {172.f, 48.f, 163.f, 158.f}, {164.f, 52.f, 164.f, 153.f}, {140.f, 72.f, 120.f, 116.f}})
		{
			const R::FOrt Ich = bEr ? G.Ort : L.Ort, Du = bEr ? L.Ort : G.Ort; const float Weg = R::Weite(Ich, Du), DX = (Du.X - Ich.X) / Weg, DY = (Du.Y - Ich.Y) / Weg; const R::FPunkt Z0{Ich.X, Ich.Y, T[3]}; R::FPunkt P{Ich.X + DX * T[0] - DY * T[1] * Seite, Ich.Y + DY * T[0] + DX * T[1] * Seite, T[2]};
			P.Z = R::Blickhoehe(K, P, Z0); P = R::Halte(H, N, P); bool bZu = false;
			for (const auto& X : K) for (int I = 0; I < 34; ++I) { const float U = static_cast<float>(I) / 40.f; const float QX = P.X + (Z0.X - P.X) * U, QY = P.Y + (Z0.Y - P.Y) * U, QZ = P.Z + (Z0.Z - P.Z) * U; bZu |= QX > X.X0 && QX < X.X1 && QY > X.Y0 && QY < X.Y1 && QZ > X.Z0 && QZ < X.Z1; }
			Pruefe(!bZu, W + "Kamera sieht nur Tresen, Abstand " + std::to_string(T[0]) + (bEr ? " zum anderen" : " zu Lucian") + (Seite > 0.f ? " rechts" : " links"));
		}
		// Die blaue Tuer im Reiher: dahinter geht es wirklich in die Kueche
		if (Ort == "reiher") for (const orte::FTuer& T : orte::Finde(Ort)->Tueren) if (T.Y > 60.f) { const float A = T.Dreh * 3.14159265f / 180.f; const auto Hin = R::Zu(N, Art)->Rein(orte::FOrt{T.X - std::cos(A) * T.Breit * .5f, T.Y - std::sin(A) * T.Breit * .5f + 70.f}); Pruefe(!R::Weg(N, K, E.Ort, Hin).empty(), W + "kein Weg in die Kueche"); }
		if (Ort == "reiher") for (const bool bBuero : {false, true}) { const R::FPlatz P = R::VorTreppe(N, bBuero); Pruefe(bBuero ? R::AnBuero(N, P.Ort) : R::AnTreppe(N, P.Ort), W + "Tuer nach hinten"); Pruefe(!R::Weg(N, K, E.Ort, P.Ort).empty(), W + "kein Weg nach hinten"); }
	}
	std::printf("hausraum: %d Szenenplaetze, %d Fehler\n", Szenen, Fehler); return Fehler ? 1 : 0;
}
