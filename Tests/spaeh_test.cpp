// Prueft das Beobachten: Blickfeld, Verdacht, Deckung, und dass es nie laenger dauert als frueher.
#include "CallowayDeckung.h"
#include "CallowayPlausch.h"
#include "CallowaySpaeh.h"
#include "CallowayVorgang.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <iostream>
using namespace calloway::spaeh;
#define PRUEFE(X) do { if (!(X)) { std::cerr << "FEHLER Zeile " << __LINE__ << ": " << #X << '\n'; return 1; } } while (false)
int main()
{
	const double DT = 1. / 60; const auto Bis = [DT](FVerdacht& V, double Staerke, double Ziel, double Hoechstens) { double T = 0; for (; T < Hoechstens && (Staerke > 0 ? V.Wert < Ziel : V.Wert > Ziel); T += DT) V.Weiter(DT, Staerke); return T; };
	// Offen auf 8 m: nach zwei, drei Sekunden bemerkt, danach faellt es wieder und alles geht weiter
	{ FVerdacht V; const double T = Bis(V, Reiz({8, 0, true}, {}), 1, 20); PRUEFE(T > 1. && T < 3.2 && V.bEntdeckt && V.Stufe() == Entdeckt); const double Z = Bis(V, 0, .34, 20); PRUEFE(Z < 3.5 && !V.bEntdeckt); Bis(V, 0, 0, 20); PRUEFE(V.Wert <= 0 && V.Stufe() == Ruhig); }
	// Geduckt hinter einem Wagen steigt gar nichts, egal wie nah und wie er sich bewegt
	for (double M = 1; M < 60; M += .5) for (double W = 0; W <= 180; W += 5) for (const double Tempo : {0., 1.2, 5.})
	{
		const bool bFrei = !calloway::deckung::Schneidet(0, 140 + M * 100, 0, -138, 235, 92); PRUEFE(!bFrei);
		PRUEFE(Reiz({M, W, bFrei}, {true, false, false, Tempo}) <= 0);
		// Naeher und weiter vorn ist nie unauffaelliger, geduckt nie auffaelliger als stehend
		PRUEFE(Sieht({M, W, true}, {}) >= Sieht({M + .5, W, true}, {}) && Sieht({M, W, true}, {}) >= Sieht({M, W + 5, true}, {}) && Reiz({M, W, true}, {true, false, false, Tempo}) <= Reiz({M, W, true}, {false, false, false, Tempo}));
	}
	// Wer wie bisher 25 m und mehr Abstand haelt, faellt nie auf, auch offen und im Laufen. Von hinten sehen sie nichts.
	for (double M = 25; M <= 60; M += 1) PRUEFE(Reiz({M, 0, true}, {false, false, false, 6}) <= 0);
	PRUEFE(Sieht({3, 90, true}, {}) <= 0 && Hoert({3, 180, true}, {false, false, false, 5}) > 0 && Hoert({3, 180, true}, {true, false, false, 5}) <= 0 && Reiz({50, 180, false}, {true, false, true, 0}) > 1);
	// Bleibt er stur mitten vor ihnen stehen, winken sie irgendwann ab: nie dauerhaft entdeckt
	{ FVerdacht V; double Laengst = 0, Jetzt = 0; int Oft = 0; for (double T = 0; T < 120; T += DT) { Oft += V.Weiter(DT, .9); Jetzt = V.bEntdeckt ? Jetzt + DT : 0; Laengst = std::max(Laengst, Jetzt); } PRUEFE(Oft >= 3 && Laengst < 12); }
	// Nie laenger als frueher: Alles, was damals zaehlte, zaehlt weiter, entdeckt oder nicht
	for (double M = -1; M < 80; M += .25) for (const bool bEntdeckt : {false, true}) { if (M >= 10 && M <= 60) PRUEFE(Zaehlt(M, bEntdeckt)); PRUEFE(!Zaehlt(61, bEntdeckt) && !Zaehlt(-1, bEntdeckt)); }
	PRUEFE(Zaehlt(4, false) && !Zaehlt(4, true));
	// Ein ganzer Schritt von 45 s mit jemandem, der sich staendig erwischen laesst: auf 12 m genau 45 s, auf 5 m kommt er auch ans Ziel
	for (const double M : {12., 5.}) { FVerdacht V; double Rest = 45, T = 0, B = 0; for (; Rest > 0 && T < 300; T += DT) { V.Weiter(DT, Reiz({M, 0, true}, {})); if (Zaehlt(M, V.bEntdeckt)) Rest -= DT; const double Neu = Balken(B, 1 - Rest / 45, V.bEntdeckt, DT); PRUEFE(Neu >= B && Neu <= 1.001); B = Neu; } PRUEFE(Rest <= 0 && (M < 10 || T < 45.1)); }
	// Sie unterhalten sich: abwechselnd, ohne lange Pausen, nichts zweimal, und nach einer Stoerung geht es weiter
	{
		namespace P = calloway::plausch; PRUEFE(P::Gespraeche() >= 10); P::FPlausch U; U.Beginne(7, 0.f); std::set<std::string> Schon; int Vorher = -1, Thema = -1; size_t Zahl = 0; float Zuletzt = 0.f, Ende = 0.f;
		for (float T = 0.f; Zahl < P::Saetze().size(); T += 1.f / 60.f) { PRUEFE(T < 400.f); if (const P::FSatz* S = U.Weiter(T)) { ++Zahl; PRUEFE(Schon.insert(S->Text).second && T + .001f >= Ende && T - Zuletzt < 9.f); if (S->Gespraech == Thema) PRUEFE(S->Wer != Vorher); else PRUEFE(S->Wer == 0); Thema = S->Gespraech; Vorher = S->Wer; Zuletzt = T; Ende = T + P::Dauer(S->Text); } }
		U.Beginne(0, 0.f); PRUEFE(U.Weiter(0.f) && !U.Weiter(.5f)); U.Stoere(1.f); PRUEFE(!U.Weiter(2.f)); const P::FSatz* S = U.Weiter(3.f); PRUEFE(S && S->Gespraech == 1 && S->Wer == 0);
	}
	// Bei jedem Beobachten der Geschichte passiert etwas, das man sieht und das Sinn ergibt
	{
		namespace X = calloway::vorgang; using enum X::ETat; std::map<std::string, double> Benutzt; int Schritte = 0;
		for (const char* Datei : {"Story/story.txt", "Story/straenge.txt"})
		{
			std::ifstream In(Datei); PRUEFE(In); std::string Z, Ort;
			while (std::getline(In, Z))
			{
				if (Z.rfind("goto ", 0) == 0) { Ort = Z.substr(5); Ort = Ort.substr(0, Ort.find(' ')); }
				if (Z.rfind("ride ", 0) == 0) { Ort = Z.substr(Z.find('|') + 2); Ort = Ort.substr(0, Ort.find(' ')); }
				if (Z.rfind("watch ", 0) != 0 || Z.find("SEKUNDEN") != std::string::npos) continue;
				++Schritte; const int Sek = std::atoi(Z.c_str() + 6); const X::FVorgang* V = X::Fuer(Ort, Sek); if (!V) { std::cerr << "Hier passiert nichts: " << Datei << ", " << Ort << ' ' << Z << '\n'; return 1; } Benutzt.emplace(V->Name, Sek); Benutzt[V->Name] = std::min(Benutzt[V->Name], 1. * Sek);
			}
		}
		if (Benutzt.size() != X::Alle().size()) { for (const auto& V : X::Alle()) if (!Benutzt.count(V.Name)) std::cerr << "unbenutzt: " << V.Name << '\n'; return 1; }
		for (const X::FVorgang& V : X::Alle())
		{
			const auto Schlecht = [&V](const char* Was, const X::FAkt& A) { std::cerr << V.Name << ", " << A.Wer << " ab " << A.Ab << ": " << Was << '\n'; return 1; };
			const double Kuerzest = Benutzt[V.Name]; std::set<int> Arten, Wer; std::set<std::string> Notizen; double NotizZuletzt = -1; const char* Vorher = ""; double Leer = 0;
			for (size_t I = 0; I < V.Akte.size(); ++I)
			{
				const X::FAkt& A = V.Akte[I]; Arten.insert(static_cast<int>(A.Tat)); Wer.insert(A.Wer);
				if (A.Wer != X::Gast && (A.Wer < 0 || A.Wer >= V.Leute)) return Schlecht("diese Person gibt es nicht", A);
				if (A.Zu == A.Wer || (A.Zu >= 0 && A.Zu < 4 && A.Zu >= V.Leute)) return Schlecht("falscher Blick", A);
				if ((A.Tat == Packt || A.Tat == Reicht) && (A.Zu < 0 || A.Zu > X::Gast)) return Schlecht("wen?", A);
				if (A.Notiz[0] && !Notizen.insert(A.Notiz).second) return Schlecht("Notiz doppelt", A);
				if (std::strlen(A.Notiz) > 72) return Schlecht("Notiz zu lang", A);
				// Wer zum naechsten Platz geht, kommt dort auch an: hoechstens 2 m je Sekunde
				const X::FAkt* Davor = nullptr; for (size_t K = 0; K < I; ++K) if (V.Akte[K].Wer == A.Wer) Davor = &V.Akte[K];
				if (!Davor) { if (A.Ab != 0) return Schlecht("wo war er vorher?", A); continue; }
				if (Davor->Ab >= A.Ab) return Schlecht("Reihenfolge", A);
				if (Davor->Tat == Weg || Davor->Tat == Einsteigen) return Schlecht("war schon weg", A);
				const auto Fest = [](const X::FAkt& K) { return K.Tat != Streife && K.Tat != Packt && K.Tat != Drinnen && K.Tat != Hinein && K.Tat != Weg && K.Tat != Einsteigen && K.Tat != Schleppt; };
				if (Fest(A) && Fest(*Davor))
				{
					double Ende = 1; for (size_t K = I + 1; K < V.Akte.size(); ++K) if (V.Akte[K].Wer == A.Wer) { Ende = V.Akte[K].Ab; break; }
					if (std::hypot(A.X - Davor->X, A.Y - Davor->Y) / 140. > (Ende - A.Ab) * Kuerzest) return Schlecht("so schnell kommt er da nicht hin", A);
				}
			}
			for (int W = 0; W < V.Leute; ++W) if (!Wer.count(W)) { std::cerr << V.Name << ": " << W << " steht nur herum\n"; return 1; }
			for (double T = 0; T <= 1.; T += .01) { const char* N = X::Notiz(V, T); if (T > .05 && !N[0]) Leer += .01; if (N != Vorher && std::strcmp(N, Vorher)) { if (NotizZuletzt >= 0 && (T - NotizZuletzt) * Kuerzest < 1.9) { std::cerr << V.Name << ": Notiz zu kurz: " << Vorher << '\n'; return 1; } NotizZuletzt = T; Vorher = N; } }
			PRUEFE(Notizen.size() >= 3 && Arten.size() >= 3 && Leer < .4);
			// Niemand steht im anderen
			for (double T = 0; T <= 1.; T += .02) for (int A = 0; A < 5; ++A) for (int B = A + 1; B < 5; ++B)
			{
				const X::FAkt *P = X::Jetzt(V, A, T), *Q = X::Jetzt(V, B, T); const auto Steh = [](const X::FAkt* K) { return K && (K->Tat == Steht || K->Tat == Redet || K->Tat == Notiert || K->Tat == Foto || K->Tat == Telefon || K->Tat == Zeigt || K->Tat == Reicht || K->Tat == Wehrt); };
				if (Steh(P) && Steh(Q) && std::hypot(P->X - Q->X, P->Y - Q->Y) < 75.) { std::cerr << V.Name << ": " << A << " und " << B << " stehen ineinander bei " << T << '\n'; return 1; }
			}
		}
		std::cout << Schritte << " Vorgaenge beim Beobachten\n";
	}
	std::cout << "OK (spaeh): Blickfeld, Verdacht steigt und faellt, geduckt unsichtbar, nie laenger als frueher\n"; return 0;
}
