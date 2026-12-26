#include "CallowayRing.h"
#include "CallowayBruecke.h"
#include "CallowayLand.h"
#include <algorithm>
#include <cmath>

namespace calloway::ring
{
namespace
{
constexpr float kGrad = 57.2957795f;
float Weich(float T) { T = std::clamp(T, 0.f, 1.f); return T * T * (3.f - 2.f * T); }
float Weicher(float T) { T = std::clamp(T, 0.f, 1.f); return T * T * T * (T * (T * 6.f - 15.f) + 10.f); }
float Weit(FPoint A, FPoint B) { return std::hypot(A.X - B.X, A.Y - B.Y); }

/** Geschlossene oder offene Kurve durch Kontrollpunkte, in gleichen Schritten. */
std::vector<FPoint> Schritte(const std::vector<FPoint>& Fein, float Schritt, bool bRund)
{
	float Lang = 0.f; for (size_t I = 1; I < Fein.size(); ++I) Lang += Weit(Fein[I - 1], Fein[I]);
	const int N = std::max(2, static_cast<int>(std::lround(Lang / Schritt))); const float D = Lang / static_cast<float>(N); std::vector<FPoint> P{Fein[0]}; float Rest = D;
	for (size_t I = 1; I < Fein.size(); ++I)
	{
		FPoint A = Fein[I - 1]; const FPoint B = Fein[I]; float L = Weit(A, B);
		while (L >= Rest && static_cast<int>(P.size()) < N) { const float T = Rest / L; A = {A.X + (B.X - A.X) * T, A.Y + (B.Y - A.Y) * T}; P.push_back(A); L -= Rest; Rest = D; }
		Rest -= L;
	}
	P.push_back(Fein.back()); if (bRund) P.back() = P.front();
	return P;
}
std::vector<FPoint> Bogen(const std::vector<FPoint>& K, bool bRund) // Catmull-Rom, geht durch jeden Punkt
{
	std::vector<FPoint> F; const int N = static_cast<int>(K.size()), Teile = bRund ? N : N - 1;
	const auto Bei = [&](int I) { if (bRund) return K[static_cast<size_t>((I % N + N) % N)]; if (I < 0) return FPoint{K[0].X * 2.f - K[1].X, K[0].Y * 2.f - K[1].Y}; if (I >= N) return FPoint{K[static_cast<size_t>(N - 1)].X * 2.f - K[static_cast<size_t>(N - 2)].X, K[static_cast<size_t>(N - 1)].Y * 2.f - K[static_cast<size_t>(N - 2)].Y}; return K[static_cast<size_t>(I)]; };
	for (int I = 0; I < Teile; ++I)
	{
		const FPoint A = Bei(I - 1), B = Bei(I), C = Bei(I + 1), D = Bei(I + 2); const float T0 = 0.f, T1 = T0 + std::sqrt(Weit(A, B)), T2 = T1 + std::sqrt(Weit(B, C)), T3 = T2 + std::sqrt(Weit(C, D));
		const auto Misch = [](FPoint P, FPoint Q, float U0, float U1, float U) { const float W = (U - U0) / (U1 - U0); return FPoint{P.X + (Q.X - P.X) * W, P.Y + (Q.Y - P.Y) * W}; };
		for (int S = 0; S < 48; ++S) { const float U = T1 + (T2 - T1) * static_cast<float>(S) / 48.f; const FPoint A1 = Misch(A, B, T0, T1, U), A2 = Misch(B, C, T1, T2, U), A3 = Misch(C, D, T2, T3, U); F.push_back(Misch(Misch(A1, A2, T0, T2, U), Misch(A2, A3, T1, T3, U), T1, T2, U)); }
	}
	F.push_back(bRund ? K[0] : K.back()); return F;
}
/** Schnitte aus Punkten: Blick nach rechts aus den Nachbarn, Weg aufaddiert. */
std::vector<FSchnitt> Reihe(const std::vector<FPoint>& P, float Halb, bool bRund)
{
	std::vector<FSchnitt> V; const size_t N = P.size(); float S = 0.f;
	for (size_t I = 0; I < N; ++I)
	{
		const FPoint A = I ? P[I - 1] : bRund ? P[N - 2] : P[0], B = I + 1 < N ? P[I + 1] : bRund ? P[1] : P[N - 1]; const float L = std::max(Weit(A, B), 1.e-4f); if (I) S += Weit(P[I - 1], P[I]);
		V.push_back({P[I], {-(B.Y - A.Y) / L, (B.X - A.X) / L}, S, 0.f, Halb, Halb});
	}
	return V;
}
FPoint Aus3(const FSchnitt& X, float Q) { return {X.M.X + X.R.X * Q, X.M.Y + X.R.Y * Q}; }

float RampeQ(float Weg) { return kRechts + (kRampeQ - kRechts) * Weicher(Weg / 120.f); } // Weg ab der Stelle, an der sie den Ring verlaesst
constexpr float kFrei = kHalb + kWand + .35f; // ab hier hat die Rampe ihre eigene Wand
float RampeAb() { static const float A = [] { float W = 0.f; while (RampeQ(W) - kRampe < kFrei) W += .5f; return W + 3.f; }(); return A; }
float RampeHoch(float Weg)
{
	const float A = RampeAb(), E = kRampeLang - kZubringer - 9.f, Rund = 24.f, M = (kHoch - kUnten) / (E - A - Rund); // Rundung oben und unten je 24 Meter
	if (Weg <= A) return kHoch;
	if (Weg >= E) return kUnten;
	if (Weg < A + Rund) return kHoch - M * (Weg - A) * (Weg - A) / (2.f * Rund);
	if (Weg > E - Rund) return kUnten + M * (E - Weg) * (E - Weg) / (2.f * Rund);
	return kHoch - M * (Weg - A - Rund * .5f);
}

/** Mittellinie der Autobahnen und ihre Anschlussstellen. Haengt an nichts anderem, damit sich das Gelaende danach richten kann. */
struct FLinie { std::vector<FSchnitt> P; bool bRund; };
struct FWahl { const char* Name; int Bahn; FPoint Nahe; bool bKreuz; };
const std::vector<FWahl>& Wahl()
{
	static const std::vector<FWahl> W = {{"Villenhügel", 0, {-1986, -956}, false}, {"Galerieviertel", 0, {-278, -1475}, false}, {"Nordkreuz", 0, {1111, -1144}, true}, {"Kesselwerk", 0, {1750, -872}, false}, {"Speicherstadt", 0, {1867, -330}, false}, {"Hafen", 0, {1947, 933}, false},
		{"Kap Halden", 0, {625, 1317}, false}, {"Bahnhof", 0, {-778, 1650}, false}, {"Theaterviertel", 0, {-1230, 461}, false}, {"Westkreuz", 0, {-1556, -164}, true}, {"Opernviertel", 1, {-78, -578}, false}, {"Turmviertel", 1, {639, -606}, false}};
	return W;
}
struct FLinien { FLinie L[kAutobahnen]; std::vector<FStelle> St; };
std::vector<FPoint> Glatt(std::vector<FPoint> P, bool bRund, int Mal)
{
	const size_t N = P.size(); for (int M = 0; M < Mal; ++M) { std::vector<FPoint> Q = P; for (size_t I = 0; I < N; ++I) { if (!bRund && (I < 8 || I + 9 > N)) continue; const FPoint A = P[I ? I - 1 : N - 2], B = P[I + 1 < N ? I + 1 : 1]; Q[I] = {(A.X + 2.f * P[I].X + B.X) * .25f, (A.Y + 2.f * P[I].Y + B.Y) * .25f}; } P = Q; if (bRund) P[N - 1] = P[0]; }
	return P;
}
FSchnitt Zwischenschnitt(const std::vector<FSchnitt>& P, bool bRund, float S)
{
	const float L = P.back().S; S = bRund ? std::fmod(std::fmod(S, L) + L, L) : std::clamp(S, 0.f, L); size_t A = 0, E = P.size() - 1; while (E - A > 1) { const size_t M = (A + E) / 2; (P[M].S <= S ? A : E) = M; }
	const FSchnitt &U = P[A], &V = P[E]; const float T = (S - U.S) / std::max(V.S - U.S, 1.e-4f); FSchnitt X = T < .5f ? U : V; X.S = S; const auto M = [T](float X0, float X1) { return X0 + (X1 - X0) * T; };
	X.M = {M(U.M.X, V.M.X), M(U.M.Y, V.M.Y)}; X.R = {M(U.R.X, V.R.X), M(U.R.Y, V.R.Y)}; const float N = std::hypot(X.R.X, X.R.Y); X.R = {X.R.X / N, X.R.Y / N}; X.Z = M(U.Z, V.Z); X.L = M(U.L, V.L); X.Re = M(U.Re, V.Re); return X;
}
size_t NahI(const std::vector<FSchnitt>& V, FPoint P) { size_t B = 0; float D = 1.e18f; for (size_t I = 0; I < V.size(); ++I) { const float X = V[I].M.X - P.X, Y = V[I].M.Y - P.Y; if (const float W = X * X + Y * Y; W < D) { D = W; B = I; } } return B; }
const FSchnitt& Nah(const std::vector<FSchnitt>& V, FPoint P) { return V[NahI(V, P)]; }
const FLinien& Linien()
{
	static const FLinien L = []
	{
		FLinien A; const std::vector<FPoint> Ring = {{-1806, -372}, {-1903, -594}, {-1972, -817}, {-2000, -1122}, {-1875, -1400}, {-1583, -1525}, {-1306, -1489}, {-1056, -1394}, {-778, -1414}, {-458, -1483}, {-139, -1475}, {111, -1386}, {417, -1192}, {778, -1172}, {1111, -1144}, {1417, -969}, {1694, -894}, {1839, -761}, {1869, -539}, {1867, -289}, {1917, -11}, {1933, 406}, {1944, 683}, {1944, 989}, {1833, 1225}, {1583, 1361}, {1306, 1397}, {1083, 1303}, {861, 1283}, {583, 1322}, {278, 1308}, {0, 1294}, {-278, 1461}, {-556, 1633}, {-861, 1642}, {-1139, 1517}, {-1244, 1211}, {-1239, 878}, {-1231, 544}, {-1231, 239}, {-1319, 17}, {-1556, -164}};
		A.L[0] = {Reihe(Glatt(Schritte(Bogen(Ring, true), 4.f, true), true, 90), kHalb, true), true};
		for (const FWahl& W : Wahl()) if (W.Bahn == 0) { const FSchnitt& X = Nah(A.L[0].P, W.Nahe); A.St.push_back({0, X.S, X.M, X.R, W.Name, W.bKreuz}); }
		// Die Querspange laeuft an beiden Enden genau auf ihr Kreuz am Ring zu
		const auto Vor = [&](const char* Name, float Q) { for (const FStelle& S : A.St) if (S.Name == Name) return FPoint{S.Ort.X + S.Rechts.X * Q, S.Ort.Y + S.Rechts.Y * Q}; return FPoint{0, 0}; };
		const std::vector<FPoint> Quer = {Vor("Westkreuz", kQuerstueck), Vor("Westkreuz", 80.f), Vor("Westkreuz", 170.f), {-944, -483}, {-556, -567}, {-111, -583}, {250, -561}, {556, -581}, {833, -706}, {980, -905}, Vor("Nordkreuz", 130.f), Vor("Nordkreuz", 70.f), Vor("Nordkreuz", kQuerstueck)};
		A.L[1] = {Reihe(Glatt(Schritte(Bogen(Quer, false), 4.f, false), false, 60), kHalb, false), false};
		for (const FWahl& W : Wahl()) if (W.Bahn == 1) { const FSchnitt& X = Nah(A.L[1].P, W.Nahe); A.St.push_back({1, X.S, X.M, X.R, W.Name, false}); }
		return A;
	}();
	return L;
}

/** Woran eine Strasse haengt: an einer Kreuzung am Bezirksrand, an einem Zubringer, an einer anderen Strasse oder an nichts. */
struct FEnde { enum class EArt { Frei, Stadt, Stelle, Strasse } Art = EArt::Frei; int A = 0, B = 0, C = 0; const char* Name = ""; };
FEnde Stadt(int T, int Seite, int K) { return {FEnde::EArt::Stadt, T, Seite, K, ""}; }
FEnde AnStelle(const char* Name, int Seite) { return {FEnde::EArt::Stelle, Seite, 0, 0, Name}; }
FEnde An(const char* Name) { return {FEnde::EArt::Strasse, 0, 0, 0, Name}; }
struct FLandweg { const char* Name; float Halb; int Haus; float Steil; FEnde Von, Nach; std::vector<FPoint> K; };
constexpr float kAllee = 6.f, kLandstrasse = 4.2f, kWeg = 3.6f; constexpr FPoint kKapOrt{350.f, 520.f};
FPoint Kap(float X, float Y) { return {X + kKapOrt.X, Y + kKapOrt.Y}; }
const std::vector<FLandweg>& Landwege()
{
	const FEnde Frei{}; static const std::vector<FLandweg> W = {
		// Zufahrten zur Autobahn
		{"Villenauffahrt", kZubringer, 0, .06f, AnStelle("Villenhügel", 1), Stadt(0, 3, 6), {}}, {"Museumsauffahrt", kZubringer, 0, .06f, AnStelle("Galerieviertel", 1), Stadt(1, 0, 6), {}}, {"Werksauffahrt", kZubringer, 0, .06f, AnStelle("Kesselwerk", -1), Stadt(8, 2, 7), {}}, {"Speicherauffahrt", kZubringer, 0, .06f, AnStelle("Speicherstadt", 1), Stadt(3, 1, 4), {}},
		{"Hafenauffahrt", kZubringer, 0, .06f, AnStelle("Hafen", 1), Stadt(7, 1, 4), {}}, {"Strandauffahrt", kZubringer, 0, .06f, AnStelle("Kap Halden", 1), Stadt(10, 2, 5), {}}, {"Bahnhofsauffahrt", kZubringer, 0, .06f, AnStelle("Bahnhof", 1), Stadt(9, 2, 4), {}}, {"Kanalauffahrt", kZubringer, 0, .06f, AnStelle("Theaterviertel", 1), Stadt(11, 3, 4), {}},
		{"Theaterauffahrt", kZubringer, 0, .06f, AnStelle("Theaterviertel", -1), Stadt(4, 0, 6), {}}, {"Opernauffahrt", kZubringer, 0, .06f, AnStelle("Opernviertel", 1), Stadt(2, 0, 3), {}}, {"Galerieauffahrt", kZubringer, 0, .06f, AnStelle("Opernviertel", -1), Stadt(1, 2, 6), {}}, {"Turmallee", kAllee, 4, .06f, AnStelle("Turmviertel", 1), Stadt(6, 0, 6), {}},
		// Alleen zwischen den Bezirken
		{"Opernallee", kAllee, 4, .05f, Stadt(6, 3, 2), Stadt(2, 1, 6), {}}, {"Casinoallee", kAllee, 4, .05f, Stadt(6, 2, 3), Stadt(10, 0, 3), {}}, {"Alte Allee", kAllee, 4, .05f, Stadt(5, 0, 2), Stadt(2, 2, 5), {}}, {"Brunnenallee", kAllee, 4, .05f, Stadt(5, 1, 2), Stadt(10, 3, 3), {}}, {"Haldenallee", kAllee, 4, .05f, Stadt(5, 0, 4), Stadt(6, 3, 5), {}},
		{"Kanalallee", kAllee, 4, .05f, Stadt(11, 1, 5), Stadt(2, 3, 7), {}}, {"Wasserallee", kAllee, 4, .05f, Stadt(5, 3, 3), Stadt(11, 2, 7), {}}, {"Bahnhofsallee", kAllee, 4, .05f, Stadt(9, 1, 3), Stadt(5, 2, 3), {}}, {"Fährstraße", kAllee, 4, .05f, Stadt(9, 0, 7), Stadt(11, 2, 1), {}}, {"Hafenallee", kAllee, 4, .05f, Stadt(10, 1, 4), Stadt(7, 3, 2), {}},
		{"Buchtallee", kAllee, 0, .05f, Stadt(6, 1, 2), Stadt(3, 2, 0), {}}, {"Strandallee", kAllee, 1, .05f, Stadt(9, 3, 1), Stadt(4, 1, 6), {}}, {"Mühlenstraße", kLandstrasse, 3, .06f, Stadt(0, 1, 7), Stadt(11, 0, 4), {}}, {"Höhenstraße", kLandstrasse, 2, .07f, Stadt(0, 0, 8), Stadt(1, 3, 1), {{-1010, -1050}, {-900, -1190}, {-740, -1200}}}, {"Schlotstraße", kLandstrasse, 0, .06f, Stadt(3, 0, 5), Stadt(8, 2, 5), {}},
		// Landstrassen
		{"Seestraße", kLandstrasse, 3, .07f, Stadt(1, 1, 4), AnStelle("Turmviertel", -1), {{140, -950}, {250, -850}, {345, -800}, {440, -770}, {545, -722}}},
		{"Weststraße", kLandstrasse, 3, .06f, Stadt(4, 3, 1), Stadt(0, 2, 4), {{-1960, 420}, {-2040, 260}, {-2030, 60}, {-1950, -120}, {-1862, -270}, {-1888, -420}, {-1790, -560}, {-1690, -590}}},
		{"Nordstraße", kLandstrasse, 2, .07f, AnStelle("Villenhügel", -1), AnStelle("Galerieviertel", -1), {{-2100, -960}, {-2170, -1130}, {-2100, -1330}, {-1950, -1520}, {-1760, -1650}, {-1520, -1650}, {-1280, -1600}, {-1080, -1500}, {-900, -1500}, {-740, -1610}, {-560, -1730}, {-370, -1740}, {-250, -1650}}},
		{"Nordbuchtstraße", kLandstrasse, 1, .07f, Stadt(8, 3, 6), An("Seestraße"), {{1330, -1430}, {1190, -1530}, {1010, -1560}, {850, -1440}, {760, -1300}, {690, -1190}, {640, -1080}, {500, -1000}, {478, -880}, {440, -770}}},
		{"Hochofenstraße", kLandstrasse, 0, .06f, Stadt(8, 1, 2), Stadt(8, 0, 2), {{2240, -1500}, {2260, -1700}, {2120, -1880}, {1900, -1950}, {1720, -1910}}},
		{"Molenweg", kLandstrasse, 0, .06f, AnStelle("Hafen", -1), Stadt(7, 2, 3), {{1998, 1010}, {1960, 1190}, {1840, 1330}, {1680, 1430}, {1530, 1430}, {1430, 1350}}},
		{"Strandstraße", kLandstrasse, 1, .06f, Stadt(4, 3, 6), An("Strandallee"), {{-2060, 1090}, {-1990, 1260}, {-1830, 1380}, {-1640, 1440}, {-1450, 1400}, {-1345, 1240}, {-1330, 1060}}},
		{"Kapstraße", kLandstrasse, 1, .06f, Frei, Frei, {Kap(512, 1394), Kap(420, 1412), Kap(300, 1436), Kap(170, 1440), Kap(40, 1462), Kap(-90, 1482), Kap(-210, 1500), Kap(-330, 1536), Kap(-404, 1606), Kap(-352, 1688), Kap(-230, 1716), Kap(-90, 1704), Kap(50, 1690), Kap(190, 1712), Kap(330, 1772), Kap(470, 1806), Kap(610, 1786), Kap(716, 1712), Kap(850, 1662), Kap(980, 1572), Kap(1084, 1484), Kap(1132, 1396), Kap(1086, 1316), Kap(966, 1290), Kap(840, 1308), Kap(724, 1346), Kap(620, 1366)}},
		{"Kapbrücke", kZubringer, 0, .06f, AnStelle("Kap Halden", -1), An("Kapstraße"), {{632, 1420}, {690, 1600}, {800, 1790}, Kap(512, 1394)}},
		{"Dünenstraße", kLandstrasse, 0, .06f, AnStelle("Bahnhof", -1), An("Kapstraße"), {{-700, 1730}, {-520, 1748}, {-350, 1790}, {-200, 1900}, {-130, 2010}, Kap(-404, 1606)}},
		{"Serpentinenweg", kWeg, 0, .085f, An("Kapstraße"), Frei, {Kap(716, 1712), Kap(684, 1664), Kap(628, 1612), Kap(588, 1556), Kap(604, 1524), Kap(642, 1532), Kap(706, 1578), Kap(776, 1612), Kap(832, 1610), Kap(846, 1584), Kap(806, 1566), Kap(728, 1530), Kap(672, 1484), Kap(656, 1444), Kap(680, 1424), Kap(722, 1444), Kap(766, 1470), Kap(792, 1492)}},
		{"Feuerweg", kWeg, 0, .07f, An("Kapstraße"), Frei, {Kap(1132, 1396), Kap(1180, 1386), Kap(1216, 1360), Kap(1240, 1336)}}, {"Möwenweg", kWeg, 1, .06f, An("Kapstraße"), An("Kapstraße"), {Kap(40, 1462), Kap(58, 1524), Kap(30, 1584), Kap(34, 1640), Kap(50, 1690)}},
		{"Dünenweg", kWeg, 1, .06f, An("Kapstraße"), An("Kapstraße"), {Kap(-210, 1500), Kap(-188, 1560), Kap(-196, 1610), Kap(-226, 1662), Kap(-230, 1716)}}, {"Fischerstieg", 3.4f, 1, .06f, An("Dünenweg"), An("Möwenweg"), {Kap(-196, 1610), Kap(-130, 1596), Kap(-50, 1606), Kap(30, 1584)}},
				// Die Vorstadt: krumme Wohnstrassen fuellen die Luecken zwischen den Bezirken im Kern
		{"Ahornweg", kLandstrasse, 4, 0.060f, An("Turmallee"), An("Opernauffahrt"), {{671, -413}, {454, -408}, {260, -408}, {93, -458}, {-68, -519}}},
		{"Lindenweg", kLandstrasse, 4, 0.060f, An("Turmallee"), An("Ahornweg"), {{704, -197}, {524, -169}, {385, -213}, {332, -308}, {371, -408}}},
		{"Speicherweg", kLandstrasse, 4, 0.060f, An("Turmallee"), An("Buchtallee"), {{677, -358}, {816, -386}, {904, -274}, {999, -205}}},
		{"Schleusenweg", kLandstrasse, 4, 0.060f, An("Mühlenstraße"), An("Kanalallee"), {{-1101, -280}, {-907, -280}, {-712, -280}, {-546, -269}, {-440, -136}, {-401, 3}, {-387, 92}}},
		{"Webergasse", kWeg, 1, 0.070f, An("Schleusenweg"), An("Schleusenweg"), {{-834, -280}, {-807, -408}, {-657, -452}, {-518, -402}, {-512, -241}}},
		{"Brückengasse", kLandstrasse, 4, 0.050f, An("Kanalallee"), An("Wasserallee"), {{-362, 81}, {-312, 198}, {-307, 309}, {-387, 414}}},
		{"Schauspielweg", kLandstrasse, 4, 0.050f, An("Alte Allee"), An("Opernallee"), {{-43, 287}, {79, 287}, {166, 203}, {210, 59}}},
		{"Marktstraße", kLandstrasse, 4, 0.050f, An("Haldenallee"), An("Casinoallee"), {{149, 342}, {246, 420}, {371, 481}, {468, 503}, {560, 509}}},
		{"Brunnengasse", kLandstrasse, 4, 0.050f, An("Marktstraße"), An("Brunnenallee"), {{266, 431}, {260, 559}, {238, 687}, {210, 759}}},
		{"Südstraße", kLandstrasse, 4, 0.060f, An("Bahnhofsallee"), An("Brunnenallee"), {{-448, 981}, {-365, 1120}, {-226, 1192}, {-46, 1148}, {99, 1059}, {171, 920}, {204, 776}}},
		{"Rangierweg", kWeg, 1, 0.060f, An("Südstraße"), An("Bahnhofsauffahrt"), {{-268, 1187}, {-329, 1314}, {-434, 1426}, {-573, 1492}, {-784, 1520}}},
		{"Rennbahnweg", kWeg, 1, 0.060f, An("Südstraße"), An("Strandauffahrt"), {{99, 1059}, {218, 1120}, {357, 1181}, {496, 1242}, {627, 1253}}},
		{"Gleisstraße", kLandstrasse, 4, 0.050f, An("Fährstraße"), An("Bahnhofsallee"), {{-751, 642}, {-634, 603}, {-551, 687}, {-562, 837}, {-496, 1003}}},
		{"Fischergasse", kLandstrasse, 4, 0.050f, An("Wasserallee"), An("Gleisstraße"), {{-407, 406}, {-484, 470}, {-596, 620}}},
		{"Zollstraße", kLandstrasse, 4, 0.050f, An("Casinoallee"), An("Hafenallee"), {{554, 531}, {704, 526}, {877, 559}, {971, 670}, {1004, 809}, {1016, 942}}},
		{"Reedergasse", kLandstrasse, 4, 0.050f, An("Hafenallee"), An("Strandauffahrt"), {{943, 948}, {999, 1076}, {971, 1198}, {816, 1231}, {627, 1259}}},
		{"Villenkehre", kWeg, 2, 0.085f, An("Höhenstraße"), An("Mühlenstraße"), {{-1018, -1024}, {-918, -941}, {-807, -997}, {-696, -924}, {-773, -786}, {-946, -780}, {-1057, -691}, {-1087, -552}, {-1184, -441}}},
		{"Ufergasse", kWeg, 1, 0.050f, An("Kanalauffahrt"), An("Fährstraße"), {{-1146, 470}, {-1151, 559}, {-1018, 637}, {-893, 620}, {-790, 581}}},
{"Haldenblick", kWeg, 0, .085f, An("Seestraße"), Frei, {{345, -800}, {385, -842}, {425, -885}, {405, -925}, {335, -905}, {245, -888}, {192, -912}, {212, -948}, {300, -962}, {388, -980}, {412, -1016}, {370, -1040}, {290, -1020}, {215, -1000}, {182, -1026}, {205, -1062}, {258, -1080}, {296, -1074}}}};
	return W;
}

struct FBau { std::vector<FBahn> B; int Zubringer0 = 0, Land0 = 0; };
/** Hoehen einer Strasse am Boden: folgt dem Gelaende, aber weich und nie steiler als erlaubt. Ueber Wasser hebt sie sich zur Bruecke. */
void Legen(std::vector<FSchnitt>& P, float Steil, bool bRund, float Anfang, float Ende)
{
	const size_t N = P.size(); std::vector<float> H(N); for (size_t I = 0; I < N; ++I) { const float U = Uferweit(P[I].M); H[I] = std::max(kUnten, land::Natur(P[I].M) + .15f); if (U < 7.f) { H[I] = 5.2f; P[I].bErde = false; } else P[I].bErde = true; }
	const auto Fest = [&] { if (Anfang > -90.f) H[0] = Anfang; if (Ende > -90.f) H[N - 1] = Ende; if (bRund) H[N - 1] = H[0]; };
	const auto Glaetten = [&](int Mal) { for (int K = 0; K < Mal; ++K) { std::vector<float> G = H; for (size_t I = 0; I < N; ++I) { const size_t V = I ? I - 1 : bRund ? N - 2 : 0, W = I + 1 < N ? I + 1 : bRund ? 1 : N - 1; G[I] = (H[V] + 2.f * H[I] + H[W]) * .25f; } H = G; Fest(); } };
	Fest(); Glaetten(120);
	for (int Runde = 0; Runde < 12; ++Runde)
	{
		std::vector<float> A = H, B = H; for (int Doppelt = 0; Doppelt < (bRund ? 2 : 1); ++Doppelt)
		{
			for (size_t I = 1; I < N; ++I) { const float D = Steil * (P[I].S - P[I - 1].S); A[I] = std::clamp(A[I], A[I - 1] - D, A[I - 1] + D); } if (bRund) A[0] = A[N - 1];
			for (size_t I = N - 1; I-- > 0;) { const float D = Steil * (P[I + 1].S - P[I].S); B[I] = std::clamp(B[I], B[I + 1] - D, B[I + 1] + D); } if (bRund) B[N - 1] = B[0];
		}
		for (size_t I = 0; I < N; ++I) H[I] = (A[I] + B[I]) * .5f;
		Fest(); Glaetten(6);
	}
	for (size_t I = 0; I < N; ++I) P[I].Z = H[I];
}

FBau Bauen()
{
	FBau G; const FLinien& L = Linien(); const std::vector<FStelle>& St = L.St;
	for (int I = 0; I < kAutobahnen; ++I) G.B.push_back({I ? "Querspange" : "Hafenring", EBahn::Ring, L.L[I].bRund, -1, L.L[I].P, 0, kHalb});
	const auto Finden = [&](const std::string& Name) -> const FStelle& { for (const FStelle& S : St) if (S.Name == Name) return S; return St[0]; };
	// --- Landstrassen und Alleen zuerst: Verlauf und Hoehe auf dem Gelaende
	std::vector<FBahn> Land; const auto Strasse0 = [&](const char* Name) -> const FBahn& { for (const FBahn& B : Land) if (B.Name == Name) return B; return Land[0]; };
	for (const FLandweg& W : Landwege())
	{
		const bool bRund = W.Von.Art == FEnde::EArt::Frei && W.Nach.Art == FEnde::EArt::Frei; std::vector<FPoint> K = W.K; FPoint P[2], V[2]; float Z[2] = {-99.f, -99.f}, Ab[2] = {0.f, 0.f}; bool bGerade[2] = {false, false};
		for (int E = 0; E < 2; ++E)
		{
			const FEnde& X = E ? W.Nach : W.Von; if (X.Art == FEnde::EArt::Stadt) { const FRandknoten R = Randknoten(X.A, X.B, X.C); P[E] = {R.Ort.X + R.Raus.X * 9.6f, R.Ort.Y + R.Raus.Y * 9.6f}; V[E] = R.Raus; Z[E] = kUnten; bGerade[E] = true; }
			else if (X.Art == FEnde::EArt::Stelle) { const FStelle& S = Finden(X.Name); const float Q = static_cast<float>(X.A); P[E] = {S.Ort.X + S.Rechts.X * Q * kQuerstueck, S.Ort.Y + S.Rechts.Y * Q * kQuerstueck}; V[E] = {S.Rechts.X * Q, S.Rechts.Y * Q}; Z[E] = kUnten; bGerade[E] = true; }
			else if (X.Art == FEnde::EArt::Strasse) { const FBahn& B = Strasse0(X.Name); const FSchnitt& N = Nah(B.P, E ? K.back() : K.front()); (E ? K.back() : K.front()) = N.M; Z[E] = N.Z; Ab[E] = B.Halb; }
		}
		if (bGerade[0]) { K.insert(K.begin(), {P[0], {P[0].X + V[0].X * 22.f, P[0].Y + V[0].Y * 22.f}}); } if (bGerade[1]) { K.push_back({P[1].X + V[1].X * 22.f, P[1].Y + V[1].Y * 22.f}); K.push_back(P[1]); }
		std::vector<FPoint> F; if (W.K.empty()) { const float D = Weit(P[0], P[1]) * .42f; for (int I = 0; I <= 160; ++I) { const float T = static_cast<float>(I) / 160.f, U = 1.f - T; const FPoint B1{P[0].X + V[0].X * D, P[0].Y + V[0].Y * D}, B2{P[1].X + V[1].X * D, P[1].Y + V[1].Y * D}; F.push_back({P[0].X * U * U * U + 3.f * B1.X * U * U * T + 3.f * B2.X * U * T * T + P[1].X * T * T * T, P[0].Y * U * U * U + 3.f * B1.Y * U * U * T + 3.f * B2.Y * U * T * T + P[1].Y * T * T * T}); } } else F = Bogen(K, bRund);
		FBahn B{W.Name, EBahn::Land, bRund, -1, Reihe(Glatt(Schritte(F, 2.f, bRund), bRund, 8), W.Halb, bRund), W.Haus, W.Halb}; Legen(B.P, W.Steil, bRund, Z[0], Z[1]);
		const float Lang = B.Lang(); for (int E = 0; E < 2; ++E)
		{
			const bool bAn = Ab[E] > 0.f, bStadt = (E ? W.Nach : W.Von).Art == FEnde::EArt::Stadt; if (!bAn && !bStadt) continue; // Einmuendung: wird am Rand der anderen Strasse breiter
			for (FSchnitt& X : B.P) { const float D = (E ? Lang - X.S : X.S) - Ab[E]; if (D < 7.f) X.L = X.Re = W.Halb + 4.f * (1.f - std::max(D, 0.f) / 7.f) * (1.f - std::max(D, 0.f) / 7.f); if (D < 3.f) X.Z -= .012f; }
			if (bAn) B.P.erase(std::remove_if(B.P.begin(), B.P.end(), [&](const FSchnitt& X) { return (E ? Lang - X.S : X.S) < Ab[E] - 1.6f; }), B.P.end());
		}
		if (W.Nach.Art == FEnde::EArt::Frei && !bRund) for (FSchnitt& X : B.P) if (const float D = Lang - X.S; D < 24.f) X.L = X.Re = W.Halb + 5.4f * Weich((24.f - D) / 10.f); // Wendeplatz am Ende
		const float S0 = B.P.front().S; for (FSchnitt& X : B.P)
		{
			X.S -= S0; if (!X.bErde) { X.WandL = X.WandR = 1; continue; }
			if (X.S < 14.f || B.P.back().S - S0 - X.S < 14.f) continue;
			for (const float Q : {-1.f, 1.f}) { const float Unten = std::min(land::Natur(Aus3(X, Q * (W.Halb + 8.f))), land::Natur(Aus3(X, Q * (W.Halb + 14.f)))); if (Unten < X.Z - 2.4f) (Q < 0.f ? X.WandL : X.WandR) = 3; }
		}
		Land.push_back(B);
	}
	// --- Hoehe der Autobahnen: am Boden, wo Platz ist, sonst auf Stuetzen. Ueber jeder Strasse bleibt genug Luft.
	for (int A = 0; A < kAutobahnen; ++A)
	{
		std::vector<FSchnitt>& P = G.B[static_cast<size_t>(A)].P; const bool bRund = L.L[A].bRund; const size_t N = P.size(); const float Lang = P.back().S; std::vector<float> H(N), Erd(N); std::vector<bool> bHoch(N, false);
		const auto Bei = [&](float S0, float S1) { const float D = std::fabs(S0 - S1); return bRund ? std::min(D, Lang - D) : D; };
		for (size_t I = 0; I < N; ++I) { Erd[I] = land::Natur(P[I].M); H[I] = std::max(Erd[I] + .7f, 1.2f); if (Stadtweit(P[I].M) < 60.f) { H[I] = std::max(H[I], kHoch); bHoch[I] = true; } if (Uferweit(P[I].M) < 16.f) { H[I] = std::max(H[I], kHoch + 1.5f); bHoch[I] = true; } }
		const auto Ueber = [&](FPoint M, float Z, float Rand) { const size_t J = NahI(P, M); if (Weit(P[J].M, M) > Rand) return; const float S = P[J].S; for (size_t I = 0; I < N; ++I) if (Bei(P[I].S, S) < 30.f) { H[I] = std::max(H[I], Z + 7.4f); bHoch[I] = true; } };
		for (const FBahn& B : Land) for (size_t I = 0; I < B.P.size(); I += 4) Ueber(B.P[I].M, B.P[I].Z, 11.f);
		for (float S = -20.f; S < 120.f; S += 8.f) Ueber(bruecke::Punkt(S, 0.f), bruecke::Hoehe(S), 14.f);
		for (const FStelle& S : St) if (S.Bahn == A) for (size_t I = 0; I < N; ++I) if (Bei(P[I].S, S.S) < 256.f) { H[I] = std::max(H[I], kHoch); bHoch[I] = true; }
		if (!bRund) { for (size_t I = 0; I < N; ++I) { const float E = std::min(P[I].S, Lang - P[I].S); if (E < 40.f) H[I] = kUnten; } }
		const auto Kante = [&] { for (int M = 0; M < (bRund ? 2 : 1); ++M) { for (size_t I = 1; I < N; ++I) H[I] = std::max(H[I], H[I - 1] - .034f * (P[I].S - P[I - 1].S)); if (bRund) H[0] = std::max(H[0], H[N - 1]); for (size_t I = N - 1; I-- > 0;) H[I] = std::max(H[I], H[I + 1] - .034f * (P[I + 1].S - P[I].S)); if (bRund) H[N - 1] = std::max(H[N - 1], H[0]); } }; Kante();
		if (!bRund) for (size_t I = 0; I < N; ++I) { const float E = std::min(P[I].S, Lang - P[I].S); H[I] = std::min(H[I], E < 24.f ? kUnten : kUnten + (E - 24.f) * .055f); }
		for (int M = 0; M < 260; ++M) { std::vector<float> Q = H; for (size_t I = 0; I < N; ++I) { if (!bRund && (I == 0 || I + 1 == N)) continue; const size_t V = I ? I - 1 : N - 2, W = I + 1 < N ? I + 1 : 1; Q[I] = (H[V] + 2.f * H[I] + H[W]) * .25f; } if (bRund) Q[N - 1] = Q[0]; H = Q; }
		for (size_t I = 0; I < N; ++I) { float Frei = 1.e9f; for (const FStelle& S : St) if (S.Bahn == A) Frei = std::min(Frei, Bei(P[I].S, S.S)); const float T = Weich((Frei - 252.f) / 190.f); P[I].Z = kHoch + (H[I] - kHoch) * T; P[I].bErde = !bHoch[I] && P[I].Z - Erd[I] < 5.f; }
		for (size_t I = 0; I < N; ++I) if (P[I].bErde) { size_t J = I; while (J < N && P[J].bErde) ++J; if (J - I < 22 && I && J < N) for (size_t K = I; K < J; ++K) P[K].bErde = false; I = J; } // keine kurzen Daemme
		if (!bRund) for (FSchnitt& X : P) { const float E = std::min(X.S, Lang - X.S); if (X.Z < 1.6f) X.bErde = true; 
			if (E < 60.f) X.L = X.Re = kZubringer + (kHalb - kZubringer) * Weich(E / 60.f); }
		for (FSchnitt& X : P) X.WandL = X.WandR = X.bErde ? (X.Z > 1.f ? 3 : 0) : 1;
	}
	// --- Rampen: vier je Stelle, an der Autobahn entlang. Seite +1 rechts, -1 links. Vor: laeuft mit bis zum Zubringer, sonst von ihm weg.
	for (size_t I = 0; I < St.size(); ++I) for (const float Seite : {1.f, -1.f}) for (const bool bVor : {true, false})
	{
		const FStelle& S0 = St[I]; const FBahn& Ring = G.B[static_cast<size_t>(S0.Bahn)]; FBahn B{S0.Name, EBahn::Rampe, false, static_cast<int>(I), {}, 0, kRampe}; std::vector<FSchnitt> V;
		for (float Weg = 0.f; Weg <= kRampeLang - kZubringer + .3f; Weg += 3.f)
		{
			Weg = std::min(Weg, kRampeLang - kZubringer + .25f); const float Q = RampeQ(Weg); const FSchnitt X = Schnitt(Ring, S0.S + (bVor ? -1.f : 1.f) * (kRampeLang - Weg)); FSchnitt R{Aus3(X, Seite * Q), X.R, 0.f, RampeHoch(Weg) + (X.Z - kHoch) * (Weg < 30.f ? 1.f : 0.f), kRampe, kRampe};
			const bool bEigen = Q - kRampe >= kFrei; const float Innen = bEigen ? kRampe : Q - kHalb; const float Ende = kRampeLang - kZubringer - Weg, Mehr = Ende < 8.f ? 5.f * (1.f - Ende / 8.f) * (1.f - Ende / 8.f) : 0.f; // unten weitet sich die Einmuendung
			(Seite > 0.f ? R.L : R.Re) = Innen + Mehr; (Seite > 0.f ? R.Re : R.L) = kRampe + Mehr; const unsigned char Zu = R.Z > .75f ? 1 : 0; (Seite > 0.f ? R.WandR : R.WandL) = Q + kRampe > kHalb + .1f ? Zu : 0; (Seite > 0.f ? R.WandL : R.WandR) = bEigen ? Zu : 0;
			if (Q + kRampe > kHalb + .02f) V.push_back(R);
		}
		if (!bVor) std::reverse(V.begin(), V.end());
		float S = 0.f; for (size_t J = 0; J < V.size(); ++J) { if (J) S += Weit(V[J - 1].M, V[J].M); V[J].S = S; }
		B.P = V; G.B.push_back(B);
	}
	// Wo eine Rampe an der Autobahn liegt, hat sie keine Wand. Zur Stadt hin steht Laermschutz.
	for (int A = 0; A < kAutobahnen; ++A) for (FSchnitt& X : G.B[static_cast<size_t>(A)].P)
	{
		const float Rund = G.B[static_cast<size_t>(A)].Lang(); float Frei = 1.e9f; for (const FStelle& S : St)
		{
			if (S.Bahn != A) continue;
			const float D = A ? X.S - S.S : std::remainder(X.S - S.S, Rund), Weg = kRampeLang - std::fabs(D); Frei = std::min(Frei, std::fabs(D)); if (Weg < 0.f || Weg > kRampeLang) continue;
			const float Q = RampeQ(Weg); if (Q + kRampe > kHalb && Q - kRampe < kFrei) X.WandL = X.WandR = 0;
		}
		for (const float Q : {-1.f, 1.f}) { unsigned char& W = Q < 0.f ? X.WandL : X.WandR; if (W == 1 && Frei > 262.f && Stadtweit(Aus3(X, Q * 30.f)) < 70.f) W = 2; }
	}
	// --- Zubringer: das Stueck unter der Autobahn zwischen den Rampen
	G.Zubringer0 = static_cast<int>(G.B.size()); for (size_t I = 0; I < St.size(); ++I)
	{
		const FStelle& S = St[I]; std::vector<FPoint> P; for (int J = 0; J <= 22; ++J) { const float Q = kQuerstueck - 2.f * kQuerstueck * static_cast<float>(J) / 22.f; P.push_back({S.Ort.X + S.Rechts.X * Q, S.Ort.Y + S.Rechts.Y * Q}); }
		FBahn B{S.Name, EBahn::Zubringer, false, static_cast<int>(I), Reihe(P, kZubringer, false), 0, kZubringer}; for (FSchnitt& Y : B.P) { Y.Z = kUnten + .008f; Y.bErde = true; } G.B.push_back(B);
	}
	G.Land0 = static_cast<int>(G.B.size()); G.B.insert(G.B.end(), Land.begin(), Land.end()); return G;
}
const FBau& Bau() { static const FBau G = Bauen(); return G; }

/** Felder von 32 Metern, darin die Stuecke jeder Bahn, damit das Nachsehen schnell geht. */
struct FFeld { int X0 = 0, Y0 = 0, NX = 0, NY = 0; std::vector<std::vector<std::pair<int, int>>> Liste; };
constexpr float kFeld = 32.f;
const FFeld& Feld()
{
	static const FFeld F = []
	{
		FFeld A; float X0 = 1.e9f, X1 = -1.e9f, Y0 = 1.e9f, Y1 = -1.e9f; const std::vector<FBahn>& B = Bau().B; for (const FBahn& C : B) for (const FSchnitt& X : C.P) { X0 = std::min(X0, X.M.X); X1 = std::max(X1, X.M.X); Y0 = std::min(Y0, X.M.Y); Y1 = std::max(Y1, X.M.Y); }
		A.X0 = static_cast<int>(std::floor(X0 / kFeld)) - 1; A.Y0 = static_cast<int>(std::floor(Y0 / kFeld)) - 1; A.NX = static_cast<int>(std::floor(X1 / kFeld)) + 2 - A.X0; A.NY = static_cast<int>(std::floor(Y1 / kFeld)) + 2 - A.Y0; A.Liste.resize(static_cast<size_t>(A.NX * A.NY));
		for (size_t C = 0; C < B.size(); ++C) for (size_t I = 0; I + 1 < B[C].P.size(); ++I)
		{
			const FSchnitt &U = B[C].P[I], &V = B[C].P[I + 1]; float AX = 1.e9f, BX = -1.e9f, AY = 1.e9f, BY = -1.e9f; for (const FSchnitt* X : {&U, &V}) for (const float Q : {-X->L - 1.f, X->Re + 1.f}) { const FPoint P = Aus3(*X, Q); AX = std::min(AX, P.X); BX = std::max(BX, P.X); AY = std::min(AY, P.Y); BY = std::max(BY, P.Y); }
			for (int Y = static_cast<int>(std::floor(AY / kFeld)); Y <= static_cast<int>(std::floor(BY / kFeld)); ++Y) for (int X = static_cast<int>(std::floor(AX / kFeld)); X <= static_cast<int>(std::floor(BX / kFeld)); ++X) { const int NX = X - A.X0, NY = Y - A.Y0; if (NX >= 0 && NY >= 0 && NX < A.NX && NY < A.NY) A.Liste[static_cast<size_t>(NX + NY * A.NX)].push_back({static_cast<int>(C), static_cast<int>(I)}); }
		}
		return A;
	}();
	return F;
}
template <class T> void Umher(FPoint P, float Weite, T Ruf)
{
	const FFeld& F = Feld(); const int R = static_cast<int>(std::ceil(Weite / kFeld)), MX = static_cast<int>(std::floor(P.X / kFeld)) - F.X0, MY = static_cast<int>(std::floor(P.Y / kFeld)) - F.Y0;
	for (int Y = std::max(0, MY - R); Y <= std::min(F.NY - 1, MY + R); ++Y) for (int X = std::max(0, MX - R); X <= std::min(F.NX - 1, MX + R); ++X) for (const auto& E : F.Liste[static_cast<size_t>(X + Y * F.NX)]) Ruf(E.first, E.second);
}
/** Lage zwischen zwei Schnitten. T 0 bis 1, Q nach rechts. */
bool Zwischen(const FSchnitt& A, const FSchnitt& B, FPoint P, float& T, float& Q)
{
	const float D0 = (P.X - A.M.X) * A.R.Y - (P.Y - A.M.Y) * A.R.X, D1 = (P.X - B.M.X) * B.R.Y - (P.Y - B.M.Y) * B.R.X; if (D0 < 0.f || D1 > 0.f || D0 - D1 < 1.e-6f) return false; // Vor ist (R.Y, -R.X)
	T = D0 / (D0 - D1); const FPoint M{A.M.X + (B.M.X - A.M.X) * T, A.M.Y + (B.M.Y - A.M.Y) * T}, R{A.R.X + (B.R.X - A.R.X) * T, A.R.Y + (B.R.Y - A.R.Y) * T}; Q = ((P.X - M.X) * R.X + (P.Y - M.Y) * R.Y) / std::hypot(R.X, R.Y); return true;
}
}

const std::vector<FBahn>& Bahnen() { return Bau().B; }
const std::vector<FStelle>& Stellen() { return Linien().St; }
FPoint Quer(const FSchnitt& X, float Q) { return Aus3(X, Q); }
float Dreh(const FSchnitt& X) { return std::atan2(-X.R.X, X.R.Y) * kGrad; }
FSchnitt Schnitt(const FBahn& B, float S) { return Zwischenschnitt(B.P, B.bRund, S); }
void Autobahnweit(FPoint P, float& Weit0, float& Stelle)
{
	float Best = 1.e18f, S = 0.f; int A = 0; for (int I = 0; I < kAutobahnen; ++I) { const std::vector<FSchnitt>& V = Linien().L[I].P; for (size_t J = 0; J < V.size(); J += 4) { const float X = V[J].M.X - P.X, Y = V[J].M.Y - P.Y, D = X * X + Y * Y; if (D < Best) { Best = D; S = V[J].S; A = I; } } }
	Weit0 = std::sqrt(Best); Stelle = 1.e9f; const float L = Linien().L[A].P.back().S; for (const FStelle& T : Linien().St) if (T.Bahn == A) { const float D = std::fabs(T.S - S); Stelle = std::min(Stelle, Linien().L[A].bRund ? std::min(D, L - D) : D); } if (A == 1) Stelle = std::min({Stelle, S, L - S});
}
float Steigung(const FBahn& B, float S) { const float L = B.Lang(), A = B.bRund ? S - 1.5f : std::max(S - 1.5f, 0.f), E = B.bRund ? S + 1.5f : std::min(S + 1.5f, L); return (Schnitt(B, E).Z - Schnitt(B, A).Z) / std::max(E - A, .1f); }
bool Finde(FPoint P, float Bis, FAuf& Aus)
{
	Aus = {}; float Best = -1.e9f; const std::vector<FBahn>& B = Bau().B; Umher(P, 0.f, [&](int C, int I)
	{
		const FSchnitt &U = B[static_cast<size_t>(C)].P[static_cast<size_t>(I)], &V = B[static_cast<size_t>(C)].P[static_cast<size_t>(I + 1)]; float T, Q; if (!Zwischen(U, V, P, T, Q)) return;
		if (Q < -(U.L + (V.L - U.L) * T) - .02f || Q > U.Re + (V.Re - U.Re) * T + .02f) return;
		const float Z = U.Z + (V.Z - U.Z) * T; if (Z > Bis || Z <= Best) return; Best = Z; Aus = {C, U.S + (V.S - U.S) * T, Q, Z};
	});
	return Aus.Bahn >= 0;
}
bool ImWeg(FPoint P, float Rand)
{
	bool bDa = false; const std::vector<FBahn>& B = Bau().B; Umher(P, Rand, [&](int C, int I)
	{
		if (bDa) return;
		const FSchnitt &U = B[static_cast<size_t>(C)].P[static_cast<size_t>(I)], &V = B[static_cast<size_t>(C)].P[static_cast<size_t>(I + 1)]; float T, Q; if (Zwischen(U, V, P, T, Q)) bDa = Q > -(U.L + (V.L - U.L) * T) - Rand && Q < U.Re + (V.Re - U.Re) * T + Rand;
	});
	return bDa;
}
bool Naechste(FPoint P, float Hoch, float Weit0, FAuf& Aus)
{
	Aus = {}; float Best = Weit0; const std::vector<FBahn>& B = Bau().B; Umher(P, Weit0, [&](int C, int I)
	{
		const FSchnitt &U = B[static_cast<size_t>(C)].P[static_cast<size_t>(I)], &V = B[static_cast<size_t>(C)].P[static_cast<size_t>(I + 1)]; const float DX = V.M.X - U.M.X, DY = V.M.Y - U.M.Y, T = std::clamp(((P.X - U.M.X) * DX + (P.Y - U.M.Y) * DY) / (DX * DX + DY * DY), 0.f, 1.f), Z = U.Z + (V.Z - U.Z) * T;
		const FPoint M{U.M.X + DX * T, U.M.Y + DY * T}; const float D = std::hypot(P.X - M.X, P.Y - M.Y) + std::fabs(Z - Hoch) * 2.f; if (D < Best) { Best = D; Aus = {C, U.S + (V.S - U.S) * T, (P.X - M.X) * U.R.X + (P.Y - M.Y) * U.R.Y, Z}; }
	});
	return Aus.Bahn >= 0;
}
}
