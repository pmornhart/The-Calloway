#include "CallowayStadtbild.h"
#include "CallowayCore.h"
#include "CallowayLage.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace calloway
{
namespace
{
	/** Eigener kleiner Zufall, damit die Reihenfolge in CallowayCity.cpp gleich bleibt und alle Tueren stehen, wo sie standen. */
	struct FWurf
	{
		uint32_t S;
		explicit FWurf(unsigned Z) : S(Z * 2654435761u + 0x9E3779B9u) {}
		float operator()() { S ^= S << 13u; S ^= S >> 17u; S ^= S << 5u; return static_cast<float>(S >> 8u) / 16777216.f; }
		float operator()(float A, float B) { return A + (B - A) * (*this)(); }
	};
	const FWandart Arten[kWandarten] = {
		{'A', 260.f, .56f, 1.f, 1.f, 1.f}, {'B', 190.f, .72f, 1.f, 1.f, 1.f}, {'C', 320.f, .5f, 1.f, 1.f, 1.f},      // die drei alten: Ziegelbraun, Beton, Sandstein
		{'A', 260.f, .56f, 1.35f, .74f, .62f}, {'A', 260.f, .56f, .62f, .66f, .74f}, {'C', 320.f, .5f, 1.28f, 1.2f, 1.02f}, {'C', 320.f, .5f, .62f, .80f, .74f}, {'B', 190.f, .72f, 1.25f, 1.08f, .86f},
		{'D', 230.f, .5f, 1.f, 1.f, 1.f}, {'D', 230.f, .5f, .72f, .70f, .72f},                                      // Klinker
		{'E', 210.f, .58f, 1.f, 1.f, 1.f}, {'E', 210.f, .58f, .70f, .78f, .92f},                                    // heller Kalkstein mit Pfeilern
		{'F', 170.f, .66f, 1.f, 1.f, 1.f}, {'F', 170.f, .66f, .9f, 1.2f, 1.25f}};                                   // dunkles Art deco mit Messinglisenen
	void Nimm(std::vector<FTeil>& T, ETeil F, float X, float Y, float Z, float W, float D, float H, int Art = 0, float Dreh = 0.f, float Neigung = 0.f) { T.push_back({F, X, Y, Z, W, D, H, Art, Dreh, Neigung}); }
	/** Gesims um eine Dachkante */
	void Kante(std::vector<FTeil>& T, float X, float Y, float Z, float W, float D, float Dick = 60.f) { Nimm(T, ETeil::Stein, X, Y, Z, W + Dick, D + Dick, Dick); }
}

const FWandart& Wandart(int Art) { return Arten[std::clamp(Art, 0, kWandarten - 1)]; }
int WandartFuer(const std::string& Bezirk, unsigned Zufall)
{
	struct FWahl { const char* Id; int A[5]; };
	static const FWahl Wahl[] = {{"altstadt", {0, 3, 8, 5, 9}}, {"theater", {0, 10, 3, 12, 5}}, {"hafen", {9, 4, 1, 8, 0}}, {"bahnhof", {1, 9, 4, 10, 8}}, {"galerie", {2, 5, 10, 6, 3}}, {"casino", {10, 12, 13, 5, 2}},
		{"kanal", {3, 8, 6, 0, 5}}, {"speicher", {8, 9, 3, 0, 8}}, {"oper", {10, 2, 5, 11, 12}}, {"kessel", {9, 4, 1, 8, 4}}, {"villen", {5, 2, 6, 10, 3}}, {"turm", {1, 12, 11, 13, 7}}};
	FWurf R(Zufall ^ 0x51ab3u); R(); for (const FWahl& W : Wahl) if (Bezirk == W.Id) return W.A[static_cast<int>(R() * 4.999f)];
	return 0;
}

FHausform Haus(const std::string& Bezirk, float X, float Y, float W, float D, float H, int Art, bool bVilla, unsigned Zufall)
{
	FHausform F{{}, H, true}; std::vector<FTeil>& T = F.Teile; FWurf R(Zufall); R(); R(); const float Boden = 16.f;
	if (H <= 3200.f)
	{
		Nimm(T, ETeil::Wand, X, Y, Boden, W, D, H, Art); Kante(T, X, Y, H, W, D);
		const bool bAlt = Bezirk == "altstadt" || Bezirk == "speicher" || Bezirk == "kanal" || Bezirk == "theater"; const float Los = R(), Oben = H + 40.f; const float Wuerfel = R(); const bool bLaengs = W > D * 1.4f || (D <= W * 1.4f && Wuerfel < .5f); // bei langen Zeilen laeuft der First laengs
		const auto Dach = [&](ETeil Teil, float Hoch) { F.bFlach = false; if (bLaengs) Nimm(T, Teil, X, Y, Oben, W + 90.f, D + 90.f, Hoch); else Nimm(T, Teil, X, Y, Oben, D + 90.f, W + 90.f, Hoch, 0, 90.f); };
		if (bVilla) { Dach(Los < .55f ? ETeil::Walm : ETeil::Sattel, R(430.f, 620.f)); if (R() < .4f) { Nimm(T, ETeil::Wand, X + (R() < .5f ? -1.f : 1.f) * (W * .5f - 190.f), Y, Boden, 420.f, D + 160.f, H + 260.f, Art); Nimm(T, ETeil::Spitze, T.back().X, Y, H + 260.f, 480.f, 480.f, 520.f); } }
		else if (bAlt && Los < .42f) Dach(ETeil::Sattel, R(620.f, 980.f));
		else if (Los < (bAlt ? .74f : .24f)) Dach(ETeil::Mansarde, R(420.f, 640.f));
		else if (Los > .86f)
		{
			// Eckturm mit Kuppel oder Spitze zur Kreuzung
			const float S = R(620.f, 820.f), EX = X + (R() < .5f ? -1.f : 1.f) * (W - S) * .5f, EY = Y + (R() < .5f ? -1.f : 1.f) * (D - S) * .5f, Mehr = R(380.f, 760.f);
			Nimm(T, ETeil::Wand, EX, EY, H, S - 20.f, S - 20.f, Mehr, Art); Kante(T, EX, EY, H + Mehr - 30.f, S, S, 50.f); Nimm(T, R() < .5f ? ETeil::Kuppel : ETeil::Spitze, EX, EY, H + Mehr, S * .96f, S * .96f, S * R(.8f, 1.3f)); F.bFlach = false;
		}
		else if (Los > .66f && H > 1200.f) { const float Mehr = 350.f * std::floor(R(1.f, 3.9f)); Nimm(T, ETeil::Wand, X, Y, H, W * .72f, D * .72f, Mehr, Art); Kante(T, X, Y, H + Mehr, W * .72f, D * .72f, 44.f); F.bFlach = false; }
		return F;
	}
	// Turm: voller Sockel, darueber Stufen, oben eine Krone. Welche, entscheidet der Zufall.
	const float Sockel = std::clamp(H * R(.30f, .55f), 3200.f, 6400.f), Los = R(); F.Flachdach = Sockel;
	Nimm(T, ETeil::Wand, X, Y, Boden, W, D, Sockel, Art); Kante(T, X, Y, Sockel, W, D, 80.f);
	float Z = Sockel, WW = W, DD = D; const int Stufen = H > 9000.f ? 3 : H > 5200.f ? 2 : 1; const float Rest = std::max(H * 1.12f - Sockel, 900.f), Eng = Los < .3f ? .88f : .76f; const float Schief = H > 5200.f && Los > .8f ? (R() < .5f ? -1.f : 1.f) * W * .10f : 0.f;
	for (int I = 0; I < Stufen; ++I)
	{
		WW *= Eng; DD *= Eng; const float Hoch = Rest * (Stufen == 1 ? 1.f : Stufen == 2 ? (I ? .38f : .62f) : I == 0 ? .46f : I == 1 ? .32f : .22f);
		Nimm(T, ETeil::Wand, X + Schief, Y, Z, WW, DD, Hoch, Art); Z += Hoch; Kante(T, X + Schief, Y, Z, WW, DD, 60.f);
	}
	Z += 60.f; const float Oben = std::min(WW, DD), Wahl = R(); const bool bLang = std::max(WW, DD) > Oben * 1.4f; const float KW = bLang ? Oben : WW, KD = bLang ? Oben : DD; // Kronen bleiben auch auf langen Haeusern rund
	if (Wahl < .34f) { const float Hoch = Oben * R(1.3f, 2.1f); Nimm(T, ETeil::Krone, X + Schief, Y, Z, KW * .92f, KD * .92f, Hoch); Z += Hoch; }
	else if (Wahl < .54f) { const float Hoch = Oben * R(1.2f, 2.1f); Nimm(T, ETeil::Spitze, X + Schief, Y, Z, KW * .9f, KD * .9f, Hoch); Z += Hoch; }
	else if (Wahl < .68f) { const float Hoch = Oben * R(.55f, .8f); Nimm(T, ETeil::Kuppel, X + Schief, Y, Z, KW * .9f, KD * .9f, Hoch); Z += Hoch; }
	else if (Wahl < .80f) { const float Hoch = Oben * R(.35f, .5f); Nimm(T, ETeil::Walm, X + Schief, Y, Z, WW + 60.f, DD + 60.f, Hoch); Z += Hoch; }
	else { Nimm(T, ETeil::Stein, X + Schief, Y, Z, WW * .4f, DD * .5f, 420.f); const float Mast = R(900.f, 2200.f); Nimm(T, ETeil::Rund, X + Schief, Y, Z + 420.f, 46.f, 46.f, Mast); Z += 420.f + Mast; }
	if (Z > 7000.f) Nimm(T, ETeil::Rotlicht, X + Schief, Y, Z, 60.f, 60.f, 60.f);
	return F;
}

FHausform Wahrzeichen(const std::string& Ort, float X, float Y, float W, float D, float H, int Art, unsigned Zufall)
{
	FHausform F{{}, H, true}; std::vector<FTeil>& T = F.Teile; FWurf R(Zufall ^ 77u); R(); R(); const float Boden = 16.f;
	const auto Ist = [&Ort](std::initializer_list<const char*> L) { return std::any_of(L.begin(), L.end(), [&Ort](const char* S) { return Ort == S; }); };
	if (Ort == "penthouse")
	{
		F.Flachdach = 5200.f; Nimm(T, ETeil::Wand, X, Y, Boden, W, D, 5200.f, 13); Kante(T, X, Y, 5200.f, W, D, 90.f);
		const float Hs[] = {5600.f, 4600.f, 3600.f}; float Z = 5200.f, Q = 1.f; for (const float Hoch : Hs) { Q *= .74f; Nimm(T, ETeil::Wand, X, Y, Z, W * Q, D * Q, Hoch, 13); Z += Hoch; Kante(T, X, Y, Z, W * Q, D * Q, 70.f); }
		Nimm(T, ETeil::Krone, X, Y, Z + 60.f, W * Q * .9f, D * Q * .9f, 3400.f); Nimm(T, ETeil::Rotlicht, X, Y, Z + 3460.f, 80.f, 80.f, 80.f); return F;
	}
	if (Ort == "leuchtturm")
	{
		F.Flachdach = 700.f; F.bFlach = false; Nimm(T, ETeil::Wand, X, Y, Boden, W, D, 700.f, Art); Kante(T, X, Y, 700.f, W, D, 70.f);
		Nimm(T, ETeil::Rund, X, Y, 740.f, 1100.f, 1100.f, 1500.f); Nimm(T, ETeil::Rund, X, Y, 2240.f, 940.f, 940.f, 1900.f); Nimm(T, ETeil::Rund, X, Y, 4140.f, 1250.f, 1250.f, 60.f); Nimm(T, ETeil::Lampe, X, Y, 4200.f, 420.f, 420.f, 420.f); Nimm(T, ETeil::Kuppel, X, Y, 4640.f, 820.f, 820.f, 560.f); return F;
	}
	Nimm(T, ETeil::Wand, X, Y, Boden, W, D, H, Art); Nimm(T, ETeil::Stein, X, Y, H, W + 90.f, D + 90.f, 80.f);
	if (Ist({"kapelle", "friedhof"})) { F.bFlach = false; const float Q = std::min(860.f, W * .36f), Z = Q * 1.977f, V = Y - D * .5f + Q * .558f; Nimm(T, ETeil::Sattel, X, Y, H + 60.f, W + 90.f, D + 90.f, std::min(1500.f, W * .7f)); Nimm(T, ETeil::Wand, X, V, H, Q, Q, Z, Art); Nimm(T, ETeil::Spitze, X, V, H + Z, Q * 1.047f, Q * 1.047f, Q * 2.442f); }
	else if (Ist({"sternwarte", "oper", "theater", "bank", "boerse", "zollamt", "auktion", "museum", "botschaft"})) { F.bFlach = false; Nimm(T, ETeil::Stein, X, Y, H + 80.f, W * .5f, D * .6f, 420.f); Nimm(T, ETeil::Kuppel, X, Y, H + 500.f, D * .52f, D * .52f, D * .42f); }
	else if (Ist({"kraftwerk", "stahlwerk", "werft"})) for (int I = 0; I < 3; ++I) { const float KX = X + (static_cast<float>(I) - 1.f) * W * .28f, Hoch = 3400.f + R(0.f, 1400.f); Nimm(T, ETeil::Rund, KX, Y + D * .2f, H, 420.f, 420.f, Hoch); Nimm(T, ETeil::Rotlicht, KX, Y + D * .2f, H + Hoch, 70.f, 70.f, 50.f); }
	else if (Ist({"casino", "club", "hotel", "grandhotel", "bahnhof", "kino"})) { F.bFlach = false; Nimm(T, ETeil::Wand, X, Y, H, W * .55f, D * .6f, 1400.f, Art); Kante(T, X, Y, H + 1400.f, W * .55f, D * .6f, 70.f); Nimm(T, ETeil::Krone, X, Y, H + 1460.f, D * .34f, D * .34f, 1200.f); }
	else if (R() < .4f) { F.bFlach = false; Nimm(T, ETeil::Mansarde, X, Y, H + 60.f, W + 80.f, D + 80.f, R(480.f, 700.f)); }
	return F;
}

std::vector<FTeil> Ferne()
{
	std::vector<FTeil> T; FWurf R(1933u); R(); R(); const float HX = static_cast<float>(kCellsX) * kCellMeters * 50.f, HY = static_cast<float>(kCellsY) * kCellMeters * 50.f;
	// Hochhaeuser am West- und Nordufer, zur Mitte hin hoeher, in drei Reihen hintereinander
	for (int Ufer = 0; Ufer < 2; ++Ufer)
	{
		const float Halb = (Ufer ? HX : HY) * 1.65f, Weg = (Ufer ? HY : HX) + 95000.f;
		for (int Reihe = 0; Reihe < 3; ++Reihe) for (float A = -Halb; A < Halb; A += R(4200.f, 7600.f))
		{
			const float Mitte = std::exp(-A * A / (Halb * Halb * .16f)) + .55f * std::exp(-(A - Halb * .62f) * (A - Halb * .62f) / (Halb * Halb * .02f)), Quer = -(Weg + static_cast<float>(Reihe) * 16000.f + R(0.f, 7000.f)), B = R(2600.f, 5200.f), Q = R();
			const float Hoch = 1600.f + R(0.f, 2600.f) + Mitte * Q * Q * (12000.f + static_cast<float>(Reihe) * 5500.f), X = Ufer ? A : Quer, Y = Ufer ? Quer : A;
			Nimm(T, ETeil::Fern, X, Y, -300.f, B, B * R(.7f, 1.1f), Hoch + 300.f);
			if (Hoch > 6000.f) { const float Mehr = Hoch * R(.14f, .34f); Nimm(T, ETeil::Fern, X, Y, Hoch, B * .62f, B * .62f, Mehr); const float Los = R(); if (Los < .5f) Nimm(T, Los < .22f ? ETeil::Krone : ETeil::Spitze, X, Y, Hoch + Mehr, B * .56f, B * .56f, B * R(.8f, 1.7f)); if (Hoch > 9000.f) Nimm(T, ETeil::Rotlicht, X, Y, Hoch + Mehr + (Los < .5f ? B * 1.2f : 0.f), 170.f, 170.f, 170.f); }
		}
	}
	// Suedufer: flache Haeuserzeile. Osten: Frachter auf Reede.
	for (float A = -HX * 1.2f; A < HX * 1.2f; A += R(5200.f, 12000.f)) { const float B = R(3000.f, 8000.f); Nimm(T, ETeil::Fern, A, HY + 105000.f + R(0.f, 26000.f), -300.f, B, 3000.f, 300.f + R(900.f, 2600.f)); }
	for (int I = 0; I < 4; ++I)
	{
		const float X = HX + 34000.f + R(0.f, 60000.f), Y = -HY + static_cast<float>(I) * HY * .62f + R(0.f, 9000.f); // Frachter mit Bruecke, Schornstein und Lichterkette
		Nimm(T, ETeil::FernStein, X, Y, -350.f, 1900.f, 13000.f, 1150.f); Nimm(T, ETeil::Fern, X, Y + 4300.f, 800.f, 1600.f, 1700.f, 1500.f); Nimm(T, ETeil::FernStein, X, Y + 5000.f, 2300.f, 420.f, 420.f, 700.f); for (const float M : {-3600.f, 400.f}) Nimm(T, ETeil::FernStein, X, Y + M, 800.f, 110.f, 110.f, 2300.f); for (int K = 0; K < 7; ++K) Nimm(T, ETeil::Lampe, X - 960.f, Y - 5600.f + static_cast<float>(K) * 1500.f, 830.f, 50.f, 50.f, 50.f);
	}
	// Haengebruecke vom Westrand hinueber, mit Lichtern auf den Seilen
	FPoint West{-1.e9f, 0.f}; for (const FPoint& P : Kueste()) if (P.X < 0.f && std::fabs(P.Y) < 60.f && P.X > West.X) West = P;
	const float X0 = West.X * 100.f + 900.f, X1 = X0 - 94000.f, By = 0.f, Deck = 2600.f, Spitze = 11500.f, P0 = X0 - 24000.f, P1 = X1 + 24000.f;
	Nimm(T, ETeil::FernStein, (X0 + X1) * .5f, By, Deck, X0 - X1, 1700.f, 260.f); Nimm(T, ETeil::FernStein, X0 - 600.f, By, -350.f, 1300.f, 2100.f, Deck + 480.f); // Widerlager am Ufer
	for (const float P : {P0, P1}) { for (const float K : {-1.f, 1.f}) Nimm(T, ETeil::FernStein, P, By + K * 900.f, -400.f, 620.f, 420.f, Spitze + 400.f); for (const float Z : {6000.f, 8600.f, 11000.f}) Nimm(T, ETeil::FernStein, P, By, Z, 480.f, 2100.f, 420.f); Nimm(T, ETeil::Rotlicht, P, By, Spitze + 40.f, 200.f, 200.f, 200.f); }
	const auto Seil = [&](float A, float B, float ZA, float ZB, float Durch)
	{
		const int N = 14; const auto Hoehe = [&](float Q) { return ZA + (ZB - ZA) * Q - Durch * 4.f * Q * (1.f - Q); };
		for (int I = 0; I < N; ++I)
		{
			const float Q0 = static_cast<float>(I) / N, Q1 = static_cast<float>(I + 1) / N, XA = A + (B - A) * Q0, XB = A + (B - A) * Q1, Za = Hoehe(Q0), Zb = Hoehe(Q1), Lang = std::hypot(XB - XA, Zb - Za);
			for (const float K : {-1.f, 1.f}) { Nimm(T, ETeil::FernStein, (XA + XB) * .5f, By + K * 880.f, (Za + Zb) * .5f, Lang + 40.f, 70.f, 70.f, 0, 0.f, std::atan2(Zb - Za, XB - XA) * 57.29578f); if (Zb > Deck + 500.f) Nimm(T, ETeil::FernStein, XB, By + K * 880.f, Deck, 26.f, 26.f, Zb - Deck); }
			Nimm(T, ETeil::Lampe, XB, By, Zb + 60.f, 90.f, 90.f, 90.f);
		}
	};
	Seil(P0, P1, Spitze, Spitze, Spitze - Deck - 700.f); Seil(X0, P0, Deck + 250.f, Spitze, 900.f); Seil(P1, X1, Spitze, Deck + 250.f, 900.f);
	return T;
}

std::vector<FTeil> Hafenbauten()
{
	std::vector<FTeil> T; FWurf R(1934u); R(); R();
	const auto Kran = [&](float X, float Y, float S, bool bQuer)
	{
		// Portal, Turm, Ausleger ueber das Wasser
		const auto Stueck = [&](float A, float B, float Z, float W, float D, float H) { if (bQuer) Nimm(T, ETeil::FernStein, X + B, Y + A, Z, D, W, H); else Nimm(T, ETeil::FernStein, X + A, Y + B, Z, W, D, H); };
		for (const float K : {-1.f, 1.f}) for (const float M : {-1.f, 1.f}) Stueck(M * 420.f * S, K * 700.f * S, 0.f, 120.f, 120.f, 2900.f * S);
		Stueck(0.f, 0.f, 2900.f * S, 1100.f * S, 1700.f * S, 260.f); Stueck(0.f, 0.f, 3100.f * S, 260.f, 260.f, 1500.f * S); Stueck(-900.f * S, 0.f, 4000.f * S, 5200.f * S, 170.f, 190.f); Stueck(300.f * S, 0.f, 3160.f * S, 520.f, 420.f, 460.f); Nimm(T, ETeil::Rotlicht, X, Y, 4600.f * S, 110.f, 110.f, 110.f);
	};
	const auto Frachter = [&](float X, float Y, float Lang)
	{
		Nimm(T, ETeil::FernStein, X, Y, -350.f, 1900.f, Lang, 1050.f); Nimm(T, ETeil::FernStein, X, Y - Lang * .5f - 300.f, -350.f, 1000.f, 700.f, 1180.f); Nimm(T, ETeil::Stein, X, Y + Lang * .30f, 700.f, 1500.f, 1500.f, 1300.f); Nimm(T, ETeil::Stein, X, Y + Lang * .30f - 250.f, 2000.f, 1000.f, 700.f, 380.f);
		Nimm(T, ETeil::Rund, X, Y + Lang * .39f, 2000.f, 420.f, 420.f, 800.f); for (const float M : {-.26f, .05f}) { Nimm(T, ETeil::Rund, X, Y + Lang * M, 700.f, 90.f, 90.f, 2000.f); Nimm(T, ETeil::Stein, X, Y + Lang * (M - .1f), 700.f, 1100.f, 1100.f, 130.f); } for (int K = 0; K < 7; ++K) Nimm(T, ETeil::Lampe, X - 940.f, Y - Lang * .42f + static_cast<float>(K) * Lang * .12f, 720.f, 45.f, 45.f, 45.f);
	};
	// Auf jedem Pier ein Lagerhaus mit Satteldach, ein Kran am Kopf und Stapel aus Kisten
	int Nr = 0; for (const FPier& P : Piers())
	{
		const bool bOst = P.Fuss.X > 1200.f; const float X = bOst ? 140000.f : P.Fuss.X * 100.f, Y = bOst ? P.Fuss.Y * 100.f : -108000.f, W = bOst ? 5200.f : 2100.f, D = bOst ? 2100.f : 5200.f, H = 700.f + R(0.f, 350.f); const int Art = Nr % 3 == 0 ? 8 : Nr % 3 == 1 ? 9 : 4;
		Nimm(T, ETeil::Wand, X, Y, 0.f, W, D, H, Art); Kante(T, X, Y, H, W, D); Nimm(T, ETeil::Sattel, X, Y, H + 40.f, 5290.f, 2190.f, 520.f, 0, bOst ? 0.f : 90.f);
		const float KX = P.Kopf.X * 100.f, KY = P.Kopf.Y * 100.f; Kran(bOst ? KX - 1900.f : KX, bOst ? KY : KY + 1900.f, .82f + R(0.f, .25f), bOst);
		for (int I = 0; I < 7; ++I) { const float A = R(-1.f, 1.f) * 900.f, B = (I < 3 ? 900.f + R(0.f, 500.f) : 3500.f + R(0.f, 500.f)), S = R(150.f, 260.f); Nimm(T, ETeil::Stein, bOst ? KX - B : KX + A, bOst ? KY + A : KY + B, 0.f, S, S, S * R(.7f, 1.6f), 0, R(-14.f, 14.f)); }
		++Nr;
	}
	Frachter(11800.f, -112500.f, 11500.f); Frachter(28200.f, -113000.f, 13000.f); return T;
}
}
