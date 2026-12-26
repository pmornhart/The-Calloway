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

const FOrtmodell& Ortmodell(ETeil Form)
{
	static const FOrtmodell M[kOrtmodelle] = {{"Hochofen", 34, 28, 46}, {"Winderhitzer", 28, 11, 34}, {"Schlot", 6, 6, 56}, {"Kuehlturm", 32, 32, 42}, {"Kesselhaus", 26, 20, 32}, {"Foerderband", 34, 4, 22}, {"Schiff", 46, 16, 21}, {"Portalkran", 30, 40, 36}, {"Bahnhalle", 42, 43, 20},
		{"Uhrturm", 10, 10, 34}, {"Portikus", 28, 5, 17}, {"Buehnenhaus", 30, 22, 20}, {"Lichtfront", 38, 4, 26}, {"Sternwarte", 22, 22, 18}, {"Schrott", 40, 30, 18}, {"Zelt", 46, 40, 24}, {"Tribuene", 48, 22, 24}};
	return M[std::clamp(static_cast<int>(Form) - static_cast<int>(ETeil::Hochofen), 0, kOrtmodelle - 1)];
}
/** Rueckt die Aufbauten eines Wahrzeichens auf sein Dach: Was fuer ein breiteres Haus gedacht war, wird als Ganzes kleiner. Schilder und Saeulen an der Front bleiben an der Wand. */
static void AufsDach(std::vector<FTeil>& T)
{
	const FTeil U = T[0]; const float Basis = U.Z + U.H + 54.f, Rand = 90.f; float S = 1.f; // Basis: Oberkante des Gesimses
	const auto Front = [](const FTeil& Q) { return Q.Form == ETeil::Portikus || Q.Form == ETeil::Lichtfront; };
	const auto Raus = [&U](const FTeil& Q, bool bX) { const bool bQuer = std::fabs(Q.Dreh - 90.f) < 1.f; return bX ? std::fabs(Q.X - U.X) + (bQuer ? Q.D : Q.W) * .5f - U.W * .5f : std::fabs(Q.Y - U.Y) + (bQuer ? Q.W : Q.D) * .5f - U.D * .5f; };
	for (const FTeil& Q : T) if (!Front(Q) && Q.Form != ETeil::Dampf) { const float A = Raus(Q, true), B = Raus(Q, false); if (A > Rand) S = std::min(S, (U.W * .5f + Rand - 5.f) / (U.W * .5f + A)); if (B > Rand) S = std::min(S, (U.D * .5f + Rand - 5.f) / (U.D * .5f + B)); }
	for (FTeil& Q : T)
	{
		if (Front(Q)) { if (Q.W > U.W * .96f) { const float K = U.W * .96f / Q.W, Hinten = Q.Y + Q.D * .5f; Q.W *= K; Q.D *= K; Q.H *= K; Q.Y = Hinten - Q.D * .5f; } continue; }
		if (S > .999f || (std::fabs(Q.X - U.X) < 1.f && std::fabs(Q.Y - U.Y) < 1.f && Raus(Q, true) <= Rand && Raus(Q, false) <= Rand)) continue; // Haus, Gesims und Dach passen schon
		Q.X = U.X + (Q.X - U.X) * S; Q.Y = U.Y + (Q.Y - U.Y) * S; Q.W *= S; Q.D *= S; Q.H *= S; if (Q.Z > Basis) Q.Z = Basis + (Q.Z - Basis) * S;
	}
}
static FHausform WahrzeichenRoh(const std::string& Ort, float X, float Y, float W, float D, float H, int Art, unsigned Zufall)
{
	FHausform F{{}, H, true}; std::vector<FTeil>& T = F.Teile; FWurf R(Zufall ^ 77u); R(); R(); const float Boden = 16.f;
	const auto Ist = [&Ort](std::initializer_list<const char*> L) { return std::any_of(L.begin(), L.end(), [&Ort](const char* S) { return Ort == S; }); };
	// Modell in echter Groesse mal Mass. AX, AY: Abstand zur Mitte des Hauses, vorn zur Strasse ist -Y.
	const auto Stell = [&](ETeil G, float AX, float AY, float Z, float Mass = 1.f) { const FOrtmodell& M = Ortmodell(G); Nimm(T, G, X + AX, Y + AY, Z, M.W * 100.f * Mass, M.D * 100.f * Mass, M.H * 100.f * Mass); };
	const auto Haus0 = [&](float Hoch, int Wandart0) { F.Flachdach = H = Hoch; F.bFlach = false; Nimm(T, ETeil::Wand, X, Y, Boden, W, D, H, Wandart0); Nimm(T, ETeil::Stein, X, Y, H, W + 90.f, D + 90.f, 70.f); };
	const auto Rauch = [&](float AX, float AY, float Z, float Dick, float Hoch) { Nimm(T, ETeil::Dampf, X + AX, Y + AY, Z, Dick, Dick, Hoch); };
	const float Vorn = -D * .5f, Dach = 70.f, Ueber = 760.f; // Ueber: gleich ueber der Leuchtschrift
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
	// --- Werke: niedrige Halle bis zur Strasse, dahinter ragt das auf, woran man sie erkennt
	if (Ort == "stahlwerk")
	{
		Haus0(850.f, 9); const float Z = H + Dach; Stell(ETeil::Hochofen, -760.f, -250.f, Z); Stell(ETeil::Winderhitzer, 1450.f, 1500.f, Z, .82f); Stell(ETeil::Foerderband, -900.f, 1880.f, Z, .92f);
		for (const float K : {-1.f, 1.f}) { Stell(ETeil::Schlot, 2280.f, K * 420.f - 300.f, Z, K > 0.f ? 1.f : .86f); const float Hoch = Z + 5600.f * (K > 0.f ? 1.f : .86f); Nimm(T, ETeil::Rotlicht, X + 2280.f, Y + K * 420.f - 300.f, Hoch, 80.f, 80.f, 60.f); Rauch(2280.f, K * 420.f - 300.f, Hoch, 620.f, 2600.f); }
		Rauch(-760.f, -250.f, Z + 4350.f, 900.f, 2200.f); Rauch(1080.f, -900.f, Z + 300.f, 700.f, 1500.f); Nimm(T, ETeil::Rohr, X + 1250.f, Y - 1350.f, Z, 1300.f, 1300.f, 1050.f, 1); Nimm(T, ETeil::Kuppel, X + 1250.f, Y - 1350.f, Z + 1050.f, 1300.f, 1300.f, 420.f); return F;
	}
	if (Ort == "kraftwerk")
	{
		Haus0(850.f, 1); const float Z = H + Dach; Stell(ETeil::Kuehlturm, 1080.f, 560.f, Z, .95f); Rauch(1080.f, 560.f, Z + 3700.f, 1750.f, 4200.f); Stell(ETeil::Kesselhaus, -1560.f, 150.f, Z, .86f); Nimm(T, ETeil::Sattel, X, Y - 1600.f, Z, W - 200.f, 1100.f, 420.f);
		for (const float K : {-1.f, 1.f}) { const float AX = -1500.f + K * 700.f; Stell(ETeil::Schlot, AX, 1700.f, Z, .95f); Nimm(T, ETeil::Rotlicht, X + AX, Y + 1700.f, Z + 5320.f, 80.f, 80.f, 60.f); Rauch(AX, 1700.f, Z + 5320.f, 560.f, 2400.f); } return F;
	}
	if (Ort == "werft") { Haus0(780.f, 4); Stell(ETeil::Schiff, 200.f, 0.f, H + Dach); Stell(ETeil::Portalkran, -200.f, 0.f, H + Dach); Nimm(T, ETeil::Rotlicht, X - 200.f, Y, H + Dach + 3560.f, 110.f, 110.f, 110.f); return F; }
	if (Ort == "hafen") { Haus0(1150.f, 9); Stell(ETeil::Portalkran, 1300.f, 0.f, H + Dach, .9f); Stell(ETeil::Uhrturm, -1900.f, Vorn + 620.f, H + Dach, .75f); for (int I = 0; I < 9; ++I) Nimm(T, ETeil::Stahl, X - 900.f + static_cast<float>(I % 3) * 640.f, Y + 1300.f, H + Dach + static_cast<float>(I / 3) * 260.f, 610.f, 1220.f, 255.f, I % 4 == 1 ? 2 : I % 3 == 0 ? 0 : 1); return F; }
	if (Ort == "schrottplatz") { Haus0(760.f, 4); Stell(ETeil::Schrott, 0.f, 0.f, H + Dach, 1.2f); return F; }
	if (Ort == "kuehlhaus") { Haus0(std::min(H, 1700.f), 1); for (int I = 0; I < 4; ++I) { Nimm(T, ETeil::Rohr, X - 1650.f + static_cast<float>(I) * 1100.f, Y + 1300.f, H + Dach, 900.f, 900.f, 1500.f, 1); Nimm(T, ETeil::Kuppel, X - 1650.f + static_cast<float>(I) * 1100.f, Y + 1300.f, H + Dach + 1500.f, 900.f, 900.f, 330.f); } Rauch(1650.f, -300.f, H + Dach, 500.f, 900.f); Stell(ETeil::Foerderband, -300.f, -400.f, H + Dach, .8f); return F; }
	// --- Bahnhof, Depot und Markthalle: Glasdach als Tonne
	if (Ort == "bahnhof") { Haus0(1050.f, 10); Stell(ETeil::Bahnhalle, -560.f, -80.f, H + Dach, .9f); Stell(ETeil::Uhrturm, 2020.f, Vorn + 640.f, H + Dach, 1.f); return F; }
	if (Ort == "fischmarkt") { Haus0(820.f, 9); Stell(ETeil::Bahnhalle, 0.f, 0.f, H + Dach, .86f); return F; }
	if (Ort == "depot") { Haus0(900.f, 9); for (const float K : {-1.f, 1.f}) { const FOrtmodell& M = Ortmodell(ETeil::Bahnhalle); Nimm(T, ETeil::Bahnhalle, X + K * 1300.f, Y, H + Dach, 2450.f, M.D * 98.f, 1250.f); } return F; }
	// --- Buehnen und Vergnuegen
	if (Ist({"oper", "theater"})) { const bool bOper = Ort == "oper"; const float Mass = bOper ? 1.5f : 1.15f; Haus0(std::min(H, bOper ? 1750.f : 1500.f), bOper ? 10 : 2); Stell(ETeil::Portikus, 0.f, Vorn - 110.f, Ueber, bOper ? 1.f : .8f); Stell(ETeil::Buehnenhaus, 0.f, 420.f, H + Dach, Mass); return F; }
	if (Ort == "casino") { Haus0(std::min(H, 2200.f), 12); Stell(ETeil::Lichtfront, 0.f, Vorn - 130.f, Ueber, 1.25f); Nimm(T, ETeil::Wand, X, Y + 500.f, H, W * .6f, D * .5f, 1500.f, 12); Nimm(T, ETeil::Krone, X, Y + 500.f, H + 1500.f, D * .42f, D * .42f, 2300.f); return F; }
	if (Ist({"club", "kino", "spielhalle"})) { Haus0(std::min(H, 1900.f), Art); Stell(ETeil::Lichtfront, 0.f, Vorn - 110.f, Ueber, Ort == "kino" ? .9f : .72f); Nimm(T, ETeil::Wand, X, Y + 300.f, H, W * .55f, D * .5f, 700.f, Art); Kante(T, X, Y + 300.f, H + 700.f, W * .55f, D * .5f, 70.f); return F; }
	if (Ort == "zirkus") { Haus0(740.f, 0); Stell(ETeil::Zelt, 0.f, 0.f, H + Dach, 1.08f); return F; }
	if (Ort == "rennbahn") { Haus0(780.f, 1); Stell(ETeil::Tribuene, 0.f, 500.f, H + Dach, 1.08f); return F; }
	// --- Geld, Amt und Wissenschaft: Saeulen, Kuppel, Uhr
	if (Ist({"bank", "boerse", "museum", "botschaft", "auktion"}))
	{
		Haus0(Ort == "bank" ? std::max(H, 2600.f) : std::min(H, 2100.f), Ort == "bank" ? 11 : 10); Stell(ETeil::Portikus, 0.f, Vorn - 90.f, Ueber, Ort == "bank" ? 1.25f : Ort == "museum" ? 1.15f : Ort == "boerse" ? 1.05f : .8f); const float Z = H + Dach;
		if (Ort == "bank") { Nimm(T, ETeil::Stein, X, Y, Z, W * .62f, D * .7f, 460.f); Nimm(T, ETeil::Kuppel, X, Y, Z + 460.f, D * .62f, D * .62f, D * .56f); }
		else if (Ort == "boerse") { Stell(ETeil::Bahnhalle, 0.f, 250.f, Z, .72f); Stell(ETeil::Uhrturm, -2100.f, Vorn + 600.f, Z, .85f); }
		else if (Ort == "museum") for (const float K : {-1.f, 0.f, 1.f}) Nimm(T, ETeil::Kuppel, X + K * 1650.f, Y + 200.f, Z, K == 0.f ? 1900.f : 1200.f, K == 0.f ? 1900.f : 1200.f, K == 0.f ? 1700.f : 950.f);
		else Nimm(T, Ort == "botschaft" ? ETeil::Mansarde : ETeil::Walm, X, Y, Z, W + 60.f, D + 60.f, 760.f);
		return F;
	}
	if (Ist({"zollamt", "postamt", "brueckenhaus"})) { Haus0(std::min(H, 1700.f), Ort == "zollamt" ? 8 : Art); Nimm(T, ETeil::Walm, X, Y, H + Dach, W + 60.f, D + 60.f, 900.f); Stell(ETeil::Uhrturm, Ort == "postamt" ? -1950.f : 0.f, Vorn + 560.f, H - 300.f, Ort == "zollamt" ? 1.12f : .9f); return F; }
	if (Ort == "sternwarte") { Haus0(std::min(H, 1500.f), 10); Nimm(T, ETeil::Stein, X, Y, H + Dach, 3400.f, 3400.f, 260.f); Stell(ETeil::Sternwarte, 0.f, 0.f, H + Dach + 260.f, 1.4f); for (const float K : {-1.f, 1.f}) Nimm(T, ETeil::Kuppel, X + K * 2100.f, Y + 1500.f, H + Dach, 900.f, 900.f, 760.f); return F; }
	Nimm(T, ETeil::Wand, X, Y, Boden, W, D, H, Art); Nimm(T, ETeil::Stein, X, Y, H, W + 90.f, D + 90.f, 80.f);
	if (Ist({"kapelle", "friedhof"})) { F.bFlach = false; const float Q = std::min(860.f, W * .36f), Z = Q * 1.977f, V = Y - D * .5f + Q * .558f; Nimm(T, ETeil::Sattel, X, Y, H + 60.f, W + 90.f, D + 90.f, std::min(1500.f, W * .7f)); Nimm(T, ETeil::Wand, X, V, H, Q, Q, Z, Art); Nimm(T, ETeil::Spitze, X, V, H + Z, Q * 1.047f, Q * 1.047f, Q * 2.442f); }
	else if (Ist({"hotel", "grandhotel"})) { F.bFlach = false; Nimm(T, ETeil::Wand, X, Y, H, W * .55f, D * .6f, 1400.f, Art); Kante(T, X, Y, H + 1400.f, W * .55f, D * .6f, 70.f); Nimm(T, ETeil::Krone, X, Y, H + 1460.f, D * .34f, D * .34f, 1200.f); }
	else if (Ist({"lagerhaus", "gewuerz", "teekontor", "kaffee"})) { F.bFlach = false; for (const float K : {-1.f, 0.f, 1.f}) Nimm(T, ETeil::Sattel, X + K * W / 3.f, Y, H + 80.f, D + 60.f, W / 3.f, 760.f, 0, 90.f); } // drei Speichergiebel zur Strasse
	else if (Ist({"villa", "gestuet"})) { F.bFlach = false; Nimm(T, ETeil::Mansarde, X, Y, H + 60.f, W + 80.f, D + 80.f, 720.f); Stell(ETeil::Portikus, 0.f, Vorn - 60.f, Ueber, .62f); }
	else if (R() < .4f) { F.bFlach = false; Nimm(T, ETeil::Mansarde, X, Y, H + 60.f, W + 80.f, D + 80.f, R(480.f, 700.f)); }
	return F;
}

