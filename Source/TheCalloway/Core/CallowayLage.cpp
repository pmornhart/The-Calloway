#include "CallowayLage.h"
#include <algorithm>
#include <cmath>
#include <complex>

namespace calloway
{
namespace
{
using FZahl = std::complex<double>;
constexpr float kGrad = 57.2957795f; constexpr int kTeil = kViertel + kSpalt;
struct FBezirksbogen { FZahl Mitte, Kraft, C[3]; double Rund; };
const FBezirksbogen& Bogen(int I)
{
	static const std::vector<FBezirksbogen> Alle = [] { std::vector<FBezirksbogen> V; for (const auto& Z : kLageplan) { const double W = static_cast<double>(Z[2]) / 57.29577951; V.push_back({{Z[0], Z[1]}, FZahl(std::cos(W), std::sin(W)) * static_cast<double>(Z[3] * kHalbviertel), {{Z[4], Z[5]}, {Z[6], Z[7]}, {Z[8], Z[9]}}, 0.}); } return V; }();
	return Alle[static_cast<size_t>(I)];
}
FZahl Bieg(const FBezirksbogen& B, FZahl Z) { return B.Mitte + B.Kraft * Z * (1. + Z * (B.C[0] / 2. + Z * (B.C[1] / 3. + Z * B.C[2] / 4.))); }
FZahl Steil(const FBezirksbogen& B, FZahl Z) { return B.Kraft * (1. + Z * (B.C[0] + Z * (B.C[1] + Z * B.C[2]))); }
FPoint Meter(FZahl Z) { return {static_cast<float>(Z.real()), static_cast<float>(Z.imag())}; }
FPoint Planmitte(int I) { return {(static_cast<float>(I % kViertelX * kTeil + kViertel / 2) - kKnotenX * .5f) * kCellMeters, (static_cast<float>(I / kViertelX * kTeil + kViertel / 2) - kKnotenY * .5f) * kCellMeters}; }
FZahl Innen(int I, FPoint P) { const FPoint M = Planmitte(I); return {static_cast<double>((P.X - M.X) / kHalbviertel), static_cast<double>((P.Y - M.Y) / kHalbviertel)}; }
FZahl Zurueck(const FBezirksbogen& B, FPoint W)
{
	const FZahl Ziel(W.X, W.Y); constexpr double kRand = 1.94; FZahl Z = (Ziel - B.Mitte) / B.Kraft; const auto Halt = [&] { Z = {std::clamp(Z.real(), -kRand, kRand), std::clamp(Z.imag(), -kRand, kRand)}; };
	Halt(); for (int I = 0; I < 8; ++I) { Z -= (Bieg(B, Z) - Ziel) / Steil(B, Z); Halt(); } return Z;
}
/** Fester Zufall je Feld und Nummer, 0 bis 1. */
float Los(int X, int Y, int Nr) { unsigned N = static_cast<unsigned>(X + 7) * 1597334677u ^ static_cast<unsigned>(Y + 13) * 3812015801u ^ static_cast<unsigned>(Nr + 1) * 2654435769u; N = (N ^ (N >> 15u)) * 2246822519u; N ^= N >> 13u; N *= 3266489917u; N ^= N >> 16u; return static_cast<float>(N & 16777215u) / 16777216.f; }
bool Besonders(int X, int Y)
{
	for (const FLocation& L : Locations()) if (L.CellX == X && L.CellY == Y) return true;
	for (const FShop& L : Shops()) if (L.Location < 0 && L.CellX == X && L.CellY == Y) return true;
	for (const FEstate& E : Estates()) if (E.CellX == X && E.CellY == Y) return true;
	return false;
}
}

int Stueck(FPoint P)
{
	const auto Achse = [](float A, int Linien, int Zahl) { return std::clamp(static_cast<int>(std::floor((A / kCellMeters + static_cast<float>(Linien + kSpalt) * .5f) / static_cast<float>(kTeil))), 0, Zahl - 1); };
	return Achse(P.X, kKnotenX, kViertelX) + Achse(P.Y, kKnotenY, kViertelY) * kViertelX;
}
FLage Biegung(FPoint P) { const int I = Stueck(P); const FBezirksbogen& B = Bogen(I); const FZahl Z = Innen(I, P), S = Steil(B, Z); return {Meter(Bieg(B, Z)), static_cast<float>(std::arg(S)) * kGrad, static_cast<float>(std::abs(S)) / kHalbviertel}; }
FLage Lage(FPoint P)
{
	const FPoint M{(std::floor(P.X / kCellMeters) + .5f) * kCellMeters, (std::floor(P.Y / kCellMeters) + .5f) * kCellMeters}; const float DX = P.X - M.X, DY = P.Y - M.Y;
	if (std::max(std::fabs(DX), std::fabs(DY)) > 30.5f) return Biegung(P);
	const FLage L = Biegung(M); const float C = std::cos(L.Dreh / kGrad) * L.Mass, S = std::sin(L.Dreh / kGrad) * L.Mass; return {{L.Ort.X + DX * C - DY * S, L.Ort.Y + DX * S + DY * C}, L.Dreh, L.Mass};
}
namespace
{
struct FNetzplan { bool Feld[kCellsX][kCellsY] = {}; bool Weg[kKnotenX + 1][kKnotenY + 1][2] = {}; };
const FNetzplan& Netzplan()
{
	static const FNetzplan N = []
	{
		FNetzplan A; for (int T = 0; T < kStuecke; ++T)
		{
			const int X0 = T % kViertelX * kViertel, Y0 = T / kViertelX * kViertel, KX0 = T % kViertelX * kTeil, KY0 = T / kViertelX * kTeil; bool Da[8][8], Fest[8][8]; struct FWahl { float Wert; int X, Y; }; std::vector<FWahl> V;
			// Umriss: je Bezirk eine andere Form, dazu etwas Zufall. Felder mit Ort, Laden oder Wohnung bleiben immer.
			const float W = static_cast<float>(T) * 1.7f, Lang = 1.f + .16f * std::sin(static_cast<float>(T) * 2.3f), Quer = 1.f - .10f * std::sin(static_cast<float>(T) * 2.3f);
			for (int X = 0; X < 8; ++X) for (int Y = 0; Y < 8; ++Y)
			{
				Da[X][Y] = true; Fest[X][Y] = Besonders(X0 + X, Y0 + Y); const float U = (static_cast<float>(X) - 3.5f) / 3.5f / Lang, Q = (static_cast<float>(Y) - 3.5f) / 3.5f / Quer, A0 = std::atan2(Q, U), R = std::hypot(U, Q) + .13f * std::sin(2.f * A0 + W) + .10f * std::sin(3.f * A0 + W * 1.9f) + .20f * (Los(X0 + X, Y0 + Y, 31) - .5f); if (!Fest[X][Y] && R > .80f) V.push_back({R, X, Y});
			}
			std::sort(V.begin(), V.end(), [](const FWahl& P, const FWahl& Q) { return P.Wert > Q.Wert; });
			bool Zu[9][9][2] = {}; const auto Feld = [&](int X, int Y) { return X >= 0 && Y >= 0 && X < 8 && Y < 8 && Da[X][Y]; };
			const auto Weg = [&](int X, int Y, int R) { return X >= 0 && Y >= 0 && X + (R == 0) <= 8 && Y + (R == 1) <= 8 && !Zu[X][Y][R] && (Feld(X, Y) || (R == 0 ? Feld(X, Y - 1) : Feld(X - 1, Y))); };
			const auto Grad = [&](int X, int Y) { return Weg(X, Y, 0) + Weg(X, Y, 1) + Weg(X - 1, Y, 0) + Weg(X, Y - 1, 1); };
			const auto Ganz = [&] // haengt noch alles zusammen, und gibt es keine Sackgasse?
			{
				int Alle0 = 0, SX = -1, SY = -1; for (int X = 0; X <= 8; ++X) for (int Y = 0; Y <= 8; ++Y) if (const int G = Grad(X, Y)) { if (G < 2) return false; ++Alle0; SX = X; SY = Y; }
				bool Schon[9][9] = {}; std::vector<std::pair<int, int>> L{{SX, SY}}; Schon[SX][SY] = true; for (size_t I = 0; I < L.size(); ++I) { const auto [X, Y] = L[I]; const auto Hin = [&](int NX, int NY, bool bWeg) { if (bWeg && !Schon[NX][NY]) { Schon[NX][NY] = true; L.push_back({NX, NY}); } }; Hin(X + 1, Y, Weg(X, Y, 0)); Hin(X, Y + 1, Weg(X, Y, 1)); if (X) Hin(X - 1, Y, Weg(X - 1, Y, 0)); if (Y) Hin(X, Y - 1, Weg(X, Y - 1, 1)); }
				return static_cast<int>(L.size()) == Alle0;
			};
			int Weniger = 0; for (const FWahl& K : V) { if (Weniger >= 27) break; Da[K.X][K.Y] = false; if (Ganz()) ++Weniger; else Da[K.X][K.Y] = true; }
			// Bloecke zusammenlegen: Strassen zwischen zwei gewoehnlichen Bloecken fallen weg, dort liegt ein Hof, ein Platz oder ein Garten
			int Fort = 0; for (int I = 0; I < 400 && Fort < 15; ++I)
			{
				const int R = static_cast<int>(Los(T, I, 41) * 2.f), X = static_cast<int>(Los(T, I, 42) * 8.f) + (R == 1), Y = static_cast<int>(Los(T, I, 43) * 8.f) + (R == 0); if (X > 7 + (R == 0 ? 0 : 1) || Y > 7 + (R == 1 ? 0 : 1) || !Weg(X, Y, R)) continue;
				const int X1 = R == 0 ? X : X - 1, Y1 = R == 0 ? Y - 1 : Y; if (!Feld(X, Y) || !Feld(X1, Y1) || Fest[X][Y] || Fest[X1][Y1]) continue;
				bool bNeben = false; for (int S = 0; S < 2; ++S) for (int A1 = std::max(0, X - 1); A1 <= std::min(8, X + 1); ++A1) for (int A2 = std::max(0, Y - 1); A2 <= std::min(8, Y + 1); ++A2) bNeben |= Zu[A1][A2][S]; if (bNeben) continue; // nie zwei nebeneinander
				Zu[X][Y][R] = true; if (Ganz()) ++Fort; else Zu[X][Y][R] = false;
			}
			for (int X = 0; X <= 8; ++X) for (int Y = 0; Y <= 8; ++Y) { if (X < 8 && Y < 8) A.Feld[X0 + X][Y0 + Y] = Da[X][Y]; for (int R = 0; R < 2; ++R) A.Weg[KX0 + X][KY0 + Y][R] = Weg(X, Y, R); }
		}
		return A;
	}();
	return N;
}
}
bool Steht(int X, int Y) { return X >= 0 && Y >= 0 && X < kCellsX && Y < kCellsY && Netzplan().Feld[X][Y]; }
bool Strasse(int X, int Y, int Achse) { return X >= 0 && Y >= 0 && X <= kKnotenX && Y <= kKnotenY && Netzplan().Weg[X][Y][Achse]; }
int Arme(int X, int Y) { return Strasse(X, Y, 0) + Strasse(X, Y, 1) + Strasse(X - 1, Y, 0) + Strasse(X, Y - 1, 1); }
FPoint Knoten(int X, int Y) { return {(static_cast<float>(X) - kKnotenX * .5f) * kCellMeters, (static_cast<float>(Y) - kKnotenY * .5f) * kCellMeters}; }
FRandknoten Randknoten(int T, int Seite, int K)
{
	const int X0 = T % kViertelX * kTeil, Y0 = T / kViertelX * kTeil; const FPoint N = Seite == 0 ? FPoint{0, -1} : Seite == 1 ? FPoint{1, 0} : Seite == 2 ? FPoint{0, 1} : FPoint{-1, 0};
	for (int I = 0; I <= kViertel; ++I)
	{
		const int X = X0 + (Seite == 1 ? kViertel - I : Seite == 3 ? I : K), Y = Y0 + (Seite == 0 ? I : Seite == 2 ? kViertel - I : K); if (Arme(X, Y) < 2) continue;
		const FPoint P = Knoten(X, Y); const FLage L = Biegung(P); const float W = L.Dreh / kGrad, C = std::cos(W), S = std::sin(W); return {X, Y, P, L.Ort, {N.X * C - N.Y * S, N.X * S + N.Y * C}};
	}
	return {-1, -1, {0, 0}, {0, 0}, {0, 0}};
}
/** Abstand auf dem Plan zum naechsten Feld, das steht, samt halber Strasse und Gehweg. Innen negativ. */
static float Feldweit(int T, FPoint P)
{
	const int X0 = T % kViertelX * kViertel, Y0 = T / kViertelX * kViertel; const float Halb = kCellMeters * .5f + 14.f; float D = 1.e9f, Tief = 0.f;
	for (int X = X0; X < X0 + kViertel; ++X) for (int Y = Y0; Y < Y0 + kViertel; ++Y) if (Steht(X, Y))
	{
		const FPoint M = Feldmitte(X, Y); const float DX = std::fabs(P.X - M.X) - Halb, DY = std::fabs(P.Y - M.Y) - Halb; if (DX <= 0.f && DY <= 0.f) Tief = std::max(Tief, -std::max(DX, DY)); else D = std::min(D, std::hypot(std::max(DX, 0.f), std::max(DY, 0.f)));
	}
	return Tief > 0.f ? -Tief : D;
}
FPoint Plan(FPoint W, float* Weit)
{
	// Die Ecken ohne Haeuser duerfen sich ueberschneiden, deshalb zaehlt das naechste stehende Feld
	FPoint Best{0.f, 0.f}; float Nah = 1.e9f; for (int I = 0; I < kStuecke; ++I)
	{
		const FBezirksbogen& B = Bogen(I); const float Grob = static_cast<float>(std::abs(FZahl(W.X, W.Y) - B.Mitte)) - 560.f; if (Grob > Nah) continue; // so weit reicht kein Bezirk
		const FZahl Z = Zurueck(B, W); const FPoint M = Planmitte(I), P{M.X + static_cast<float>(Z.real()) * kHalbviertel, M.Y + static_cast<float>(Z.imag()) * kHalbviertel}; const float D = std::max(Feldweit(I, P), Grob); if (D < Nah) { Nah = D; Best = P; }
	}
	if (Weit) *Weit = Nah;
	return Best;
}
float Stadtweit(FPoint W) { float Weit = 0.f; const FPoint P = Plan(W, &Weit); return std::fabs(Weit) < 200.f ? Weit * Biegung(P).Mass : Weit; }
std::vector<FPoint> GebogenerWeg(const std::vector<FPoint>& Weg)
{
	std::vector<FPoint> Aus; if (Weg.empty()) return Aus; Aus.push_back(Lage(Weg[0]).Ort);
	for (size_t I = 1; I < Weg.size(); ++I)
	{
		const FPoint A = Weg[I - 1], B = Weg[I]; const int N = std::max(1, static_cast<int>(std::ceil(std::hypot(B.X - A.X, B.Y - A.Y) / 40.f)));
		for (int K = 1; K <= N; ++K) { const float T = static_cast<float>(K) / static_cast<float>(N); Aus.push_back(Lage({A.X + (B.X - A.X) * T, A.Y + (B.Y - A.Y) * T}).Ort); }
	}
	return Aus;
}

const std::vector<FPier>& Piers()
{
	// Drei am Hafen und zwei bei den Speichern, alle in die Haldener Bucht
	static const std::vector<FPier> P = []
	{
		std::vector<FPier> V; const auto Setze = [&V](int T, int Seite, float K, float Lang, float Breite) { const FPoint M = Planmitte(T); const float Y = Seite ? kHalbviertel : -kHalbviertel, R = Seite ? 1.f : -1.f; V.push_back({{M.X + K, M.Y + Y}, {M.X + K, M.Y + Y + R * Lang}, Breite}); };
		Setze(7, 0, -120.f, 268.f, 56.f); Setze(7, 0, 34.f, 250.f, 50.f); Setze(7, 0, 196.f, 214.f, 58.f); Setze(3, 1, -140.f, 206.f, 50.f); Setze(3, 1, 20.f, 222.f, 56.f); return V;
	}();
	return P;
}
namespace
{
std::vector<FPoint> Rundweg(const std::vector<FPoint>& K, float Schritt, float Zacken)
{
	std::vector<FPoint> F; const size_t N = K.size(); const auto Weit = [](FPoint A, FPoint B) { return std::hypot(A.X - B.X, A.Y - B.Y); }; float W = 0.f;
	for (size_t I = 0; I < N; ++I)
	{
		const FPoint A = K[(I + N - 1) % N], B = K[I], C = K[(I + 1) % N], D = K[(I + 2) % N]; const float T1 = std::sqrt(Weit(A, B)), T2 = T1 + std::sqrt(Weit(B, C)), T3 = T2 + std::sqrt(Weit(C, D)); const int S0 = std::max(1, static_cast<int>(std::lround(Weit(B, C) / Schritt)));
		const auto Misch = [](FPoint P, FPoint Q, float U0, float U1, float U) { const float M = (U - U0) / (U1 - U0); return FPoint{P.X + (Q.X - P.X) * M, P.Y + (Q.Y - P.Y) * M}; };
		for (int S = 0; S < S0; ++S)
		{
			const float U = T1 + (T2 - T1) * static_cast<float>(S) / static_cast<float>(S0); const FPoint A1 = Misch(A, B, 0.f, T1, U), A2 = Misch(B, C, T1, T2, U), A3 = Misch(C, D, T2, T3, U); FPoint Q = Misch(Misch(A1, A2, 0.f, T2, U), Misch(A2, A3, T1, T3, U), T1, T2, U);
			const float L = std::max(Weit(B, C), 1.f), Z = Zacken * (std::sin(W * .031f) * 1.2f + std::sin(W * .0731f + 1.f) + .6f * std::sin(W * .171f + 2.f)); W += Schritt; Q.X += (C.Y - B.Y) / L * Z; Q.Y -= (C.X - B.X) / L * Z; F.push_back(Q);
		}
	}
	return F;
}
}
const std::vector<FPoint>& Kueste()
{
	static const std::vector<FPoint> Alle = []
	{
		// Von Hand gesetzt, im Uhrzeigersinn: Nordkueste, Kesselhalbinsel, Haldener Bucht, Suedkueste, Kap Halden, Westkueste, Kanalmuendung
		const std::vector<FPoint> K = {{-2310, -1050}, {-2270, -1330}, {-2090, -1500}, {-1950, -1720}, {-1650, -1790}, {-1420, -1690}, {-1190, -1720}, {-1010, -1580}, {-840, -1610}, {-700, -1780}, {-430, -1870}, {-160, -1780}, {60, -1600}, {250, -1500}, {420, -1330}, {600, -1290}, {740, -1390}, {830, -1600}, {1010, -1720}, {1230, -1700}, {1400, -1830}, {1560, -2050}, {1880, -2110}, {2190, -1990}, {2370, -1740}, {2370, -1400}, {2230, -1120}, {2020, -960}, {1890, -860}, {1950, -690}, {2030, -480}, {1960, -240}, {1760, -90},
			{1560, -58}, {1360, -56}, {1190, -44}, {1070, 20}, {1036, 150}, {1034, 330}, {1050, 480}, {1120, 566}, {1260, 590}, {1450, 584}, {1660, 560}, {1830, 580}, {1990, 700}, {2090, 930}, {2060, 1190}, {1900, 1390}, {1660, 1500}, {1400, 1490}, {1200, 1400}, {1030, 1370}, {860, 1440}, {600, 1460}, {380, 1420}, {200, 1470}, {60, 1600}, {-20, 1760}, {30, 1890},
			{130, 1950}, {260, 1945}, {380, 1925}, {500, 1885}, {640, 1899}, {762, 1881}, {870, 1865}, {982, 1839}, {1082, 1795}, {1208, 1763}, {1338, 1735}, {1460, 1745}, {1546, 1783}, {1632, 1795}, {1688, 1839}, {1670, 1899}, {1606, 1957}, {1570, 2045}, {1492, 2131}, {1380, 2193}, {1290, 2269}, {1170, 2321}, {1086, 2389}, {960, 2429}, {822, 2435}, {706, 2395}, {596, 2335}, {480, 2305}, {350, 2323}, {220, 2339}, {90, 2331}, {-34, 2307}, {-132, 2233},
			{-200, 2100}, {-270, 1930}, {-420, 1800}, {-640, 1760}, {-860, 1830}, {-1080, 1790}, {-1270, 1640}, {-1480, 1560}, {-1720, 1540}, {-1960, 1420}, {-2120, 1230}, {-2140, 1000}, {-2100, 800}, {-2120, 600}, {-2230, 430}, {-2190, 300}, {-1980, 262}, {-1740, 268}, {-1520, 240}, {-1370, 196}, {-1300, 120}, {-1350, 66}, {-1530, 86}, {-1750, 130}, {-1980, 120}, {-2130, 0}, {-2110, -190}, {-1960, -340}, {-1950, -500}, {-2110, -640}, {-2230, -830}};
		std::vector<FPoint> F = Rundweg(K, 20.f, 3.f);
		// Offene Kueste: Buchten und Nasen, an den Kais bleibt die Linie ruhig
		{ std::vector<FPoint> G = F; const size_t N = F.size(); for (size_t I = 0; I < N; ++I) { const FPoint A = F[(I + N - 1) % N], B = F[(I + 1) % N]; const float L = std::max(std::hypot(B.X - A.X, B.Y - A.Y), .1f), W = static_cast<float>(I) * 20.f, Q = std::clamp((Stadtweit(F[I]) - 120.f) / 160.f, 0.f, 1.f) * (17.f * std::sin(W * .0113f + 1.f) + 13.f * std::sin(W * .0247f) + 8.f * std::sin(W * .0531f + 2.f)); G[I].X += (B.Y - A.Y) / L * Q; G[I].Y -= (B.X - A.X) / L * Q; } F = G; }
		// Piers: der Streifen Ufer davor wird durch drei Kanten ersetzt
		for (const FPier& P : Piers())
		{
			const FPoint A = Biegung(P.Fuss).Ort, E = Biegung(P.Kopf).Ort; const float L = std::hypot(E.X - A.X, E.Y - A.Y), H = P.Breite * .5f * Biegung(P.Fuss).Mass; const FPoint V{(E.X - A.X) / L, (E.Y - A.Y) / L}, R{-V.Y, V.X}; const size_t N = F.size();
			const auto Quer = [&](FPoint Q) { return (Q.X - A.X) * R.X + (Q.Y - A.Y) * R.Y; }; const auto Vor = [&](FPoint Q) { return (Q.X - A.X) * V.X + (Q.Y - A.Y) * V.Y; }; const auto Drin = [&](FPoint Q) { return std::fabs(Quer(Q)) < H + 1.f && Vor(Q) > -60.f && Vor(Q) < L; };
			size_t I0 = N; for (size_t I = 0; I < N; ++I) if (Drin(F[I]) && !Drin(F[(I + N - 1) % N])) { I0 = I; break; } if (I0 == N) continue;
			size_t I1 = I0; while (Drin(F[(I1 + 1) % N])) I1 = (I1 + 1) % N; const FPoint Vorher = F[(I0 + N - 1) % N], Danach = F[(I1 + 1) % N]; const float S = Quer(Vorher) > Quer(Danach) ? 1.f : -1.f;
			const auto Schnitt = [&](FPoint P0, FPoint P1, float Q) { const float T = (Q - Quer(P0)) / (Quer(P1) - Quer(P0)); return Vor(P0) + (Vor(P1) - Vor(P0)) * T; }; const float V0 = Schnitt(Vorher, F[I0], S * H), V1 = Schnitt(F[I1], Danach, -S * H); const auto Bei = [&](float Q, float T) { return FPoint{A.X + R.X * Q + V.X * T, A.Y + R.Y * Q + V.Y * T}; };
			std::vector<FPoint> Neu; for (float T = V0; T < L - 6.f; T += 34.f) Neu.push_back(Bei(S * H, T)); Neu.push_back(Bei(S * H, L)); Neu.push_back(Bei(0.f, L)); Neu.push_back(Bei(-S * H, L)); for (float T = L - 34.f; T > V1 + 6.f; T -= 34.f) Neu.push_back(Bei(-S * H, T)); Neu.push_back(Bei(-S * H, V1));
			std::vector<FPoint> G; for (size_t I = (I1 + 1) % N; I != I0; I = (I + 1) % N) G.push_back(F[I]); G.insert(G.end(), Neu.begin(), Neu.end()); F = G;
		}
		std::vector<FPoint> G; for (const FPoint& P : F) if (G.empty() || std::hypot(P.X - G.back().X, P.Y - G.back().Y) > 2.f) G.push_back(P); return G;
	}();
	return Alle;
}
const std::vector<FPoint>& See()
{
	static const std::vector<FPoint> S = Rundweg({{560, -930}, {640, -1010}, {770, -1040}, {880, -1000}, {930, -910}, {900, -820}, {800, -770}, {690, -790}, {590, -840}}, 16.f, 2.f); return S;
}
namespace
{
bool Umschlossen(const std::vector<FPoint>& K, FPoint W) { bool bIn = false; for (size_t I = 0, J = K.size() - 1; I < K.size(); J = I++) if ((K[I].Y > W.Y) != (K[J].Y > W.Y) && W.X < (K[J].X - K[I].X) * (W.Y - K[I].Y) / (K[J].Y - K[I].Y) + K[I].X) bIn = !bIn; return bIn; }
float Abstand(const std::vector<FPoint>& K, FPoint W) { float D = 1.e18f; for (size_t I = 0, J = K.size() - 1; I < K.size(); J = I++) { const float X = K[I].X - K[J].X, Y = K[I].Y - K[J].Y, T = std::clamp(((W.X - K[J].X) * X + (W.Y - K[J].Y) * Y) / (X * X + Y * Y), 0.f, 1.f), A = W.X - K[J].X - X * T, B = W.Y - K[J].Y - Y * T; D = std::min(D, A * A + B * B); } return std::sqrt(D); }
}
bool AnLand(FPoint W) { return Umschlossen(Kueste(), W) && !(W.X > 500.f && W.X < 990.f && W.Y > -1100.f && W.Y < -710.f && Umschlossen(See(), W)); }
float Uferweit(FPoint W) { const float D = std::min(Abstand(Kueste(), W), Abstand(See(), W)); return AnLand(W) ? D : -D; }
const std::vector<FUfer>& Ufer()
{
	static const std::vector<FUfer> Linie = []
	{
		std::vector<FUfer> U; const std::vector<FPoint>& K = Kueste(); const size_t N = K.size();
		for (size_t I = 0; I < N; ++I) { const FPoint A = K[(I + N - 1) % N], B = K[(I + 1) % N]; const float L = std::max(std::hypot(B.X - A.X, B.Y - A.Y), .1f); const FPoint In{-(B.Y - A.Y) / L, (B.X - A.X) / L}; bool bPier = false; for (const FPier& P : Piers()) { const FPoint F = Biegung(P.Fuss).Ort, E = Biegung(P.Kopf).Ort; const float T = std::clamp(((K[I].X - F.X) * (E.X - F.X) + (K[I].Y - F.Y) * (E.Y - F.Y)) / ((E.X - F.X) * (E.X - F.X) + (E.Y - F.Y) * (E.Y - F.Y)), 0.f, 1.02f); bPier |= std::hypot(K[I].X - F.X - (E.X - F.X) * T, K[I].Y - F.Y - (E.Y - F.Y) * T) < P.Breite * .7f; } U.push_back({{K[I].X + In.X * 6.f, K[I].Y + In.Y * 6.f}, K[I], bPier || Stadtweit(K[I]) < 105.f || (K[I].X > 1000.f && K[I].X < 1960.f && K[I].Y > -100.f && K[I].Y < 650.f)}); }
		return U;
	}();
	return Linie;
}

EBlock Block(int X, int Y)
{
	static const std::vector<EBlock> Alle = []
	{
		std::vector<EBlock> A(static_cast<size_t>(kCellsX * kCellsY), EBlock::Vier); std::vector<bool> Seite(A.size(), false);
		for (int I = 0; I < kPages; ++I) { const FPage P = Page(I); Seite[static_cast<size_t>(P.CellX + P.CellY * kCellsX)] = true; }
		// Gruenzuege: Stadtpark in der Mitte, dazu je ein Park in mehreren Bezirken
		struct FGruen { int X0, Y0, X1, Y1; }; static const FGruen Gruen[] = {{14, 12, 17, 14}, {4, 5, 5, 6}, {11, 0, 12, 1}, {24, 5, 25, 7}, {27, 15, 29, 16}, {8, 20, 9, 21}, {19, 21, 21, 22}, {2, 14, 3, 15}};
		for (int CY = 0; CY < kCellsY; ++CY) for (int CX = 0; CX < kCellsX; ++CX)
		{
			if (Besonders(CX, CY)) continue;
			EBlock& B = A[static_cast<size_t>(CX + CY * kCellsX)]; bool bPark = Los(CX, CY, 1) < .025f; for (const FGruen& G : Gruen) bPark |= CX >= G.X0 && CX <= G.X1 && CY >= G.Y0 && CY <= G.Y1;
			if (bPark) { B = EBlock::Park; continue; }
			// Wo eine Buchseite in der Gasse liegt, bleibt die Gasse. Villen stehen immer einzeln.
			if (Seite[static_cast<size_t>(CX + CY * kCellsX)] || Districts()[static_cast<size_t>(DistrictAt(CX, CY))].Id == "villen") continue;
			const float L = Los(CX, CY, 2); if (L < .68f) B = static_cast<EBlock>(1 + std::min(5, static_cast<int>(L / .68f * 6.f)));
		}
		return A;
	}();
	return X < 0 || Y < 0 || X >= kCellsX || Y >= kCellsY ? EBlock::Vier : Alle[static_cast<size_t>(X + Y * kCellsX)];
}
FGrund Grund(EBlock B, int I)
{
	const float Q = 1450.f; FGrund G{I % 2 ? Q : -Q, I / 2 ? Q : -Q, 0.f, 0.f, true}; const bool bQuer = B == EBlock::Quer || (B == EBlock::Sued && I < 2) || (B == EBlock::Nord && I >= 2), bLaengs = B == EBlock::Laengs || (B == EBlock::West && I % 2 == 0) || (B == EBlock::Ost && I % 2 == 1);
	if (bQuer) { G.bDa = I % 2 == 0; G.X = 0.f; G.MehrW = 2.f * Q; }
	if (bLaengs) { G.bDa = I < 2; G.Y = 0.f; G.MehrD = 2.f * Q; }
	if (B == EBlock::Park) G.bDa = false;
	return G;
}
bool Gruenseite(int X, int Y, int S) { const int NX = X + (S == 0 ? 1 : S == 2 ? -1 : 0), NY = Y + (S == 1 ? 1 : S == 3 ? -1 : 0); return NX / kViertel == X / kViertel && NY / kViertel == Y / kViertel && Steht(X, Y) && Steht(NX, NY) && Block(X, Y) == EBlock::Park && Block(NX, NY) == EBlock::Park; }
bool Friedhof(int X, int Y)
{
	static const int Nr = [] { for (int I = 0; I < kLocations; ++I) if (Locations()[static_cast<size_t>(I)].Id == "friedhof") return I; return -1; }();
	return Nr >= 0 && Locations()[static_cast<size_t>(Nr)].CellX == X && Locations()[static_cast<size_t>(Nr)].CellY == Y;
}
constexpr float kGrabX = -8.4f, kGrabY = -13.2f; // links vom Weg, gleich hinter dem Tor
const std::vector<FGrab>& Graeber()
{
	static const std::vector<FGrab> Alle = []
	{
		std::vector<FGrab> G{{kGrabX, kGrabY, 0.f, 1.15f, 2}}; const FLocation* L = nullptr; for (const FLocation& O : Locations()) if (O.Id == "friedhof") L = &O;
		if (!L) return G;
		const std::vector<FBaum> B = Baeume(L->CellX, L->CellY); int Nr = 0;
		for (int R = 0; R < 13; ++R) for (const float Q : {4.2f, 7.6f, 11.f, 14.4f, 17.8f, 21.2f, 24.6f}) for (const float S : {-1.f, 1.f})
		{
			const int K = ++Nr; const float X = S * Q + .5f * (Los(K, R, 21) - .5f), Y = -22.4f + static_cast<float>(R) * 3.9f + .5f * (Los(K, R, 22) - .5f);
			if (Los(K, R, 23) < .16f || (Q < 11.f && Y > -1.f) || (S > 0.f && Q > 14.f && Y < -8.f) || Y > 26.f) continue; // Kapelle, Laden und ein paar Luecken
			if (std::fabs(X - kGrabX) < 3.1f && Y > kGrabY - 6.4f && Y < kGrabY + 1.6f) continue; // Platz fuer das neue Grab, die Bank davor und den Weg dorthin
			bool bFrei = true; for (const FBaum& T : B) bFrei &= std::hypot(T.X - X, T.Y - Y) > 1.7f; if (!bFrei) continue;
			const float A = Los(K, R, 24); G.push_back({X, Y, 9.f * (Los(K, R, 25) - .5f), .82f + .34f * Los(K, R, 26), A < .52f ? 0 : A < .78f ? 1 : 2});
		}
		return G;
	}();
	return Alle;
}
static FPoint Blockmitte(int Ort) { const FLocation& L = Locations()[static_cast<size_t>(std::clamp(Ort, 0, kLocations - 1))]; return Feldmitte(L.CellX, L.CellY); }
static bool AmFriedhof(int Ort) { return Ort >= 0 && Ort < kLocations && Locations()[static_cast<size_t>(Ort)].Id == "friedhof"; }
FSitzbank Bank(int Ort)
{
	const FPoint C = Blockmitte(Ort); if (AmFriedhof(Ort)) return {{C.X + kGrabX, C.Y + kGrabY - 3.3f}, 90.f};
	return {{C.X + 4.1f, C.Y - 29.48f}, -90.f}; // in der Reihe der anderen Baenke am Bordstein, Blick zur Strasse
}
FPoint Treffpunkt(int Ort, EStep Schritt)
{
	if (Schritt == EStep::Sit) { const FSitzbank B = Bank(Ort); const float W = B.Blick * 3.14159265f / 180.f; return {B.Ort.X + .7f * std::cos(W), B.Ort.Y + .7f * std::sin(W)}; }
	if (AmFriedhof(Ort) && (Schritt == EStep::Talk || Schritt == EStep::Collect)) { const FPoint C = Blockmitte(Ort); return {C.X + kGrabX + 1.5f, C.Y + kGrabY - .9f}; }
	return Schritt == EStep::Enter ? Haustuer(Ort) : Doorstep(Ort);
}
FPoint Haustuer(int Ort)
{
	const FOrtshaus H = Ortshaus(Locations()[static_cast<size_t>(std::clamp(Ort, 0, kLocations - 1))].Id.c_str(), 0.f); const FPoint C = Blockmitte(Ort);
	return {C.X, C.Y + (H.Y - H.D * .5f) / 100.f - 1.1f};
}
FOrtshaus Ortshaus(const char* Ort, float Hoch) { return std::string(Ort) == "friedhof" ? FOrtshaus{1400.f, 1500.f, 2300.f, 760.f} : FOrtshaus{300.f, 5300.f, 4500.f, Hoch}; }
bool Teich(int X, int Y) { return Block(X, Y) == EBlock::Park && Los(X, Y, 5) < .4f; }
std::vector<FBaum> Baeume(int X, int Y)
{
	if (Friedhof(X, Y)) return {{-26.f, -18.f, 1.25f}, {-13.f, -20.f, .95f}, {-25.5f, -2.f, 1.1f}, {-12.f, 10.f, 1.2f}, {-26.f, 14.f, .9f}, {-20.f, 26.5f, 1.3f}, {13.f, -9.f, 1.05f}, {26.f, 2.f, 1.2f}, {12.f, 12.f, 1.1f}, {25.5f, 15.f, .95f}, {18.f, 26.5f, 1.25f}, {-3.f, 27.8f, .85f}};
	std::vector<FBaum> B; if (Block(X, Y) != EBlock::Park) return B;
	for (int I = 0; I < 90 && B.size() < 30; ++I)
	{
		// Wege: ein Kreuz und ein Ring in der Mitte bleiben frei
		const FBaum T{(Los(X, Y, 100 + I * 3) - .5f) * 50.f, (Los(X, Y, 101 + I * 3) - .5f) * 50.f, .75f + .6f * Los(X, Y, 102 + I * 3)};
		bool bFrei = std::fabs(T.X) > 3.4f && std::fabs(T.Y) > 3.4f && std::hypot(T.X, T.Y) > 12.5f; for (const FBaum& K : B) bFrei &= std::hypot(K.X - T.X, K.Y - T.Y) > 5.2f;
		if (bFrei) B.push_back(T);
	}
	// Am Saum zum Nachbarpark: eine Reihe zwischen den Laternen
	for (int S = 0; S < 4; ++S) if (Gruenseite(X, Y, S)) for (const float A : {-23.f, -8.5f, 0.f, 8.5f, 23.f}) { const float Q = S == 0 || S == 1 ? 31.7f : -31.7f; B.push_back(S % 2 ? FBaum{A, Q, .72f} : FBaum{Q, A, .72f}); }
	return B;
}
}
