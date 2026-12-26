// Prueft Wetter, Hausformen und Stadtplan ohne Unreal. Mit Angabe schreibt es Vorschaudaten:
// welt <Stunde> <0-4> | haeuser | karte <handy|navi|nah> <datei.svg> [x y blick]
#include "CallowayKarte.h"
#include "CallowayStadtbild.h"
#include "CallowayWetter.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <set>
using namespace calloway;
static int GChecks = 0;
#define PRUEFE(X) do { ++GChecks; if (!(X)) { std::printf("FEHLER Zeile %d: %s\n", __LINE__, #X); std::exit(1); } } while (0)
static bool Anteil(float V) { return V >= 0.f && V <= 1.0001f; }

static void Wetterpruefung()
{
	int Zahl[5] = {}; FWelt Alt = Welt(kErsteStunde); bool bTag = false, bNacht = false;
	PRUEFE(Wetter(kErsteStunde) == EWetter::Regen); PRUEFE(Alt.Tag < .01f && Alt.Regen > .7f && Alt.Laternen > .95f && Alt.Fenster > .9f);
	for (double H = kErsteStunde; H < 24.0 * 60; H += .05)
	{
		const FWelt W = Welt(H); ++Zahl[static_cast<int>(Wetter(H))];
		for (const float V : {W.Tag, W.Wolken, W.Regen, W.Nebel, W.Gewitter, W.Nass, W.Fenster, W.Laternen, W.Sterne}) PRUEFE(Anteil(V));
		for (const FTon& T : {W.Zenit, W.Horizont, W.LichtTon}) PRUEFE(T.R >= 0 && T.G >= 0 && T.B >= 0 && T.B <= 1.f);
		// Nichts darf springen: drei Spielminuten sind auf der Uhr hoechstens sieben Sekunden
		PRUEFE(std::fabs(W.Tag - Alt.Tag) < .06f && std::fabs(W.Regen - Alt.Regen) < .13f && std::fabs(W.LichtStark - Alt.LichtStark) < 1.1f && std::fabs(W.Fenster - Alt.Fenster) < .1f && std::fabs(W.Nass - Alt.Nass) < .2f);
		if (W.bSonne != Alt.bSonne) PRUEFE(W.LichtStark < .25f && Alt.LichtStark < .25f); // Lichtwechsel nur, wenn es fast aus ist
		PRUEFE(W.Hoch > 1.f && W.LichtStark >= 0.f); bTag |= W.Tag > .95f; bNacht |= W.Tag < .01f && W.Sterne > .7f; Alt = W;
	}
	PRUEFE(bTag && bNacht); for (const int Z : Zahl) PRUEFE(Z > 0);
	double H = 0; float S = 0; while (H < 24.0) { H = UhrWeiter(H, 1.f); S += 1.f; } PRUEFE(std::fabs(S / 60.f - kTagMinuten - kNachtMinuten) < .2f);
	PRUEFE(std::fabs(UhrBis(22.0, 8.0) - 32.0) < 1e-6 && std::fabs(UhrBis(7.0, 8.0) - 8.0) < 1e-6);
	const FWelt Tag = WeltMit(13.0, EWetter::Klar), Nacht = WeltMit(1.0, EWetter::Klar); PRUEFE(Tag.Tag > .95f && Tag.LichtStark > 5.f && Tag.Laternen < .05f && Nacht.Sterne > .9f && Nacht.LichtStark < 1.2f);
}
struct FStil { const char* Id; float Low, Tall; };
static const FStil Stile[] = {{"altstadt", 11, 9}, {"theater", 16, 22}, {"hafen", 8, 8}, {"bahnhof", 14, 26}, {"galerie", 15, 16}, {"casino", 18, 45}, {"kanal", 9, 10}, {"speicher", 13, 7}, {"oper", 20, 24}, {"kessel", 10, 20}, {"villen", 7, 3}, {"turm", 38, 120}};
/** Alle Haeuser der Stadt, nachgestellt mit eigenem Zufall (die Hoehen im Spiel wuerfelt CallowayCity.cpp). */
static std::vector<FTeil> Stadt(std::vector<FHausform>* Formen = nullptr)
{
	std::vector<FTeil> Alle; unsigned Z = 1912; const auto Wurf = [&Z]() { Z = Z * 196314165u + 907633515u; return static_cast<float>(Z >> 9u) / 8388608.f; };
	for (int X = 0; X < kCellsX; ++X) for (int Y = 0; Y < kCellsY; ++Y)
	{
		const std::string& Id = Districts()[static_cast<size_t>(DistrictAt(X, Y))].Id; FStil S = Stile[0]; for (const FStil& T : Stile) if (Id == T.Id) S = T;
		const float CX = (static_cast<float>(X) + .5f - kCellsX * .5f) * 8000.f, CY = (static_cast<float>(Y) + .5f - kCellsY * .5f) * 8000.f; int Ort = -1; for (int L = 0; L < kLocations; ++L) if (Locations()[static_cast<size_t>(L)].CellX == X && Locations()[static_cast<size_t>(L)].CellY == Y) Ort = L;
		for (int I = 0; I < (Ort >= 0 ? 1 : 4); ++I)
		{
			FHausform F; const unsigned Nr = static_cast<unsigned>(X * 1000 + Y * 10 + I); const int Art = WandartFuer(Id, Nr);
			if (Ort >= 0) { const FLocation& L = Locations()[static_cast<size_t>(Ort)]; F = Wahrzeichen(L.Id, CX, CY + 300.f, 5300.f, 4500.f, 1300.f + S.Low * 45.f + static_cast<float>(Ort * 37 % 9) * 90.f, Art, Nr); }
			else { const bool bV = Id == "villen"; const float H = 100.f * (S.Low * (.8f + .55f * Wurf()) + S.Tall * std::pow(Wurf(), 2.2f)); F = Haus(Id, CX + (I % 2 ? 1450.f : -1450.f), CY + (I / 2 ? 1450.f : -1450.f), (bV ? 1700.f : 2600.f) - 260.f * Wurf(), (bV ? 1500.f : 2600.f) - 260.f * Wurf(), H, Art, bV, Nr); }
			Alle.insert(Alle.end(), F.Teile.begin(), F.Teile.end()); if (Formen) Formen->push_back(F);
		}
	}
	return Alle;
}
static void Hauspruefung()
{
	std::vector<FHausform> Formen; Stadt(&Formen); std::set<std::string> Verschieden; size_t Teile = 0;
	for (const FHausform& F : Formen)
	{
		PRUEFE(!F.Teile.empty() && F.Teile[0].Form == ETeil::Wand && F.Teile[0].Z < 20.f); Teile += F.Teile.size(); const FTeil& U = F.Teile[0]; std::string K; float Oben = 0.f;
		for (const FTeil& T : F.Teile)
		{
			PRUEFE(T.W > 0 && T.D > 0 && T.H > 0 && T.Art >= 0 && T.Art < kWandarten); K += static_cast<char>('a' + static_cast<int>(T.Form)); Oben = std::max(Oben, T.Z + T.H);
			PRUEFE(std::fabs(T.X - U.X) + T.W * .5f <= U.W * .5f + 420.f && std::fabs(T.Y - U.Y) + T.D * .5f <= U.D * .5f + 420.f); // nichts ragt auf die Strasse
		}
		PRUEFE(Oben < 26000.f); Verschieden.insert(K + std::to_string(U.Art) + std::to_string(static_cast<int>(Oben) / 400));
	}
	PRUEFE(Verschieden.size() > 400); // so viele deutlich verschiedene Haeuser
	const std::vector<FTeil> Weit = Ferne(); PRUEFE(Weit.size() > 300 && Weit.size() < 2500); for (const FTeil& T : Weit) PRUEFE(std::fabs(T.X) > kCellsX * 4000.f || std::fabs(T.Y) > kCellsY * 4000.f);
	std::printf("Haeuser %zu, Teile %zu, verschiedene Formen %zu, andere Ufer %zu Teile\n", Formen.size(), Teile, Verschieden.size(), Weit.size());
}
static FKartenblick Blick(const std::string& Art, FPoint Ich, float Richtung)
{
	FKartenblick B; B.Ich = B.Mitte = Ich; B.Blick = Richtung; B.bZiel = true; B.Ziel = Doorstep(5); B.Weg = Route(Ich, B.Ziel);
	if (Art == "navi") { B.Breite = 300; B.Hoehe = 190; B.Mass = .95f; B.Dreh = NaviDreh(Richtung); B.Mitte = {Ich.X + 45.f * std::cos(Richtung * .0174533f), Ich.Y + 45.f * std::sin(Richtung * .0174533f)}; }
	else if (Art == "nah") { B.Breite = 336; B.Hoehe = 400; B.Mass = .62f; B.bNamen = true; }
	else { B.Breite = 336; B.Hoehe = 262; B.Mass = .1275f; B.Mitte = {0, 0}; B.bNamen = true; }
	return B;
}
static void Kartenpruefung()
{
	FGame G; for (const char* Art : {"handy", "navi", "nah"}) for (float W = 0.f; W < 360.f; W += 45.f) for (const FPoint P : {FPoint{0, 0}, FPoint{1270, -940}, FPoint{-1290, 900}})
	{
		const FKartenblick B = Blick(Art, P, W); const std::vector<FKartenform> F = Karte(G, B); PRUEFE(F.size() > 30 && F.size() < 4000);
		for (const FKartenform& K : F) PRUEFE(std::isfinite(K.X) && std::isfinite(K.Y) && std::isfinite(K.X2) && (K.Farbe & 255u) > 0u);
		// Im Navi zeigt der Pfeil immer nach oben: die Spitze liegt ueber dem Schaft
		if (!std::strcmp(Art, "navi")) { const FKartenform& L = F.back(); PRUEFE(L.Art == FKartenform::EArt::Kreis && L.Y < F[F.size() - 2].Y - 8.f); }
	}
	PRUEFE(std::fabs(WegMeter({{0, 0}, {30, 40}}) - 50.f) < .01f);
}
static void Svg(const FKartenblick& B, const char* Datei)
{
	FGame G; std::ofstream O(Datei); O << "<svg xmlns='http://www.w3.org/2000/svg' width='" << B.Breite * 3 << "' height='" << B.Hoehe * 3 << "' viewBox='0 0 " << B.Breite << ' ' << B.Hoehe << "' font-family='Libre Franklin,Arial' font-weight='700'>";
	for (const FKartenform& F : Karte(G, B))
	{
		char C[64]; std::snprintf(C, sizeof C, "rgba(%u,%u,%u,%.2f)", F.Farbe >> 24u, (F.Farbe >> 16u) & 255u, (F.Farbe >> 8u) & 255u, static_cast<double>(F.Farbe & 255u) / 255.0);
		switch (F.Art)
		{
		case FKartenform::EArt::Linie: O << "<line x1='" << F.X << "' y1='" << F.Y << "' x2='" << F.X2 << "' y2='" << F.Y2 << "' stroke='" << C << "' stroke-width='" << F.Dick << "'/>"; break;
		case FKartenform::EArt::Kreis: O << "<circle cx='" << F.X << "' cy='" << F.Y << "' r='" << F.X2 << "' fill='" << C << "'/>"; break;
		case FKartenform::EArt::Text: O << "<text x='" << F.X << "' y='" << F.Y + F.Dick * .45f << "' font-size='" << F.Dick * 1.33f << "' text-anchor='middle' fill='" << C << "'>" << F.Text << "</text>"; break;
		default: O << "<rect x='" << -F.X2 * .5f << "' y='" << -F.Y2 * .5f << "' width='" << F.X2 << "' height='" << F.Y2 << "' fill='" << C << "' transform='translate(" << F.X << ' ' << F.Y << ") rotate(" << F.Dreh << ")'/>";
		}
	}
	O << "</svg>";
}
int main(int N, char** A)
{
	const std::string Was = N > 1 ? A[1] : "";
	if (Was == "welt")
	{
		const FWelt W = WeltMit(std::atof(A[2]), static_cast<EWetter>(std::atoi(A[3])));
		std::printf("{\"Tag\":%g,\"Wolken\":%g,\"Regen\":%g,\"Nebel\":%g,\"Nass\":%g,\"Fenster\":%g,\"Laternen\":%g,\"Sterne\":%g,\"Hoch\":%g,\"Seit\":%g,\"Stark\":%g,\"Licht\":[%g,%g,%g],\"Zenit\":[%g,%g,%g],\"Horizont\":[%g,%g,%g],\"SonneHoch\":%g,\"SonneSeit\":%g,\"MondHoch\":%g,\"MondSeit\":%g,\"Phase\":%g}\n", W.Tag, W.Wolken, W.Regen, W.Nebel, W.Nass, W.Fenster, W.Laternen, W.Sterne, W.Hoch, W.Seit, W.LichtStark, W.LichtTon.R, W.LichtTon.G, W.LichtTon.B, W.Zenit.R, W.Zenit.G, W.Zenit.B, W.Horizont.R, W.Horizont.G, W.Horizont.B, W.SonneHoch, W.SonneSeit, W.MondHoch, W.MondSeit, W.MondPhase);
		return 0;
	}
	if (Was == "haeuser")
	{
		std::vector<FTeil> T = Stadt(); const std::vector<FTeil> Weit = Ferne(); T.insert(T.end(), Weit.begin(), Weit.end()); std::printf("[");
		for (size_t I = 0; I < T.size(); ++I) std::printf("%s[%d,%.0f,%.0f,%.0f,%.0f,%.0f,%.0f,%d,%.1f,%.2f]", I ? "," : "", static_cast<int>(T[I].Form), T[I].X, T[I].Y, T[I].Z, T[I].W, T[I].D, T[I].H, T[I].Art, T[I].Dreh, T[I].Neigung);
		std::printf("]\n"); return 0;
	}
	if (Was == "karte") { Svg(Blick(A[2], {N > 4 ? static_cast<float>(std::atof(A[4])) : 163.f, N > 5 ? static_cast<float>(std::atof(A[5])) : 5.f}, N > 6 ? static_cast<float>(std::atof(A[6])) : 0.f), A[3]); return 0; }
	Wetterpruefung(); Hauspruefung(); Kartenpruefung(); std::printf("OK (stadtbild): %d Pruefungen zu Wetter, Haeusern und Karte\n", GChecks);
}