FHausform Wahrzeichen(const std::string& Ort, float X, float Y, float W, float D, float H, int Art, unsigned Zufall) { FHausform F = WahrzeichenRoh(Ort, X, Y, W, D, H, Art, Zufall); if (!F.Teile.empty()) AufsDach(F.Teile); return F; }

const float* Fernfarbe(int Art)
{
	// Backstein, Sand, Kalkstein, blaues Glas, gruenes Glas, Beton, Weiss, Anthrazit, Ocker, Terrakotta, Rostrot, Graublau
	static const float F[kFernfarben][3] = {{.190f, .066f, .042f}, {.330f, .245f, .160f}, {.360f, .330f, .275f}, {.070f, .120f, .175f}, {.060f, .125f, .110f}, {.225f, .215f, .200f}, {.470f, .455f, .415f}, {.055f, .058f, .068f}, {.380f, .220f, .085f}, {.300f, .120f, .062f}, {.240f, .058f, .034f}, {.150f, .185f, .230f}};
	return F[(Art / 16) % kFernfarben];
}
namespace
{
	std::vector<FFernschild> FSchilder; // fuellt BaueFerne
	std::vector<FTeil> BaueFerne()
	{
		std::vector<FTeil> T; FWurf R(1933u); R(); R(); const float HX = static_cast<float>(kCellsX) * kCellMeters * 50.f, HY = static_cast<float>(kCellsY) * kCellMeters * 50.f; constexpr float Boden = 220.f;
		static const char* const Worte[] = {"HOTEL", "RADIO", "KINO", "TANZ", "BILLARD", "NACHTCLUB"}; int Wort = 0;
		// Stil und Farbe passen zur Hoehe: unten Backstein und Putz, oben Glas, Kalkstein und Beton
		const auto Kleid = [&R](float Hoch)
		{
			static const int Tief[] = {0, 0, 3, 5, 0}, Mitte[] = {0, 1, 3, 4, 1}, Oben[] = {1, 2, 4, 2, 1}, FTief[] = {0, 1, 8, 9, 6, 10}, FMitte[] = {2, 0, 5, 1, 11, 9}, FOben[] = {2, 5, 7, 6, 11, 1}, FGlas[] = {3, 4, 3, 11, 7, 4};
			const int* const S = Hoch < 3200.f ? Tief : Hoch < 6500.f ? Mitte : Oben; const int Stil = S[static_cast<int>(R() * 4.99f)]; const int* const F = Stil == 2 ? FGlas : Hoch < 3200.f ? FTief : Hoch < 6500.f ? FMitte : FOben; return Stil + 16 * F[static_cast<int>(R() * 5.99f)];
		};
		for (int Ufer = 0; Ufer < 2; ++Ufer)
		{
			const float Halb = (Ufer ? HX : HY) * 1.65f, Weg = Ufer ? HY + 97000.f : HX + 121000.f; const auto Setze = [&](ETeil F, float A, float Q, float Z, float B, float D, float H, int Art = 0, float Dreh = 0.f) { if (Ufer) Nimm(T, F, A, Q, Z, B, D, H, Art, Dreh); else Nimm(T, F, Q, A, Z, D, B, H, Art, Dreh); };
			// Das Land selbst: Kaimauer, Uferstrasse mit fahrenden Lichtern, Laternen
			const float Kai = -(Weg - 6500.f); Setze(ETeil::Fern, 0.f, Kai - 60000.f, -900.f, Halb * 2.6f, 120000.f, 900.f + Boden, 6 + 16 * 5); Setze(ETeil::Fern, 0.f, Kai - 900.f, Boden, Halb * 2.6f, 60.f, 260.f, 7 + 16 * 7);
			for (float A = -Halb * 1.25f; A < Halb * 1.25f; A += 5600.f) Setze(ETeil::Lampe, A, Kai - 260.f, Boden + 700.f, 130.f, 130.f, 90.f);
			for (int Reihe = 0; Reihe < 4; ++Reihe) for (float A = -Halb * 1.05f; A < Halb * 1.05f; A += Reihe == 0 ? R(3300.f, 5800.f) : R(4700.f, 8000.f))
			{
				// Zur Mitte hin hoeher, dazu ein zweiter Haufen weiter rechts. Vorn am Wasser bleibt es niedrig, hinten ragt es auf.
				const float Mitte = std::exp(-A * A / (Halb * Halb * .13f)) + .7f * std::exp(-(A - Halb * .62f) * (A - Halb * .62f) / (Halb * Halb * .02f)) + .35f * std::exp(-(A + Halb * .75f) * (A + Halb * .75f) / (Halb * Halb * .015f)), Q = R(), B = R(2100.f, Reihe == 0 ? 4300.f : 3900.f), D = B * R(.65f, 1.05f);
				const float Hoch = Reihe == 0 ? 1300.f + R(0.f, 2300.f) + Mitte * Q * 2600.f : 1700.f + R(0.f, 2600.f) + Mitte * std::pow(Q, 1.7f) * (15500.f + static_cast<float>(Reihe) * 5200.f), Quer = -(Weg + static_cast<float>(Reihe) * 13500.f + R(0.f, 5500.f)), Dreh = Reihe == 0 ? 0.f : R(-16.f, 16.f); const int Art = Kleid(Hoch);
				if (!Ufer && Reihe < 2 && std::fabs(A + 38000.f) < 5200.f) continue; // hinter der Bruecke geht eine Strasse weiter
				if (Hoch < 3200.f)
				{
					Setze(ETeil::Fern, A, Quer, Boden, B, D, Hoch, Art, Dreh); if (const float Los = R(); Los < .5f) { const ETeil Dach = Los < .3f ? ETeil::Sattel : Los < .4f ? ETeil::Walm : ETeil::Mansarde; const bool bQuer = (Ufer == 0) != (B < D); Nimm(T, Dach, T.back().X, T.back().Y, Boden + Hoch, bQuer ? T.back().D + 90.f : T.back().W + 90.f, bQuer ? T.back().W + 90.f : T.back().D + 90.f, R(420.f, 880.f), 0, Dreh + (bQuer ? 90.f : 0.f)); }
					else if (Los < .75f) Setze(ETeil::Fern, A + B * .2f, Quer, Boden + Hoch, B * .3f, D * .4f, 340.f, Art, Dreh);
				}
				else
				{
					// Hochhaus: breiter Fuss, Schaft, ein bis zwei Ruecksprung-Stufen, obendrauf Krone, Spitze, Mast oder ein Technikgeschoss
					const float Fuss = Hoch * R(.10f, .20f), Schaft = Hoch * R(.55f, .74f), S1 = R(.74f, .90f), S2 = R(.46f, .64f); Setze(ETeil::Fern, A, Quer, Boden, B, D, Fuss, Art, Dreh); Setze(ETeil::Fern, A, Quer, Boden + Fuss, B * S1, D * S1, Schaft - Fuss, Art, Dreh); float Z = Boden + Schaft;
					Setze(ETeil::Fern, A, Quer, Z, B * S2, D * S2, Hoch - Schaft, Art, Dreh); Z = Boden + Hoch; const float Los = R(), K = std::min(B, D) * S2;
					if (Hoch > 6500.f && Los < .28f) { Nimm(T, ETeil::Krone, T.back().X, T.back().Y, Z, K, K, K * R(.8f, 1.5f), 0, Dreh); Z += K * 1.1f; } else if (Hoch > 6500.f && Los < .52f) { Nimm(T, ETeil::Spitze, T.back().X, T.back().Y, Z, K, K, K * R(1.1f, 2.2f), 0, Dreh); Z += K * 1.5f; }
					else { Setze(ETeil::Fern, A, Quer, Z, B * S2 * .5f, D * S2 * .5f, 420.f, 5 + 16 * 5, Dreh); Z += 420.f; if (Los > .74f) { const float Mast = R(1200.f, 3400.f); Setze(ETeil::FernStein, A, Quer, Z, 60.f, 60.f, Mast); Z += Mast; } }
					if (Hoch > 7200.f) Setze(ETeil::Rotlicht, A, Quer, Z, 200.f, 200.f, 200.f);
				}
				if (Reihe < 2 && Hoch > 2000.f && Hoch < 6400.f && R() < .30f) { const int W = Wort++; const float Vorn = Quer + D * .5f + 120.f; FSchilder.push_back({Worte[W % 6], Ufer ? A : Vorn, Ufer ? Vorn : A, Boden + Hoch + 620.f, Ufer ? 90.f : 0.f, 900.f + R(0.f, 500.f), W % 5}); }
			}
		}
		// Riesenrad am Westufer: Kranz, Speichen und bunte Lichter
		{
			const float X = -(HX + 116500.f), Y = 27000.f, Rad = 3100.f, Z = Boden + Rad + 500.f; const auto Stab = [&](float Y0, float Z0, float Y1, float Z1, float Dick) { const float Lang = std::hypot(Y1 - Y0, Z1 - Z0); Nimm(T, ETeil::Rohr, X, (Y0 + Y1) * .5f, (Z0 + Z1 - Lang) * .5f, Dick, Dick, Lang, 1, 90.f, std::atan2(Z1 - Z0, Y1 - Y0) * 57.29578f - 90.f); };
			for (int I = 0; I < 24; ++I) { const float A = static_cast<float>(I) * .2617994f, N = A + .2617994f; Stab(Y + std::cos(A) * Rad, Z + std::sin(A) * Rad, Y + std::cos(N) * Rad, Z + std::sin(N) * Rad, 60.f); if (I % 2 == 0) Stab(Y, Z, Y + std::cos(A) * Rad, Z + std::sin(A) * Rad, 28.f); Nimm(T, I % 3 ? ETeil::Lampe : ETeil::Rotlicht, X + 60.f, Y + std::cos(A) * Rad, Z + std::sin(A) * Rad - 70.f, 150.f, 150.f, 150.f); if (I % 2) Nimm(T, ETeil::Lampe, X + 60.f, Y + std::cos(A) * Rad * .55f, Z + std::sin(A) * Rad * .55f - 50.f, 90.f, 90.f, 90.f); }
			for (const float K : {-1.f, 1.f}) Stab(Y + K * 1500.f, Boden, Y, Z, 110.f);
		}
		// Funkturm im Norden: Betonschaft, Kanzel mit Lichterkranz, rotweisser Mast
		{
			const float X = -46000.f, Y = -(HY + 128000.f); Nimm(T, ETeil::Rund, X, Y, Boden, 1500.f, 1500.f, 6500.f); Nimm(T, ETeil::Rund, X, Y, Boden + 6500.f, 980.f, 980.f, 8500.f); Nimm(T, ETeil::Rund, X, Y, Boden + 14200.f, 3000.f, 3000.f, 520.f); Nimm(T, ETeil::Rund, X, Y, Boden + 14720.f, 2300.f, 2300.f, 420.f); Nimm(T, ETeil::Bake, X, Y, Boden + 15140.f, 260.f, 260.f, 4700.f); Nimm(T, ETeil::Rotlicht, X, Y, Boden + 19840.f, 260.f, 260.f, 260.f);
			for (int I = 0; I < 16; ++I) { const float A = static_cast<float>(I) * .3926991f; Nimm(T, ETeil::Lampe, X + std::cos(A) * 1520.f, Y + std::sin(A) * 1520.f, Boden + 14400.f, 130.f, 130.f, 130.f); }
		}
		// Suedufer: flache Haeuserzeile mit Speichern und Daechern
		Nimm(T, ETeil::Fern, 0.f, HY + 160000.f, -900.f, HX * 3.f, 116000.f, 900.f + Boden, 6 + 16 * 5); for (float A = -HX * 1.4f; A < HX * 1.4f; A += 6400.f) Nimm(T, ETeil::Lampe, A, HY + 102500.f, Boden + 600.f, 110.f, 110.f, 90.f);
		for (float A = -HX * 1.3f; A < HX * 1.3f; A += R(3200.f, 7600.f)) { const float B = R(2400.f, 5600.f), H = R(900.f, 2600.f), Y = HY + 105500.f + R(0.f, 16000.f); const int Art = Kleid(H); Nimm(T, ETeil::Fern, A, Y, Boden, B, 1900.f, H, Art); if (R() < .6f) Nimm(T, R() < .7f ? ETeil::Sattel : ETeil::Walm, A, Y, Boden + H, B + 90.f, 1990.f, R(500.f, 900.f)); }
		// Osten: Frachter auf Reede mit Aufbau, Schornstein und Lichterkette
		for (int I = 0; I < 4; ++I)
		{
			const float X = HX + 34000.f + R(0.f, 60000.f), Y = -HY + static_cast<float>(I) * HY * .62f + R(0.f, 9000.f); const int Rumpf = 5 + 16 * (I % 2 ? 10 : 7);
			Nimm(T, ETeil::Fern, X, Y, -350.f, 1900.f, 13000.f, 1150.f, Rumpf); Nimm(T, ETeil::Fern, X, Y + 4300.f, 800.f, 1600.f, 1700.f, 1500.f, 3 + 16 * 6); Nimm(T, ETeil::Fern, X, Y + 5000.f, 2300.f, 420.f, 420.f, 700.f, 5 + 16 * 8); for (const float M : {-3600.f, 400.f}) Nimm(T, ETeil::FernStein, X, Y + M, 800.f, 110.f, 110.f, 2300.f);
			for (int K = 0; K < 5; ++K) Nimm(T, ETeil::Fern, X, Y - 5000.f + static_cast<float>(K) * 1650.f, 800.f, 1500.f, 1250.f, R(260.f, 900.f), 5 + 16 * static_cast<int>(R() * 11.99f));
			for (int K = 0; K < 7; ++K) Nimm(T, ETeil::Lampe, X - 960.f, Y - 5600.f + static_cast<float>(K) * 1500.f, 830.f, 50.f, 50.f, 50.f);
		}
		return T;
	}
}
/** Wo unser eigenes Umland bis ans andere Ufer reicht, steht dort kein fernes Haus und keine Kaimauer. */
static std::vector<FTeil> OhneUmland(std::vector<FTeil> Alle)
{
	constexpr float Schritt = 40.f, Luft = 90.f; constexpr int Halb = 80; // Streifen von Nord nach Sued, in Metern
	const auto Belegt = [](float Y0, float Y1)
	{
		std::vector<char> B(static_cast<size_t>(2 * Halb), 0);
		for (int I = 0; I < 2 * Halb; ++I) for (float Y = Y0; Y <= Y1 && !B[static_cast<size_t>(I)]; Y += 20.f) for (const float K : {-Luft, 0.f, Schritt * .5f, Schritt, Schritt + Luft}) if (AnLand({static_cast<float>(I - Halb) * Schritt + K, Y})) B[static_cast<size_t>(I)] = 1;
		return B;
	};
	float Nord = 0.f, Sued = 0.f; for (const FTeil& T : Alle) if (T.W > 200000.f) { if (T.Y < 0.f) Nord = std::min(Nord, T.Y * .01f + T.D * .005f); else Sued = T.Y * .01f - T.D * .005f; }
	const std::vector<char> BN = Belegt(Nord - 800.f, Nord + Luft), BS = Belegt(Sued - Luft, Sued + 800.f); std::vector<FTeil> Neu;
	const auto Weg = [](const std::vector<char>& B, float X0, float X1) { for (int I = static_cast<int>(std::floor(X0 / Schritt)) + Halb; I <= static_cast<int>(std::floor(X1 / Schritt)) + Halb; ++I) if (I >= 0 && I < 2 * Halb && B[static_cast<size_t>(I)]) return true; return false; };
	for (const FTeil& T : Alle)
	{
		const float X = T.X * .01f, Y = T.Y * .01f, H = T.W * .005f; const bool bNord = Y < Nord + 40.f, bSued = Y > Sued - 40.f;
		if (!bNord && !bSued) { if (!AnLand({X, Y})) Neu.push_back(T); continue; }
		const std::vector<char>& B = bNord ? BN : BS;
		if (T.W < 200000.f) { if (!Weg(B, X - H, X + H)) Neu.push_back(T); continue; }
		// Kai und Uferstrasse: in freie Stuecke zerlegt
		for (float X0 = X - H; X0 < X + H;)
		{
			float X1 = std::min(X + H, (std::floor(X0 / Schritt + .001f) + 1.f) * Schritt); const bool bWeg = Weg(B, X0 + .5f, X1 - .5f); while (X1 < X + H - .5f && Weg(B, X1 + .5f, std::min(X + H, X1 + Schritt) - .5f) == bWeg) X1 = std::min(X + H, X1 + Schritt);
			if (!bWeg && X1 - X0 > 1.f) { FTeil N = T; N.X = (X0 + X1) * 50.f; N.W = (X1 - X0) * 100.f; Neu.push_back(N); } X0 = X1;
		}
	}
	FSchilder.erase(std::remove_if(FSchilder.begin(), FSchilder.end(), [&](const FFernschild& F) { const float X = F.X * .01f, Y = F.Y * .01f; return Y < Nord + 40.f ? Weg(BN, X - 30.f, X + 30.f) : Y > Sued - 40.f ? Weg(BS, X - 30.f, X + 30.f) : AnLand({X, Y}); }), FSchilder.end());
	return Neu;
}
std::vector<FTeil> Ferne() { static const std::vector<FTeil> T = OhneUmland(BaueFerne()); return T; }
const std::vector<FFernschild>& Fernschilder() { Ferne(); return FSchilder; }
const std::vector<std::vector<FKamm>>& Huegel()
{
	static const std::vector<std::vector<FKamm>> Alle = []
	{
		std::vector<std::vector<FKamm>> H; FWurf R(77u); R();
		for (int Kette = 0; Kette < 3; ++Kette)
		{
			// Ein Bogen von Sueden ueber Westen nach Nordosten, jede Kette weiter weg und hoeher
			const float Rad = 3650.f + static_cast<float>(Kette) * 620.f, Basis = 70.f + static_cast<float>(Kette) * 75.f, P1 = R(0.f, 6.f), P2 = R(0.f, 6.f), P3 = R(0.f, 6.f); std::vector<FKamm> K;
			for (float W = 96.f; W <= 318.f; W += 1.5f) { const float A = W / 57.29578f, Rand = std::min(1.f, std::min(W - 96.f, 318.f - W) / 24.f), Berg = .55f + .30f * std::sin(A * 5.f + P1) + .22f * std::sin(A * 11.3f + P2) + .10f * std::sin(A * 27.f + P3) + .04f * std::sin(A * 63.f + P1); K.push_back({std::cos(A) * Rad * 1.12f, std::sin(A) * Rad, 6.f + Rand * std::max(.12f, Berg) * Basis * 1.7f}); }
			H.push_back(K);
		}
		return H;
	}();
	return Alle;
}

