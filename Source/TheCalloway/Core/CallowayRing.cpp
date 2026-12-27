#include "CallowayRing.h"
#include "CallowayNetz.h"
#include "CallowayBecken.h"
#include "CallowayBruecke.h"
#include "CallowayLand.h"
#include <algorithm>
#include <cmath>
#include <map>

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

/** Woran eine Strasse haengt: am Ende einer Stadtstrasse (Netz), an einem Zubringer, an einer anderen Strasse oder an nichts. */
struct FEnde { enum class EArt { Frei, Netz, Stelle, Strasse } Art = EArt::Frei; int A = 0; FPoint P{0.f, 0.f}; const char* Name = ""; };
FEnde Stadt(float X, float Y) { return {FEnde::EArt::Netz, 0, {X, Y}, ""}; }
FEnde AnStelle(const char* Name, int Seite) { return {FEnde::EArt::Stelle, Seite, {0.f, 0.f}, Name}; }
FEnde An(const char* Name) { return {FEnde::EArt::Strasse, 0, {0.f, 0.f}, Name}; }
struct FLandweg { const char* Name; float Halb; int Haus; float Steil; FEnde Von, Nach; std::vector<FPoint> K; };
constexpr float kAllee = 6.f, kLandstrasse = 4.2f, kWeg = 3.6f; constexpr FPoint kKapOrt{350.f, 520.f};
FPoint Kap(float X, float Y) { return {X + kKapOrt.X, Y + kKapOrt.Y}; }
const std::vector<FLandweg>& Landwege()
{
	const FEnde Frei{}; static const std::vector<FLandweg> W = {
		// Landstrassen
		{"Seestraße", kLandstrasse, 3, .07f, Stadt(39, -899), AnStelle("Turmviertel", -1), {{140, -930}, {250, -850}, {345, -800}, {440, -770}, {545, -722}}},
		{"Weststraße", kLandstrasse, 3, .06f, Stadt(-2040, 500), Stadt(-1800, -610), {{-2070, 440}, {-2060, 260}, {-2030, 60}, {-1950, -120}, {-1862, -270}, {-1888, -420}, {-1860, -560}}},
		{"Höhenstraße", kLandstrasse, 2, .07f, Stadt(-900, -940), Stadt(-640, -960), {{-840, -975}, {-770, -950}, {-700, -930}}},
		{"Nordstraße", kLandstrasse, 2, .07f, AnStelle("Villenhügel", -1), AnStelle("Galerieviertel", -1), {{-2100, -960}, {-2170, -1130}, {-2100, -1330}, {-1950, -1520}, {-1760, -1650}, {-1520, -1650}, {-1280, -1600}, {-1080, -1500}, {-900, -1500}, {-740, -1610}, {-560, -1730}, {-370, -1740}, {-250, -1650}}},
		{"Nordbuchtstraße", kLandstrasse, 1, .07f, Stadt(1490, -1510), An("Seestraße"), {{1400, -1500}, {1290, -1440}, {1190, -1530}, {1010, -1560}, {850, -1440}, {760, -1300}, {690, -1190}, {640, -1080}, {500, -1000}, {478, -880}, {440, -770}}},
		{"Hochofenstraße", kLandstrasse, 0, .06f, Stadt(2080, -1100), Stadt(1890, -1830), {{2130, -1080}, {2215, -1180}, {2260, -1400}, {2240, -1620}, {2130, -1800}, {1990, -1880}}},
		{"Molenweg", kLandstrasse, 0, .06f, AnStelle("Hafen", -1), Frei, {{2030, 1015}, {2012, 1180}, {1930, 1310}, {1790, 1405}, {1600, 1440}, {1400, 1440}, {1200, 1360}}},
		{"Strandstraße", kLandstrasse, 1, .06f, Stadt(-2040, 930), Stadt(-1720, 1330), {{-2080, 990}, {-2070, 1100}, {-1990, 1260}, {-1880, 1370}, {-1780, 1390}}},
		{"Kapstraße", kLandstrasse, 1, .06f, Frei, Frei, {Kap(512, 1394), Kap(420, 1412), Kap(300, 1436), Kap(170, 1440), Kap(40, 1462), Kap(-90, 1482), Kap(-210, 1500), Kap(-330, 1536), Kap(-404, 1606), Kap(-352, 1688), Kap(-230, 1716), Kap(-90, 1704), Kap(50, 1690), Kap(190, 1712), Kap(330, 1772), Kap(470, 1806), Kap(610, 1786), Kap(716, 1712), Kap(850, 1662), Kap(980, 1572), Kap(1084, 1484), Kap(1132, 1396), Kap(1086, 1316), Kap(966, 1290), Kap(840, 1308), Kap(724, 1346), Kap(620, 1366)}},
		{"Kapbrücke", kZubringer, 0, .06f, AnStelle("Kap Halden", -1), An("Kapstraße"), {{632, 1420}, {690, 1600}, {800, 1790}, Kap(512, 1394)}},
		{"Dünenstraße", kLandstrasse, 0, .06f, AnStelle("Bahnhof", -1), An("Kapstraße"), {{-700, 1730}, {-520, 1748}, {-350, 1790}, {-200, 1900}, {-130, 2010}, Kap(-404, 1606)}},
		{"Südweststraße", kLandstrasse, 1, .06f, Stadt(-1380, 1270), An("Dünenstraße"), {{-1330, 1330}, {-1290, 1440}, {-1180, 1560}, {-1020, 1660}, {-870, 1725}, {-745, 1722}}},
		{"Serpentinenweg", kWeg, 0, .085f, An("Kapstraße"), Frei, {Kap(716, 1712), Kap(684, 1664), Kap(628, 1612), Kap(588, 1556), Kap(604, 1524), Kap(642, 1532), Kap(706, 1578), Kap(776, 1612), Kap(832, 1610), Kap(846, 1584), Kap(806, 1566), Kap(728, 1530), Kap(672, 1484), Kap(656, 1444), Kap(680, 1424), Kap(722, 1444), Kap(766, 1470), Kap(792, 1492)}},
		{"Feuerweg", kWeg, 0, .07f, An("Kapstraße"), Frei, {Kap(1132, 1396), Kap(1180, 1386), Kap(1216, 1360), Kap(1240, 1336)}}, {"Möwenweg", kWeg, 1, .06f, An("Kapstraße"), An("Kapstraße"), {Kap(40, 1462), Kap(58, 1524), Kap(30, 1584), Kap(34, 1640), Kap(50, 1690)}},
		{"Dünenweg", kWeg, 1, .06f, An("Kapstraße"), An("Kapstraße"), {Kap(-210, 1500), Kap(-188, 1560), Kap(-196, 1610), Kap(-226, 1662), Kap(-230, 1716)}}, {"Fischerstieg", 3.4f, 1, .06f, An("Dünenweg"), An("Möwenweg"), {Kap(-196, 1610), Kap(-130, 1596), Kap(-50, 1606), Kap(30, 1584)}},
		{"Villenkehre", kWeg, 2, 0.085f, An("Höhenstraße"), Stadt(-960, -770), {{-770, -950}, {-700, -890}, {-690, -820}, {-760, -760}, {-860, -730}}},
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

/** Am Kesselwerk kreuzt draussen eine Allee: Dort gibt es keine Auffahrt nach Norden. */
bool Hat(const FStelle& S, float Seite, bool bVor) { return !(S.Name == "Kesselwerk" && Seite < 0.f && bVor); }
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
			const FEnde& X = E ? W.Nach : W.Von; if (X.Art == FEnde::EArt::Netz) { const FPoint N = netz::Nah(X.P, 60.f).Weit < 60.f ? netz::Bei(netz::Strassen()[static_cast<size_t>(netz::Nah(X.P, 60.f).Strasse)], netz::Nah(X.P, 60.f).S).P : X.P; if (E) K.push_back(N); else K.insert(K.begin(), N); Z[E] = kUnten; }
			else if (X.Art == FEnde::EArt::Stelle) { const FStelle& S = Finden(X.Name); const float Q = static_cast<float>(X.A); P[E] = {S.Ort.X + S.Rechts.X * Q * kQuerstueck, S.Ort.Y + S.Rechts.Y * Q * kQuerstueck}; V[E] = {S.Rechts.X * Q, S.Rechts.Y * Q}; Z[E] = kUnten; bGerade[E] = true; }
			else if (X.Art == FEnde::EArt::Strasse) { const FBahn& B = Strasse0(X.Name); const FSchnitt& N = Nah(B.P, E ? K.back() : K.front()); (E ? K.back() : K.front()) = N.M; Z[E] = N.Z; Ab[E] = B.Halb; }
		}
		if (bGerade[0]) { K.insert(K.begin(), {P[0], {P[0].X + V[0].X * 22.f, P[0].Y + V[0].Y * 22.f}}); } if (bGerade[1]) { K.push_back({P[1].X + V[1].X * 22.f, P[1].Y + V[1].Y * 22.f}); K.push_back(P[1]); }
		std::vector<FPoint> F; if (W.K.empty()) { const float D = Weit(P[0], P[1]) * .42f; for (int I = 0; I <= 160; ++I) { const float T = static_cast<float>(I) / 160.f, U = 1.f - T; const FPoint B1{P[0].X + V[0].X * D, P[0].Y + V[0].Y * D}, B2{P[1].X + V[1].X * D, P[1].Y + V[1].Y * D}; F.push_back({P[0].X * U * U * U + 3.f * B1.X * U * U * T + 3.f * B2.X * U * T * T + P[1].X * T * T * T, P[0].Y * U * U * U + 3.f * B1.Y * U * U * T + 3.f * B2.Y * U * T * T + P[1].Y * T * T * T}); } } else F = Bogen(K, bRund);
		FBahn B{W.Name, EBahn::Land, bRund, -1, Reihe(Glatt(Schritte(F, 2.f, bRund), bRund, 8), W.Halb, bRund), W.Haus, W.Halb}; Legen(B.P, W.Steil, bRund, Z[0], Z[1]);
		const float Lang = B.Lang(); for (int E = 0; E < 2; ++E)
		{
			const bool bAn = Ab[E] > 0.f, bNetz = (E ? W.Nach : W.Von).Art == FEnde::EArt::Netz; if (!bAn && !bNetz) continue; if (bNetz) { for (FSchnitt& X : B.P) if ((E ? Lang - X.S : X.S) < 3.f) X.Z -= .012f; continue; } // Einmuendung: wird am Rand der anderen Strasse breiter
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
		// Muendet sie ueber einen Gehweg, steigt sie sanft auf Bordsteinhoehe
		std::vector<float> Hier; for (const FSchnitt& X : B.P) if (X.Z < .3f) for (const float Q : {-1.f, -.5f, 0.f, .5f, 1.f}) if (netz::AufBelag(Aus3(X, Q * (W.Halb + .3f)))) { Hier.push_back(X.S); break; }
		for (FSchnitt& X : B.P) for (const float S : Hier) X.Z = std::max(X.Z, netz::kBordstein + .025f - std::max(std::fabs(X.S - S) - 1.f, 0.f) * .05f);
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
		for (const netz::FStrasse& T : netz::Strassen()) for (float S = 0.f; S < T.Lang(); S += 9.f) Ueber(netz::Bei(T, S).P, 0.f, 11.f);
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
		if (!Hat(St[I], Seite, bVor)) continue;
		const FStelle& S0 = St[I]; const FBahn& Ring = G.B[static_cast<size_t>(S0.Bahn)]; FBahn B{S0.Name, EBahn::Rampe, false, static_cast<int>(I), {}, 0, kRampe}; std::vector<FSchnitt> V;
		constexpr float kBis = kRampeLang - kZubringer + .6f; for (float Weg0 = 0.f; Weg0 < kBis + 2.9f; Weg0 += 3.f)
		{
			const float Weg = std::min(Weg0, kBis), Q = RampeQ(Weg); const FSchnitt X = Schnitt(Ring, S0.S + (bVor ? -1.f : 1.f) * (kRampeLang - Weg)); FSchnitt R{Aus3(X, Seite * Q), X.R, 0.f, RampeHoch(Weg) + (X.Z - kHoch) * (Weg < 30.f ? 1.f : 0.f), kRampe, kRampe};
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
			const float Q = RampeQ(Weg); if (Q + kRampe > kHalb && Q - kRampe < kFrei) { if (Hat(S, -1.f, D < 0.f)) X.WandL = 0; if (Hat(S, 1.f, D < 0.f)) X.WandR = 0; }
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
int Rampe(int Stelle, bool bRechts, bool bVor)
{
	int N = kAutobahnen; for (int I = 0; I <= Stelle; ++I) for (const float Seite : {1.f, -1.f}) for (const bool bV : {true, false}) { const bool bHat = Hat(Stellen()[static_cast<size_t>(I)], Seite, bV); if (I == Stelle && (Seite > 0.f) == bRechts && bV == bVor) return bHat ? N : -1; N += bHat; }
	return -1;
}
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
bool ImMeer(FPoint P, float Hoch)
{
	if (!wasser::ImWasser(P)) return false;
	float Oben = 0.f; if (bruecke::Boden(P, Oben) && Hoch > Oben - 1.5f) return false;
	FAuf A; return !Finde(P, Hoch + 1.5f, A) || Hoch < A.Hoch - 1.5f;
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

// --- Bauwerk: Netze, Pfeiler, Laternen, Wegweiser ---
namespace
{
/** Liegt unter dieser Stelle etwas, wo kein Pfeiler stehen darf? */
bool Verbaut(FPoint P, float Dick, float Hoch)
{
	const netz::FNah N = netz::Nah(P, 40.f); if (N.Strasse >= 0 && N.Weit < netz::Strassen()[static_cast<size_t>(N.Strasse)].Halb + Dick + .5f) return true;
	bool bZu = false; const std::vector<FBahn>& B = Bau().B; Umher(P, 4.f, [&](int C, int I)
	{
		if (bZu) return;
		const FSchnitt &U = B[static_cast<size_t>(C)].P[static_cast<size_t>(I)], &V = B[static_cast<size_t>(C)].P[static_cast<size_t>(I + 1)]; if (std::min(U.Z, V.Z) > Hoch - 2.f) return;
		if (float T, Q; Zwischen(U, V, P, T, Q)) bZu = Q > -std::max(U.L, V.L) - Dick - .7f && Q < std::max(U.Re, V.Re) + Dick + .7f;
	});
	return bZu;
}
float Grund(FPoint P) { if (netz::AufPlatte(P)) return 0.f; float H = -9.f; if (!land::Boden(P, H)) return -9.f; return std::max(H, -9.f); }
struct FEcke { FPoint P; float Z; };
/** Fuellt die Stuecke von etwa 480 Metern. */
struct FKiste
{
	std::map<std::pair<int, int>, FNetz> Alle;
	void Setze(FEcke A, FEcke B, FEcke C, FEcke D, const float (&U)[4], const float (&V)[4], float NX, float NY, float NZ, float Art, float Halb)
	{
		FFlaeche F{}; const FEcke E[4] = {A, B, C, D}; for (int I = 0; I < 4; ++I) { F.P[I][0] = E[I].P.X * 100.f; F.P[I][1] = E[I].P.Y * 100.f; F.P[I][2] = E[I].Z * 100.f; F.Uv[I][0] = U[I]; F.Uv[I][1] = V[I]; }
		const float L = std::max(std::sqrt(NX * NX + NY * NY + NZ * NZ), 1.e-6f); F.N[0] = NX / L; F.N[1] = NY / L; F.N[2] = NZ / L; F.A[0] = Art; F.A[1] = Halb; F.Farbe[0] = F.Farbe[1] = F.Farbe[2] = 1.f;
		const std::pair<int, int> K{static_cast<int>(std::floor(A.P.X / 480.f)), static_cast<int>(std::floor(A.P.Y / 480.f))}; FNetz& N = Alle[K]; N.Mitte = {(static_cast<float>(K.first) + .5f) * 480.f, (static_cast<float>(K.second) + .5f) * 480.f}; N.Flaechen.push_back(F);
	}
	std::vector<FNetz> Fertig() const { std::vector<FNetz> V; for (const auto& E : Alle) V.push_back(E.second); return V; }
};
/** Halbe Breite der Mittelleitwand. Wo die Querspange unten ankommt und schmal wird, hoert sie auf. */
bool Mittelwand(const FBahn& B, const FSchnitt& X) { return B.Art == EBahn::Ring && (B.bRund || std::min(X.S, B.Lang() - X.S) > 66.f); }
}

namespace
{
/** Kopf zwischen Autobahn und Rampe: Hier fangen zwei Waende an, ein runder Betonklotz fasst beide ein. Reihen von der Spitze nach hinten, links und rechts ein Punkt. */
struct FNase { struct FReihe { FPoint A, B; float Z; }; std::vector<FReihe> R; FPoint Spitze, Mitte; float Dreh, Z, Lang, Breit; };
const std::vector<FNase>& Nasen()
{
	static const std::vector<FNase> Alle = []
	{
		std::vector<FNase> N; const std::vector<FStelle>& St = Stellen(); for (const FStelle& S : St) for (const float Seite : {1.f, -1.f}) for (const bool bVor : {true, false})
		{
			if (!Hat(S, Seite, bVor)) continue;
			const FBahn& Ring = Bau().B[static_cast<size_t>(S.Bahn)]; const float Ab = RampeAb() - 3.f, Hinten = Ab + 4.6f, Vorn = Ab - .9f, Innen = kHalb - .03f; FNase K{};
			const auto Aussen = [&](float Weg) { return RampeQ(Weg) - kRampe + .03f; }; const auto Bei = [&](float Weg) { return Schnitt(Ring, S.S + (bVor ? -1.f : 1.f) * (kRampeLang - Weg)); };
			const auto Reihe1 = [&](float Weg, float Q0, float Q1) { const FSchnitt X = Bei(Weg); K.R.push_back({Aus3(X, Seite * Q0), Aus3(X, Seite * Q1), X.Z}); };
			const float M = (Innen + Aussen(Vorn)) * .5f, Halb = (Aussen(Vorn) - Innen) * .5f; for (const float W : {87.f, 72.f, 54.f, 36.f, 18.f}) { const float C = std::cos(W / kGrad) * Halb; Reihe1(Vorn - std::sin(W / kGrad) * Halb, M - C, M + C); }
			for (float Weg = Vorn; Weg < Hinten + .01f; Weg += (Hinten - Vorn) / 4.f) Reihe1(Weg, Innen, Aussen(Weg));
			const FSchnitt V = Bei(Vorn - Halb), H = Bei(Hinten); const FPoint A = Aus3(V, Seite * M), C = Aus3(H, Seite * (Innen + Aussen(Hinten)) * .5f);
			K.Spitze = Aus3(Bei(Vorn + .3f), Seite * M); K.Mitte = {(A.X + C.X) * .5f, (A.Y + C.Y) * .5f}; K.Dreh = std::atan2(C.Y - A.Y, C.X - A.X) * kGrad; K.Z = (V.Z + H.Z) * .5f; K.Lang = Weit(A, C); K.Breit = Halb * 2.f + .1f; N.push_back(K);
		}
		return N;
	}();
	return Alle;
}
void NasenNetz(FKiste& K)
{
	constexpr float kOben = 1.f, kUnter = -.3f; for (const FNase& N : Nasen())
	{
		const float U[4] = {0.f, 0.f, 1.f, 1.f}, W[4] = {0.f, 1.f, 1.f, 0.f}; const auto Wand = [&](FPoint A, FPoint B, float ZA, float ZB, FPoint Weg)
		{
			float X = B.Y - A.Y, Y = A.X - B.X; if (X * ((A.X + B.X) * .5f - Weg.X) + Y * ((A.Y + B.Y) * .5f - Weg.Y) < 0.f) { X = -X; Y = -Y; }
			K.Setze({A, ZA + kUnter}, {B, ZB + kUnter}, {B, ZB + kOben}, {A, ZA + kOben}, U, W, X, Y, 0.f, 4.f, kHalb);
		};
		for (size_t I = 0; I + 1 < N.R.size(); ++I)
		{
			const FNase::FReihe &V = N.R[I], &H = N.R[I + 1]; const FPoint M{(V.A.X + V.B.X + H.A.X + H.B.X) * .25f, (V.A.Y + V.B.Y + H.A.Y + H.B.Y) * .25f};
			Wand(V.A, H.A, V.Z, H.Z, M); Wand(V.B, H.B, V.Z, H.Z, M); K.Setze({V.A, V.Z + kOben}, {H.A, H.Z + kOben}, {H.B, H.Z + kOben}, {V.B, V.Z + kOben}, U, W, 0.f, 0.f, 1.f, 4.f, kHalb);
		}
		Wand(N.R.front().A, N.R.front().B, N.R.front().Z, N.R.front().Z, N.Mitte); Wand(N.R.back().A, N.R.back().B, N.R.back().Z, N.R.back().Z, N.Mitte);
	}
}
}

std::vector<FNetz> Netz(ENetz Welches)
{
	FKiste K; for (const FBahn& B : Bau().B) for (size_t I = 0; I + 1 < B.P.size(); ++I)
	{
		const FSchnitt &X = B.P[I], &Y = B.P[I + 1]; const float DS = std::max(Y.S - X.S, .01f), G = -(Y.Z - X.Z) / DS; const FPoint V{X.R.Y, -X.R.X}; const float Auf = X.bErde ? 0.f : (X.WandR == 0 ? .15f : 0.f) + (X.WandL == 0 ? .3f : 0.f), Art = B.Art == EBahn::Ring ? Auf : B.Art == EBahn::Rampe ? 1.f : 2.f;
		// Flaeche laengs der Bahn von Q0, H0 nach Q1, H1. Q und H duerfen vorn und hinten verschieden sein.
		const auto Band = [&](float QA0, float H0, float QA1, float H1, float QB0, float QB1, float NQ, float NZ, float A)
		{
			const float U[4] = {QA0, QB0, QB1, QA1}, W[4] = {X.S, Y.S, Y.S, X.S}; K.Setze({Aus3(X, QA0), X.Z + H0}, {Aus3(Y, QB0), Y.Z + H0}, {Aus3(Y, QB1), Y.Z + H1}, {Aus3(X, QA1), X.Z + H1}, U, W, X.R.X * NQ + V.X * G * NZ, X.R.Y * NQ + V.Y * G * NZ, NZ, A, B.Halb);
		};
		if (Welches == ENetz::Fahrbahn) { Band(-X.L, 0.f, X.Re, 0.f, -Y.L, Y.Re, 0.f, 1.f, Art); continue; }
		if (Welches == ENetz::Beton && Mittelwand(B, X) && Mittelwand(B, Y))
		{
			for (const float Q : {-1.f, 1.f}) { Band(Q * kMitte, 0.f, Q * kMitte * .5f, .86f, Q * kMitte, Q * kMitte * .5f, Q, .2f, 4.f); }
			Band(-kMitte * .5f, .86f, kMitte * .5f, .86f, -kMitte * .5f, kMitte * .5f, 0.f, 1.f, 4.f);
		}
		if (B.Art == EBahn::Zubringer) continue; // liegt flach auf der Strasse
		// Wie weit reicht der Rand nach unten: am Boden nur ein Sockel, niedrige Rampen stehen auf Mauern, sonst schwebt der Kasten auf Pfeilern
		const float Luft = X.Z - std::min({Grund(X.M), Grund(Aus3(X, -X.L - .3f)), Grund(Aus3(X, X.Re + .3f))}); const bool bVoll = !X.bErde && Luft < 2.6f; const float Tief = X.bErde ? std::max(1.1f, std::min(Luft, 7.f) + .4f) : bVoll ? std::max(Luft, 0.f) + .4f : .75f;
		for (const float Q : {-1.f, 1.f})
		{
			// Eine Wand steht nur, wo sie vorn und hinten steht. Sonst liefe sie schraeg ins Leere.
			const auto Steht = [&](size_t J) -> unsigned char { const FSchnitt &A = B.P[J], &C = B.P[J + 1]; const unsigned char W0 = Q < 0.f ? A.WandL : A.WandR, W1 = Q < 0.f ? C.WandL : C.WandR; return W1 == 0 && W0 < 3 ? 0 : W0; };
			const unsigned char Wand = Steht(I); const float R0 = Q < 0.f ? X.L : X.Re, R1 = Q < 0.f ? Y.L : Y.Re, Stark = Wand == 1 || Wand == 2 ? kWand : Wand == 3 ? .55f : .12f, Oben = Wand == 1 ? .95f : Wand == 2 ? 1.15f : 0.f;
			if (Welches == ENetz::Beton)
			{
				if (Oben > 0.f) for (const bool bEnde : {false, true}) // Stirnseite, damit man nicht in die hohle Wand schaut
				{
					if (bEnde ? I + 2 < B.P.size() && Steht(I + 1) : I > 0 && Steht(I - 1)) continue;
					const FSchnitt& E = bEnde ? Y : X; const float R = bEnde ? R1 : R0, N = bEnde ? 1.f : -1.f, U[4] = {0.f, 1.f, 1.f, 0.f}, W[4] = {0.f, 0.f, 1.f, 1.f}; const FPoint A = Aus3(E, Q * R), C = Aus3(E, Q * (R + Stark)); K.Setze({A, E.Z - .1f}, {C, E.Z - .1f}, {C, E.Z + Oben}, {A, E.Z + Oben}, U, W, V.X * N, V.Y * N, 0.f, 4.f, B.Halb);
				}
				if (Oben > 0.f) Band(Q * R0, 0.f, Q * (R0 + .06f), Oben, Q * R1, Q * (R1 + .06f), -Q, 0.f, 4.f);
				if (B.Art != EBahn::Land || !X.bErde || Wand) Band(Q * (R0 + (Oben > 0.f ? .06f : 0.f)), Oben, Q * (R0 + Stark), Oben, Q * (R1 + (Oben > 0.f ? .06f : 0.f)), Q * (R1 + Stark), 0.f, 1.f, 4.f);
				const float Aussen = B.Art == EBahn::Land && X.bErde && !Wand ? 0.f : Stark; Band(Q * (R0 + Aussen), Oben, Q * (R0 + Aussen), -Tief, Q * (R1 + Aussen), Q * (R1 + Aussen), Q, 0.f, 4.f);
				if (!X.bErde && !bVoll) { Band(Q * (R0 + Stark), -Tief, Q * R0 * .62f, -kDicke, Q * (R1 + Stark), Q * R1 * .62f, Q * .4f, -1.f, 3.f); if (Q > 0.f) Band(-X.L * .62f, -kDicke, X.Re * .62f, -kDicke, -Y.L * .62f, Y.Re * .62f, 0.f, -1.f, 3.f); }
			}
			else if (Welches == ENetz::Glas && Wand == 2) for (const float N : {-1.f, 1.f}) Band(Q * (R0 + .2f + N * .03f), Oben, Q * (R0 + .2f + N * .03f), 3.2f, Q * (R1 + .2f + N * .03f), Q * (R1 + .2f + N * .03f), N * Q, 0.f, 0.f);
			else if (Welches == ENetz::Planke && Wand >= 2)
			{
				const bool bGlas = Wand == 2; const float H0 = bGlas ? 3.2f : .42f, H1 = bGlas ? 3.32f : .74f, Q0 = bGlas ? .12f : .2f, Q1 = bGlas ? .28f : .29f;
				Band(Q * (R0 + Q0), H0, Q * (R0 + Q0), H1, Q * (R1 + Q0), Q * (R1 + Q0), -Q, 0.f, 0.f); Band(Q * (R0 + Q1), H0, Q * (R0 + Q1), H1, Q * (R1 + Q1), Q * (R1 + Q1), Q, 0.f, 0.f); Band(Q * (R0 + Q0), H1, Q * (R0 + Q1), H1, Q * (R1 + Q0), Q * (R1 + Q1), 0.f, 1.f, 0.f);
				if (I % 2 == 0 || bGlas) // Pfosten
				{
					const float Von = bGlas ? 1.1f : -.5f, Bis = bGlas ? 3.2f : .7f; const FPoint A = Aus3(X, Q * (R0 + Q0)), C = Aus3(X, Q * (R0 + Q1 + .06f)), D{V.X * .1f, V.Y * .1f}; const FPoint A1{A.X + D.X, A.Y + D.Y}, C1{C.X + D.X, C.Y + D.Y}; const float U[4] = {0.f, .1f, .1f, 0.f}, W[4] = {0.f, 0.f, 1.f, 1.f};
					const auto Seite = [&](FPoint M, FPoint N, float NX, float NY) { K.Setze({M, X.Z + Von}, {N, X.Z + Von}, {N, X.Z + Bis}, {M, X.Z + Bis}, U, W, NX, NY, 0.f, 0.f, 0.f); }; Seite(A, A1, -X.R.X * Q, -X.R.Y * Q); Seite(C, C1, X.R.X * Q, X.R.Y * Q); Seite(A, C, -V.X, -V.Y); Seite(A1, C1, V.X, V.Y);
				}
			}
		}
	}
	if (Welches == ENetz::Beton) NasenNetz(K);
	return K.Fertig();
}
const std::vector<FPfeiler>& Pfeiler()
{
	static const std::vector<FPfeiler> Alle = []
	{
		std::vector<FPfeiler> P; const std::vector<FBahn>& B = Bau().B; for (const FBahn& A : B)
		{
			if (A.Art == EBahn::Zubringer) continue;
			const bool bBreit = A.Art == EBahn::Ring; const float Dick = bBreit ? .85f : .7f, Feld0 = bBreit ? 30.f : 22.f; float Zuletzt = -1.e9f;
			for (float S = 6.f; S < A.Lang() - 4.f; S += 2.f)
			{
				if (S - Zuletzt < Feld0) continue;
				const FSchnitt X = Schnitt(A, S); if (X.bErde) continue;
				float Neben = -1.f; for (const float Lage : {5.2f, 3.4f, 7.6f}) // enger oder breiter, wo unten eine Strasse schraeg kreuzt
				{
					bool bFrei = true; for (const float Q : {-1.f, 1.f}) { if (!bBreit && Q > 0.f) break; const FPoint M = Aus3(X, bBreit ? Q * Lage : (X.Re - X.L) * .5f); if (X.Z - Grund(M) < 2.6f || Verbaut(M, Dick, X.Z)) bFrei = false; } if (bFrei) { Neben = Lage; break; }
					if (!bBreit || S - Zuletzt < Feld0 + 6.f) break;
				}
				if (Neben < 0.f) continue;
				for (const float Q : {-1.f, 1.f}) { if (!bBreit && Q > 0.f) break; P.push_back({Aus3(X, bBreit ? Q * Neben : (X.Re - X.L) * .5f), Dick, X.Z - kDicke + .05f}); } Zuletzt = S;
			}
		}
		return P;
	}();
	return Alle;
}
std::vector<FTeil> Bauteile()
{
	std::vector<FTeil> T; for (const FPfeiler& P : Pfeiler())
	{
		const float U = Grund(P.Ort) - .6f; FAuf A; float D = 0.f; if (Finde(P.Ort, P.Oben + kDicke + .3f, A)) D = Dreh(Schnitt(Bau().B[static_cast<size_t>(A.Bahn)], A.S));
		const auto Setze = [&](float L, float B, float Z0, float Z1) { T.push_back({ETeil::Beton, P.Ort.X * 100.f, P.Ort.Y * 100.f, Z0 * 100.f, L * 100.f, B * 100.f, (Z1 - Z0) * 100.f, 0, D}); };
		Setze(P.Dick * 1.5f, P.Dick * 2.f, U, P.Oben - .9f); Setze(P.Dick * 1.7f, P.Dick * 2.9f, P.Oben - .9f, P.Oben - .45f); Setze(P.Dick * 1.9f, P.Dick * 3.8f, P.Oben - .45f, P.Oben);
	}
	for (const FNase& N : Nasen()) // rotweisse Bake auf dem Kopf an der Abfahrt
	{
		T.push_back({ETeil::Stahl, N.Spitze.X * 100.f, N.Spitze.Y * 100.f, (N.Z + .9f) * 100.f, 7.f, 7.f, 130.f, 1, N.Dreh}); T.push_back({ETeil::Bake, N.Spitze.X * 100.f, N.Spitze.Y * 100.f, (N.Z + 1.15f) * 100.f, 10.f, 34.f, 100.f, 0, N.Dreh});
	}
	// Schilderbruecken: ein Mast aussen, einer in der Mitte, oben ein Doppelbalken
	for (const FTafel& S : Tafeln())
	{
		FAuf A; if (!Finde(S.Ort, S.Hoch, A)) continue;
		const FSchnitt X = Schnitt(Bau().B[static_cast<size_t>(A.Bahn)], A.S); const float D = Dreh(X);
		T.push_back({ETeil::Stahl, S.Ort.X * 100.f, S.Ort.Y * 100.f, (S.Hoch - .95f) * 100.f, 14.f, S.Breit * 100.f, 190.f, 1, D}); if (S.Art != 1) continue;
		const float K = A.Q < 0.f ? -1.f : 1.f, H = S.Hoch - X.Z; const FPoint V{X.R.Y, -X.R.X}; const float Vor = std::cos((S.Blick - D) / kGrad) > 0.f ? -1.f : 1.f; // Balken hinter den Tafeln
		const auto Mast = [&](float Q, float L, float B, float Z0, float Hoch) { const FPoint P = Aus3(X, Q); T.push_back({ETeil::Stahl, (P.X + V.X * Vor * .3f) * 100.f, (P.Y + V.Y * Vor * .3f) * 100.f, (X.Z + Z0) * 100.f, L * 100.f, B * 100.f, Hoch * 100.f, 1, D}); };
		Mast(K * (kHalb + .2f), .34f, .34f, -.4f, H + 1.2f); Mast(0.f, .3f, .3f, .3f, H + .5f); for (const float Z : {-.55f, .5f}) Mast(K * (kHalb + .2f) * .5f, .2f, kHalb + .5f, H + Z, .2f);
	}
	return T;
}
std::vector<FTeil> Sperren()
{
	std::vector<FTeil> T; for (const FBahn& B : Bau().B) for (int Seite = -1; Seite <= 1; ++Seite)
	{
		const auto Hoehe = [&](const FSchnitt& X) { if (Seite == 0) return Mittelwand(B, X) ? .9f : 0.f; const unsigned char W = Seite < 0 ? X.WandL : X.WandR; return W == 1 ? 1.05f : W == 2 ? 3.3f : W == 3 ? .95f : 0.f; };
		const auto Ort = [&](const FSchnitt& X) { return Aus3(X, Seite < 0 ? -X.L - .24f : Seite > 0 ? X.Re + .24f : 0.f); };
		for (size_t I = 0; I + 1 < B.P.size();)
		{
			const float H = Hoehe(B.P[I]); if (H <= 0.f || (Hoehe(B.P[I + 1]) <= 0.f && Seite && H != .95f)) { ++I; continue; }
			size_t J = I + 1; while (J + 1 < B.P.size() && Hoehe(B.P[J]) == H && B.P[J + 1].S - B.P[I].S < 14.f && std::fabs(std::remainder(Dreh(B.P[J + 1]) - Dreh(B.P[I]), 360.f)) < 3.5f) ++J;
			const FPoint A = Ort(B.P[I]), C = Ort(B.P[J]); const float Z0 = B.P[I].Z, Z1 = B.P[J].Z, L = Weit(A, C); if (L > .05f) T.push_back({ETeil::Beton, (A.X + C.X) * 50.f, (A.Y + C.Y) * 50.f, ((Z0 + Z1) * .5f - .4f) * 100.f, L * 100.f + 8.f, Seite ? 46.f : 60.f, (H + .4f) * 100.f, 0, std::atan2(C.Y - A.Y, C.X - A.X) * kGrad, std::atan2(Z1 - Z0, L) * kGrad});
			I = J;
		}
	}
	for (const FNase& N : Nasen()) T.push_back({ETeil::Beton, N.Mitte.X * 100.f, N.Mitte.Y * 100.f, (N.Z - .3f) * 100.f, N.Lang * 100.f, N.Breit * 100.f, 130.f, 0, N.Dreh});
	return T;
}
const std::vector<FLaterne>& Laternen()
{
	static const std::vector<FLaterne> Alle = []
	{
		std::vector<FLaterne> L; const std::vector<FBahn>& B = Bau().B; for (size_t C = 0; C < B.size(); ++C)
		{
			const FBahn& A = B[C]; if (A.Art == EBahn::Zubringer) continue;
			const float Weite = A.Art == EBahn::Ring ? 27.f : A.Art == EBahn::Rampe ? 38.f : A.Haus ? 34.f : 62.f; int Nr = 0; for (float S = 13.f; S < A.Lang() - 8.f; S += Weite, ++Nr)
			{
				const FSchnitt X = Schnitt(A, S); float Q = Nr % 2 ? 1.f : -1.f; if (A.Art == EBahn::Rampe) Q = X.WandR ? 1.f : -1.f;
				const unsigned char Wand = Q < 0.f ? X.WandL : X.WandR; if (Wand == 0 && A.Art != EBahn::Land) continue;
				const bool bWand = Wand == 1 || Wand == 2; const float R = Q < 0.f ? X.L : X.Re; const FPoint P = Aus3(X, Q * (R + (bWand ? .22f : .9f))); float Fuss = X.Z + (Wand == 1 ? .95f : Wand == 2 ? 1.15f : 0.f); if (!bWand) { Fuss = Grund(P); if (Fuss < X.Z - 1.6f || Fuss < -2.f) continue; }
				if (!bWand && netz::Nah(P, 20.f).Weit < 11.f) continue; // dort stehen schon die Laternen der Stadt
				if (FAuf F; Finde(P, Fuss + 7.5f, F) && F.Hoch > Fuss - 1.4f) continue; // eine andere Bahn liegt im Weg
				L.push_back({P, Fuss, Dreh(X) + (Q > 0.f ? -90.f : 90.f), static_cast<int>(C)});
			}
		}
		return L;
	}();
	return Alle;
}
const std::vector<FTafel>& Tafeln()
{
	static const std::vector<FTafel> Alle = []
	{
		std::vector<FTafel> T; const std::vector<FStelle>& St = Stellen(); for (const FStelle& S : St) for (const float R : {1.f, -1.f}) // in Fahrtrichtung der Bahn und dagegen
		{
			const FBahn& B = Bau().B[static_cast<size_t>(S.Bahn)]; const float Lang = B.Lang(); float Bei = S.S - R * (kRampeLang + 46.f); if (B.bRund) Bei = std::fmod(Bei + Lang, Lang); else if (Bei < 90.f || Bei > Lang - 90.f) continue;
			const FStelle* Dann = nullptr; float Best = 1.e9f; for (const FStelle& N : St) if (&N != &S && N.Bahn == S.Bahn) { float D = (N.S - S.S) * R; if (B.bRund && D < 0.f) D += Lang; if (D > 0.f && D < Best) { Best = D; Dann = &N; } }
			const FSchnitt X = Schnitt(B, Bei); const float Blick = Dreh(X) + (R > 0.f ? 180.f : 0.f), Hoch = X.Z + 6.6f; T.push_back({Aus3(X, R * 7.1f), Hoch, Blick, S.Name, 1, 4.9f}); if (Dann) T.push_back({Aus3(X, R * 2.5f), Hoch, Blick, Dann->Name, 0, 3.9f});
		}
		return T;
	}();
	return Alle;
}
}
