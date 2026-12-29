// Prueft Polizei, Zeugen und Kurzschliessen ohne Unreal: Sie jagen nur, was sie sehen, und geben immer irgendwann auf.
#include "CallowayPolizei.h"
#include <cstdio>
#include <string>
using namespace calloway::polizei;
static int Fehler = 0; static long Zahl = 0;
static void Pruefe(bool b, const std::string& W) { ++Zahl; if (!b && ++Fehler < 12) std::printf("FEHLER: %s\n", W.c_str()); }
int main()
{
	// Sehen: nie durch Waende, nie im Ruecken (ausser ganz nah), weiter weg nie leichter
	for (int M = 1; M < 120; ++M) for (int W = 0; W <= 180; W += 5) for (int K = 0; K < 8; ++K)
	{
		const bool J = K & 1, G = K & 2, F = K & 4; const std::string Wo = std::to_string(M) + " m, " + std::to_string(W) + " Grad, Fall " + std::to_string(K);
		Pruefe(!Sieht({double(M), double(W), false}, J, G, F), "sieht durch die Wand: " + Wo);
		const bool S = Sieht({double(M), double(W), true}, J, G, F); if (S) Pruefe(Sieht({M - .5, double(W), true}, J, G, F), "naeher sieht er schlechter: " + Wo);
		if (W > 100 && M > 9) Pruefe(!S, "Augen im Hinterkopf: " + Wo);
		if (M > 85) Pruefe(!S, "zu weit: " + Wo);
		if (F && M > 19) Pruefe(!S, "kennt den fremden Wagen: " + Wo);
		if (S && !J) Pruefe(Sieht({double(M), double(W), true}, true, G, F), "sieht in der Jagd schlechter: " + Wo);
	}
	Pruefe(Bemerkt({15, 40, true}, false) && !Bemerkt({15, 40, false}, false) && !Bemerkt({15, 170, true}, false) && !Bemerkt({40, 0, true}, false) && Bemerkt({40, 170, false}, true) && !Bemerkt({80, 0, true}, true), "Zeugen");
	// Ablauf: Meldung, Anfahrt, Suche, Jagd, verloren, Suche, Ruhe
	{
		FLage L; const V2 Tat{100, 50}, Weg{400, 300}; L.Meldung(Tat); L.Weiter(.1, true, false, Weg, false); Pruefe(L.Phase == EPhase::Anfahrt && L.Unterwegs() && Abstand(L.Ziel(0, Weg), Tat) < .01, "faehrt zum Tatort, nicht zu ihm");
		L.Weiter(.1, true, false, Weg, true); Pruefe(L.Phase == EPhase::Suche && !L.Unterwegs(), "sucht am Tatort");
		for (int I = 0; I < 600; ++I) { L.Weiter(.1, true, false, Weg, true); Pruefe(L.Phase == EPhase::Suche, "erraet ihn"); for (int S = 0; S < 3; ++S) { Pruefe(Abstand(L.Ziel(S, Weg), Tat) <= kSuchweit + .01, "sucht zu weit weg"); Pruefe(Abstand(L.Fussziel(S), Tat) < 40., "Polizist zu weit weg"); } }
		L.Weiter(.1, true, true, Weg, true); Pruefe(L.Phase == EPhase::Jagd && Abstand(L.Ziel(1, Weg), Weg) < .01, "jagt nicht"); L.Meldung(Tat); Pruefe(L.Phase == EPhase::Jagd, "laesst sich ablenken");
		const V2 Um{450, 300}, Fort{900, 900}; for (int I = 0; I < 20; ++I) L.Weiter(.1, true, false, Um, false); Pruefe(L.Phase == EPhase::Jagd, "verliert ihn sofort");
		for (int I = 0; I < 10; ++I) L.Weiter(.1, true, false, I < 6 ? Um : Fort, false);
		Pruefe(L.Phase == EPhase::Suche && Abstand(L.Ort, Um) < .01, "weiss ohne Sicht, wo er ist");
		L.Meldung(Tat); Pruefe(L.Phase == EPhase::Anfahrt, "neue Meldung zaehlt nicht"); double T = 0; while (L.Unterwegs() && T < 100) { L.Weiter(.1, true, false, Fort, false); T += .1; } Pruefe(T <= kAnfahrt + .3, "kommt nie an");
		L.Weiter(.1, false, false, Fort, false); Pruefe(L.Phase == EPhase::Ruhe, "hoert nie auf");
	}
	{ FLage L; L.Weiter(.1, true, false, {7, 8}, false); Pruefe(L.Phase == EPhase::Anfahrt && Abstand(L.Ort, {7, 8}) < .01, "Anzeige aus der Geschichte"); }
	// Knacken: gleich lang bei jeder Bildrate, Abbruch beginnt den Teil neu, das Schloss bleibt offen
	for (const double Bild : {30., 60., 144.})
	{
		FKnacken K{true, true}; double T = 0; int Male = 0; while (K.Braucht() && T < 60) { Male += K.Weiter(1 / Bild); T += 1 / Bild; Pruefe(K.Teil() >= 0 && K.Teil() <= 1, "Anzeige"); } Pruefe(Male == 2 && std::abs(T - kSchloss - kKabel) < .1, "Dauer " + std::to_string(T));
		FKnacken A{true, true}; for (int I = 0; I < Bild * 3; ++I) A.Weiter(1 / Bild); A.Abbruch(); Pruefe(A.bZu && A.Teil() == 0, "Abbruch am Schloss"); while (A.bZu) A.Weiter(1 / Bild); A.Abbruch(); Pruefe(!A.bZu && A.bAus, "Schloss wieder zu");
	}
	{ int N = 0; for (int I = 48; I < 256; ++I) N += Alarm(I); Pruefe(N > 30 && N < 80, "Alarmanlagen: " + std::to_string(N)); Pruefe(!FKnacken{}.Braucht() && !FKnacken{}.Weiter(9), "eigener Wagen"); }
	if (Fehler) { std::printf("%d Fehler\n", Fehler); return 1; } std::printf("OK (polizei): sehen, suchen, Zeugen und Kurzschliessen (%ld Pruefungen)\n", Zahl); return 0;
}
