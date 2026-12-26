#include "CallowayKarte.h"
#include <algorithm>
#include <cmath>

namespace calloway
{
namespace
{
	using EArt = FKartenform::EArt;
	constexpr float kGrad = 3.14159265f / 180.f;
	constexpr uint32_t kWasser = 0x102C39FFu, kUfer = 0x2F6273FFu, kStrasse = 0x6A655DFFu, kAllee = 0x978B75FFu, kWeg = 0x3FB2FFFFu, kWegRand = 0x0B3A5CFFu, kGold = 0xE0A63AFFu, kRot = 0xE5263FFFu, kWeiss = 0xF6EFE3FFu, kDunkel = 0x131217FFu;
	uint32_t Hell(uint32_t F, float Q)
	{
		uint32_t R = 0; for (const int S : {24, 16, 8}) { const float V = std::clamp(static_cast<float>((F >> S) & 255u) * Q, 0.f, 255.f); R |= static_cast<uint32_t>(V) << S; } return R | (F & 255u);
	}
	/** Grundton der Blocks je Bezirk, damit man sie auseinanderhaelt */
	uint32_t Ton(const std::string& Id)
	{
		struct FTonwahl { const char* Id; uint32_t F; };
		static const FTonwahl T[] = {{"altstadt", 0x3A2E2AFFu}, {"theater", 0x3A2833FFu}, {"hafen", 0x24343DFFu}, {"bahnhof", 0x32323AFFu}, {"galerie", 0x353142FFu}, {"casino", 0x3E2A2BFFu}, {"kanal", 0x26383AFFu}, {"speicher", 0x3B2F27FFu}, {"oper", 0x36303AFFu}, {"kessel", 0x33312DFFu}, {"villen", 0x2A3A2CFFu}, {"turm", 0x293243FFu}};
		for (const FTonwahl& W : T) if (Id == W.Id) return W.F;
		return 0x2E2E34FFu;
	}
	struct FMaler
	{
		const FKartenblick& B; std::vector<FKartenform>& Aus; float C, S;
		FMaler(const FKartenblick& Blick, std::vector<FKartenform>& Ziel) : B(Blick), Aus(Ziel), C(std::cos(Blick.Dreh * kGrad)), S(std::sin(Blick.Dreh * kGrad)) {}
		FPoint Bild(FPoint P) const { const float X = (P.X - B.Mitte.X) * B.Mass, Y = (P.Y - B.Mitte.Y) * B.Mass; return {B.Breite * .5f + X * C - Y * S, B.Hoehe * .5f + X * S + Y * C}; }
		bool Sichtbar(FPoint Q, float Rand) const { return Q.X > -Rand && Q.Y > -Rand && Q.X < B.Breite + Rand && Q.Y < B.Hoehe + Rand; }
		void Strich(float X, float Y, float X2, float Y2, float Dick, uint32_t F) { Aus.push_back({EArt::Linie, X, Y, X2, Y2, Dick, 0.f, F, {}}); }
		void Kreis(FPoint P, float R, uint32_t F) { Aus.push_back({EArt::Kreis, P.X, P.Y, R, R, 0.f, 0.f, F, {}}); }
		/** Rechteck in Metern */
		void Feld(FPoint Mitte, float W, float H, uint32_t F) { const FPoint Q = Bild(Mitte); if (Sichtbar(Q, (W + H) * .5f * B.Mass)) Aus.push_back({EArt::Feld, Q.X, Q.Y, W * B.Mass, H * B.Mass, 0.f, B.Dreh, F, {}}); }
		/** Zeichen in einem runden Feld: 0 Laden, 1 Club, 2 Haus, 3 Geschaeft, 4 Ziel, 5 Wagen */
		void Zeichen(FPoint Q, float R, int Art, uint32_t Grund, uint32_t Vorn)
		{
			Kreis(Q, R + 1.4f, 0x0A0A0DD8u); Kreis(Q, R, Grund); const float U = R / 10.f, D = std::max(1.3f, 1.7f * U);
			const auto L = [&](float X, float Y, float X2, float Y2) { Strich(Q.X + X * U, Q.Y + Y * U, Q.X + X2 * U, Q.Y + Y2 * U, D, Vorn); };
			switch (Art)
			{
			case 0: L(-4, -2, 4, -2); L(4, -2, 5, 5); L(5, 5, -5, 5); L(-5, 5, -4, -2); L(-2, -2, -1.5f, -5); L(-1.5f, -5, 1.5f, -5); L(1.5f, -5, 2, -2); break;             // Tasche
			case 1: L(-2.5f, 4, -2.5f, -5); L(-2.5f, -5, 4, -6); L(4, -6, 4, 3); Kreis({Q.X - 4.f * U, Q.Y + 4.f * U}, 2.1f * U, Vorn); Kreis({Q.X + 2.5f * U, Q.Y + 3.f * U}, 2.1f * U, Vorn); break; // Noten
			case 2: L(-6, 0, 0, -6); L(0, -6, 6, 0); L(-4, -1, -4, 5); L(4, -1, 4, 5); L(-4, 5, 4, 5); L(0, 5, 0, 1.5f); break;                                                  // Haus
			case 3: L(-4, 5, -4, -5); L(-4, -5, 0, 1); L(0, 1, 4, -5); L(4, -5, 4, 5); break;                                                                                    // M wie Mark
			case 4: L(-3, 6, -3, -6); L(-3, -6, 5, -3.4f); L(5, -3.4f, -3, -.6f); L(-3, -4, 3, -3.4f); L(-3, -2.6f, 3, -3.2f); break;                                             // Flagge
			default: L(-6, 2, 6, 2); L(-6, 2, -5, -1); L(-5, -1, -2.5f, -4); L(-2.5f, -4, 2.5f, -4); L(2.5f, -4, 4, -1); L(4, -1, 6, 2); Kreis({Q.X - 3.4f * U, Q.Y + 3.4f * U}, 1.9f * U, Vorn); Kreis({Q.X + 3.4f * U, Q.Y + 3.4f * U}, 1.9f * U, Vorn); break; // Wagen
			}
		}
	};
}

float WegMeter(const std::vector<FPoint>& Weg)
{
	float M = 0.f; for (size_t I = 1; I < Weg.size(); ++I) M += std::hypot(Weg[I].X - Weg[I - 1].X, Weg[I].Y - Weg[I - 1].Y); return M;
}

std::vector<FKartenform> Karte(const FGame& Spiel, const FKartenblick& B)
{
	std::vector<FKartenform> Aus; Aus.reserve(1400); FMaler M(B, Aus); const float HX = kCellsX * kCellMeters * .5f, HY = kCellsY * kCellMeters * .5f, Block = kCellMeters - 20.f; const bool bNah = B.Mass > .55f;
	Aus.push_back({EArt::Feld, B.Breite * .5f, B.Hoehe * .5f, B.Breite, B.Hoehe, 0.f, 0.f, kWasser, {}});
	// Das andere Ufer und die Bruecke nach Westen, dann die Stadt mit heller Uferkante
	M.Feld({-HX - 1400.f, 0.f}, 900.f, HY * 4.f, 0x1B2024FFu); M.Feld({0.f, -HY - 1400.f}, HX * 4.f, 900.f, 0x1B2024FFu); M.Feld({-HX - 480.f, 0.f}, 960.f, bNah ? 17.f : 24.f, kStrasse);
	const float Rand = bNah ? 3.f : 14.f; M.Feld({0.f, 0.f}, HX * 2.f + 40.f + Rand, HY * 2.f + 40.f + Rand, kUfer); M.Feld({0.f, 0.f}, HX * 2.f + 28.f, HY * 2.f + 28.f, kStrasse);
	// Die grossen Alleen zwischen den Bezirken sind heller, das hilft beim Zurechtfinden
	for (int I = 1; I < kCellsX / 8; ++I) M.Feld({static_cast<float>(I - kCellsX / 16) * 8.f * kCellMeters, 0.f}, 21.f, HY * 2.f + 20.f, kAllee);
	for (int I = 1; I < kCellsY / 8; ++I) M.Feld({0.f, (static_cast<float>(I) - kCellsY / 16.f) * 8.f * kCellMeters}, HX * 2.f + 20.f, 21.f, kAllee);
	const float Weit = std::hypot(B.Breite, B.Hoehe) * .5f / B.Mass + kCellMeters;
	const auto Feldnr = [](float V, int N) { return std::clamp(static_cast<int>(std::floor(V / kCellMeters + static_cast<float>(N) * .5f)), 0, N - 1); };
	const int X0 = Feldnr(B.Mitte.X - Weit, kCellsX), X1 = Feldnr(B.Mitte.X + Weit, kCellsX), Y0 = Feldnr(B.Mitte.Y - Weit, kCellsY), Y1 = Feldnr(B.Mitte.Y + Weit, kCellsY);
	std::vector<int> Ort(static_cast<size_t>(kCellsX * kCellsY), -1); for (int L = 0; L < kLocations; ++L) { const FLocation& O = Locations()[static_cast<size_t>(L)]; Ort[static_cast<size_t>(O.CellY * kCellsX + O.CellX)] = L; }
	const auto Mitte = [](int X, int Y) { return FPoint{(static_cast<float>(X) + .5f - kCellsX * .5f) * kCellMeters, (static_cast<float>(Y) + .5f - kCellsY * .5f) * kCellMeters}; };
	for (int Y = Y0; Y <= Y1; ++Y) for (int X = X0; X <= X1; ++X)
	{
		const int D = DistrictAt(X, Y), L = Ort[static_cast<size_t>(Y * kCellsX + X)]; const std::string& Id = Districts()[static_cast<size_t>(D)].Id; uint32_t F = Ton(Id); const FPoint P = Mitte(X, Y);
		if (Spiel.OwnsDistrict(D)) F = Id == "villen" ? 0x54502BFFu : 0x57401FFFu;
		if (D == B.Bezirk) F = Hell(F, 1.45f);
		M.Feld(P, Block, Block, F);
		if (!bNah) { if (L >= 0) M.Feld(P, 40.f, 34.f, Hell(F, Spiel.Businesses.count(L) ? 2.6f : 1.7f)); continue; }
		if (L >= 0) { M.Feld({P.X, P.Y + 3.f}, 53.f, 45.f, Hell(F, 1.6f)); continue; }
		const bool bVilla = Id == "villen"; for (int I = 0; I < 4; ++I) M.Feld({P.X + (I % 2 ? 14.5f : -14.5f), P.Y + (I / 2 ? 14.5f : -14.5f)}, bVilla ? 15.f : 25.f, bVilla ? 13.f : 25.f, Hell(F, 1.22f + .1f * static_cast<float>((X * 3 + Y * 5 + I * 7) % 4)));
	}
	// Weg zum Ziel
	for (const int Lage : {0, 1}) for (size_t I = 1; I < B.Weg.size(); ++I)
	{
		const FPoint P = M.Bild(B.Weg[I - 1]), Q = M.Bild(B.Weg[I]); const float Dick = bNah ? 7.f : 3.4f; M.Strich(P.X, P.Y, Q.X, Q.Y, Lage ? Dick : Dick + 3.f, Lage ? kWeg : kWegRand);
		if (Lage && bNah && M.Sichtbar(Q, 10.f)) M.Kreis(Q, Dick * .5f, kWeg);
	}
	// Orte: im Navi mit Zeichen, im Ueberblick klein
	const float R = bNah ? 9.f : B.Mass > .2f ? 6.5f : 4.2f; const uint32_t Laden = 0x1E8C7DFFu, Lila = 0x7A3AA0FFu, Blau = 0x33597FFFu;
	const auto Setze = [&](FPoint P, int Art, uint32_t Grund, uint32_t Vorn) { const FPoint Q = M.Bild(P); if (M.Sichtbar(Q, R * 2.f)) M.Zeichen(Q, R, Art, Grund, Vorn); };
	for (int I = 0; I < static_cast<int>(Hideouts().size()); ++I) Setze(HideoutDoor(I), 2, Spiel.Owns(Hideouts()[static_cast<size_t>(I)].Id) ? kGold : Blau, Spiel.Owns(Hideouts()[static_cast<size_t>(I)].Id) ? kDunkel : kWeiss);
	for (int I = 0; I < static_cast<int>(Shops().size()); ++I) Setze(ShopDoor(I), Shops()[static_cast<size_t>(I)].Kind == EShop::Auto ? 5 : 0, Laden, kWeiss);
	for (int I = 0; I < static_cast<int>(Estates().size()); ++I) Setze(EstateDoor(I), Estates()[static_cast<size_t>(I)].Club ? 1 : 2, Spiel.Holds(I) ? kGold : Lila, Spiel.Holds(I) ? kDunkel : kWeiss);
	for (const auto& G : Spiel.Businesses) Setze(Doorstep(G.first), 3, kGold, kDunkel);
	if (B.bNamen) for (int Y = 0; Y < kCellsY / 8; ++Y) for (int X = 0; X < kCellsX / 8; ++X)
	{
		const FPoint Q = M.Bild({(static_cast<float>(X) - 1.5f) * 8.f * kCellMeters, (static_cast<float>(Y) - 1.f) * 8.f * kCellMeters - (B.Mass < .2f ? 235.f : 0.f)}); const std::string& Name = Districts()[static_cast<size_t>(DistrictAt(X * 8 + 4, Y * 8 + 4))].Name; const float Gross = B.Mass < .2f ? 8.f : 12.f;
		if (!M.Sichtbar(Q, 60.f)) continue;
		for (const FPoint& V : {FPoint{1.f, 1.f}, FPoint{-1.f, 0.f}, FPoint{0.f, -1.f}}) Aus.push_back({EArt::Text, Q.X + V.X, Q.Y + V.Y, 0.f, 0.f, Gross, 0.f, 0x0A0A0DE0u, Name});
		Aus.push_back({EArt::Text, Q.X, Q.Y, 0.f, 0.f, Gross, 0.f, kWeiss, Name});
	}
	if (B.bZiel)
	{
		// Liegt das Ziel ausserhalb, klebt die Flagge am Rand in seiner Richtung
		FPoint Q = M.Bild(B.Ziel); const float G = bNah ? 11.f : 7.5f, HB = B.Breite * .5f - G - 4.f, HH = B.Hoehe * .5f - G - 4.f, DX = Q.X - B.Breite * .5f, DY = Q.Y - B.Hoehe * .5f, K = std::max(std::fabs(DX) / HB, std::fabs(DY) / HH);
		if (K > 1.f) Q = {B.Breite * .5f + DX / K, B.Hoehe * .5f + DY / K};
		M.Zeichen(Q, G, 4, kRot, kWeiss);
	}
	// Der Boss: Pfeil in Blickrichtung
	const FPoint Q = M.Bild(B.Ich); const float W = (B.Blick + B.Dreh) * kGrad, CW = std::cos(W), SW = std::sin(W);
	for (const int Lage : {0, 1})
	{
		const float U = (bNah ? 1.f : .72f) * (Lage ? 1.f : 1.32f), V = Lage ? 0.f : -.6f; const uint32_t F = Lage ? kWeiss : kDunkel; const auto P = [&](float X, float Y) { X = X * U + V; Y *= U; return FPoint{Q.X + X * CW - Y * SW, Q.Y + X * SW + Y * CW}; };
const FPoint Spitze = P(11.f, 0.f), Links = P(-7.f, -7.f), Rechts = P(-7.f, 7.f), Kerbe = P(-3.6f, 0.f); const float Dick = 2.4f * U;
		for (int I = 0; I <= 6; ++I) { const float A = static_cast<float>(I) / 6.f; for (const FPoint& E : {Links, Rechts}) M.Strich(Spitze.X, Spitze.Y, E.X + (Kerbe.X - E.X) * A, E.Y + (Kerbe.Y - E.Y) * A, Dick, F); }
		for (const FPoint& E : {Links, Rechts}) { M.Strich(Kerbe.X, Kerbe.Y, E.X, E.Y, Dick, F); M.Kreis(E, Dick * .5f, F); } M.Kreis(Spitze, Dick * .5f, F);
	}
	return Aus;
}
}
