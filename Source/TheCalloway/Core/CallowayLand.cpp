#include "CallowayLand.h"
#include "CallowayBruecke.h"
#include "CallowayNetz.h"
#include "CallowayRing.h"
#include <algorithm>
#include <cmath>

namespace calloway::land
{
namespace
{
float Weich(float T) { T = std::clamp(T, 0.f, 1.f); return T * T * (3.f - 2.f * T); }
float Los(int X, int Y, int Nr) { unsigned N = static_cast<unsigned>(X + 991) * 1597334677u ^ static_cast<unsigned>(Y + 577) * 3812015801u ^ static_cast<unsigned>(Nr + 1) * 2654435769u; N = (N ^ (N >> 15u)) * 2246822519u; N ^= N >> 13u; N *= 3266489917u; N ^= N >> 16u; return static_cast<float>(N & 16777215u) / 16777216.f; }
}
namespace
{
/** Grobe Abstandsfelder alle 16 Meter: Ufer, Stadt, Autobahn, Anschlussstelle. Dazwischen wird gemischt, das reicht fuers Gelaende und geht schnell. */
constexpr float kMasche = 16.f, kX0 = -2512.f, kY0 = -2256.f; constexpr int kNX = 316, kNY = 306;
struct FFelder { std::vector<float> W[4]; };
const FFelder& Felder()
{
	static const FFelder F = []
	{
		FFelder A; for (std::vector<float>& V : A.W) V.resize(static_cast<size_t>(kNX * kNY));
		for (int Y = 0; Y < kNY; ++Y) for (int X = 0; X < kNX; ++X) { const size_t I = static_cast<size_t>(X + Y * kNX); const FPoint P{kX0 + static_cast<float>(X) * kMasche, kY0 + static_cast<float>(Y) * kMasche}; A.W[0][I] = Uferweit(P); A.W[1][I] = 1.e4f; A.W[2][I] = A.W[3][I] = 1.e4f; if (A.W[0][I] < -90.f) continue; A.W[1][I] = Stadtweit(P); ring::Autobahnweit(P, A.W[2][I], A.W[3][I]); }
		return A;
	}();
	return F;
}
float Aus(int Nr, FPoint P)
{
	const float X = std::clamp((P.X - kX0) / kMasche, 0.f, static_cast<float>(kNX) - 1.01f), Y = std::clamp((P.Y - kY0) / kMasche, 0.f, static_cast<float>(kNY) - 1.01f); const int IX = static_cast<int>(X), IY = static_cast<int>(Y); const float U = X - static_cast<float>(IX), V = Y - static_cast<float>(IY); const std::vector<float>& W = Felder().W[Nr]; const size_t I = static_cast<size_t>(IX + IY * kNX);
	return (W[I] * (1.f - U) + W[I + 1] * U) * (1.f - V) + (W[I + static_cast<size_t>(kNX)] * (1.f - U) + W[I + static_cast<size_t>(kNX) + 1] * U) * V;
}
}
float Natur(FPoint W)
{
	const float D = Aus(0, W), Stadt = Aus(1, W), Bahn = Aus(2, W), Stelle = Aus(3, W); const float Fels = .5f + .5f * std::sin(W.X * .0043f + 1.3f) * std::cos(W.Y * .0037f); if (D < 0.f) return kStrand + std::max(D * .34f, -6.f);
	struct FBerg { float X, Y, Hoch, RX, RY; }; static const FBerg Berge[] = {
		{290, -1066, 92, 190, 135}, {200, -1130, 26, 220, 90}, {470, -1060, 20, 130, 90}, // Haldenberg am See
		{-900, -1230, 46, 190, 130}, {-1010, -720, 34, 190, 150}, {-720, -780, 20, 150, 150}, {-1890, -700, 26, 110, 200}, {-1800, -1300, 30, 120, 120}, {-2160, -1240, 24, 90, 170}, {-1450, -470, 22, 260, 110}, // rund um den Villenhuegel
		{-500, -1760, 24, 170, 80}, {1050, -1540, 34, 150, 110}, {2110, -1050, 16, 90, 60}, {-1750, 60, 10, 130, 60}, {-2060, 1120, 6, 90, 200}, {-500, 1700, 9, 190, 70}, {720, -480, 12, 190, 90}, {1080, -620, 16, 110, 120},
		{1118, 2020, 52, 165, 118}, {1250, 1950, 20, 120, 80}, {650, 2130, 24, 130, 84}, {910, 2180, 15, 120, 70}, {290, 2170, 5, 130, 60}, {1550, 1842, 13, 90, 66}, {1330, 1940, 12, 110, 80}}; // Kap Halden
	float B = 0.f; for (const FBerg& M : Berge) { const float X = (W.X - M.X) / M.RX, Y = (W.Y - M.Y) / M.RY, Q = X * X + Y * Y; if (Q < 14.f) B += M.Hoch * std::exp(-Q); }
	const float Rauh = std::sin(W.X * .043f + W.Y * .021f) * 1.1f + std::sin(W.X * .019f - W.Y * .051f + 2.f) * 1.3f + std::sin(W.X * .097f + W.Y * .083f) * .35f, Welle = 3.f * std::sin(W.X * .0071f + 1.f) * std::sin(W.Y * .0083f) + 2.f * std::sin(W.X * .013f - W.Y * .011f);
	const float Frei = .12f + .88f * Weich((Bahn - 24.f) / 150.f), Ufer = kStrand + 6.3f * Weich(D / (12.f + 26.f * (1.f - Fels))), Berg = B * Frei * Weich((D - 4.f) / 62.f), Hoch = Ufer + Berg + (Welle * Frei + Rauh * (.45f + std::min(Berg, 20.f) * .05f)) * Weich((D - 14.f) / 50.f);
	// Bis an die Stadt und rund um die Anschlussstellen liegt das Land flach auf Strassenhoehe
	const float Nah = std::max(1.f - Weich((Stadt - 3.f) / 85.f), (1.f - Weich((Bahn - 34.f) / 70.f)) * (1.f - Weich((Stelle - 262.f) / 80.f))); return Hoch + (-.12f - Hoch) * Nah;
}

bool FGitter::Da(int X, int Y) const { return X >= 0 && Y >= 0 && X + 1 < NX && Y + 1 < NY && std::max({Bei(X, Y), Bei(X + 1, Y), Bei(X, Y + 1), Bei(X + 1, Y + 1)}) > -8.f; }
const FGitter& Gitter()
{
	static const FGitter G = []
	{
		FGitter A{620, 602, -2472.f, -2208.f, {}, {}}; const size_t N = static_cast<size_t>(A.NX * A.NY); std::vector<float> Nah(N, 99.f), Gewicht(N, 0.f), Summe(N, 0.f);
		// Strassen einschneiden: Jede Ecke im Umkreis merkt sich, wie nah und wie hoch die Fahrbahn liegt
		for (const ring::FBahn& B : ring::Bahnen())
		{
			for (const ring::FSchnitt& X : B.P)
			{
				if (!X.bErde && !(B.Art == ring::EBahn::Rampe && X.Z < .9f)) continue;
				const int MX = static_cast<int>(std::lround((X.M.X - A.X0) / kZelle)), MY = static_cast<int>(std::lround((X.M.Y - A.Y0) / kZelle));
				for (int Y = std::max(0, MY - 6); Y <= std::min(A.NY - 1, MY + 6); ++Y) for (int Z = std::max(0, MX - 6); Z <= std::min(A.NX - 1, MX + 6); ++Z)
				{
					const float D = std::max(0.f, std::hypot(A.X0 + static_cast<float>(Z) * kZelle - X.M.X, A.Y0 + static_cast<float>(Y) * kZelle - X.M.Y) - std::max(X.L, X.Re)), W = std::pow(1.f / (D + .6f), 5.f); const size_t I = static_cast<size_t>(Z + Y * A.NX);
					Nah[I] = std::min(Nah[I], D); Gewicht[I] += W; Summe[I] += W * X.Z;
				}
			}
		}
		A.H.resize(N); A.Ufer.resize(N); for (int Y = 0; Y < A.NY; ++Y) for (int X = 0; X < A.NX; ++X)
		{
			const size_t I = static_cast<size_t>(X + Y * A.NX); const FPoint P{A.X0 + static_cast<float>(X) * kZelle, A.Y0 + static_cast<float>(Y) * kZelle}; A.Ufer[I] = Aus(0, P); const float H = Natur(P);
			A.H[I] = Nah[I] > 90.f ? H : Summe[I] / Gewicht[I] - .45f + (H - Summe[I] / Gewicht[I] + .45f) * Weich((Nah[I] - 6.5f) / 20.f);
		}
		// Am Rand der Stadt bleibt das Gelaende unter dem Pflaster
		for (int Y = 0; Y < A.NY; ++Y) for (int X = 0; X < A.NX; ++X)
		{
			float& H = A.H[static_cast<size_t>(X + Y * A.NX)]; if (H < -.12f) continue;
			const FPoint P{A.X0 + static_cast<float>(X) * kZelle, A.Y0 + static_cast<float>(Y) * kZelle}; bool bStadt = false; for (float U = -8.f; U < 8.5f && !bStadt; U += 2.f) for (float V = -8.f; V < 8.5f; V += 2.f) if (netz::AufPlatte({P.X + U, P.Y + V})) { bStadt = true; break; } if (bStadt) H = -.12f;
		}
		for (const FTeil& T : netz::Sockel()) // auch hinter Haeusern und Hoefen am Stadtrand waechst nichts durch den Boden
		{
			const float W = T.Dreh / 57.29578f, C = std::cos(W), S = std::sin(W), BX = T.W * .005f + 8.f, BY = T.D * .005f + 8.f, R = std::hypot(BX, BY); const FPoint M{T.X * .01f, T.Y * .01f};
			for (int Y = static_cast<int>((M.Y - R - A.Y0) / kZelle); Y <= static_cast<int>((M.Y + R - A.Y0) / kZelle) + 1; ++Y) for (int X = static_cast<int>((M.X - R - A.X0) / kZelle); X <= static_cast<int>((M.X + R - A.X0) / kZelle) + 1; ++X)
			{
				if (!A.Da(X, Y)) continue;
				const float DX = A.X0 + static_cast<float>(X) * kZelle - M.X, DY = A.Y0 + static_cast<float>(Y) * kZelle - M.Y; if (std::fabs(DX * C + DY * S) < BX && std::fabs(DY * C - DX * S) < BY) { float& H = A.H[static_cast<size_t>(X + Y * A.NX)]; H = std::min(H, -.12f); }
			}
		}
		// Zwischen den Ecken wird das Gelaende gerade gezogen: Wo es dabei ueber eine Fahrbahn steigt, kommen die Ecken tiefer
		for (int Runde = 0; Runde < 3; ++Runde) for (const ring::FBahn& B : ring::Bahnen()) for (size_t J = 0; J + 1 < B.P.size(); ++J) for (const float Teil : {0.f, .5f})
		{
			const ring::FSchnitt &X = B.P[J], &V1 = B.P[J + 1]; if (!X.bErde && X.Z > .9f) continue;
			for (float Q = -1.f; Q < 1.05f; Q += .25f)
			{
				const float R = Q < 0.f ? X.L + .5f : X.Re + .5f; const FPoint P{X.M.X + (V1.M.X - X.M.X) * Teil + X.R.X * Q * R, X.M.Y + (V1.M.Y - X.M.Y) * Teil + X.R.Y * Q * R}; const float GX = (P.X - A.X0) / kZelle, GY = (P.Y - A.Y0) / kZelle; const int IX = static_cast<int>(std::floor(GX)), IY = static_cast<int>(std::floor(GY)); if (IX < 0 || IY < 0 || IX + 1 >= A.NX || IY + 1 >= A.NY) continue;
				const float U = GX - static_cast<float>(IX), V = GY - static_cast<float>(IY); float &H0 = A.H[static_cast<size_t>(IX + IY * A.NX)], &H1 = A.H[static_cast<size_t>(IX + 1 + (IY + 1) * A.NX)], &H2 = U > V ? A.H[static_cast<size_t>(IX + 1 + IY * A.NX)] : A.H[static_cast<size_t>(IX + (IY + 1) * A.NX)];
				const float W2 = std::fabs(U - V), W1 = std::min(U, V), W0 = 1.f - W1 - W2, Zu = H0 * W0 + H1 * W1 + H2 * W2 - (X.Z + (V1.Z - X.Z) * Teil) + .15f; if (Zu <= 0.f) continue;
				const float Teiler = W0 * W0 + W1 * W1 + W2 * W2; H0 -= Zu * W0 / Teiler; H1 -= Zu * W1 / Teiler; H2 -= Zu * W2 / Teiler;
			}
		}
		return A;
	}();
	return G;
}
bool Zeigt(int X, int Y)
{
	static const std::vector<char> V = []
	{
		const FGitter& G = Gitter(); std::vector<char> A(static_cast<size_t>(G.NX * G.NY), 0); const auto Ecke = [&G](int I, int J) { return FPoint{G.X0 + static_cast<float>(I) * kZelle, G.Y0 + static_cast<float>(J) * kZelle}; };
		std::vector<char> Platte(A.size()); for (int J = 0; J < G.NY; ++J) for (int I = 0; I < G.NX; ++I) Platte[static_cast<size_t>(I + J * G.NX)] = netz::AufPlatte(Ecke(I, J));
		for (int J = 0; J + 1 < G.NY; ++J) for (int I = 0; I + 1 < G.NX; ++I)
		{
			const size_t N = static_cast<size_t>(I + J * G.NX), B = static_cast<size_t>(G.NX); const FPoint E = Ecke(I, J), M{E.X + kZelle * .5f, E.Y + kZelle * .5f}; bool bUnten = Platte[N] && Platte[N + 1] && Platte[N + B] && Platte[N + B + 1] && netz::AufPlatte(M);
			for (float U = 0.f; U < 8.1f && bUnten; U += 1.f) for (float V2 = 0.f; V2 < 8.1f; V2 += 1.f) if (!netz::AufPlatte({E.X + U, E.Y + V2})) { bUnten = false; break; }
			A[N] = G.Da(I, J) && !bUnten && !netz::ImKanal(M);
		}
		const auto Kante = [&](const std::vector<FPoint>& K, bool bSee) { for (size_t I = 0; I < K.size(); ++I) { if (bSee && !netz::Kai(static_cast<int>(I))) continue; const FPoint P = K[I], Q = K[(I + 1) % K.size()]; const int N = std::max(1, static_cast<int>(std::hypot(Q.X - P.X, Q.Y - P.Y) * 4.f)); for (int J = 0; J <= N; ++J) { const float T = static_cast<float>(J) / static_cast<float>(N); const int CX = static_cast<int>(std::floor((P.X + (Q.X - P.X) * T - G.X0) / kZelle)), CY = static_cast<int>(std::floor((P.Y + (Q.Y - P.Y) * T - G.Y0) / kZelle)); if (CX >= 0 && CY >= 0 && CX < G.NX && CY < G.NY) A[static_cast<size_t>(CX + CY * G.NX)] = 0; } } };
		Kante(Kueste(), true); for (const std::vector<FPoint>& R : netz::Kanaele()) Kante(R, false); return A;
	}();
	const FGitter& G = Gitter(); return X >= 0 && Y >= 0 && X < G.NX && Y < G.NY && V[static_cast<size_t>(X + Y * G.NX)] != 0;
}
bool Boden(FPoint W, float& Hoch)
{
	const FGitter& G = Gitter(); const float X = (W.X - G.X0) / kZelle, Y = (W.Y - G.Y0) / kZelle; const int IX = static_cast<int>(std::floor(X)), IY = static_cast<int>(std::floor(Y)); if (!G.Da(IX, IY)) return false;
	const float U = X - static_cast<float>(IX), V = Y - static_cast<float>(IY), A = G.Bei(IX, IY), B = G.Bei(IX + 1, IY), C = G.Bei(IX, IY + 1), D = G.Bei(IX + 1, IY + 1);
	Hoch = U > V ? A + (B - A) * U + (D - B) * V : A + (C - A) * V + (D - C) * U; return true;
}
const std::vector<FHaus>& Haeuser()
{
	static const std::vector<FHaus> Alle = []
	{
		std::vector<FHaus> V; int Nr = 0; for (const ring::FBahn& B : ring::Bahnen())
		{
			if (!B.Haus) continue; // Vorort, Villen, Hoefe, Stadthaeuser
			const float Schritt = B.Haus == 1 ? 25.f : B.Haus == 2 ? 46.f : B.Haus == 3 ? 150.f : 23.5f; for (float S = B.Haus == 4 ? 20.f : 26.f; S < B.Lang() - 16.f; S += Schritt) for (const float K : {-1.f, 1.f})
			{
				++Nr; const bool bStadt = B.Haus == 4; const float L0 = Los(Nr, 3, 1); if (B.Haus != 4 && Los(Nr, 9, 1) < (B.Haus == 3 ? .35f : .16f)) continue;
				const ring::FSchnitt X = ring::Schnitt(B, S + (bStadt ? 0.f : 5.f * (L0 - .5f))); if (!X.bErde) continue;
				const float W = bStadt ? 21.f : (B.Haus == 2 ? 13.f : 9.2f) + 3.6f * Los(Nr, 5, 1), D = bStadt ? 14.f + 2.f * Los(Nr, 6, 1) : (B.Haus == 2 ? 10.f : 7.6f) + 1.8f * Los(Nr, 6, 1), H = bStadt ? 10.5f + 3.5f * std::floor(Los(Nr, 7, 1) * 3.99f) : Los(Nr, 7, 1) < .55f || B.Haus > 1 ? 6.4f : 3.4f;
				const float Weit = X.Re + (bStadt ? 4.6f + D * .5f : 9.5f + 3.5f * Los(Nr, 4, 1) + (B.Haus == 2 ? 6.f : B.Haus == 3 ? 12.f : 0.f)); const FPoint P = ring::Quer(X, K * Weit); const float Eck = std::hypot(W, D) * .5f;
				if (Uferweit(P) < Eck + 9.f || ring::ImWeg(P, bStadt ? D * .5f + 3.4f : Eck + 1.4f)) continue;
				bool bFrei = Stadtweit(P) > Eck + 3.f; for (const FHaus& A : V) if (std::fabs(A.Ort.X - P.X) < 40.f) bFrei &= std::hypot(A.Ort.X - P.X, A.Ort.Y - P.Y) > (bStadt && A.Typ == 4 ? 20.f : Eck + std::hypot(A.W, A.D) * .5f + 2.f); if (!bFrei) continue;
				// Boden unter den vier Ecken: nicht zu schief, und das Haus steht so, dass vorn keine Luecke bleibt
				float Tief = 1.e9f, Oben = -1.e9f; for (const float A : {-1.f, 1.f}) for (const float C : {-1.f, 1.f}) { float Z = 0.f; const FPoint E{P.X + X.R.X * A * D * .5f - X.R.Y * C * W * .5f, P.Y + X.R.Y * A * D * .5f + X.R.X * C * W * .5f}; if (!Boden(E, Z)) bFrei = false; Tief = std::min(Tief, Z); Oben = std::max(Oben, Z); }
				if (!bFrei || Oben - Tief > 1.9f) continue;
				V.push_back({P, Oben + .12f, ring::Dreh(X) + (K > 0.f ? 0.f : 180.f), W, D, H, Nr, B.Haus}); // Vorderseite (-Y im Haus) zur Strasse
			}
		}
		return V;
	}();
	return Alle;
}
std::vector<FTeil> Bauten()
{
	std::vector<FTeil> T; const auto An = [&T](FPoint O, float Dreh, float Z, ETeil F, float X, float Y, float H0, float W, float D, float H, int Art = 0, float Mehr = 0.f) { const float A = Dreh / 57.2957795f; T.push_back({F, (O.X + X * std::cos(A) - Y * std::sin(A)) * 100.f, (O.Y + X * std::sin(A) + Y * std::cos(A)) * 100.f, (Z + H0) * 100.f, W * 100.f, D * 100.f, H * 100.f, Art, Dreh + Mehr, 0.f}); };
	for (const FHaus& A : Haeuser())
	{
		const float L1 = Los(A.Art, 1, 2), L2 = Los(A.Art, 2, 2), L3 = Los(A.Art, 3, 2), Seite = L1 < .5f ? -1.f : 1.f; const int Wand = WandartFuer("villen", static_cast<unsigned>(A.Art) * 2654435761u); const auto Teil = [&](ETeil F, float X, float Y, float Z, float W, float D, float H, int Art = 0, float Mehr = 0.f) { An(A.Ort, A.Dreh, A.Hoch, F, X, Y, Z, W, D, H, Art, Mehr); };
		Teil(ETeil::Stein, 0, 0, -2.4f, A.W + .3f, A.D + .3f, 2.5f); Teil(ETeil::Wand, 0, 0, .1f, A.W, A.D, A.H, Wand); const float Dach = 2.6f + 1.4f * L2; Teil(L3 < .6f ? ETeil::Sattel : L3 < .85f ? ETeil::Walm : ETeil::Mansarde, 0, 0, A.H + .1f, A.W + 1.f, A.D + 1.f, Dach);
		Teil(ETeil::Stein, Seite * A.W * .3f, A.D * .18f, A.H, .8f, .8f, Dach + .9f); // Schornstein
		if (A.H > 5.f && L2 > .4f) { Teil(ETeil::Wand, -Seite * (A.W * .5f + 1.9f), .8f, .1f, 3.9f, A.D * .7f, 3.1f, Wand); Teil(ETeil::Stein, -Seite * (A.W * .5f + 1.9f), .8f, 3.2f, 4.3f, A.D * .7f + .4f, .22f); } // Anbau
		Teil(ETeil::Stein, Seite * A.W * .18f, -A.D * .5f - 1.1f, -1.2f, 3.4f, 2.2f, 1.5f); Teil(ETeil::Stein, Seite * A.W * .18f, -A.D * .5f - 1.1f, 2.7f, 3.6f, 2.4f, .16f); for (const float K : {-1.f, 1.f}) Teil(ETeil::Rohr, Seite * A.W * .18f + K * 1.5f, -A.D * .5f - 2.05f, .3f, .16f, .16f, 2.4f, 1); // Vordach
		Teil(ETeil::Lampe, Seite * A.W * .18f, -A.D * .5f - .5f, 2.4f, .22f, .22f, .22f);
	}
	// Leuchtfeuer auf der Felsnase: weisser Turm mit roten Baendern, Umlauf, Laterne, daneben das Haus des Waerters
	{
		float Z = 0.f; Boden(kFeuer, Z); const auto Teil = [&](ETeil F, float X, float Y, float H0, float W, float D, float H, int Art = 0) { An(kFeuer, 24.f, Z, F, X, Y, H0, W, D, H, Art); };
		Teil(ETeil::Rund, 0, 0, -4.f, 11.f, 11.f, 5.f); const float R[] = {7.4f, 6.9f, 6.4f, 5.9f, 5.4f, 5.f}; for (int I = 0; I < 6; ++I) Teil(I % 2 ? ETeil::Bake : ETeil::Rund, 0, 0, 1.f + static_cast<float>(I) * 3.9f, R[I], R[I], 3.9f, I % 2);
		Teil(ETeil::Rund, 0, 0, 24.4f, 7.4f, 7.4f, .4f); Teil(ETeil::Rohr, 0, 0, 24.8f, 3.6f, 3.6f, .7f, 1); Teil(ETeil::Lampe, 0, 0, 25.5f, 2.6f, 2.6f, 2.4f, 1); Teil(ETeil::Kuppel, 0, 0, 28.f, 4.2f, 4.2f, 2.2f);
		for (int I = 0; I < 12; ++I) { const float W = static_cast<float>(I) * .5235988f; Teil(ETeil::Rohr, std::cos(W) * 3.5f, std::sin(W) * 3.5f, 24.8f, .09f, .09f, 1.1f, 1); }
	}
	return T;
}
const std::vector<FAussichtsbank>& Baenke()
{
	static const std::vector<FAussichtsbank> B = [] { std::vector<FAussichtsbank> V; for (const ring::FBahn& A : ring::Bahnen()) if (A.Name == "Serpentinenweg" || A.Name == "Haldenblick") { const ring::FSchnitt X = ring::Schnitt(A, A.Lang() - 7.f); for (const float Q : {-1.f, 1.f}) { const FPoint P = ring::Quer(X, Q * (X.Re + 1.6f)); V.push_back({P, std::atan2(X.R.Y * Q, X.R.X * Q) * 57.2957795f}); } } return V; }();
	return B;
}
const std::vector<FBaum>& Baeume()
{
	static const std::vector<FBaum> Alle = []
	{
		// Haeuser in Feldern von 32 Metern, damit das Nachsehen schnell geht
		constexpr float kKasten = 32.f; constexpr int kBreit = 160; std::vector<std::vector<int>> Kasten(static_cast<size_t>(kBreit * kBreit)); const auto Nummer = [](float X, float Y) { return static_cast<size_t>(std::clamp(static_cast<int>((X + 2560.f) / kKasten), 0, kBreit - 1) + std::clamp(static_cast<int>((Y + 2400.f) / kKasten), 0, kBreit - 1) * kBreit); };
		for (size_t I = 0; I < Haeuser().size(); ++I) for (const float A : {-1.f, 0.f, 1.f}) for (const float C : {-1.f, 0.f, 1.f}) Kasten[Nummer(Haeuser()[I].Ort.X + A * kKasten, Haeuser()[I].Ort.Y + C * kKasten)].push_back(static_cast<int>(I));
		std::vector<FBaum> B; constexpr float kSchritt = 10.5f; for (int Y = 0; Y < 456; ++Y) for (int X = 0; X < 468; ++X)
		{
			const FPoint P{-2450.f + (static_cast<float>(X) + Los(X, Y, 11)) * kSchritt, -2180.f + (static_cast<float>(Y) + Los(X, Y, 12)) * kSchritt}; if (Aus(0, P) < 11.f) continue;
			// Waelder mit klaren Raendern an den Haengen, dazwischen Felder und Wiesen, in Stadtnaehe lockere Parks
			const float Stadt = Aus(1, P), Fleck = std::sin(P.X * .0071f + 2.f) * std::sin(P.Y * .0083f + .7f) + .55f * std::sin(P.X * .017f + P.Y * .011f) + .3f * std::sin(P.X * .031f - P.Y * .037f), Berg = Natur(P); const float Wald = Stadt < 90.f ? .10f + .16f * Weich(Fleck) : std::clamp((Fleck + std::min(Berg, 40.f) * .02f - .22f) * 2.6f, .012f, .60f);
			if (Aus(0, P) < 46.f && P.X > 1000.f && P.X < 1960.f && P.Y > -130.f && P.Y < 680.f) continue; // Kai und Piers bleiben frei
			if (Los(X, Y, 13) > Wald || Stadt < 6.f || ring::ImWeg(P, 5.f) || bruecke::ImWeg(P, 6.f)) continue;
			bool bFrei = true; for (const FPoint& A : {kAussicht, kGipfel, kFeuer}) bFrei &= std::hypot(P.X - A.X, P.Y - A.Y) > 26.f; // oben bleibt der Blick frei
			for (const FPoint& A : {kAussicht, kGipfel}) if (std::fabs(P.X - A.X) < 34.f && (P.Y - A.Y) * (A.Y > 0.f ? -1.f : 1.f) > 0.f && std::fabs(P.Y - A.Y) < 60.f) bFrei = false;
			for (const int I : Kasten[Nummer(P.X, P.Y)]) { const FHaus& H = Haeuser()[static_cast<size_t>(I)]; bFrei &= std::hypot(H.Ort.X - P.X, H.Ort.Y - P.Y) > (H.Typ == 4 ? 15.f : 10.5f); } if (bFrei) B.push_back({P.X, P.Y, .8f + .75f * Los(X, Y, 14)});
		}
		return B;
	}();
	return Alle;
}
}
