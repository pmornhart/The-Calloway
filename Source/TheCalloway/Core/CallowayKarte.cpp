#include "CallowayKarte.h"
#include "CallowayBruecke.h"
#include "CallowayLage.h"
#include <algorithm>
#include <cmath>

namespace calloway
{
namespace
{
	using EArt = FKartenform::EArt;
	constexpr float kGrad = 3.14159265f / 180.f;
	constexpr uint32_t kWasser = 0x102C39FFu, kUfer = 0x2F6273FFu, kStrasse = 0x6A655DFFu, kWeg = 0x3FB2FFFFu, kWegRand = 0x0B3A5CFFu, kGold = 0xE0A63AFFu, kRot = 0xE5263FFFu, kWeiss = 0xF6EFE3FFu, kDunkel = 0x131217FFu;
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

void Einpassen(FKartenblick& B)
{
	B.Mass = std::clamp(B.Mass, B.Hoehe / kUebersicht, 1.6f); const float X = kBildMeter * .5f - B.Breite * .5f / B.Mass, Y = kBildMeter * .5f - B.Hoehe * .5f / B.Mass;
	B.Mitte = {std::clamp(B.Mitte.X, kBildX - std::max(X, 0.f), kBildX + std::max(X, 0.f)), std::clamp(B.Mitte.Y, kBildY - std::max(Y, 0.f), kBildY + std::max(Y, 0.f))};
}
FPoint Aufgedeckt(const FKartenblick& B, float X, float Y)
{
	const float C = std::cos(B.Dreh * kGrad), S = std::sin(B.Dreh * kGrad), U = (X - B.Breite * .5f) / B.Mass, V = (Y - B.Hoehe * .5f) / B.Mass; return {B.Mitte.X + U * C + V * S, B.Mitte.Y - U * S + V * C};
}

std::vector<FKartenform> Karte(const FGame& Spiel, const FKartenblick& B)
{
	std::vector<FKartenform> Aus; Aus.reserve(1400); FMaler M(B, Aus); const bool bNah = B.Mass > .55f, bZeichen = B.Mass > .26f;
	Aus.push_back({EArt::Feld, B.Breite * .5f, B.Hoehe * .5f, B.Breite, B.Hoehe, 0.f, 0.f, B.bBild ? 0x07111AFFu : kWasser, {}});
	const FPoint Bild = M.Bild({kBildX, kBildY}); if (B.bBild) Aus.push_back({EArt::Bild, Bild.X, Bild.Y, kBildMeter * B.Mass, kBildMeter * B.Mass, 0.f, B.Dreh, kWeiss, B.Mass > .3f ? "Karte_Stadt" : "Karte_Plan"});
	else
	{
		// Ersatz ohne Bilder: Uferlinie, Bloecke und Strassen aus denselben Daten
		const auto Stueck = [&](FPoint P, float W, float H, uint32_t F) { const FLage L = Lage(P); const FPoint Q = M.Bild(L.Ort); if (M.Sichtbar(Q, (W + H) * .7f * B.Mass)) Aus.push_back({EArt::Feld, Q.X, Q.Y, W * L.Mass * B.Mass, H * L.Mass * B.Mass, 0.f, B.Dreh + L.Dreh, F, {}}); };
		for (int Y = 0; Y < kCellsY; ++Y) for (int X = 0; X < kCellsX; ++X) if (Steht(X, Y)) Stueck(Feldmitte(X, Y), kCellMeters + 22.f, kCellMeters + 22.f, kStrasse);
		for (int Y = 0; Y < kCellsY; ++Y) for (int X = 0; X < kCellsX; ++X) if (Steht(X, Y)) Stueck(Feldmitte(X, Y), kCellMeters - 20.f, kCellMeters - 20.f, calloway::Block(X, Y) == EBlock::Park ? 0x24452EFFu : Ton(Districts()[static_cast<size_t>(DistrictAt(X, Y))].Id));
		const std::vector<FPoint>& U = Kueste(); for (size_t I = 0; I < U.size(); ++I) { const FPoint P = M.Bild(U[I]), Q = M.Bild(U[(I + 1) % U.size()]); if (M.Sichtbar(P, 60.f)) M.Strich(P.X, P.Y, Q.X, Q.Y, 1.6f, kUfer); }
	}
	// Westbruecke: liegt ueber dem Wasser und fehlt deshalb im gemalten Plan. In Stuecken, damit am Bildrand nichts haengt
	for (const auto& [Breite, F] : {std::pair<float, uint32_t>{24.f, 0xB4452CFFu}, {15.f, 0x9A8F80FFu}}) for (float S = 0.f; S < bruecke::kEnde - 1.f; S += bruecke::kEnde / 12.f)
	{
		const FPoint P = M.Bild(bruecke::Punkt(S, 0.f)), Q = M.Bild(bruecke::Punkt(S + bruecke::kEnde / 12.f, 0.f)); if (M.Sichtbar(P, 90.f) || M.Sichtbar(Q, 90.f)) M.Strich(P.X, P.Y, Q.X, Q.Y, std::max(Breite * B.Mass, Breite < 20.f ? 1.6f : 3.6f), F);
	}
	// Weg zum Ziel: breiter Schein, dunkler Rand, helle Mitte
	const float Dick = bNah ? 7.f : bZeichen ? 5.f : 3.2f; struct FStrich { float Breite; uint32_t F; };
	for (const FStrich& L : {FStrich{Dick * 2.9f, 0x3FB2FF2Eu}, FStrich{Dick + 3.f, kWegRand}, FStrich{Dick, kWeg}, FStrich{Dick * .34f, 0xD6F1FFFFu}}) for (size_t I = 1; I < B.Weg.size(); ++I)
	{
		const FPoint P = M.Bild(B.Weg[I - 1]), Q = M.Bild(B.Weg[I]); if (!M.Sichtbar(P, 90.f) && !M.Sichtbar(Q, 90.f)) continue;
		M.Strich(P.X, P.Y, Q.X, Q.Y, L.Breite, L.F); if (L.Breite <= Dick + 3.f && L.Breite > 2.f) M.Kreis(Q, L.Breite * .5f, L.F);
	}
	// Orte: nah mit Zeichen, im Ueberblick nur Punkte, damit nichts uebereinander liegt
	const float R = bNah ? 9.f : 7.f; const uint32_t Laden = 0x1E8C7DFFu, Lila = 0x7A3AA0FFu, Blau = 0x33597FFFu;
	const auto Setze = [&](FPoint P, int Art, uint32_t Grund, uint32_t Vorn) { const FPoint Q = M.Bild(Lage(P).Ort); if (!M.Sichtbar(Q, R * 2.f)) return; if (bZeichen) { M.Zeichen(Q, R, Art, Grund, Vorn); return; } const bool bMein = Grund == kGold; M.Kreis(Q, bMein ? 4.4f : 3.2f, 0x05070BE0u); M.Kreis(Q, bMein ? 3.2f : 2.1f, bMein ? 0xFFD27AFFu : Hell(Grund, 1.6f)); };
	for (int I = 0; I < static_cast<int>(Hideouts().size()); ++I) Setze(HideoutDoor(I), 2, Spiel.Owns(Hideouts()[static_cast<size_t>(I)].Id) ? kGold : Blau, Spiel.Owns(Hideouts()[static_cast<size_t>(I)].Id) ? kDunkel : kWeiss);
	for (int I = 0; I < static_cast<int>(Shops().size()); ++I) Setze(ShopDoor(I), Shops()[static_cast<size_t>(I)].Kind == EShop::Auto ? 5 : 0, Laden, kWeiss);
	for (int I = 0; I < static_cast<int>(Estates().size()); ++I) Setze(EstateDoor(I), Estates()[static_cast<size_t>(I)].Club ? 1 : 2, Spiel.Holds(I) ? kGold : Lila, Spiel.Holds(I) ? kDunkel : kWeiss);
	for (const auto& G : Spiel.Businesses) Setze(Doorstep(G.first), 3, kGold, kDunkel);
	if (B.bNamen) for (int Y = 0; Y < kCellsY / 8; ++Y) for (int X = 0; X < kCellsX / 8; ++X)
	{
		// Grossbuchstaben mit Luft dazwischen wie auf einem alten Stadtplan, eigene Bezirke in Gold
		const int Nr = DistrictAt(X * 8 + 4, Y * 8 + 4); const auto& Teil = kLageplan[X + Y * kViertelX]; const FPoint Q = M.Bild({Teil[0], Teil[1] - (bZeichen ? 0.f : 60.f)}); if (!M.Sichtbar(Q, 90.f)) continue;
		const std::string& Name = Districts()[static_cast<size_t>(Nr)].Name; std::vector<std::string> Zeichen;
		for (size_t I = 0; I < Name.size();) { const size_t N = (static_cast<unsigned char>(Name[I]) & 0xE0u) == 0xC0u ? 2 : 1; std::string C = Name.substr(I, N); if (N == 1 && C[0] >= 'a' && C[0] <= 'z') C[0] = static_cast<char>(C[0] - 32); else if (C == "\303\244") C = "\303\204"; else if (C == "\303\266") C = "\303\226"; else if (C == "\303\274") C = "\303\234"; Zeichen.push_back(C); I += N; }
		const float Gross = bNah ? 13.f : B.Mass > .2f ? 11.f : 7.f, Platz = B.Mass * 8.f * kCellMeters * .9f; const uint32_t F = Spiel.OwnsDistrict(Nr) ? 0xFFD27AFFu : Nr == B.Bezirk ? kWeiss : 0xE9DCC4E6u;
		// Passt der Name nicht in seinen Bezirk, steht er ohne Luft und lange Namen in zwei Zeilen, sonst laufen die Nachbarn ineinander
		const size_t Laenge = Zeichen.size(); const bool bEng = B.Mass <= .2f || static_cast<float>(Laenge) * Gross * 1.6f > Platz; const size_t Schnitt = !bEng || Laenge < 9 ? 0 : Name.size() > 7 && Name.compare(Name.size() - 7, 7, "viertel") == 0 ? Laenge - 7 : Name.size() > 5 && Name.compare(Name.size() - 5, 5, "stadt") == 0 ? Laenge - 5 : 0;
		std::string Zeile[2]; for (size_t I = 0; I < Laenge; ++I) { std::string& Z = Zeile[Schnitt && I >= Schnitt ? 1 : 0]; Z += (Z.empty() || bEng ? "" : "\342\200\211") + Zeichen[I]; }
		if (Schnitt) Zeile[0] += "-";
		for (int Z = 0; Z < (Schnitt ? 2 : 1); ++Z)
		{
			const float Hoch = Schnitt ? (static_cast<float>(Z) - .5f) * Gross * 1.3f : 0.f;
			for (const FPoint& V : {FPoint{1.2f, 1.2f}, FPoint{-1.2f, 0.f}, FPoint{0.f, -1.2f}, FPoint{0.f, 1.6f}}) Aus.push_back({EArt::Text, Q.X + V.X, Q.Y + Hoch + V.Y, 0.f, 0.f, Gross, 0.f, 0x05070BD0u, Zeile[Z]});
			Aus.push_back({EArt::Text, Q.X, Q.Y + Hoch, 0.f, 0.f, Gross, 0.f, F, Zeile[Z]});
		}
	}
	if (B.bNamen)
	{
		// Gegenden ohne eigenen Bezirk, kleiner und leiser
		struct FName { float X, Y; const char* Text; }; const float Gross = bNah ? 11.f : B.Mass > .2f ? 9.f : 5.6f; for (const FName& N : {FName{540.f, 2170.f, "KAP HALDEN"}, FName{300.f, -1010.f, "HALDENBERG"}, FName{745.f, -905.f, "HALDENSEE"}, FName{1500.f, 270.f, "HALDENER BUCHT"}, FName{700.f, 1640.f, "KAPBUCHT"}})
		{
			const FPoint Q = M.Bild({N.X, N.Y}); if (!M.Sichtbar(Q, 90.f)) continue;
			for (const FPoint& V : {FPoint{1.f, 1.f}, FPoint{-1.f, 0.f}, FPoint{0.f, -1.f}}) Aus.push_back({EArt::Text, Q.X + V.X, Q.Y + V.Y, 0.f, 0.f, Gross, 0.f, 0x05070BD0u, N.Text});
			Aus.push_back({EArt::Text, Q.X, Q.Y, 0.f, 0.f, Gross, 0.f, 0xC9D6D0D0u, N.Text});
		}
	}
	if (B.bZiel)
	{
		// Liegt das Ziel ausserhalb, klebt die Flagge am Rand in seiner Richtung
		FPoint Q = M.Bild(B.Ziel); const float G = bNah ? 11.f : 7.5f, HB = B.Breite * .5f - G - 4.f, HH = B.Hoehe * .5f - G - 4.f, DX = Q.X - B.Breite * .5f, DY = Q.Y - B.Hoehe * .5f, K = std::max(std::fabs(DX) / HB, std::fabs(DY) / HH);
		if (K > 1.f) Q = {B.Breite * .5f + DX / K, B.Hoehe * .5f + DY / K};
		for (const float Schein : {2.1f, 1.6f}) M.Kreis(Q, G * Schein, 0xE0A63A3Cu); // goldener Schein, damit man das Ziel sofort findet
		M.Zeichen(Q, G, 4, kRot, kWeiss);
	}
	if (B.bKompass)
	{
		// Rote Nadel nach Norden, helle nach Sueden
		const FPoint K{B.Breite - 27.f, 27.f}; M.Kreis(K, 15.5f, 0xB98A3CFFu); M.Kreis(K, 14.f, 0x0B0D12F2u); const float NX = M.S, NY = -M.C;
		for (const float V : {1.f, -1.f}) for (int I = -2; I <= 2; ++I) { const float Q = static_cast<float>(I) * 1.3f; M.Strich(K.X - NY * Q, K.Y + NX * Q, K.X + NX * 11.f * V, K.Y + NY * 11.f * V, 1.6f, V > 0.f ? kRot : 0xCFC4B2FFu); }
		M.Kreis(K, 1.8f, kGold);
	}
	// Der Boss: Pfeil in Blickrichtung auf weichem Schein
	{ const FPoint Hier = M.Bild(B.Ich); for (const float G : {20.f, 15.f}) M.Kreis(Hier, G * (bNah ? 1.f : .7f), 0x3FB2FF30u); }
	const FPoint Q = M.Bild(B.Ich); const float W = (B.Blick + B.Dreh) * kGrad, CW = std::cos(W), SW = std::sin(W);
	for (const int Lage : {0, 1})
	{
		const float U = (bNah ? 1.f : .72f) * (Lage ? 1.f : 1.32f), V = Lage ? 0.f : -.6f; const uint32_t F = Lage ? kWeiss : kDunkel; const auto P = [&](float X, float Y) { X = X * U + V; Y *= U; return FPoint{Q.X + X * CW - Y * SW, Q.Y + X * SW + Y * CW}; };
		const FPoint Spitze = P(11.f, 0.f), Links = P(-7.f, -7.f), Rechts = P(-7.f, 7.f), Kerbe = P(-3.6f, 0.f); const float Stift = 2.4f * U;
		for (int I = 0; I <= 6; ++I) { const float A = static_cast<float>(I) / 6.f; for (const FPoint& E : {Links, Rechts}) M.Strich(Spitze.X, Spitze.Y, E.X + (Kerbe.X - E.X) * A, E.Y + (Kerbe.Y - E.Y) * A, Stift, F); }
		for (const FPoint& E : {Links, Rechts}) { M.Strich(Kerbe.X, Kerbe.Y, E.X, E.Y, Stift, F); M.Kreis(E, Stift * .5f, F); } M.Kreis(Spitze, Stift * .5f, F);
	}
	return Aus;
}
}
