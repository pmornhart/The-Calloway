// Laeden von innen: Raummasse, Einrichtung, Platz der Waren, Wege durch die Tuer und die Aussparung im Haus. Ohne Unreal, geprueft in Tests/laden_test.cpp.
// Alles hier zaehlt in Zentimetern ab der Mitte der Tuer: X laeuft an der Hauswand entlang (nach Osten), Y geht in das Haus hinein, Z ab dem Boden.
#pragma once
#include "CallowayCore.h"
#include "CallowayStadtbild.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace calloway::laden
{
struct FOrt { float X = 0.f, Y = 0.f; };
struct FKasten { float X0, X1, Y0, Y1, Z0, Z1; };
// Raum innen. Rechts ist weniger Platz, weil die Laeden am Rand der grossen Haeuser liegen. Wand: Dicke der Vorderwand.
constexpr float kLinks = -500.f, kRechts = 340.f, kVorn = 20.f, kHinten = 800.f, kHoch = 330.f, kRand = 6.f;
constexpr float kTuerHalb = 78.f, kTuerHoch = 226.f, kGlasHalb = 325.f, kFrontHalb = 345.f, kFrontTief = 36.f;
/** Theke hinten rechts mit Halbtuer, dahinter steht der Inhaber. */
constexpr float kThekeLinks = -150.f, kThekeVorn = 577.f, kThekeHinten = 642.f, kThekeHoch = 104.f;
constexpr FOrt kInhaber{95.f, 712.f}, kThekenplatz{95.f, 520.f};
/** So breit ist ein Mensch (Radius seiner Kapsel) mit etwas Luft. */
constexpr float kMensch = 38.f;

/** Echte Laeden zum Hineingehen. Der Kiosk bleibt ein Kiosk, die Wagen stehen am Strassenrand. */
inline bool Begehbar(EShop Art) { return Art != EShop::Auto && Art != EShop::Kiosk; }
/** Steht jemand drin? Luft ist der Abstand zur Tuerlinie, ab dem es zaehlt. */
inline bool Drin(FOrt P, float Luft = 0.f) { return P.X > kLinks - kRand && P.X < kRechts + kRand && P.Y > Luft && P.Y < kHinten + kRand; }

// ---------------------------------------------------------------- Aussparung im Haus
/** Der Blumenladen auf dem Friedhof ist ein eigenes kleines Haus: Mitte ab Blockmitte und Groesse auf dem Plan. Vorn bleibt es bei -1950. */
constexpr struct { float X, Y, W, D; } kHofladen{2165.f, -1495.f, 970.f, 910.f};
/** Schneidet den Laden aus dem Erdgeschoss: aus einer Wandkiste werden Obergeschoss, Rueckteil, beide Seiten und die Streifen neben der Glasfront.
    TuerX und WandY liegen auf dem Plan, Mass ist der oertliche Massstab der Stadt, Boden die Hoehe des Ladenbodens. */
inline std::vector<FTeil> Aussparung(const FTeil& Haus, float TuerX, float Mass, float Boden)
{
	std::vector<FTeil> T; const float X0 = Haus.X - Haus.W * .5f, X1 = Haus.X + Haus.W * .5f, Y0 = Haus.Y - Haus.D * .5f, Y1 = Haus.Y + Haus.D * .5f;
	const float L = std::max(X0, TuerX + (kLinks - kRand) / Mass), R = std::min(X1, TuerX + (kRechts + kRand) / Mass), H = Y0 + (kHinten + kRand) / Mass, Oben = Boden + kHoch + kRand, V = Y0 + (kVorn - 1.f) / Mass;
	const auto Nimm = [&T, &Haus](float XA, float XB, float YA, float YB, float ZA, float ZB) { if (XB - XA > .5f && YB - YA > .5f && ZB - ZA > .5f) { FTeil N = Haus; N.X = (XA + XB) * .5f; N.Y = (YA + YB) * .5f; N.Z = ZA; N.W = XB - XA; N.D = YB - YA; N.H = ZB - ZA; T.push_back(N); } };
	Nimm(X0, X1, Y0, Y1, Oben, Haus.Z + Haus.H); Nimm(X0, X1, H, Y1, Haus.Z, Oben); Nimm(X0, L, Y0, H, Haus.Z, Oben); Nimm(R, X1, Y0, H, Haus.Z, Oben);
	Nimm(L, TuerX - kGlasHalb / Mass, Y0, V, Haus.Z, Oben); Nimm(TuerX + kGlasHalb / Mass, R, Y0, V, Haus.Z, Oben); return T;
}
/** Was vorn fest ist: beide Fensterseiten und der Sturz ueber der Tuer. */
inline std::vector<FKasten> Front()
{
	return {{-kFrontHalb, -kTuerHalb, -kFrontTief, 0.f, 0.f, kHoch + kRand}, {kTuerHalb, kFrontHalb, -kFrontTief, 0.f, 0.f, kHoch + kRand}, {-kTuerHalb, kTuerHalb, -kFrontTief, 0.f, kTuerHoch, kHoch + kRand}};
}

// ---------------------------------------------------------------- Einrichtung
/** Modell SM_Laden_<Modell>. Dreh: wohin es blickt, 0 = +X (steht an der linken Wand), 180 = rechte Wand, -90 = Rueckwand. Tief und Breit: Grundriss, 0 = nichts im Weg. */
struct FMoebel { const char* Modell; float X, Y, Dreh, Tief, Breit, Hoch; };
/** Aussehen je Art: Stoffe fuer Wand, Sockel und Boden aus calloway_einrichten.py. */
struct FAussehen { const char* Wand; const char* Sockel; const char* Boden; };
inline FAussehen Aussehen(EShop Art)
{
	switch (Art)
	{
	case EShop::Schuhe: return {"Wandblau", "Taefelholz", "Dielen"};
	case EShop::Herren: return {"Tapete", "Taefelholz", "Dielen"};
	case EShop::Hut: return {"Wandrot", "Taefelholz", "Dielen"};
	case EShop::Barbier: return {"Weisswand", "Kachelgruen", "Kachel"};
	case EShop::Waffen: return {"Decke", "Taefelholz", "Dielen"};
	case EShop::Apotheke: return {"Weisswand", "Kachelwand", "Kachel"};
	case EShop::Blumen: return {"Weisswand", "Kachelgruen", "Kachel"};
	case EShop::Schmuck: return {"Wandblau", "Taefelholz", "Dielen"};
	default: return {"Decke", "Taefelholz", "Dielen"};
	}
}
/** Regale links stehen in zwei Feldern von je drei Metern. */
constexpr float kFeld = 300.f, kFeldA = 285.f, kFeldB = 595.f;
/** Wo die Ware in ihrem Regal steht: Abstand zur Wand, Hoehe, Preisschild (Abstand, Hoehe) und wo der Kaeufer steht. */
struct FRegal { const char* A; const char* B; float Tief, Weit, Hoch, SchildWeit, SchildHoch, Davor; };
inline FRegal Regal(EShop Art)
{
	switch (Art)
	{
	case EShop::Schuhe: return {"Schuhregal", "Schuhregal", 42.f, 25.f, 106.f, 43.f, 101.f, 106.f};
	case EShop::Herren: return {"Kleiderwand", "Kleiderwand", 42.f, 27.f, 196.f, 43.f, 50.f, 108.f};
	case EShop::Hut: return {"Hutwand", "Hutwand", 42.f, 24.f, 124.f, 43.f, 97.f, 106.f};
	case EShop::Waffen: return {"Waffenwand", "Munitionsregal", 42.f, 14.f, 104.f, 43.f, 57.f, 106.f};
	case EShop::Apotheke: return {"Apothekenregal", "Apothekenregal", 42.f, 26.f, 106.f, 43.f, 101.f, 106.f};
	case EShop::Blumen: return {"Blumenstand", "Blumenstand", 74.f, 34.f, 62.f, 75.f, 26.f, 132.f};
	case EShop::Barbier: return {"Friseurplatz", "Friseurplatz", 34.f, 34.f, 88.f, 35.f, 84.f, 212.f};
	case EShop::Schmuck: return {"Schmucktheke", "", 64.f, 40.f, 121.f, 65.f, 112.f, 122.f};
	default: return {"Kuchentheke", "", 64.f, 40.f, 121.f, 65.f, 112.f, 122.f};
	}
}
/** Rueckwand hinter der Theke. */
inline const char* Rueckwand(EShop Art) { return Art == EShop::Essen ? "Flaschenregal" : Art == EShop::Apotheke ? "Apothekenregal" : Art == EShop::Barbier || Art == EShop::Blumen ? "Tiegelregal" : "Lagerregal"; }
inline std::vector<FMoebel> Moebel(EShop Art)
{
	if (!Begehbar(Art)) return {};
	const FRegal R = Regal(Art); std::vector<FMoebel> M = {{"Theke", 95.f, (kThekeVorn + kThekeHinten) * .5f, -90.f, kThekeHinten - kThekeVorn, 490.f, kThekeHoch}, {Rueckwand(Art), 95.f, kHinten, -90.f, 0.f, 0.f, 0.f}};
	M.push_back({R.A, kLinks, kFeldA, 0.f, R.Tief, kFeld, 220.f}); if (*R.B) M.push_back({R.B, kLinks, kFeldB, 0.f, R.Tief, kFeld, 220.f});
	const auto Rechts = [&M](const char* Was, float Y, float Tief, float Breit, float Hoch) { M.push_back({Was, kRechts, Y, 180.f, Tief, Breit, Hoch}); };
	if (Art == EShop::Schuhe || Art == EShop::Herren || Art == EShop::Hut || Art == EShop::Waffen || Art == EShop::Schmuck) M.push_back({"Teppich", -95.f, 355.f, 0.f, 0.f, 0.f, 0.f});
	switch (Art)
	{
	case EShop::Schuhe: Rechts("Standspiegel", 170.f, 40.f, 80.f, 190.f); Rechts("Sitzbank", 345.f, 62.f, 170.f, 48.f); break;
	case EShop::Herren: Rechts("Standspiegel", 170.f, 40.f, 80.f, 190.f); Rechts("Kleiderstaender", 345.f, 66.f, 180.f, 150.f); break;
	case EShop::Hut: Rechts("Standspiegel", 170.f, 40.f, 80.f, 190.f); Rechts("Huttisch", 345.f, 80.f, 170.f, 110.f); break;
	case EShop::Barbier: M.push_back({"Friseurstuhl", kLinks + 122.f, kFeldA, 180.f, 74.f, 66.f, 120.f}); M.push_back({"Friseurstuhl", kLinks + 122.f, kFeldB, 180.f, 74.f, 66.f, 120.f}); Rechts("Sitzbank", 290.f, 62.f, 170.f, 48.f); break;
	case EShop::Schmuck: Rechts("Standspiegel", 170.f, 40.f, 80.f, 190.f); Rechts("Sitzbank", 345.f, 62.f, 170.f, 48.f); break;
	case EShop::Waffen: Rechts("Waffenvitrine", 300.f, 62.f, 240.f, 100.f); break;
	case EShop::Apotheke: Rechts("Apothekenregal", 300.f, 42.f, 300.f, 220.f); break;
	case EShop::Blumen: Rechts("Blumenstand", 300.f, 74.f, 300.f, 130.f); break;
	default: for (const FOrt& T : {FOrt{272.f, 200.f}, FOrt{272.f, 408.f}, FOrt{-405.f, 632.f}}) M.push_back({"Esstisch", T.X, T.Y, 0.f, 72.f, 72.f, 76.f});
		M.push_back({"Esstuhl", 272.f, 141.f, 90.f, 43.f, 43.f, 90.f}); M.push_back({"Esstuhl", 272.f, 349.f, 90.f, 43.f, 43.f, 90.f}); M.push_back({"Esstuhl", -405.f, 691.f, -90.f, 43.f, 43.f, 90.f}); break;
	}
	return M;
}
/** Grundriss eines Moebels. An den Waenden liegt der Ursprung an der Wand, sonst in der Mitte. */
inline FKasten Grundriss(const FMoebel& M)
{
	const float B = M.Breit * .5f, T = M.Tief;
	if (M.X <= kLinks) return {M.X, M.X + T, M.Y - B, M.Y + B, 0.f, M.Hoch};
	if (M.X >= kRechts) return {M.X - T, M.X, M.Y - B, M.Y + B, 0.f, M.Hoch};
	if (M.Dreh == -90.f) return {M.X - B, M.X + B, M.Y - T * .5f, M.Y + T * .5f, 0.f, M.Hoch};
	return {M.X - T * .5f, M.X + T * .5f, M.Y - B, M.Y + B, 0.f, M.Hoch};
}
/** Alles, wogegen man laeuft: Moebel, Halbtuer an der Theke, die Podeste hinter den Schaufenstern. Ware und Kamera stoeren sich nicht daran. */
inline std::vector<FKasten> Hindernisse(EShop Art)
{
	std::vector<FKasten> K; for (const FMoebel& M : Moebel(Art)) if (M.Tief > 0.f) K.push_back(Grundriss(M));
	K.push_back({kThekeLinks, kThekeLinks + 8.f, kThekeHinten, kHinten, 0.f, 100.f}); K.push_back({-kGlasHalb, -92.f, kVorn, 78.f, 0.f, 46.f}); K.push_back({92.f, kGlasHalb, kVorn, 78.f, 0.f, 46.f}); return K;
}
inline bool Frei(const std::vector<FKasten>& K, FOrt P, float Radius = kMensch)
{
	if (P.Y < kVorn + Radius ? std::abs(P.X) > kTuerHalb - Radius : P.X < kLinks + Radius || P.X > kRechts - Radius || P.Y > kHinten - Radius) return false;
	return std::none_of(K.begin(), K.end(), [P, Radius](const FKasten& C) { const float X = P.X - std::clamp(P.X, C.X0, C.X1), Y = P.Y - std::clamp(P.Y, C.Y0, C.Y1); return X * X + Y * Y < Radius * Radius; });
}

// ---------------------------------------------------------------- Waren
/** Modell der Ware. Eigen: aus Tools/laeden_bauen.py (SM_Laden_...), sonst SM_<Modell>. Fach: dieser Stoff bekommt die Farbe der Ware. Neig und Dreh: Lage im Regal, Tiefer: rutscht so weit nach unten. */
struct FWare { std::string Modell; const char* Fach = ""; float Neig = 0.f, Dreh = 0.f, Tiefer = 0.f; };
inline FWare Ware(const FGood& G)
{
	const auto Ist = [&G](std::initializer_list<const char*> L) { return std::any_of(L.begin(), L.end(), [&G](const char* S) { return G.Id == S; }); };
	switch (G.Kind)
	{
	case EGood::Schuhe: return {G.Id == "stiefelette" ? "Laden_Stiefel" : "Laden_Schuhe", "Schuhleder", 0.f, 24.f};
	case EGood::Hut: return {G.Id == "melone" ? "Hut_Melone" : G.Id == "zylinder" ? "Hut_Zylinder" : G.Id == "strohhut" ? "Hut_Stroh" : "Hut_Fedora", "Filz", 0.f, 18.f};
	case EGood::Anzug: return {G.Id == "pelzkragen" ? "Laden_Mantel" : G.Id == "frack" || G.Id == "smoking" ? "Laden_Smoking" : G.Id == "tweed" ? "Laden_Weste" : "Laden_Sakko", "Stoff", 0.f, 0.f};
	case EGood::Waffe: { const std::string W = G.Ref == "revolver" ? "Revolver" : G.Ref == "flinte" ? "Flinte" : G.Ref == "karabiner" ? "Karabiner" : G.Ref == "trommel" ? "Trommel" : G.Ref == "fluester" ? "Fluester" : "Pistole"; return {"Waffe_" + W, "", 90.f, 90.f, W == "Revolver" || W == "Fluester" || W == "Pistole" ? -22.f : 0.f}; }
	case EGood::Munition: return {"Laden_Munition", "", 0.f, 0.f};
	case EGood::Schmuck: return {Ist({"armbanduhr", "taschenuhr", "chronograph"}) ? "Laden_Uhr" : G.Id == "siegelring" ? "Laden_Ring" : "Laden_Nadel", "Stahl", 0.f, 0.f};
	case EGood::Dienst: if (Ist({"veilchen"})) return {"Laden_Veilchen"}; if (Ist({"rosen"})) return {"Laden_Rosen"}; if (Ist({"orchidee"})) return {"Laden_Orchidee"}; return {};
	default: break;
	}
	if (Ist({"hustenbonbons"})) return {"Laden_Bonbons"};
	if (Ist({"verbandskasten"})) return {"Laden_Verband"};
	if (Ist({"espresso", "mokka", "zimtkaffee"})) return {"Laden_Tasse", "", 0.f, 20.f};
	if (Ist({"tagessuppe", "erbsensuppe", "krabbensuppe", "gulasch"})) return {"Laden_Suppe", "", 0.f, 20.f};
	if (Ist({"bockwurst"})) return {"Laden_Wurst", "", 0.f, 20.f};
	if (Ist({"fischbroetchen", "raeucheraal"})) return {"Laden_Fisch", "", 0.f, 20.f};
	if (Ist({"sahnetorte"})) return {"Laden_Torte"};
	if (Ist({"zimtschnecke", "mandelgebaeck", "pralinen", "puffer"})) return {"Laden_Gebaeck", "", 0.f, 20.f};
	if (Ist({"hauswein", "spaetlese", "jahrgangswein", "champagner"})) return {"Laden_Wein"};
	if (Ist({"popcorn"})) return {"Laden_Popcorn"};
	if (Ist({"kola", "limonade", "gurkenwasser"})) return {"Laden_Flasche"};
	if (Ist({"pausensekt", "tonic", "kinderpunsch"})) return {"Laden_Glas"};
	if (Ist({"mandeln", "salznuesse", "eiskonfekt", "kaesenachos"})) return {"Laden_Tuete"};
	if (Ist({"zuckerwatte"})) return {"Laden_Zuckerwatte"};
	if (Ist({"jasmintee", "schichtkaffee"})) return {"Laden_Tasse", "", 0.f, 20.f};
	if (Ist({"bratwurst"})) return {"Laden_Wurst", "", 0.f, 20.f};
	if (Ist({"reiskuchen", "pfannkuchen"})) return {"Laden_Gebaeck", "", 0.f, 20.f};
	if (Ist({"lachshappen"})) return {"Laden_Fisch", "", 0.f, 20.f};
	return {"Laden_Gericht", "", 0.f, 20.f};
}
/** Platz einer Ware im Laden. Gut: Nummer in Goods(). Blick: Richtung, in die sie schaut. Steh: von hier aus greift man zu. Schild: Preisschild. */
struct FPlatz { int Gut = -1; float X = 0.f, Y = 0.f, Z = 0.f, Blick = 0.f; FOrt Steh; float SchildX = 0.f, SchildY = 0.f, SchildZ = 0.f; };
inline std::vector<FPlatz> Plaetze(const FShop& S)
{
	std::vector<FPlatz> P; if (!Begehbar(S.Kind)) return P;
	// Waffen haengen im ersten Feld, Munition liegt im zweiten. Sonst wird gleichmaessig auf beide Felder verteilt.
	std::vector<int> A, B; const FRegal R = Regal(S.Kind); const size_t Halb = !*R.B || S.Kind == EShop::Barbier ? S.Goods.size() : S.Goods.size() <= 3 ? S.Goods.size() : (S.Goods.size() + 1) / 2;
	for (size_t I = 0; I < S.Goods.size(); ++I) { const int G = S.Goods[I]; const bool bZwei = S.Kind == EShop::Waffen ? Goods()[static_cast<size_t>(G)].Kind != EGood::Waffe : I >= Halb; (bZwei ? B : A).push_back(G); }
	for (const std::vector<int>* L : {&A, &B}) for (size_t I = 0; I < L->size(); ++I)
	{
		const float N = static_cast<float>(L->size()), Y = (L == &A ? kFeldA : kFeldB) + ((static_cast<float>(I) + .5f) / N - .5f) * 276.f; const bool bMunition = S.Kind == EShop::Waffen && L == &B;
		P.push_back({(*L)[I], kLinks + (bMunition ? 26.f : R.Weit), Y, bMunition ? 106.f : R.Hoch, 0.f, {kLinks + R.Davor, Y}, kLinks + R.SchildWeit, Y, bMunition ? 101.f : R.SchildHoch});
	}
	return P;
}
/** Welche Ware sieht er gerade an? Er muss davor stehen, bei zwei nahen entscheidet der Blick (Einheitsvektor). -1: keine. */
inline int Naechste(const std::vector<FPlatz>& P, FOrt Ich, FOrt Blick)
{
	int Best = -1; float Klein = 1e9f;
	for (size_t I = 0; I < P.size(); ++I)
	{
		const float DX = P[I].X - Ich.X, DY = P[I].Y - Ich.Y, Weit = std::hypot(DX, DY), Greif = std::hypot(P[I].Steh.X - P[I].X, P[I].Steh.Y - P[I].Y) + 48.f; if (Weit > Greif || Weit < 1.f) continue;
		const float Hin = (DX * Blick.X + DY * Blick.Y) / Weit; if (Hin < .25f) continue;
		const float Wert = Weit + 130.f * (1.f - Hin); if (Wert < Klein) { Klein = Wert; Best = static_cast<int>(I); }
	}
	return Best;
}
inline bool AnTheke(FOrt P) { return P.X > kThekeLinks - 20.f && P.X < kRechts && P.Y > kThekeVorn - 125.f && P.Y < kThekeVorn; }

// ---------------------------------------------------------------- Kunden
/** Kunde: geht zwischen A und B hin und her und schaut sich an, was dort steht. bSitzt: sitzt bei A am Tisch und schaut zu SiehA. */
struct FGast { FOrt A, SiehA, B, SiehB; bool bSitzt = false; };
inline std::vector<FGast> Gaeste(EShop Art)
{
	switch (Art)
	{
	case EShop::Essen: return {{{272.f, 259.f}, {272.f, 200.f}, {}, {}, true}, {{-405.f, 573.f}, {-405.f, 632.f}, {}, {}, true}};
	case EShop::Barbier: return {{{200.f, 160.f}, {-60.f, 300.f}, {200.f, 430.f}, {95.f, 700.f}}};
	case EShop::Blumen: return {{{200.f, 250.f}, {340.f, 250.f}, {200.f, 400.f}, {340.f, 380.f}}};
	default: return {{{218.f, 180.f}, {340.f, 180.f}, {218.f, 430.f}, {340.f, 380.f}}, {{-300.f, 700.f}, {-500.f, 700.f}, {-230.f, 640.f}, {95.f, 700.f}}};
	}
}

// ---------------------------------------------------------------- Wege
/** Naechstes Stueck Weg von Von nach Nach, ohne durch die Glasfront zu laufen: erst vor die Tuer, dann hindurch. */
inline FOrt Weg(FOrt Von, FOrt Nach)
{
	const bool bRein = Drin(Nach), bDurch = bRein ? Drin(Von, kVorn + 42.f) : !Drin(Von, -kFrontTief - 34.f); if (bDurch) return Nach;
	// Steht er schon in der Tuer oder gerade davor, geht er hindurch, sonst erst gerade vor die Tuer
	const bool bSchwelle = std::abs(Von.X) < kTuerHalb && Von.Y > -kFrontTief - 34.f && Von.Y < kVorn + 42.f; if (bSchwelle || std::abs(Von.X) < 26.f) return {0.f, bRein ? kVorn + 95.f : -kFrontTief - 95.f};
	return {0.f, bRein ? -kFrontTief - 60.f : kVorn + 65.f};
}
/** Hier warten die Leibwaechter, solange der Boss einkauft: links und rechts neben der Tuer, mit dem Ruecken zur Wand. */
inline FOrt Posten(int I) { return {(I % 2 ? 1.f : -1.f) * (135.f + 80.f * static_cast<float>(I / 2)), -kFrontTief - 62.f}; }
/** Tuerfluegel: 0 zu, 1 offen. Wer naeher als zwei Meter kommt, dem geht sie auf. */
inline bool TuerAuf(FOrt P, float Weit = 215.f) { return std::hypot(P.X, std::max(0.f, std::abs(P.Y + 10.f) - 10.f)) < Weit; }
}
