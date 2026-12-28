// Prueft ohne Unreal: Die Filmkamera findet an Armen, Koepfen und Schirmen vorbei, zittert nicht hin und her und bleibt stehen, wo sie schon gut steht.
#include "CallowayBlick.h"
#include <cstdio>
#include <string>
using namespace calloway::blick;
static int Fehler = 0; static long Zahl = 0;
static void Pruefe(bool b, const std::string& W) { ++Zahl; if (!b && ++Fehler < 12) std::printf("FEHLER: %s\n", W.c_str()); }
/** Jemand steht bei X, Y und schaut zum Ursprung. Arm: wie hoch der rechte Unterarm erhoben ist, etwa mit einem Schirm. */
static void Mensch(std::vector<FStab>& T, double X, double Y, double Arm)
{
	const double L = std::hypot(X, Y); const P3 V{-X / L, -Y / L, 0}, R{V.Y, -V.X, 0}, M{X, Y, 0};
	T.push_back({M + P3{0, 0, 95}, M + P3{0, 0, 140}, 18.}); T.push_back({M + P3{0, 0, 158}, M + P3{0, 0, 170}, 12.});
	for (const double S : {-1., 1.}) { const P3 O = M + R * (S * 19.) + P3{0, 0, 143}, E = O + P3{0, 0, -27}, H = S > 0 && Arm > 0 ? E + V * 18. + P3{0, 0, Arm} : E + P3{0, 0, -26}; T.push_back({O, E, 6.}); T.push_back({E, H, 6.}); if (S > 0 && Arm > 0) T.push_back({H, H + P3{0, 0, 62}, 2.}); }
}
int main()
{
	Pruefe(std::abs(Abstand({0, 0, 0}, {10, 0, 0}, {5, 7, 0}, {5, 20, 0}) - 7.) < 1e-9, "Abstand"); Pruefe(std::abs(Abstand({0, 0, 0}, {10, 0, 0}, {0, 3, 0}, {10, 3, 0}) - 3.) < 1e-9, "Abstand gleichlaufend");
	int Ohne = 0, Alle = 0;
	for (const double Weg : {88., 116., 142., 168.}) for (const double Arm : {0., 22., 30.}) for (const double Fern : {128., 164., 172., 268.}) for (const double Seit : {-58., 48., 52., 62.}) for (const double Dritt : {0., -125., 125.})
	{	// Gezeigt wird, wer im Ursprung steht und nach +X schaut. Der andere steht ihm gegenueber.
		std::vector<FStab> T; Mensch(T, Weg, 0, Arm); if (Dritt != 0.) Mensch(T, Weg * .5, Dritt, 0.); const P3 Ziel{0, 0, 162}, Auge{Fern, Seit, 170}; ++Alle;
		const FWahl W = Suche(Auge, Ziel, T, true, {}); const bool bGut = Frei(Stelle(Auge, Ziel, W), Ziel, T, true); if (!bGut) ++Ohne;
		const FWahl N = Suche(Auge, Ziel, T, true, W); Pruefe(N.Grad == W.Grad && N.Hoch == W.Hoch && N.Nah == W.Nah, "bleibt nicht stehen");
	}
	Pruefe(Ohne == 0, std::to_string(Ohne) + " von " + std::to_string(Alle) + " Bildern verstellt");
	{ std::vector<FStab> T; Mensch(T, 400, 0, 0); const FWahl W = Suche({160, 50, 170}, {0, 0, 162}, T, true, {}); Pruefe(W.Grad == 0. && W.Hoch == 0. && W.Nah == 1., "weicht ohne Grund aus"); }
	if (Fehler) { std::printf("%d Fehler\n", Fehler); return 1; }
	std::printf("OK (blick): Filmkamera in %d Stellungen frei, %ld Pruefungen\n", Alle, Zahl); return 0;
}
