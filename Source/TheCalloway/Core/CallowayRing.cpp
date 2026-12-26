#include "CallowayRing.h"
#include "CallowayBruecke.h"
#include "CallowayKap.h"
#include <algorithm>
#include <cmath>

namespace calloway::ring
{
namespace
{
constexpr float kGrad = 57.2957795f, kHX = kCellsX * kCellMeters * .5f, kHY = kCellsY * kCellMeters * .5f;
float Weich(float T) { T = std::clamp(T, 0.f, 1.f); return T * T * (3.f - 2.f * T); }
float Weicher(float T) { T = std::clamp(T, 0.f, 1.f); return T * T * T * (T * (T * 6.f - 15.f) + 10.f); }
float Weit(FPoint A, FPoint B) { return std::hypot(A.X - B.X, A.Y - B.Y); }

/** Kreuzungen am Stadtrand, an denen man auf den Ring kommt. Seite: 0 Norden, 1 Osten, 2 Sueden, 3 Westen. */
struct FWahl { FPoint Plan; int Seite; const char* Name; };
constexpr FWahl kWahl[kStellen] = {{{-720.f, -960.f}, 0, "Villenhügel"}, {{1280.f, -480.f}, 1, "Speicherstadt"}, {{1280.f, 400.f}, 1, "Hafen"}, {{320.f, 960.f}, 2, "Kap Halden"}, {{-640.f, 960.f}, 2, "Bahnhof"}, {{-1280.f, -560.f}, 3, "Theaterviertel"}};
constexpr float kAbstand = 58.f; // an den Anschlussstellen, vom Stadtrand bis zur Mitte des Rings

/** Punkt neben dem Stadtrand: A laeuft auf der Seite im Uhrzeigersinn, D sind echte Meter nach draussen. */
FPoint Draussen(int Seite, float A, float D)
{
	const FPoint E = Seite == 0 ? FPoint{A, -kHY} : Seite == 1 ? FPoint{kHX, A} : Seite == 2 ? FPoint{-A, kHY} : FPoint{-kHX, -A}, N = Seite == 0 ? FPoint{0, -1} : Seite == 1 ? FPoint{1, 0} : Seite == 2 ? FPoint{0, 1} : FPoint{-1, 0};
	const float G = D / Biegung(E).Mass; return Biegung({E.X + N.X * G, E.Y + N.Y * G}).Ort;
}
/** Abstand vom Rand: geschwungen, eng an Piers und Westbruecke, ruhig an den Anschlussstellen. */
struct FWelle { float A, D; };
float Abstand(int Seite, float A)
{
	static const std::vector<FWelle> W[4] = {
		{{-1090, 74}, {-985, 58}, {-440, 58}, {-190, 104}, {60, 60}, {300, 72}, {520, 60}, {760, 112}, {1000, 66}, {1090, 74}},
		{{-790, 74}, {-725, 58}, {-225, 58}, {-80, 64}, {60, 56}, {140, 58}, {665, 58}, {790, 74}},
		{{-1090, 74}, {-900, 108}, {-590, 58}, {-70, 58}, {160, 112}, {385, 58}, {860, 58}, {980, 92}, {1090, 84}},
		{{-790, 86}, {-610, 116}, {-380, 72}, {-160, 40}, {0, 40}, {190, 66}, {330, 58}, {770, 58}, {790, 60}}};
	const std::vector<FWelle>& V = W[Seite]; if (A <= V.front().A) return V.front().D;
	for (size_t I = 1; I < V.size(); ++I) if (A <= V[I].A) return V[I - 1].D + (V[I].D - V[I - 1].D) * Weich((A - V[I - 1].A) / (V[I].A - V[I - 1].A));
	return V.back().D;
}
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

/** Strassen auf dem Kap durch Kontrollpunkte in echten Metern. Anfang und Ende haengen an der genannten Bahn (-1 frei). */
struct FKapweg { const char* Name; float Halb; bool bRund; std::vector<FPoint> K; int Von, Nach; float Steil; };
const std::vector<FKapweg>& Kapwege()
{
	static const std::vector<FKapweg> W = {
		{"Kapstraße", kKapHalb, true, {{512, 1394}, {420, 1412}, {300, 1436}, {170, 1440}, {40, 1462}, {-90, 1482}, {-210, 1500}, {-330, 1536}, {-404, 1606}, {-352, 1688}, {-230, 1716}, {-90, 1704}, {50, 1690}, {190, 1712}, {330, 1772}, {470, 1806}, {610, 1786}, {716, 1712}, {850, 1662}, {980, 1572}, {1084, 1484}, {1132, 1396}, {1086, 1316}, {966, 1290}, {840, 1308}, {724, 1346}, {620, 1366}}, -1, -1, .06f},
		{"Serpentinenweg", 3.6f, false, {{716, 1712}, {684, 1664}, {628, 1612}, {588, 1556}, {604, 1524}, {642, 1532}, {706, 1578}, {776, 1612}, {832, 1610}, {846, 1584}, {806, 1566}, {728, 1530}, {672, 1484}, {656, 1444}, {680, 1424}, {722, 1444}, {766, 1470}, {792, 1492}}, 0, -1, .085f},
		{"Feuerweg", 3.6f, false, {{1132, 1396}, {1180, 1386}, {1216, 1360}, {1240, 1336}}, 0, -1, .07f},
		{"Möwenweg", 3.6f, false, {{40, 1462}, {58, 1524}, {30, 1584}, {34, 1640}, {50, 1690}}, 0, 0, .06f},
		{"Dünenweg", 3.6f, false, {{-210, 1500}, {-188, 1560}, {-196, 1610}, {-226, 1662}, {-230, 1716}}, 0, 0, .06f},
		{"Fischerstieg", 3.4f, false, {{-196, 1610}, {-130, 1596}, {-50, 1606}, {30, 1584}}, 4, 3, .06f}};
	return W;
}

struct FBau { std::vector<FBahn> B; std::vector<FStelle> St; int Zubringer0 = 0, Bruecke = 0, Kap0 = 0; };
/** Hoehen einer Strasse am Boden: folgt dem Gelaende, aber weich und nie steiler als erlaubt. Feste Enden bleiben fest. */
void Legen(std::vector<FSchnitt>& P, float Steil, bool bRund, float Anfang, float Ende)
{
	const size_t N = P.size(); std::vector<float> H(N); for (size_t I = 0; I < N; ++I) H[I] = std::max(1.6f, kap::Natur(P[I].M));
	const auto Fest = [&] { if (Anfang > -90.f) H[0] = Anfang; if (Ende > -90.f) H[N - 1] = Ende; if (bRund) H[N - 1] = H[0]; };
	const auto Glatt = [&](int Mal) { for (int K = 0; K < Mal; ++K) { std::vector<float> G = H; for (size_t I = 0; I < N; ++I) { const size_t V = I ? I - 1 : bRund ? N - 2 : 0, W = I + 1 < N ? I + 1 : bRund ? 1 : N - 1; G[I] = (H[V] + 2.f * H[I] + H[W]) * .25f; } H = G; Fest(); } };
	Fest(); Glatt(120);
	for (int Runde = 0; Runde < 12; ++Runde)
	{
		std::vector<float> A = H, B = H; for (int Doppelt = 0; Doppelt < (bRund ? 2 : 1); ++Doppelt)
		{
			for (size_t I = 1; I < N; ++I) { const float D = Steil * (P[I].S - P[I - 1].S); A[I] = std::clamp(A[I], A[I - 1] - D, A[I - 1] + D); } if (bRund) A[0] = A[N - 1];
			for (size_t I = N - 1; I-- > 0;) { const float D = Steil * (P[I + 1].S - P[I].S); B[I] = std::clamp(B[I], B[I + 1] - D, B[I + 1] + D); } if (bRund) B[N - 1] = B[0];
		}
		for (size_t I = 0; I < N; ++I) H[I] = (A[I] + B[I]) * .5f;
		Fest(); Glatt(6);
	}
	for (size_t I = 0; I < N; ++I) P[I].Z = H[I];
}
const FSchnitt& Nah(const std::vector<FSchnitt>& V, FPoint P) { size_t B = 0; float D = 1.e9f; for (size_t I = 0; I < V.size(); ++I) if (const float W = Weit(V[I].M, P); W < D) { D = W; B = I; } return V[B]; }

FBau Bauen()
{
	FBau G; // --- Der Ring: Kontrollpunkte neben dem Stadtrand, um die Ecken grosse Boegen, dann ein glatter B-Spline
	std::vector<FPoint> K; for (int Seite = 0; Seite < 4; ++Seite)
	{
		const float H = Seite % 2 ? kHY : kHX, Eck = 170.f; const int N = static_cast<int>((H - Eck) * 2.f / 45.f);
		for (int I = 0; I <= N; ++I) { const float A = -(H - Eck) + (H - Eck) * 2.f * static_cast<float>(I) / static_cast<float>(N); K.push_back(Draussen(Seite, A, Abstand(Seite, A))); }
		// Ecke: Kreisbogen auf dem Plan um einen Punkt innerhalb
		const float D0 = Abstand(Seite, H), D1 = Abstand((Seite + 1) % 4, -H - 1.f), CX = Seite < 2 ? kHX - Eck : -kHX + Eck, CY = Seite == 1 || Seite == 2 ? kHY - Eck : -kHY + Eck, M = Biegung({CX, CY}).Mass;
		for (int I = 1; I < 6; ++I) { const float T = static_cast<float>(I) / 6.f, W = (static_cast<float>(Seite) - 1.f + T) * 1.5707963f, R = Eck + (D0 + (D1 - D0) * T) / M; K.push_back(Biegung({CX + std::cos(W) * R, CY + std::sin(W) * R}).Ort); }
	}
	std::vector<FPoint> Fein; const size_t NK = K.size(); for (size_t I = 0; I < NK; ++I) for (int S = 0; S < 16; ++S)
	{
		const float T = static_cast<float>(S) / 16.f, U = 1.f - T, A = U * U * U / 6.f, B = (3.f * T * T * T - 6.f * T * T + 4.f) / 6.f, C = (-3.f * T * T * T + 3.f * T * T + 3.f * T + 1.f) / 6.f, D = T * T * T / 6.f;
		const FPoint P0 = K[(I + NK - 1) % NK], P1 = K[I], P2 = K[(I + 1) % NK], P3 = K[(I + 2) % NK]; Fein.push_back({P0.X * A + P1.X * B + P2.X * C + P3.X * D, P0.Y * A + P1.Y * B + P2.Y * C + P3.Y * D});
	}
	Fein.push_back(Fein.front()); FBahn Ring{"Hafenring", EBahn::Ring, true, -1, Reihe(Schritte(Fein, 4.f, true), kHalb, true)};
	for (const FWahl& W : kWahl)
	{
		const FPoint F = Biegung(W.Plan).Ort; const FSchnitt& N = Nah(Ring.P, F); const float Rest = (F.X - N.M.X) * N.R.Y - (F.Y - N.M.Y) * N.R.X; // wie weit das Lot daneben liegt
		G.St.push_back({W.Plan, F, N.S + Rest, W.Name, DistrictAt(std::clamp(static_cast<int>((W.Plan.X + kHX) / kCellMeters), 0, kCellsX - 1), std::clamp(static_cast<int>((W.Plan.Y + kHY) / kCellMeters), 0, kCellsY - 1))});
	}
	// Hoehe: 8 Meter an den Anschlussstellen, hoeher ueber der Westbruecke, dazwischen lange flache Kuppen
	const float Rund = Ring.Lang(); const float UeberBruecke = Nah(Ring.P, bruecke::Punkt(50.f, 0.f)).S;
	const auto Abstand0 = [Rund](float A, float B) { return std::fabs(std::remainder(A - B, Rund)); };
	for (FSchnitt& X : Ring.P)
	{
		float Frei = 1.e9f; for (const FStelle& S : G.St) Frei = std::min(Frei, Abstand0(X.S, S.S)); const float Weg = Weich((Frei - 250.f) / 170.f), Br = 1.f - Weich((Abstand0(X.S, UeberBruecke) - 40.f) / 130.f);
		X.Z = kHoch + Weg * std::max(Br * 1.8f, 1.9f * (.5f - .5f * std::cos((Frei - 250.f) / 95.f)));
		X.WandL = 1; X.WandR = 1;
	}
	G.B.push_back(Ring);
	// --- Rampen: vier je Stelle, am Ring entlang. Seite +1 zur Stadt, -1 zum Wasser. Vor: laeuft mit dem Ring bis zum Zubringer, sonst von ihm weg.
	for (int I = 0; I < kStellen; ++I) for (const float Seite : {1.f, -1.f}) for (const bool bVor : {true, false})
	{
		const FStelle& St = G.St[static_cast<size_t>(I)]; FBahn B{St.Name, EBahn::Rampe, false, I, {}}; std::vector<FSchnitt> V;
		for (float Weg = 0.f; Weg <= kRampeLang - kZubringer + .3f; Weg += 3.f)
		{
			Weg = std::min(Weg, kRampeLang - kZubringer + .25f); const float Q = RampeQ(Weg); const FSchnitt X = Schnitt(Ring, St.S + (bVor ? -1.f : 1.f) * (kRampeLang - Weg)); FSchnitt R{Aus3(X, Seite * Q), X.R, 0.f, RampeHoch(Weg) + (X.Z - kHoch) * (Weg < 30.f ? 1.f : 0.f), kRampe, kRampe};
			const bool bEigen = Q - kRampe >= kFrei; const float Innen = bEigen ? kRampe : Q - kHalb; const float Ende = kRampeLang - kZubringer - Weg, Mehr = Ende < 8.f ? 5.f * (1.f - Ende / 8.f) * (1.f - Ende / 8.f) : 0.f; // unten weitet sich die Einmuendung
			(Seite > 0.f ? R.L : R.Re) = Innen + Mehr; (Seite > 0.f ? R.Re : R.L) = kRampe + Mehr; const unsigned char Zu = R.Z > .75f ? 1 : 0; (Seite > 0.f ? R.WandR : R.WandL) = Q + kRampe > kHalb + .1f ? Zu : 0; (Seite > 0.f ? R.WandL : R.WandR) = bEigen ? Zu : 0;
			if (Q + kRampe > kHalb + .02f) V.push_back(R);
		}
		if (!bVor) std::reverse(V.begin(), V.end());
		float S = 0.f; for (size_t J = 0; J < V.size(); ++J) { if (J) S += Weit(V[J - 1].M, V[J].M); V[J].S = S; }
		B.P = V; G.B.push_back(B);
	}
	// Der Ring hat dort keine Wand, wo eine Rampe an ihm liegt
	for (FSchnitt& X : G.B[0].P) for (const FStelle& St : G.St)
	{
		const float D = std::remainder(X.S - St.S, Rund), Weg = kRampeLang - std::fabs(D); if (Weg < 0.f || Weg > kRampeLang) continue;
		const float Q = RampeQ(Weg); if (Q + kRampe > kHalb && Q - kRampe < kFrei) X.WandL = X.WandR = 0;
	}
	// Zur Stadt hin Laermschutz, ausser an den Anschlussstellen und ueber der Bruecke
	for (FSchnitt& X : G.B[0].P)
	{
		float Frei = 1.e9f; for (const FStelle& St : G.St) Frei = std::min(Frei, Abstand0(X.S, St.S)); const float Br = Abstand0(X.S, UeberBruecke);
		if (X.WandR == 1 && Frei > 262.f && Br > 60.f && std::fmod(X.S, 420.f) < 300.f) X.WandR = 2;
	}
	// --- Zubringer: vom Rand der aeussersten Strasse unter dem Ring hindurch bis zur aeusseren Rampe
	G.Zubringer0 = static_cast<int>(G.B.size()); for (int I = 0; I < kStellen; ++I)
	{
		const FStelle& St = G.St[static_cast<size_t>(I)]; const FSchnitt X = Schnitt(Ring, St.S); const float Ab = Weit(St.Fuss, X.M), Bis = kRampeQ + kRampe + .6f; std::vector<FPoint> P; const int N = static_cast<int>((Ab - 9.6f + Bis) / 2.f);
		for (int J = 0; J <= N; ++J) { const float Q = Ab - 9.6f - (Ab - 9.6f + Bis) * static_cast<float>(J) / static_cast<float>(N), T = std::max(0.f, (Q - kRampeQ) / (Ab - kRampeQ)); const FPoint G0 = Aus3(X, Q); P.push_back({G0.X + (St.Fuss.X - Aus3(X, Ab).X) * T, G0.Y + (St.Fuss.Y - Aus3(X, Ab).Y) * T}); }
		FBahn B{St.Name, EBahn::Zubringer, false, I, Reihe(P, kZubringer, false)}; for (FSchnitt& Y : B.P) { Y.Z = kUnten + .008f; if (Y.S < 7.f) Y.L = Y.Re = kZubringer + 5.f * (1.f - Y.S / 7.f) * (1.f - Y.S / 7.f); } G.B.push_back(B);
	}
	// --- Kap: zuerst die Strassen dort, dann die Bruecke hinueber
	G.Bruecke = static_cast<int>(G.B.size()); G.B.push_back({"Kapbrücke", EBahn::Kapbruecke, false, 3, {}}); G.Kap0 = static_cast<int>(G.B.size());
	for (const FKapweg& W : Kapwege())
	{
		FBahn B{W.Name, EBahn::Kap, W.bRund, -1, Reihe(Schritte(Bogen(W.K, W.bRund), 2.f, W.bRund), W.Halb, W.bRund)};
		const auto Bei = [&](int Nr, FPoint P) { return Nr < 0 ? -99.f : Nah(G.B[static_cast<size_t>(G.Kap0 + Nr)].P, P).Z; }; Legen(B.P, W.Steil, W.bRund, Bei(W.Von, W.K.front()), Bei(W.Nach, W.K.back()));
		const auto Kopf = [&](bool bAnfang, float Halb) // die Einmuendung beginnt am Rand der anderen Strasse und wird dort breiter
		{
			const float L = B.Lang(); for (FSchnitt& X : B.P) { const float D = (bAnfang ? X.S : L - X.S) - Halb; if (D < 7.f) X.L = X.Re = W.Halb + 4.f * (1.f - std::max(D, 0.f) / 7.f) * (1.f - std::max(D, 0.f) / 7.f); if (D < 3.f) X.Z -= .012f; }
			B.P.erase(std::remove_if(B.P.begin(), B.P.end(), [&](const FSchnitt& X) { return (bAnfang ? X.S : L - X.S) < Halb - 1.6f; }), B.P.end());
		};
		if (W.Von >= 0) Kopf(true, Kapwege()[static_cast<size_t>(W.Von)].Halb);
		if (W.Nach >= 0) Kopf(false, Kapwege()[static_cast<size_t>(W.Nach)].Halb);
		if (W.Nach < 0 && !W.bRund) { const float L = B.Lang(); for (FSchnitt& X : B.P) if (const float D = L - X.S; D < 24.f) X.L = X.Re = W.Halb + 5.4f * Weich((24.f - D) / 10.f); } // Wendeplatz am Ende
		const float S0 = B.P.front().S; for (FSchnitt& X : B.P) { X.S -= S0; for (const float Q : {-1.f, 1.f}) if (!W.bRund && X.S > 12.f ? true : W.bRund) { const float Unten = std::min(kap::Natur(Aus3(X, Q * (W.Halb + 8.f))), kap::Natur(Aus3(X, Q * (W.Halb + 14.f)))); if (Unten < X.Z - 2.4f) (Q < 0.f ? X.WandL : X.WandR) = 3; } }
		G.B.push_back(B);
	}
	{
		const FSchnitt X = Schnitt(Ring, G.St[3].S); const std::vector<FSchnitt>& Kap = G.B[static_cast<size_t>(G.Kap0)].P; const FPoint Ziel = Kapwege()[0].K[0]; const FPoint V{-X.R.X, -X.R.Y}, A = Aus3(X, -(kRampeQ + kRampe + .6f)); const FSchnitt& Z = Nah(Kap, Ziel); // die Bruecke trifft die Kapstrasse im rechten Winkel
		const auto P = [](FPoint O, FPoint R, float D) { return FPoint{O.X + R.X * D, O.Y + R.Y * D}; }; const FPoint Quer0 = (A.X - Ziel.X) * Z.R.X + (A.Y - Ziel.Y) * Z.R.Y > 0.f ? Z.R : FPoint{-Z.R.X, -Z.R.Y}; const float L = Weit(A, Ziel);
		std::vector<FPoint> F; for (int I = 0; I <= 160; ++I) { const float T = static_cast<float>(I) / 160.f, U = 1.f - T; const FPoint B1 = P(A, V, L * .42f), B2 = P(Ziel, Quer0, L * .42f); F.push_back({A.X * U * U * U + 3.f * B1.X * U * U * T + 3.f * B2.X * U * T * T + Ziel.X * T * T * T, A.Y * U * U * U + 3.f * B1.Y * U * U * T + 3.f * B2.Y * U * T * T + Ziel.Y * T * T * T}); }
		FBahn& B = G.B[static_cast<size_t>(G.Bruecke)]; B.P = Reihe(Schritte(F, 3.f, false), kZubringer, false); const float Lang = B.Lang();
		for (FSchnitt& Y : B.P)
		{
			const float T = Y.S / Lang; Y.Z = kUnten + (Z.Z - kUnten) * Weich(T) + 3.6f * Weich(Y.S / 120.f) * Weich((Lang - Y.S) / 120.f); const float Bis = Lang - Y.S - kKapHalb; if (Bis < 8.f) { const float M = 1.f - std::max(Bis, 0.f) / 8.f; Y.L = Y.Re = kZubringer + 4.f * M * M; Y.Z -= .012f; }
			Y.WandL = Y.WandR = Y.S > 5.f && Bis > 26.f ? 1 : 0;
		}
		B.P.erase(std::remove_if(B.P.begin(), B.P.end(), [&](const FSchnitt& Y) { return Lang - Y.S < kKapHalb - 1.6f; }), B.P.end());
	}
	return G;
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
const std::vector<FStelle>& Stellen() { return Bau().St; }
FPoint Quer(const FSchnitt& X, float Q) { return Aus3(X, Q); }
float Dreh(const FSchnitt& X) { return std::atan2(-X.R.X, X.R.Y) * kGrad; }
FSchnitt Schnitt(const FBahn& B, float S)
{
	const float L = B.Lang(); S = B.bRund ? std::fmod(std::fmod(S, L) + L, L) : std::clamp(S, 0.f, L); size_t A = 0, E = B.P.size() - 1; while (E - A > 1) { const size_t M = (A + E) / 2; (B.P[M].S <= S ? A : E) = M; }
	const FSchnitt &U = B.P[A], &V = B.P[E]; const float T = (S - U.S) / std::max(V.S - U.S, 1.e-4f); FSchnitt X = T < .5f ? U : V; X.S = S; const auto M = [T](float P, float Q) { return P + (Q - P) * T; };
	X.M = {M(U.M.X, V.M.X), M(U.M.Y, V.M.Y)}; X.R = {M(U.R.X, V.R.X), M(U.R.Y, V.R.Y)}; const float N = std::hypot(X.R.X, X.R.Y); X.R = {X.R.X / N, X.R.Y / N}; X.Z = M(U.Z, V.Z); X.L = M(U.L, V.L); X.Re = M(U.Re, V.Re); return X;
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