std::vector<FFlaeche> Fernnetz()
{
	std::vector<FFlaeche> Alle; int Nr = 0;
	for (const FTeil& T : Ferne())
	{
		if (T.Form != ETeil::Fern) continue;
		++Nr; const float W = T.Dreh / 57.29578f, C = std::cos(W), S = std::sin(W), HW = T.W * .5f, HD = T.D * .5f, Saat = static_cast<float>(Nr * 7 % 4093), Stil = static_cast<float>(T.Art % 16); const float* F = Fernfarbe(T.Art);
		const auto Ort = [&](float X, float Y, float Z, float* P) { P[0] = T.X + X * C - Y * S; P[1] = T.Y + X * S + Y * C; P[2] = Z; };
		const float Rund[5][2] = {{HW, -HD}, {HW, HD}, {-HW, HD}, {-HW, -HD}, {HW, -HD}}, Nx[4] = {1, 0, -1, 0}, Ny[4] = {0, 1, 0, -1};
		for (int I = 0; I < 4; ++I)
		{
			FFlaeche Q{}; const float Breit = I % 2 ? T.W : T.D; Ort(Rund[I][0], Rund[I][1], T.Z + T.H, Q.P[0]); Ort(Rund[I + 1][0], Rund[I + 1][1], T.Z + T.H, Q.P[1]); Ort(Rund[I + 1][0], Rund[I + 1][1], T.Z, Q.P[2]); Ort(Rund[I][0], Rund[I][1], T.Z, Q.P[3]);
			Q.N[0] = Nx[I] * C - Ny[I] * S; Q.N[1] = Nx[I] * S + Ny[I] * C; Q.Uv[1][0] = Q.Uv[2][0] = Breit * .01f; Q.Uv[0][1] = Q.Uv[1][1] = T.H * .01f; Q.A[0] = Breit * .01f; Q.A[1] = T.H * .01f; Q.B[0] = Saat; Q.B[1] = Stil; for (int K = 0; K < 3; ++K) Q.Farbe[K] = F[K]; Alle.push_back(Q);
		}
		FFlaeche Q{}; for (int I = 0; I < 4; ++I) { Ort(Rund[I][0], Rund[I][1], T.Z + T.H, Q.P[I]); Q.Uv[I][0] = Rund[I][0] * .01f; Q.Uv[I][1] = Rund[I][1] * .01f; }
		Q.N[2] = 1.f; Q.A[0] = T.W * .01f; Q.A[1] = T.D * .01f; Q.B[0] = Saat; Q.B[1] = Stil; for (int K = 0; K < 3; ++K) Q.Farbe[K] = F[K]; Alle.push_back(Q);
	}
	// Huegel: vom Kamm schraeg nach vorn herunter, die Normale zeigt zur Stadt und nach oben
	for (const std::vector<FKamm>& K : Huegel()) for (size_t I = 0; I + 1 < K.size(); ++I)
	{
		const auto Ecke = [](const FKamm& M, float Vor, float Hoch, float* P) { const float L = std::hypot(M.X, M.Y); P[0] = (M.X - M.X / L * Vor) * 100.f; P[1] = (M.Y - M.Y / L * Vor) * 100.f; P[2] = Hoch * 100.f; };
		FFlaeche Q{}; Ecke(K[I], 0.f, K[I].Hoch, Q.P[0]); Ecke(K[I + 1], 0.f, K[I + 1].Hoch, Q.P[1]); Ecke(K[I + 1], K[I + 1].Hoch * 2.2f, -3.f, Q.P[2]); Ecke(K[I], K[I].Hoch * 2.2f, -3.f, Q.P[3]);
		const float UX = Q.P[1][0] - Q.P[0][0], UY = Q.P[1][1] - Q.P[0][1], UZ = Q.P[1][2] - Q.P[0][2], VX = Q.P[3][0] - Q.P[0][0], VY = Q.P[3][1] - Q.P[0][1], VZ = Q.P[3][2] - Q.P[0][2]; float N[3] = {UY * VZ - UZ * VY, UZ * VX - UX * VZ, UX * VY - UY * VX}; const float L = std::sqrt(N[0] * N[0] + N[1] * N[1] + N[2] * N[2]) * (N[2] < 0.f ? -1.f : 1.f);
		for (int A = 0; A < 3; ++A) Q.N[A] = N[A] / L;
		Q.A[0] = Q.A[1] = 100.f; Q.B[1] = 9.f; Q.Farbe[0] = Q.Farbe[1] = Q.Farbe[2] = .1f; Alle.push_back(Q);
	}
	return Alle;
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
		const size_t Ab = T.size(); const float R0 = P.Kopf.Y < P.Fuss.Y ? 1.f : -1.f, KX = P.Kopf.X * 100.f, KY = P.Kopf.Y * 100.f, Y = KY + R0 * 9400.f, H = 700.f + R(0.f, 350.f); const int Art = Nr % 3 == 0 ? 8 : Nr % 3 == 1 ? 9 : 4;
		Nimm(T, ETeil::Wand, KX, Y, 0.f, 2100.f, 5200.f, H, Art); Kante(T, KX, Y, H, 2100.f, 5200.f); Nimm(T, ETeil::Sattel, KX, Y, H + 40.f, 5290.f, 2190.f, 520.f, 0, 90.f); Kran(KX, KY + R0 * 1900.f, .82f + R(0.f, .25f), false);
		for (int I = 0; I < 7; ++I) { const float A = R(-1.f, 1.f) * 900.f, B = (I < 3 ? 900.f + R(0.f, 500.f) : 3500.f + R(0.f, 500.f)), S = R(150.f, 260.f); Nimm(T, ETeil::Stein, KX + A, KY + R0 * B, 0.f, S, S, S * R(.7f, 1.6f), 0, R(-14.f, 14.f)); }
		const float Quer = std::atan2((P.Kopf.X - P.Fuss.X) * R0, (P.Fuss.Y - P.Kopf.Y) * R0), C = std::cos(Quer), S = std::sin(Quer); for (size_t I = Ab; I < T.size(); ++I) { FTeil& U = T[I]; const float DX = U.X - KX, DY = U.Y - KY; U.X = KX + DX * C - DY * S; U.Y = KY + DX * S + DY * C; U.Dreh += Quer * 57.29578f; }
		++Nr;
	}
	const std::vector<FPier>& P = Piers(); Frachter((P[1].Kopf.X + P[2].Kopf.X) * 50.f, P[1].Kopf.Y * 100.f + 1500.f, 11500.f); Frachter((P[3].Kopf.X + P[4].Kopf.X) * 50.f, P[3].Kopf.Y * 100.f + 1000.f, 13000.f); return T;
}
}
