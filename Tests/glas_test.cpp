// Autoglas: Schuesse treffen die richtige Scheibe, Front haelt laenger als Seite, leichte Rempler lassen Glas heil.
#include "CallowayGlas.h"
#include <iostream>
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
	if (!Fehler) std::cout << "OK (glas)\n";
	return Fehler ? 1 : 0;
}
