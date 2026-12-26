#include "CallowayKap.h"
#include "CallowayRing.h"
#include <algorithm>
#include <cmath>

namespace calloway::kap
{
namespace
{
float Weich(float T) { T = std::clamp(T, 0.f, 1.f); return T * T * (3.f - 2.f * T); }
float Los(int X, int Y, int Nr) { unsigned N = static_cast<unsigned>(X + 991) * 1597334677u ^ static_cast<unsigned>(Y + 577) * 3812015801u ^ static_cast<unsigned>(Nr + 1) * 2654435769u; N = (N ^ (N >> 15u)) * 2246822519u; N ^= N >> 13u; N *= 3266489917u; N ^= N >> 16u; return static_cast<float>(N & 16777215u) / 16777216.f; }
}
const std::vector<FPoint>& Kueste()
{
	static const std::vector<FPoint> Alle = []
	{
		const std::vector<FPoint> K = {{-548, 1590}, {-500, 1500}, {-392, 1448}, {-262, 1418}, {-120, 1410}, {0, 1378}, {130, 1352}, {270, 1366}, {392, 1348}, {500, 1332}, {612, 1306}, {712, 1262}, {838, 1230}, {968, 1202}, {1090, 1212}, {1176, 1250}, {1262, 1262}, {1318, 1306}, {1300, 1366}, {1236, 1424}, {1200, 1512}, {1122, 1598}, {1010, 1660}, {920, 1736}, {800, 1788}, {716, 1856}, {590, 1896}, {452, 1902}, {336, 1862}, {226, 1802}, {110, 1772}, {-20, 1790}, {-150, 1806}, {-280, 1798}, {-404, 1774}, {-502, 1700}};
		std::vector<FPoint> P; const size_t N = K.size(); for (size_t I = 0; I < N; ++I) for (int S = 0; S < 6; ++S)
		{
			const FPoint A = K[(I + N - 1) % N], B = K[I], C = K[(I + 1) % N], D = K[(I + 2) % N]; const float T = static_cast<float>(S) / 6.f, T2 = T * T, T3 = T2 * T; const auto M = [&](float P0, float P1, float P2, float P3) { return .5f * (2.f * P1 + (P2 - P0) * T + (2.f * P0 - 5.f * P1 + 4.f * P2 - P3) * T2 + (3.f * P1 - P0 - 3.f * P2 + P3) * T3); };
			FPoint Q{M(A.X, B.X, C.X, D.X), M(A.Y, B.Y, C.Y, D.Y)}; const float W = static_cast<float>(I * 6 + static_cast<size_t>(S)), L = std::hypot(C.X - B.X, C.Y - B.Y), Zack = 5.f * std::sin(W * 1.31f) + 3.f * std::sin(W * 2.17f + 1.f); Q.X += (C.Y - B.Y) / L * Zack; Q.Y -= (C.X - B.X) / L * Zack; P.push_back(Q); // kleine Buchten
		}
		return P;
	}();
	return Alle;
}
bool AnLand(FPoint W)
{
	if (W.Y < 1150.f || W.Y > 1950.f || W.X < -620.f || W.X > 1400.f) return false;
	const std::vector<FPoint>& K = Kueste(); bool bIn = false; for (size_t I = 0, J = K.size() - 1; I < K.size(); J = I++) if ((K[I].Y > W.Y) != (K[J].Y > W.Y) && W.X < (K[J].X - K[I].X) * (W.Y - K[I].Y) / (K[J].Y - K[I].Y) + K[I].X) bIn = !bIn;
	return bIn;
}
float Uferweit(FPoint W)
{
	const std::vector<FPoint>& K = Kueste(); float D = 1.e9f; for (size_t I = 0, J = K.size() - 1; I < K.size(); J = I++) { const float X = K[I].X - K[J].X, Y = K[I].Y - K[J].Y, T = std::clamp(((W.X - K[J].X) * X + (W.Y - K[J].Y) * Y) / (X * X + Y * Y), 0.f, 1.f); D = std::min(D, std::hypot(W.X - K[J].X - X * T, W.Y - K[J].Y - Y * T)); }
	return kap::AnLand(W) ? D : -D;
}
float Natur(FPoint W)
{
	const float D = Uferweit(W), Fels = .5f + .5f * std::sin(W.X * .011f + 1.3f) * std::cos(W.Y * .009f); if (D < 0.f) return kStrand + std::max(D * .34f, -6.f); // Fels: steiles Ufer, sonst flacher Strand
	struct FBerg { float X, Y, Hoch, RX, RY; }; static const FBerg Berge[] = {{768, 1500, 52, 165, 118}, {900, 1430, 20, 120, 80}, {300, 1610, 24, 130, 84}, {560, 1660, 15, 120, 70}, {-60, 1650, 5, 130, 60}, {1200, 1322, 13, 90, 66}, {980, 1420, 12, 110, 80}};
	float H = kStrand + 6.3f * Weich(D / (12.f + 26.f * (1.f - Fels))); float B = 0.f; for (const FBerg& M : Berge) { const float X = (W.X - M.X) / M.RX, Y = (W.Y - M.Y) / M.RY; B += M.Hoch * std::exp(-(X * X + Y * Y)); }
	const float Rauh = std::sin(W.X * .043f + W.Y * .021f) * 1.1f + std::sin(W.X * .019f - W.Y * .051f + 2.f) * 1.3f + std::sin(W.X * .097f + W.Y * .083f) * .35f; return H + B * Weich((D - 4.f) / 62.f) + Rauh * Weich((D - 14.f) / 50.f) * (.45f + std::min(B, 20.f) * .05f);
}

bool FGitter::Da(int X, int Y) const { return X >= 0 && Y >= 0 && X + 1 < NX && Y + 1 < NY && std::max({Bei(X, Y), Bei(X + 1, Y), Bei(X, Y + 1), Bei(X + 1, Y + 1)}) > -8.f; }
const FGitter& Gitter()
{
	static const FGitter G = []
	{
		FGitter A{252, 102, -664.f, 1144.f, {}, {}}; const size_t N = static_cast<size_t>(A.NX * A.NY); std::vector<float> Nah(N, 99.f), Gewicht(N, 0.f), Summe(N, 0.f);
		// Strassen einschneiden: Jede Ecke im Umkreis merkt sich, wie nah und wie hoch die Fahrbahn liegt
		for (const ring::FBahn& B : ring::Bahnen())
		{
			if (B.Art != ring::EBahn::Kap && B.Art != ring::EBahn::Kapbruecke) continue;
			for (const ring::FSchnitt& X : B.P)
			{
				if (B.Art == ring::EBahn::Kapbruecke && X.S < B.Lang() - 24.f) continue;
				const int MX = static_cast<int>(std::lround((X.M.X - A.X0) / kZelle)), MY = static_cast<int>(std::lround((X.M.Y - A.Y0) / kZelle));
				for (int Y = std::max(0, MY - 5); Y <= std::min(A.NY - 1, MY + 5); ++Y) for (int Z = std::max(0, MX - 5); Z <= std::min(A.NX - 1, MX + 5); ++Z)
				{
					const float D = std::max(0.f, std::hypot(A.X0 + static_cast<float>(Z) * kZelle - X.M.X, A.Y0 + static_cast<float>(Y) * kZelle - X.M.Y) - std::max(X.L, X.Re)), W = std::pow(1.f / (D + .6f), 5.f); const size_t I = static_cast<size_t>(Z + Y * A.NX);
					Nah[I] = std::min(Nah[I], D); Gewicht[I] += W; Summe[I] += W * X.Z;
				}
			}
		}
		A.H.resize(N); A.Ufer.resize(N); for (int Y = 0; Y < A.NY; ++Y) for (int X = 0; X < A.NX; ++X)
		{
			const size_t I = static_cast<size_t>(X + Y * A.NX); const FPoint P{A.X0 + static_cast<float>(X) * kZelle, A.Y0 + static_cast<float>(Y) * kZelle}; A.Ufer[I] = Uferweit(P); const float H = Natur(P);
			A.H[I] = Nah[I] > 90.f ? H : Summe[I] / Gewicht[I] - .45f + (H - Summe[I] / Gewicht[I] + .45f) * Weich((Nah[I] - 6.5f) / 20.f);
		}
		return A;
	}();
	return G;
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
			if (B.Art != ring::EBahn::Kap || B.Name == "Serpentinenweg" || B.Name == "Feuerweg") continue;
			const float Schritt = B.bRund ? 27.f : 22.f; for (float S = 14.f; S < B.Lang() - 12.f; S += Schritt) for (const float K : {-1.f, 1.f})
			{
				++Nr; const float L0 = Los(Nr, 3, 1); const ring::FSchnitt X = ring::Schnitt(B, S + 5.f * (L0 - .5f)); const float Weit = X.Re + 9.5f + 3.5f * Los(Nr, 4, 1); const FPoint P = ring::Quer(X, K * Weit); if (P.X > 262.f || (B.bRund && Los(Nr, 9, 1) < .16f)) continue;
				const float W = 9.2f + 3.6f * Los(Nr, 5, 1), D = 7.6f + 1.8f * Los(Nr, 6, 1), H = Los(Nr, 7, 1) < .55f ? 6.4f : 3.4f; if (Uferweit(P) < 17.f || ring::ImWeg(P, 7.4f)) continue;
				bool bFrei = true; for (const FHaus& A : V) bFrei &= std::hypot(A.Ort.X - P.X, A.Ort.Y - P.Y) > 18.5f;
				// Boden unter den vier Ecken: nicht zu schief, und das Haus steht so, dass vorn keine Luecke bleibt
				float Tief = 1.e9f, Oben = -1.e9f; for (const float A : {-1.f, 1.f}) for (const float C : {-1.f, 1.f}) { float Z = 0.f; const FPoint E{P.X + X.R.X * A * D * .5f - X.R.Y * C * W * .5f, P.Y + X.R.Y * A * D * .5f + X.R.X * C * W * .5f}; if (!Boden(E, Z)) bFrei = false; Tief = std::min(Tief, Z); Oben = std::max(Oben, Z); }
				if (!bFrei || Oben - Tief > 1.9f) continue;
				V.push_back({P, Oben + .12f, ring::Dreh(X) + (K > 0.f ? 0.f : 180.f), W, D, H, Nr}); // Vorderseite (-Y im Haus) zur Strasse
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
const std::vector<FKapbank>& Baenke()
{
	static const std::vector<FKapbank> B = [] { std::vector<FKapbank> V; for (const ring::FBahn& A : ring::Bahnen()) { if (A.Name == "Serpentinenweg") { const ring::FSchnitt X = ring::Schnitt(A, A.Lang() - 7.f); for (const float Q : {-1.f, 1.f}) { const FPoint P = ring::Quer(X, Q * (X.Re + 1.6f)); V.push_back({P, std::atan2(X.R.Y * Q, X.R.X * Q) * 57.2957795f}); } } } return V; }();
	return B;
}
const std::vector<FBaum>& Baeume()
{
	static const std::vector<FBaum> Alle = []
	{
		std::vector<FBaum> B; for (int Y = 0; Y < 90; ++Y) for (int X = 0; X < 230; ++X)
		{
			const FPoint P{-600.f + (static_cast<float>(X) + Los(X, Y, 11)) * 8.6f, 1180.f + (static_cast<float>(Y) + Los(X, Y, 12)) * 8.6f}; if (!kap::AnLand(P)) continue;
			// Wald am Hang und am Westhang, lockere Gruppen sonst, im Vorort nur einzelne Gartenbaeume
			const float Dicht = .5f + .5f * std::sin(P.X * .017f + 2.f) * std::sin(P.Y * .021f + .7f) + .18f * std::sin(P.X * .06f + P.Y * .05f); const float Wald = P.X < 262.f ? .10f + .10f * Dicht : std::clamp(Dicht * 1.25f - .12f, .04f, .82f);
			if (Los(X, Y, 13) > Wald || Uferweit(P) < 11.f || ring::ImWeg(P, 4.4f) || std::hypot(P.X - kAussicht.X, P.Y - kAussicht.Y) < 19.f || std::hypot(P.X - kFeuer.X, P.Y - kFeuer.Y) < 24.f) continue;
			// Zur Stadt hin bleibt der Blick vom Aussichtspunkt frei
			if (std::fabs(P.X - kAussicht.X) < 34.f && P.Y < kAussicht.Y && P.Y > kAussicht.Y - 60.f) continue;
			bool bFrei = true; for (const FHaus& H : Haeuser()) bFrei &= std::hypot(H.Ort.X - P.X, H.Ort.Y - P.Y) > 10.5f; if (bFrei) B.push_back({P.X, P.Y, .8f + .75f * Los(X, Y, 14)});
		}
		return B;
	}();
	return Alle;
}
}
