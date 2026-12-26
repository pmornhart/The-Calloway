// Prueft Wetter, Hausformen und Stadtplan ohne Unreal. Mit Angabe schreibt es Vorschaudaten:
// welt <Stunde> <0-4> | haeuser | karte <handy|navi|nah> <datei.svg> [x y blick]
#include "CallowayBruecke.h"
#include "CallowayKap.h"
#include "CallowayKarte.h"
#include "CallowayLage.h"
#include "CallowayRing.h"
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
			const FGrund G = Grund(Block(X, Y), I);
			FHausform F; const unsigned Nr = static_cast<unsigned>(X * 1000 + Y * 10 + I); const int Art = WandartFuer(Id, Nr);
			if (Ort >= 0) { const FLocation& L = Locations()[static_cast<size_t>(Ort)]; const FOrtshaus O = Ortshaus(L.Id.c_str(), 1300.f + S.Low * 45.f + static_cast<float>(Ort * 37 % 9) * 90.f); F = Wahrzeichen(L.Id, CX, CY + O.Y, O.W, O.D, O.H, Art, Nr); }
			else { const bool bV = Id == "villen"; const float H = 100.f * (S.Low * (.8f + .55f * Wurf()) + S.Tall * std::pow(Wurf(), 2.2f)); const float W = (bV ? 1700.f : 2600.f) - 260.f * Wurf(), D = (bV ? 1500.f : 2600.f) - 260.f * Wurf(); if (!G.bDa) continue; F = Haus(Id, CX + G.X, CY + G.Y, W + G.MehrW, D + G.MehrD, H, Art, bV, Nr); }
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
			const bool bQuer = std::fabs(T.Dreh - 90.f) < 1.f; PRUEFE(std::fabs(T.X - U.X) + (bQuer ? T.D : T.W) * .5f <= U.W * .5f + 420.f && std::fabs(T.Y - U.Y) + (bQuer ? T.W : T.D) * .5f <= U.D * .5f + 420.f); // nichts ragt auf die Strasse
		}
		PRUEFE(Oben < 26000.f); Verschieden.insert(K + std::to_string(U.Art) + std::to_string(static_cast<int>(Oben) / 400));
	}
	PRUEFE(Verschieden.size() > 400); // so viele deutlich verschiedene Haeuser
	// Wahrzeichen: Jedes Modell liegt in Rohdaten, hat dieselben Masse wie im Bauskript und steht irgendwo in der Stadt
	std::ifstream Skript("Tools/werke_bauen.py"); const std::string Text((std::istreambuf_iterator<char>(Skript)), std::istreambuf_iterator<char>()); std::set<ETeil> Benutzt; for (const FHausform& F : Formen) for (const FTeil& T : F.Teile) Benutzt.insert(T.Form);
	for (int I = 0; I < kOrtmodelle; ++I)
	{
		const ETeil Form = static_cast<ETeil>(static_cast<int>(ETeil::Hochofen) + I); const FOrtmodell& M = Ortmodell(Form); PRUEFE(Benutzt.count(Form) == 1 && std::ifstream(std::string("Rohdaten/Modelle/SM_Ort_") + M.Name + ".fbx").good()); char Mass[64]; std::snprintf(Mass, sizeof Mass, ", %.0f, %.0f, %.0f)", static_cast<double>(M.W), static_cast<double>(M.D), static_cast<double>(M.H));
		const size_t Ab = Text.find(std::string("\"") + M.Name + "\": ("); PRUEFE(Ab != std::string::npos && Text.find(Mass, Ab) < Text.find(')', Ab) + 1 && Text.find(Mass, Ab) != std::string::npos);
	}
	for (const char* Id : {"stahlwerk", "kraftwerk", "werft", "bahnhof", "oper", "casino", "bank", "zollamt", "zirkus", "sternwarte"}) { const FOrtshaus O = Ortshaus(Id, 2400.f); const FHausform F = Wahrzeichen(Id, 0.f, O.Y, O.W, O.D, O.H, 0, 5u); PRUEFE(F.Teile[0].Y - F.Teile[0].D * .5f == O.Y - O.D * .5f && F.Teile[0].W == O.W && F.Teile[0].H >= 740.f); } // Tuer, Schaufenster und Schrift bleiben an der Wand
	for (const FTeil& T : Hafenbauten()) PRUEFE(T.W > 0 && T.D > 0 && T.H > 0 && (T.X > 129000.f || T.Y < -97000.f)); // steht am Wasser, nie in der Stadt
	const std::vector<FTeil> Weit = Ferne(); PRUEFE(Weit.size() > 300 && Weit.size() < 2500); for (const FTeil& T : Weit) PRUEFE(!AnLand({T.X * .01f, T.Y * .01f}));
	std::printf("Haeuser %zu, Teile %zu, verschiedene Formen %zu, andere Ufer %zu Teile\n", Formen.size(), Teile, Verschieden.size(), Weit.size());
}
/** Biegung, Kueste, Parks: Nichts faltet sich, alle Strassen bleiben breit genug, jede Tuer liegt an Land. */
static void Lagepruefung()
{
	float Klein = 9.f, Gross = 0.f, Links = 0.f, Rechts = 0.f, Bruch = 0.f;
	for (float X = -1280.f; X <= 1280.f; X += 9.7f) for (float Y = -960.f; Y <= 960.f; Y += 9.7f)
	{
		const FLage B = Biegung({X, Y}), L = Lage({X, Y}); const FPoint Z = Plan(B.Ort); PRUEFE(std::hypot(Z.X - X, Z.Y - Y) < .02f);
		Klein = std::min(Klein, B.Mass); Gross = std::max(Gross, B.Mass); Links = std::min(Links, B.Dreh); Rechts = std::max(Rechts, B.Dreh); Bruch = std::max(Bruch, std::hypot(L.Ort.X - B.Ort.X, L.Ort.Y - B.Ort.Y));
		PRUEFE(AnLand(B.Ort));
		// Winkeltreu: ein Schritt nach Osten und einer nach Sueden stehen auch gebogen senkrecht und sind gleich lang
		const FPoint O = Biegung({X + 1.f, Y}).Ort, S = Biegung({X, Y + 1.f}).Ort; const float AX = O.X - B.Ort.X, AY = O.Y - B.Ort.Y, CX = S.X - B.Ort.X, CY = S.Y - B.Ort.Y; PRUEFE(std::fabs(AX * CX + AY * CY) < .02f && AX * CY - AY * CX > .55f);
	}
	PRUEFE(Klein > .78f && Gross < 1.3f && Links < -15.f && Rechts > 15.f && Bruch < .5f); // engste Strasse ueber 15 m, deutlich geschwungen, Bloecke passen in die Kurven
	for (int I = 0; I < kLocations; ++I) PRUEFE(AnLand(Lage(Doorstep(I)).Ort) && Block(Locations()[static_cast<size_t>(I)].CellX, Locations()[static_cast<size_t>(I)].CellY) == EBlock::Vier);
	for (size_t I = 0; I < Shops().size(); ++I) PRUEFE(AnLand(Lage(ShopDoor(static_cast<int>(I))).Ort));
	const std::vector<FPoint>& K = Kueste(); PRUEFE(K.size() > 200 && K.size() < 900); float Rund = 0.f;
	for (size_t I = 0; I < K.size(); ++I) { const FPoint A = K[I], B = K[(I + 1) % K.size()]; const float D = std::hypot(B.X - A.X, B.Y - A.Y); PRUEFE(D > .5f && D < 90.f); Rund += A.X * B.Y - B.X * A.Y; }
	PRUEFE(Rund * .5f > 5.0e6f); for (const FPier& P : Piers()) { PRUEFE(AnLand(Biegung({P.Fuss.X + (P.Kopf.X - P.Fuss.X) * .9f, P.Fuss.Y + (P.Kopf.Y - P.Fuss.Y) * .9f}).Ort)); PRUEFE(!AnLand(Biegung({P.Fuss.X + (P.Kopf.X - P.Fuss.X) * 1.1f, P.Fuss.Y + (P.Kopf.Y - P.Fuss.Y) * 1.1f}).Ort)); }
	// Friedhof: genau ein Block, Steine auf der Wiese, Weg, Treffpunkt, Kapelle und Laden bleiben frei
	int Hoefe = 0; for (int Y = 0; Y < kCellsY; ++Y) for (int X = 0; X < kCellsX; ++X) if (Friedhof(X, Y)) { ++Hoefe; PRUEFE(Baeume(X, Y).size() == 12); }
	PRUEFE(Hoefe == 1 && Graeber().size() > 70 && std::hypot(Graeber()[0].X, Graeber()[0].Y) < 17.f);
	for (int I = 0; I < kLocations; ++I)
	{	// Die Bank steht an jedem Ort auf dem Gehweg, nie auf der Strasse, und niemand sitzt vor einer Laterne oder in der Ladentuer
		const FLocation& L = Locations()[static_cast<size_t>(I)]; const float CX = (static_cast<float>(L.CellX) + .5f - kCellsX * .5f) * kCellMeters, CY = (static_cast<float>(L.CellY) + .5f - kCellsY * .5f) * kCellMeters; const FSitzbank B = Bank(I); const FPoint Da = Treffpunkt(I, EStep::Sit), Tuer = Doorstep(I);
		PRUEFE(std::fabs(B.Ort.X - CX) < 29.8f && std::fabs(B.Ort.Y - CY) < 29.8f && std::hypot(B.Ort.X - Tuer.X, B.Ort.Y - Tuer.Y) > 3.5f && std::hypot(Da.X - B.Ort.X, Da.Y - B.Ort.Y) < 1.f && AnLand(Lage(B.Ort).Ort));
		// Die Haustuer: mitten vor der Front, einen Schritt vor der Wand, nicht vorn am Gehweg
		const FOrtshaus H = Ortshaus(L.Id.c_str(), 1000.f); const FPoint Ein = Treffpunkt(I, EStep::Enter); const float Wand = CY + (H.Y - H.D * .5f) / 100.f; PRUEFE(std::fabs(Ein.X - CX) < .01f && Wand - Ein.Y > .8f && Wand - Ein.Y < 1.5f && Ein.Y > Tuer.Y + 5.f && AnLand(Lage(Ein).Ort));
		if (!Friedhof(L.CellX, L.CellY)) { PRUEFE(Treffpunkt(I, EStep::Talk).X == Tuer.X && Treffpunkt(I, EStep::Talk).Y == Tuer.Y); continue; }
		// Am Friedhof: Bank und Gespraech innen am neuen Grab, die Bank schaut darauf, kein anderer Stein im Weg
		const FPoint G{CX + Graeber()[0].X, CY + Graeber()[0].Y}, T = Treffpunkt(I, EStep::Talk); PRUEFE(B.Blick == 90.f && std::fabs(B.Ort.X - G.X) < .1f && G.Y - B.Ort.Y > 2.5f && G.Y - B.Ort.Y < 4.f && std::hypot(T.X - G.X, T.Y - G.Y) < 3.f && Treffpunkt(I, EStep::Ride).Y == Tuer.Y);
		for (size_t N = 1; N < Graeber().size(); ++N) PRUEFE(std::hypot(CX + Graeber()[N].X - B.Ort.X, CY + Graeber()[N].Y - B.Ort.Y) > 2.4f && std::hypot(CX + Graeber()[N].X - T.X, CY + Graeber()[N].Y - T.Y) > 1.3f);
		for (const FBaum& X : Baeume(L.CellX, L.CellY)) PRUEFE(std::hypot(CX + X.X - B.Ort.X, CY + X.Y - B.Ort.Y) > 2.5f);
	}
	for (const FGrab& G : Graeber()) { PRUEFE(std::fabs(G.X) > 3.3f && std::fabs(G.X) < 26.5f && G.Y > -28.f && G.Y < 27.f && G.Art >= 0 && G.Art < 3); PRUEFE(!(std::fabs(G.X) < 8.6f && G.Y > 1.4f) && !(G.X > 15.f && G.Y < -11.f)); for (const FGrab& H : Graeber()) PRUEFE(&G == &H || std::hypot(G.X - H.X, G.Y - H.Y) > 2.4f); }
	int Zahl[8] = {}; for (int Y = 0; Y < kCellsY; ++Y) for (int X = 0; X < kCellsX; ++X) { ++Zahl[static_cast<int>(Block(X, Y))]; if (Block(X, Y) == EBlock::Park) PRUEFE(Baeume(X, Y).size() > 12); }
	for (const int Z : Zahl) PRUEFE(Z > 20);
	PRUEFE(Zahl[7] < 100);
	for (int I = 0; I < kPages; ++I) { const FPage P = Page(I); const EBlock B = Block(P.CellX, P.CellY); PRUEFE(B == EBlock::Vier || B == EBlock::Park); for (const FBaum& T : Baeume(P.CellX, P.CellY)) PRUEFE(std::hypot(T.X - P.X, T.Y - P.Y) > 1.f); }
	PRUEFE(Uferbaeume().size() > 300 && Uferbaeume().size() < 3000);
	for (const FBaum& T : Uferbaeume()) { const FPoint P = Plan({T.X, T.Y}); PRUEFE(AnLand({T.X, T.Y}) && (std::fabs(P.X) > 1302.f || std::fabs(P.Y) > 982.f)); } // nie auf der Strasse
	FGame G; for (int I = 0; I + 1 < kLocations; ++I) { const std::vector<FPoint> W = GebogenerWeg(Route(Doorstep(I), Doorstep(I + 1))); PRUEFE(W.size() >= 2); for (const FPoint& P : W) PRUEFE(AnLand(P)); }
	std::printf("Lage: Massstab %.2f bis %.2f, Drehung %.0f bis %.0f Grad, Block gegen Strasse hoechstens %.2f m, Parks %d, Ufer %zu Punkte\n", static_cast<double>(Klein), static_cast<double>(Gross), static_cast<double>(Links), static_cast<double>(Rechts), static_cast<double>(Bruch), Zahl[7], K.size());
}
/** Alles, was Tools/karte_bauen.py fuer die Karten braucht. Meter in der gebogenen Stadt. */
static void Lagedaten()
{
	const auto Punkte = [](const std::vector<FPoint>& P) { std::printf("["); for (size_t I = 0; I < P.size(); ++I) std::printf("%s[%.2f,%.2f]", I ? "," : "", static_cast<double>(P[I].X), static_cast<double>(P[I].Y)); std::printf("]"); };
	const auto Kasten = [&](float X, float Y, float W, float D, float Dreh) { std::vector<FPoint> P; const float C = std::cos(Dreh * .0174533f), S = std::sin(Dreh * .0174533f); for (const auto& E : {FPoint{-1, -1}, FPoint{1, -1}, FPoint{1, 1}, FPoint{-1, 1}}) { const float A = E.X * W * .5f, B = E.Y * D * .5f; const FLage M = Lage({X, Y}); const float R = M.Dreh * .0174533f, QX = (A * C - B * S) * M.Mass, QY = (A * S + B * C) * M.Mass; P.push_back({M.Ort.X + QX * std::cos(R) - QY * std::sin(R), M.Ort.Y + QX * std::sin(R) + QY * std::cos(R)}); } Punkte(P); };
	std::printf("{\"kueste\":"); Punkte(Kueste()); std::printf(",\"strassen\":["); bool bErst = true;
	for (int Achse = 0; Achse < 2; ++Achse) for (int I = 0; I <= (Achse ? kCellsX : kCellsY); ++I)
	{
		const int N = Achse ? kCellsY : kCellsX; std::vector<FPoint> P; const float Q = (static_cast<float>(I) - static_cast<float>(Achse ? kCellsX : kCellsY) * .5f) * kCellMeters;
		for (int K = 0; K <= N * 4; ++K) { const float A = (static_cast<float>(K) * .25f - static_cast<float>(N) * .5f) * kCellMeters; P.push_back(Biegung(Achse ? FPoint{Q, A} : FPoint{A, Q}).Ort); }
		std::printf("%s{\"achse\":%d,\"nr\":%d,\"p\":", bErst ? "" : ",", Achse, I); Punkte(P); std::printf("}"); bErst = false;
	}
	std::printf("],\"bloecke\":["); bErst = true;
	for (int Y = 0; Y < kCellsY; ++Y) for (int X = 0; X < kCellsX; ++X)
	{
		const float CX = (static_cast<float>(X) + .5f - kCellsX * .5f) * kCellMeters, CY = (static_cast<float>(Y) + .5f - kCellsY * .5f) * kCellMeters;
		std::printf("%s{\"x\":%d,\"y\":%d,\"bezirk\":%d,\"art\":%d,\"teich\":%d,\"mass\":%.3f,\"p\":", bErst ? "" : ",", X, Y, DistrictAt(X, Y), static_cast<int>(Friedhof(X, Y) ? EBlock::Park : Block(X, Y)), Teich(X, Y) ? 1 : 0, static_cast<double>(Lage({CX, CY}).Mass)); Kasten(CX, CY, 60.f, 60.f, 0.f);
		std::printf(",\"m\":"); Punkte({Lage({CX, CY}).Ort}); std::printf(",\"baeume\":["); bool bB = true; for (const FBaum& T : Baeume(X, Y)) { const FPoint O = Lage({CX + T.X, CY + T.Y}).Ort; std::printf("%s[%.1f,%.1f,%.2f]", bB ? "" : ",", static_cast<double>(O.X), static_cast<double>(O.Y), static_cast<double>(T.Gross)); bB = false; } std::printf("]}"); bErst = false;
	}
	std::printf("],\"saum\":["); bErst = true;
	for (int Y = 0; Y < kCellsY; ++Y) for (int X = 0; X < kCellsX; ++X) for (int I = 0; I < 4; ++I) if (Gruenseite(X, Y, I)) { std::printf("%s", bErst ? "" : ","); const float A = 30.f + kSaum * .5f, CX = (static_cast<float>(X) + .5f - kCellsX * .5f) * kCellMeters, CY = (static_cast<float>(Y) + .5f - kCellsY * .5f) * kCellMeters; Kasten(CX + (I == 0 ? A : I == 2 ? -A : 0.f), CY + (I == 1 ? A : I == 3 ? -A : 0.f), I % 2 ? 60.f : kSaum, I % 2 ? kSaum : 60.f, 0.f); bErst = false; }
	std::printf("],\"teile\":["); bErst = true;
	std::vector<FTeil> Alle = Stadt(); const std::vector<FTeil> Hafen = Hafenbauten(); Alle.insert(Alle.end(), Hafen.begin(), Hafen.end());
	for (const FTeil& T : Alle) if (T.W > 160.f && T.D > 160.f) { std::printf("%s{\"f\":%d,\"z\":%.0f,\"h\":%.0f,\"a\":%d,\"p\":", bErst ? "" : ",", static_cast<int>(T.Form), static_cast<double>(T.Z), static_cast<double>(T.H), T.Art); Kasten(T.X * .01f, T.Y * .01f, T.W * .01f, T.D * .01f, T.Dreh); std::printf("}"); bErst = false; }
	std::printf("],\"piers\":["); bErst = true; for (const FPier& P : Piers()) { std::printf("%s", bErst ? "" : ","); Punkte({Biegung(P.Fuss).Ort, Biegung(P.Kopf).Ort}); bErst = false; }
	std::printf("],\"wiesen\":["); bErst = true; for (size_t I = 0; I < Ufer().size(); ++I) { const FUfer& P = Ufer()[I]; const FUfer& Q = Ufer()[(I + 1) % Ufer().size()]; if (!P.bWiese || !Q.bWiese) continue; std::printf("%s", bErst ? "" : ","); Punkte({P.Wiese0, P.Wiese1, Q.Wiese1, Q.Wiese0}); bErst = false; }
	std::printf("],\"uferbaeume\":["); bErst = true; for (const FBaum& T : Uferbaeume()) if (!ring::ImWeg({T.X, T.Y}, 2.5f)) { std::printf("%s[%.1f,%.1f,%.2f]", bErst ? "" : ",", static_cast<double>(T.X), static_cast<double>(T.Y), static_cast<double>(T.Gross)); bErst = false; }
	// Ring und Kap Halden: Kueste, Fahrbahnen als Schnitte, Gelaendehoehen, Haeuser und Baeume, alles schon in echten Metern
	std::printf("],\"kapkueste\":"); Punkte(kap::Kueste()); std::printf(",\"bahnen\":["); bErst = true;
	for (const ring::FBahn& W : ring::Bahnen()) { std::printf("%s{\"art\":%d,\"p\":[", bErst ? "" : ",", static_cast<int>(W.Art)); bErst = false; for (size_t I = 0; I < W.P.size(); ++I) { const ring::FSchnitt& X = W.P[I]; std::printf("%s[%.2f,%.2f,%.2f,%.2f,%.2f,%.4f,%.4f]", I ? "," : "", static_cast<double>(X.M.X), static_cast<double>(X.M.Y), static_cast<double>(X.Z), static_cast<double>(X.L), static_cast<double>(X.Re), static_cast<double>(X.R.X), static_cast<double>(X.R.Y)); } std::printf("]}"); }
	const kap::FGitter& H = kap::Gitter(); std::printf("],\"gelaende\":{\"nx\":%d,\"ny\":%d,\"x\":%.1f,\"y\":%.1f,\"zelle\":%.1f,\"h\":[", H.NX, H.NY, static_cast<double>(H.X0), static_cast<double>(H.Y0), static_cast<double>(kap::kZelle)); for (size_t I = 0; I < H.H.size(); ++I) std::printf("%s%.1f", I ? "," : "", static_cast<double>(H.H[I]));
	std::printf("]},\"kapteile\":["); bErst = true; for (const FTeil& T : kap::Bauten()) if (T.W > 160.f && T.D > 160.f) { float Z = 0.f; kap::Boden({T.X * .01f, T.Y * .01f}, Z); std::vector<FPoint> P; const float C = std::cos(T.Dreh * .0174533f), S = std::sin(T.Dreh * .0174533f); for (const auto& E : {FPoint{-1, -1}, FPoint{1, -1}, FPoint{1, 1}, FPoint{-1, 1}}) { const float A = E.X * T.W * .005f, B = E.Y * T.D * .005f; P.push_back({T.X * .01f + A * C - B * S, T.Y * .01f + A * S + B * C}); } std::printf("%s{\"f\":%d,\"z\":%.0f,\"h\":%.0f,\"a\":%d,\"p\":", bErst ? "" : ",", static_cast<int>(T.Form), static_cast<double>(T.Z - Z * 100.f), static_cast<double>(T.H), T.Art); Punkte(P); std::printf("}"); bErst = false; }
	std::printf("],\"kapbaeume\":["); bErst = true; for (const FBaum& T : kap::Baeume()) { std::printf("%s[%.1f,%.1f,%.2f]", bErst ? "" : ",", static_cast<double>(T.X), static_cast<double>(T.Y), static_cast<double>(T.Gross)); bErst = false; }
	std::printf("]}\n");
}
/** Alles fuer die Vorschau der Bruecke und des anderen Ufers (Tests/ferne_ansehen.py): Dreiecke mit 17 Zahlen je Ecke. Stoff: 0 Haus drueben, 1 Wasser, 2 Stahl, 3 Fahrbahn, 4 Beton, 5 Lampe, 6 Rotlicht, 7 Bake, 8 dunkles Metall, 9 Dach, 10 Boden, 11 Gelaender. */
static void Fernsicht(const char* Datei)
{
	std::ofstream O(Datei, std::ios::binary); size_t Zahl = 0;
	const auto Ecke = [&](const float* P, const float* N, const float* Uv, const float* A, const float* B, const float* F, int Stoff) { const float W[17] = {P[0], P[1], P[2], N[0], N[1], N[2], Uv[0], Uv[1], A[0], A[1], B[0], B[1], F[0], F[1], F[2], static_cast<float>(Stoff), 0.f}; O.write(reinterpret_cast<const char*>(W), sizeof W); ++Zahl; };
	const auto Flaeche = [&](const FFlaeche& F, int Stoff) { for (const int I : {0, 1, 2, 0, 2, 3}) Ecke(F.P[I], F.N, F.Uv[I], F.A, F.B, F.Farbe, Stoff); };
	// Kasten, Walze oder Dach aus sechs Ansichten. Neigung kippt um die Querachse wie FRotator in Unreal.
	const auto Teil = [&](FTeil T, bool bPlan, int Stoff, const float* Farbe)
	{
		if (bPlan) { const FLage L = Lage({T.X * .01f, T.Y * .01f}); T.X = L.Ort.X * 100.f; T.Y = L.Ort.Y * 100.f; T.Dreh += L.Dreh; T.W *= L.Mass; T.D *= L.Mass; }
		const float W = T.Dreh / 57.29578f, K = T.Neigung / 57.29578f, C = std::cos(W), S = std::sin(W), CK = std::cos(K), SK = std::sin(K), MZ = T.Z + T.H * .5f;
		const auto Hin = [&](float X, float Y, float Z, float* P, bool bOrt) { const float A = X * CK - Z * SK, B = X * SK + Z * CK; P[0] = A * C - Y * S + (bOrt ? T.X : 0.f); P[1] = A * S + Y * C + (bOrt ? T.Y : 0.f); P[2] = B + (bOrt ? MZ : 0.f); };
		const bool bRund = T.Form == ETeil::Rund || T.Form == ETeil::Rohr || T.Form == ETeil::Lampe || T.Form == ETeil::Rotlicht || T.Form == ETeil::Kuppel || T.Form == ETeil::Spitze || T.Form == ETeil::Krone; const int N = bRund ? (T.H > 900.f && T.W > 300.f ? 20 : 8) : 4; const float Spitz = T.Form == ETeil::Spitze ? .04f : T.Form == ETeil::Krone ? .45f : T.Form == ETeil::Kuppel ? .5f : 1.f, HW = T.W * .5f, HD = T.D * .5f, HH = T.H * .5f; const bool bFirst = T.Form == ETeil::Sattel || T.Form == ETeil::Walm || T.Form == ETeil::Mansarde;
		for (int I = 0; I < N; ++I)
		{
			const float A = (static_cast<float>(I) - .5f) * 6.2831853f / static_cast<float>(N), B = A + 6.2831853f / static_cast<float>(N), R = bRund ? 1.f : 1.41421356f; FFlaeche F{}; const float X0 = std::cos(A) * R * HW, Y0 = std::sin(A) * R * HD, X1 = std::cos(B) * R * HW, Y1 = std::sin(B) * R * HD, OX = bFirst ? (T.Form == ETeil::Sattel ? 1.f : .7f) : Spitz, OY = bFirst ? .02f : Spitz;
			Hin(X0 * OX, Y0 * OY, HH, F.P[0], true); Hin(X1 * OX, Y1 * OY, HH, F.P[1], true); Hin(X1, Y1, -HH, F.P[2], true); Hin(X0, Y0, -HH, F.P[3], true); const float M = (A + B) * .5f, Auf = bFirst ? (std::fabs(std::sin(M)) > .5f ? HD / T.H : .3f) : Spitz < 1.f ? HW * (1.f - Spitz) / T.H : 0.f, L = std::sqrt(1.f + Auf * Auf); Hin(std::cos(M) / L, std::sin(M) / L, Auf / L, F.N, false);
			const float Breit = std::hypot(X1 - X0, Y1 - Y0) * .01f, Hoch = T.H * .01f; F.Uv[1][0] = F.Uv[2][0] = Breit; F.Uv[0][1] = F.Uv[1][1] = Hoch; F.A[0] = Breit; F.A[1] = Hoch; F.B[0] = std::fabs(std::fmod(T.X * .013f + T.Y * .037f, 4000.f)); F.B[1] = static_cast<float>(T.Art % 5); for (int J = 0; J < 3; ++J) F.Farbe[J] = Farbe[J]; Flaeche(F, Stoff);
			FFlaeche D = F; Hin(X0 * OX, Y0 * OY, HH, D.P[0], true); Hin(X1 * OX, Y1 * OY, HH, D.P[1], true); Hin(0, 0, HH, D.P[2], true); Hin(0, 0, HH, D.P[3], true); Hin(0, 0, 1, D.N, false); Flaeche(D, Stoff);
		}
	};
	const float Grau[3] = {.1f, .1f, .105f}, Rot[3] = {.255f, .046f, .024f}, Ziegel[3] = {.115f, .042f, .026f}, Holz[3] = {.19f, .12f, .06f};
	for (const FFlaeche& F : Fernnetz()) Flaeche(F, 0);
	const auto Bau = [&](const FTeil& T, bool bPlan) { switch (T.Form) { case ETeil::Fern: break; case ETeil::Wand: { const float* F = Fernfarbe(T.Art * 16 * 5 + 16); Teil(T, bPlan, 0, F); break; } case ETeil::Stahl: case ETeil::Rohr: Teil(T, bPlan, T.Art == 2 ? 11 : T.Art == 1 ? 8 : 2, Rot); break; case ETeil::Beton: case ETeil::Rund: Teil(T, bPlan, 4, Grau); break; case ETeil::Lampe: Teil(T, bPlan, 5, Grau); break; case ETeil::Rotlicht: Teil(T, bPlan, 6, Grau); break; case ETeil::Bake: Teil(T, bPlan, 7, Grau); break; case ETeil::Holz: Teil(T, bPlan, 9, Holz); break; case ETeil::Sattel: case ETeil::Walm: case ETeil::Mansarde: Teil(T, bPlan, 9, Ziegel); break; case ETeil::Kuppel: case ETeil::Spitze: case ETeil::Krone: Teil(T, bPlan, 9, Grau); break; default: Teil(T, bPlan, 8, Grau); } };
	for (const FTeil& T : Ferne()) Bau(T, false);
	for (const FTeil& T : bruecke::Bauteile()) Bau(T, false);
	for (const FTeil& T : bruecke::Gelaender()) Bau(T, false);
	for (const FTeil& T : Stadt()) Bau(T, true);
	for (const FTeil& T : Hafenbauten()) Bau(T, true);
	for (const FFlaeche& F : bruecke::Netz(bruecke::ENetz::Fahrbahn)) Flaeche(F, 3);
	for (const FFlaeche& F : bruecke::Netz(bruecke::ENetz::Stahl)) { FFlaeche G = F; for (int J = 0; J < 3; ++J) G.Farbe[J] = Rot[J]; Flaeche(G, 2); }
	for (const FFlaeche& F : bruecke::Netz(bruecke::ENetz::Beton)) Flaeche(F, 4);
	for (const bruecke::FLaterne& L : bruecke::Laternen()) { const FPoint P = bruecke::Punkt(L.S, static_cast<float>(L.Seite) * 10.3f), Q = bruecke::Punkt(L.S, static_cast<float>(L.Seite) * 8.4f); const float Z = bruecke::Hoehe(L.S) * 100.f; Teil({ETeil::Stahl, P.X * 100.f, P.Y * 100.f, Z, 16.f, 16.f, 790.f}, false, 8, Grau); Teil({ETeil::Lampe, Q.X * 100.f, Q.Y * 100.f, Z + 780.f, 60.f, 30.f, 14.f}, false, 5, Grau); }
	const auto Platte = [&](FPoint A, FPoint B, FPoint C, FPoint D, float Z, int Stoff) { FFlaeche F{}; int I = 0; for (const FPoint& P : {A, B, C, D}) { F.P[I][0] = P.X * 100.f; F.P[I][1] = P.Y * 100.f; F.P[I++][2] = Z; } F.N[2] = 1.f; F.Farbe[0] = F.Farbe[1] = F.Farbe[2] = .03f; Flaeche(F, Stoff); };
	Platte({-60000, -60000}, {60000, -60000}, {60000, 60000}, {-60000, 60000}, -350.f, 1);
	for (const FUfer& U : Ufer()) { const size_t I = static_cast<size_t>(&U - Ufer().data()); const FUfer& V = Ufer()[(I + 1) % Ufer().size()]; Platte(U.Innen, U.Aussen, V.Aussen, V.Innen, -2.f, 10); Platte({0, 0}, U.Innen, V.Innen, {0, 0}, 0.f, 10); }
	std::printf("%zu Ecken\n", Zahl);
}
static FKartenblick Blick(const std::string& Art, FPoint Ich, float Richtung)
{
	FKartenblick B; B.Ich = B.Mitte = Ich; B.Blick = Richtung; B.bZiel = true; B.Weg = GebogenerWeg(Route(Ich, Doorstep(5))); B.Ziel = Lage(Doorstep(5)).Ort; B.Ich = B.Mitte = Lage(Ich).Ort; Richtung += Biegung(Ich).Dreh; B.Blick = Richtung;
	if (Art == "navi") { B.Breite = 320; B.Hoehe = 210; B.Mass = .95f; B.bKompass = true; B.Dreh = NaviDreh(Richtung); B.Mitte = {B.Ich.X + 45.f * std::cos(Richtung * .0174533f), B.Ich.Y + 45.f * std::sin(Richtung * .0174533f)}; }
	else if (Art == "nah") { B.Breite = 700; B.Hoehe = 440; B.Mass = .8f; B.bNamen = true; }
	else { B.Breite = 700; B.Hoehe = 440; B.Mass = .1f; B.Mitte = {kBildX, kBildY}; Einpassen(B); B.bNamen = true; }
	return B;
}
static void Kartenpruefung()
{
	FGame G; for (const char* Art : {"handy", "navi", "nah"}) for (float W = 0.f; W < 360.f; W += 45.f) for (const FPoint P : {FPoint{0, 0}, FPoint{1270, -940}, FPoint{-1290, 900}})
	{
		const FKartenblick B = Blick(Art, P, W); const std::vector<FKartenform> F = Karte(G, B); PRUEFE(F.size() > 12 && F.size() < 4000);
		FKartenblick Ohne = B; Ohne.bBild = false; PRUEFE(Karte(G, Ohne).size() > F.size()); // ohne die Bilder malt sie die Stadt selbst
		for (const FKartenform& K : F) PRUEFE(std::isfinite(K.X) && std::isfinite(K.Y) && std::isfinite(K.X2) && (K.Farbe & 255u) > 0u);
		// Im Navi zeigt der Pfeil immer nach oben: die Spitze liegt ueber dem Schaft
		if (!std::strcmp(Art, "navi")) { const FKartenform& L = F.back(); PRUEFE(L.Art == FKartenform::EArt::Kreis && L.Y < F[F.size() - 2].Y - 8.f); }
	}
	// Karte im Telefon: nie ueber den Bildrand hinaus, und ein Klick trifft genau die gezeichnete Stelle
	for (const float Mass : {.01f, .3f, 9.f}) for (const FPoint P : {FPoint{0, 0}, FPoint{9000, -9000}, FPoint{-9000, 400}})
	{
		FKartenblick B = Blick("nah", {0, 0}, 0.f); B.Mass = Mass; B.Mitte = P; Einpassen(B); const FPoint L = Aufgedeckt(B, 0.f, 0.f), R = Aufgedeckt(B, B.Breite, B.Hoehe);
		PRUEFE((R.X - L.X > kBildMeter ? std::fabs(L.X + R.X - 2.f * kBildX) < 1.f : L.X >= kBildX - kBildMeter * .5f - .5f && R.X <= kBildX + kBildMeter * .5f + .5f) && L.Y >= kBildY - kBildMeter * .5f - .5f && R.Y <= kBildY + kBildMeter * .5f + .5f);
	}
	{ const FKartenblick B = Blick("navi", {163, 5}, 70.f); for (const FKartenform& F : Karte(G, B)) if (F.Art == FKartenform::EArt::Bild) { const FPoint P = Aufgedeckt(B, F.X, F.Y); PRUEFE(std::fabs(P.X - kBildX) < .5f && std::fabs(P.Y - kBildY) < .5f); } }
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
		case FKartenform::EArt::Linie: O << "<line x1='" << F.X << "' y1='" << F.Y << "' x2='" << F.X2 << "' y2='" << F.Y2 << "' stroke='" << C << "' stroke-width='" << F.Dick << "' stroke-linecap='butt'/>"; break;
		case FKartenform::EArt::Kreis: O << "<circle cx='" << F.X << "' cy='" << F.Y << "' r='" << F.X2 << "' fill='" << C << "'/>"; break;
		case FKartenform::EArt::Bild: O << "<image href='" << F.Text << ".jpg' x='" << -F.X2 * .5f << "' y='" << -F.X2 * .5f << "' width='" << F.X2 << "' height='" << F.X2 << "' transform='translate(" << F.X << ' ' << F.Y << ") rotate(" << F.Dreh << ")'/>"; break;
		case FKartenform::EArt::Text: O << "<text x='" << F.X << "' y='" << F.Y + F.Dick * .45f << "' font-size='" << F.Dick * 1.33f << "' text-anchor='middle' fill='" << C << "'>" << F.Text << "</text>"; break;
		default: O << "<rect x='" << -F.X2 * .5f << "' y='" << -F.Y2 * .5f << "' width='" << F.X2 << "' height='" << F.Y2 << "' fill='" << C << "' transform='translate(" << F.X << ' ' << F.Y << ") rotate(" << F.Dreh << ")'/>";
		}
	}
	if (B.bKompass || B.Breite > 650.f) O << "<image href='" << (B.bKompass ? "Karte_Rahmen_Navi" : "Karte_Rahmen_Plan") << ".png' x='0' y='0' width='" << B.Breite << "' height='" << B.Hoehe << "'/>";
	O << "</svg>";
}
int main(int N, char** A)
{
	const std::string Was = N > 1 ? A[1] : "";
	if (Was == "ferne" && N > 2) { Fernsicht(A[2]); return 0; }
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
	if (Was == "lage") { Lagedaten(); return 0; }
	if (Was == "karte") { Svg(Blick(A[2], {N > 4 ? static_cast<float>(std::atof(A[4])) : 163.f, N > 5 ? static_cast<float>(std::atof(A[5])) : 5.f}, N > 6 ? static_cast<float>(std::atof(A[6])) : 0.f), A[3]); return 0; }
	Wetterpruefung(); Lagepruefung(); Hauspruefung(); Kartenpruefung(); std::printf("OK (stadtbild): %d Pruefungen zu Wetter, Haeusern und Karte\n", GChecks);
}
