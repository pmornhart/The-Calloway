// Prueft Tueren ohne Unreal: Niemand geht durch das Blatt, nichts ruckt, sie faellt von selbst zu und geht immer von einem weg auf.
#include "CallowayTuer.h"
#include <cstdio>
#include <string>
using namespace calloway::tuer;
static int Fehler = 0; static long Zahl = 0;
static void Pruefe(bool b, const std::string& W) { ++Zahl; if (!b && ++Fehler < 12) std::printf("FEHLER: %s\n", W.c_str()); }
/** Tiefe eines Koerpers (Rechteck, 2 Schulter halb, 18 tief) im Blatt: kleinster Abstand der vorderen und hinteren Ecken von der Blattlinie, wenn sie beiderseits liegen */
static bool Steckt(const FBlatt& B, const FGeher& G, double Breit)
{
	const double C = std::cos(B.Winkel), N = std::sin(B.Winkel); bool bMinus = false, bPlus = false;
	for (int I = 0; I <= 6; ++I) for (const double Q : {-14., 0., 14.}) { const double U = G.U - 22. + 44. * I / 6, V = G.V + Q, L = U * C + V * N, A = -U * N + V * C; if (L < 3 || L > Breit - 2) continue; (A > 0 ? bPlus : bMinus) = true; }
	return bMinus && bPlus;
}
int main()
{
	for (const double Breit : {68., 78., 103., 136.}) for (const double Bild : {30., 60., 120.}) for (const double T : {70., 120., 185.}) for (const double U0 : {.3, .5, .75, 1.}) for (const double R : {1., -1.})
	{
		const std::string Wer = "Breite " + std::to_string(Breit) + ", Tempo " + std::to_string(T) + ", Stelle " + std::to_string(U0) + ", Richtung " + std::to_string(R) + ", Bilder " + std::to_string(Bild);
		if (U0 * Breit < 34.) continue; // so nah an der Angel passt niemand durch
		FBlatt B; double Weitest = 0, Alt = 0, Zeit = 0, Zu = -1; bool bHand = false; int Ging = 0, Fiel = 0;
		for (int I = 0; Zeit < 12.; ++I)
		{
			Zeit = I / Bild; FGeher G{Breit * U0, R * (-260. + T * Zeit), 0, R * T}; Weiter(B, &G, 1, Breit, 1 / Bild, false); Ging += B.bGing; Fiel += B.bFiel;
			Pruefe(!Steckt(B, G, Breit), "geht durch das Blatt bei V " + std::to_string(G.V) + ", Winkel " + std::to_string(B.Winkel) + ": " + Wer);
			Pruefe(B.Winkel * R >= 0 && std::abs(B.Winkel) <= kWeit + 1e-6, "falsche Richtung: " + Wer); Pruefe(std::abs(B.Winkel - Alt) < 8.5 / Bild, "Ruck: " + Wer); Alt = B.Winkel;
			if (-260. + T * Zeit < -120.) Pruefe(B.Winkel == 0, "geht zu frueh auf: " + Wer);
			Weitest = std::max(Weitest, std::abs(B.Winkel)); if (const FGriff H = Hand(B, G, Breit); H.bDa) { bHand = true; Pruefe((H.V - G.V) * R > 5., "Hand hinter dem Koerper: " + Wer); }
			if (Weitest > .5 && B.Winkel == 0 && Zu < 0) Zu = Zeit;
		}
		Pruefe(Weitest > .6, "geht kaum auf (" + std::to_string(Weitest) + "): " + Wer); Pruefe(Zu > 0, "faellt nicht zu: " + Wer); Pruefe(Ging == 1 && Fiel == 1, "Klang nicht genau einmal: " + Wer); if (U0 > .4 && Breit > 70. && Breit * (1 - U0) < 48.) Pruefe(bHand, "keine Hand an der Tuer: " + Wer);
	}
	{ FBlatt B; const FGeher G{40, -60, 0, 0}; for (int I = 0; I < 200; ++I) Weiter(B, &G, 1, 78, .016, false); Pruefe(B.Winkel == 0, "geht auf, obwohl jemand nur davorsteht"); }
	{ FBlatt B; const FGeher G{40, -20, 0, 100}; for (int I = 0; I < 200; ++I) Weiter(B, &G, 1, 78, .016, true); Pruefe(B.Winkel == 0, "abgeschlossen und geht doch auf"); }
	{ // Zwei begegnen sich: Der von innen wartet nicht im Blatt, die Tuer bleibt offen, bis beide durch sind
		FBlatt B; bool bZu = false; for (int I = 0; I < 900; ++I) { const double Z = I / 60.; const FGeher G[2] = {{78, -200. + 120 * Z, 0, 120}, {40, 330. - 120 * Z, 0, -120}}; Weiter(B, G, 2, 78, 1 / 60., false); if (std::abs(G[1].V) < 30.) Pruefe(std::abs(B.Winkel) > .5, "schlaegt dem Zweiten zu"); bZu = B.Winkel == 0; } Pruefe(bZu, "bleibt offen"); }
	Pruefe(Tempo(0, 0, 78, 400) < 190 && Tempo(0, 200, 78, 400) == 400 && Tempo(200, 0, 78, 400) == 400 && Tempo(0, 0, 78, 100) == 100, "Tempo an der Tuer");
	if (Fehler) { std::printf("%d Fehler\n", Fehler); return 1; } std::printf("OK (tuer): Tueren gehen auf, geben Platz und fallen zu (%ld Pruefungen)\n", Zahl); return 0;
}
