// Autoglas: Schuesse treffen die richtige Scheibe, Front haelt laenger als Seite, leichte Rempler lassen Glas heil.
#include "CallowayGlas.h"
#include <fstream>
#include <iostream>
#include <sstream>
using namespace calloway::glas;
static int Fehler = 0;
#define PRUEFE(X) do { if (!(X)) { std::cerr << "FEHLER Zeile " << __LINE__ << ": " #X "\n"; ++Fehler; } } while (0)
int main()
{
	const FScheibe Vorn{"ScheibeVorn", 0, false, 70, 0, 112, 40, 62, 22}, Links{"ScheibeTuer", 2, true, 20, -78, 110, 45, 8, 20}, Rechts{"ScheibeRechts", 3, false, 20, 78, 110, 45, 8, 20}, Heck{"ScheibeHinten", 1, false, -110, 0, 112, 35, 58, 20};
	const FP L{20, -400, 115}, R{20, 400, 105}; const double TL = Trifft(Links, L, R), TR = Trifft(Rechts, L, R);
	PRUEFE(TL > 0 && TR > TL && TR < 1); PRUEFE(Trifft(Vorn, L, R) < 0 && Trifft(Heck, L, R) < 0);
	const FP V{600, 0, 110}, H{-600, 0, 114}; PRUEFE(Trifft(Vorn, V, H) > 0 && Trifft(Heck, V, H) > Trifft(Vorn, V, H)); PRUEFE(Trifft(Links, V, H) < 0);
	PRUEFE(Trifft(Vorn, {600, 0, 40}, {-600, 0, 40}) < 0 && Blech(250, 95, {600, 0, 40}, {-600, 0, 40}) > 0); PRUEFE(Blech(250, 95, {600, 0, 140}, {-600, 0, 140}) < 0);
	PRUEFE(Trifft(Vorn, {600, 0, 110}, {200, 0, 110}) < 0); // Schuss endet vor dem Wagen
	// Schuss von oben auf die Frontscheibe: trifft auf halber Hoehe weiter hinten als unten
	const auto X = [&](double Z) { const FP A{600, 0, Z}, B{-600, 0, Z}; return 600 - 1200 * Trifft(Vorn, A, B); }; PRUEFE(X(125) < X(100));
	FZustand S, F; PRUEFE(!S.Treffer(2, {}) && S.Treffer(2, {}) && S.bWeg && !S.Treffer(2, {})); for (int I = 0; I < 6; ++I) PRUEFE(!F.Treffer(0, {})); PRUEFE(F.Treffer(0, {}) && F.Loecher.size() == 6);
	PRUEFE(Aufprall(Vorn, 250, 0, 250, 400) <= 0 && Aufprall(Vorn, 250, 0, 250, 900) > 0 && Aufprall(Heck, 250, 0, 250, 900) <= 0); PRUEFE(Aufprall(Links, 20, -95, 250, 900) > 0 && Aufprall(Rechts, 20, -95, 250, 900) <= 0);
	// Wer am Steuer sitzt: von der Seite, von vorn und schraeg durchs Fenster getroffen. Durch die Tuer, auf der Beifahrerseite und zwischen den Sitzen nicht.
	for (const FWagenmass& W : Wagen())
	{
		const double Weit = std::clamp((W.Himmel - 2. - W.SitzZ) / 93., .5, 1.), N = std::max(W.Lehne / 57.2958, std::acos(Weit)), KX = W.SitzX - 70 * std::sin(N), KZ = W.SitzZ + 70 * std::cos(N); double Kante = 0; for (const FScheibe& Sch : W.Scheiben) if (Sch.bTuer) Kante = Sch.MZ - Sch.HZ;
		PRUEFE(Fahrer(W, {KX, -500, KZ + 10}, {KX, 500, KZ - 10}) > 0 && Fahrer(W, {KX + 700, W.SitzY, KZ}, {KX - 300, W.SitzY, KZ}) > 0 && Fahrer(W, {KX + 400, -500, KZ + 20}, {KX - 400, W.SitzY * 2 + 500, KZ - 20}) > 0);
		PRUEFE(Fahrer(W, {W.SitzX, -500, Kante - 12}, {W.SitzX, 500, Kante - 12}) < 0 && Fahrer(W, {KX + 700, -W.SitzY, KZ}, {KX - 300, -W.SitzY, KZ}) < 0 && Fahrer(W, {KX + 700, 0, KZ}, {KX - 300, 0, KZ}) < 0 && Fahrer(W, {KX, -500, KZ}, {KX, -200, KZ}) < 0 && Fahrer(W, {KX, -500, KZ + 60}, {KX, 500, KZ + 60}) < 0);
	}
	// Beide Vordertueren sind eigene Modelle, spiegelgleich. Das rechte Fenster steckt in der Tuer, nicht noch einmal im Wagen.
	const auto Datei = [](const std::string& Name) { std::ifstream D("Rohdaten/Modelle/" + Name + ".fbx", std::ios::binary); std::stringstream T; T << D.rdbuf(); return T.str(); };
	const auto Hat = [](const std::string& D, const char* Fach) { return D.find(std::string(Fach) + '\0') != std::string::npos; };
	for (const FWagenmass& W : Wagen())
	{
		const std::string N = W.Name, Rumpf = Datei(N), Li = Datei(N + "_Tuer"), Re = Datei(N + "_Tuer2"); PRUEFE(Hat(Li, "ScheibeTuer") && Hat(Re, "ScheibeRechts") && !Hat(Re, "ScheibeTuer"));
		PRUEFE(!Rumpf.empty() && !Hat(Rumpf, "ScheibeRechts") && !Hat(Rumpf, "ScheibeTuer") && Hat(Rumpf, "ScheibeRechtsHinten")); int Anzahl = 0;
		const FScheibe *A = nullptr, *B = nullptr; for (const FScheibe& X1 : W.Scheiben) { if (X1.bTuer) A = &X1; if (RechteTuer(X1)) { B = &X1; ++Anzahl; } }
		PRUEFE(A && B && Anzahl == 1 && !B->bTuer && B->Art == 3); if (A && B) PRUEFE(std::abs(A->MX - B->MX) < .2 && std::abs(A->MY + B->MY) < .2 && std::abs(A->MZ - B->MZ) < .2 && std::abs(A->HX - B->HX) < .2);
	}
	if (!Fehler) std::cout << "OK (glas)\n";
	return Fehler ? 1 : 0;
}
