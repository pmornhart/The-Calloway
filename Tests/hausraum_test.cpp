// Prueft Szenen der Geschichte in den echten Haeusern: freie Plaetze, Wege zur Tuer, Kamera, Tueren zu Buero und Schlafzimmer.
#include <array>
#include "CallowayStueck.h"
#include "CallowayHausraum.h"
#include "CallowaySzene.h"
#include <cstdio>
#include <set>
using namespace calloway; namespace R = calloway::hausraum;
static int Fehler = 0;
static void Pruefe(bool bGut, const std::string& Was) { if (!bGut) { ++Fehler; std::printf("FEHLER: %s\n", Was.c_str()); } }
int main()
{
	std::set<std::string> Da; int Szenen = 0, Dritte = 0;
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
		// Der Dritte kommt von seinem Platz herueber: neben beide, nicht in ein Moebel, und der Weg beruehrt niemanden
		int Kommt = 0; const auto Plaetze = R::Gaeste(N, Art);
		for (size_t I = 0; I < Plaetze.size() && I < 4; ++I)
		{
			auto Mit = K; for (size_t J = 0; J < Plaetze.size() && J < 4; ++J) if (J != I) Mit.push_back(R::Mensch(Plaetze[J].Ort));
			Mit.push_back(R::Mensch(L.Ort)); Mit.push_back(R::Mensch(G.Ort)); R::FOrt Hin{}; if (!R::Daneben(N, Mit, L.Ort, G.Ort, I % 2 ? 1.f : -1.f, R::Fussstelle(Plaetze[I]), Hin)) continue;
			++Kommt; Pruefe(R::Weite(Hin, L.Ort) >= 78.f && R::Weite(Hin, G.Ort) >= 78.f, W + "der Dritte steht in jemandem"); Pruefe(R::Weite(Hin, L.Ort) < 330.f && R::Weite(Hin, G.Ort) < 330.f, W + "der Dritte steht zu weit weg");
			for (const auto& X : Mit) Pruefe(Hin.X <= X.X0 || Hin.X >= X.X1 || Hin.Y <= X.Y0 || Hin.Y >= X.Y1, W + "der Dritte steht in einem Moebel");
			Pruefe(!R::InTuer(N, Hin), W + "der Dritte steht in der Tuer");
		}
		Dritte += Kommt > 0; if (!Kommt) std::printf("  %s kein Platz fuer einen Dritten\n", W.c_str());
		// Die blaue Tuer im Reiher: dahinter geht es wirklich in die Kueche
		if (Ort == "reiher") for (const orte::FTuer& T : orte::Finde(Ort)->Tueren) if (T.Y > 60.f) { const float A = T.Dreh * 3.14159265f / 180.f; const auto Hin = R::Zu(N, Art)->Rein(orte::FOrt{T.X - std::cos(A) * T.Breit * .5f, T.Y - std::sin(A) * T.Breit * .5f + 70.f}); Pruefe(!R::Weg(N, K, E.Ort, Hin).empty(), W + "kein Weg in die Kueche"); }
		if (Ort == "reiher") for (const bool bBuero : {false, true}) { const R::FPlatz P = R::VorTreppe(N, bBuero); Pruefe(bBuero ? R::AnBuero(N, P.Ort) : R::AnTreppe(N, P.Ort), W + "Tuer nach hinten"); Pruefe(!R::Weg(N, K, E.Ort, P.Ort).empty(), W + "kein Weg nach hinten"); }
	}
	{	// Lucian und Rocco nebeneinander im Theater, und vor ihnen laeuft das Stueck
		const std::string N = R::Fuer("theater", "Rocco Krahl", 3), W = N + " Sitzreihe: "; const R::FPlan* P = N.empty() ? nullptr : R::Zu(N, 3); Pruefe(P && P->bReihe && !P->bTisch, W + "gibt es nicht");
		if (P)
		{
			const auto K = R::Hindernisse(N, 3); const R::FPlatz E = R::Eingang(N), G = R::Gastgeber(N, 3), L = R::Lucian(N, 3); const float D = R::Weite(G.Ort, L.Ort), Vorn = L.Blick; Pruefe(D > 52.f && D < 76.f, W + "Abstand " + std::to_string(D)); Pruefe(std::abs(calloway::raum::Drehung(G.Blick, L.Blick)) < 1.f, W + "sie schauen nicht in dieselbe Richtung");
			Pruefe(std::abs(calloway::raum::Drehung(Vorn - 90.f, calloway::raum::Richtung(L.Ort, G.Ort))) < 4.f, W + "Rocco sitzt nicht links von Lucian"); Pruefe(!R::Weg(N, K, E.Ort, L.Vor).empty(), W + "Lucian kommt nicht zu seinem Platz"); Pruefe(R::Weite(L.Vor, L.Ort) < R::Weite(L.Vor, G.Ort), W + "er muesste ueber Rocco steigen");
			auto Voll = K; Voll.push_back(calloway::raum::Mensch(G.Ort)); Pruefe(!R::Weg(N, Voll, E.Ort, L.Vor).empty(), W + "Rocco versperrt den Weg"); Pruefe(R::Gaeste(N, 3).size() >= 4, W + "zu wenig Plaetze"); for (const R::FPlatz& X : R::Hausleute(N, 3, 6)) Pruefe(R::Weite(X.Ort, G.Ort) > 60.f && R::Weite(X.Ort, L.Ort) > 60.f, W + "Zuschauer sitzt in der Szene");
			const auto Buehne = P->Rein(orte::FOrt{0.f, 2750.f}); Pruefe(std::abs(calloway::raum::Drehung(Vorn, calloway::raum::Richtung(L.Ort, Buehne))) < 25.f, W + "die Buehne ist nicht vor ihnen"); ++Szenen;
		}
		namespace B = buehne; for (int I = 0; I < B::kRollen; ++I)
		{
			B::FStand Alt = B::Stand(I, 0.f); const B::FStand Erst = Alt; float Tempo = 0.f; int Sichtbar = 0; for (int T = 1; T <= static_cast<int>(B::kDauer) * 60; ++T)
			{
				const B::FStand X = B::Stand(I, static_cast<float>(T) / 60.f); const float V = std::hypot(X.X - Alt.X, X.Y - Alt.Y) * 60.f; Tempo = std::max(Tempo, V); Pruefe(std::abs(V) < 170.f && std::abs(B::Dreh(Alt.Blick, X.Blick)) < 7.f, "Buehne: Rolle " + std::to_string(I) + " springt bei " + std::to_string(T / 60));
				Pruefe(std::abs(X.X) <= B::kX && X.Y >= B::kY0 && X.Y <= B::kY1, "Buehne: Rolle " + std::to_string(I) + " faellt herunter"); for (int J = 0; J < I; ++J) { const B::FStand Y = B::Stand(J, static_cast<float>(T) / 60.f); Pruefe(std::hypot(X.X - Y.X, X.Y - Y.Y) > 55.f, "Buehne: Rollen " + std::to_string(I) + " und " + std::to_string(J) + " laufen ineinander bei " + std::to_string(T / 60)); } Sichtbar += std::abs(X.X) < B::kVorhang; Alt = X;
			}
			Pruefe(std::hypot(Alt.X - Erst.X, Alt.Y - Erst.Y) < 1.f, "Buehne: Rolle " + std::to_string(I) + " steht am Ende woanders als am Anfang"); Pruefe(Tempo > 50.f && Sichtbar > 900, "Buehne: Rolle " + std::to_string(I) + " tut zu wenig");
		}
		for (const B::FTat& X : B::Taten) { szene::FSpiel A; Pruefe(A.Tue(X.Was) && X.T < B::kDauer, std::string("Buehne: das Wort ") + X.Was + " gibt es nicht"); }
	}
	std::printf("hausraum: %d Szenenplaetze, davon %d mit Platz fuer einen Dritten, %d Fehler\n", Szenen, Dritte, Fehler); return Fehler ? 1 : 0;
}
