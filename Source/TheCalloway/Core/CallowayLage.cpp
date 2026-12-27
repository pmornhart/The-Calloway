#include "CallowayLage.h"
#include "CallowayNetz.h"
#include <algorithm>
#include <cmath>

namespace calloway
{
namespace
{
constexpr float kJeRad = 57.2957795f;
/** Fester Zufall je Feld und Nummer, 0 bis 1. */
float Los(int X, int Y, int Nr) { unsigned N = static_cast<unsigned>(X + 7) * 1597334677u ^ static_cast<unsigned>(Y + 13) * 3812015801u ^ static_cast<unsigned>(Nr + 1) * 2654435769u; N = (N ^ (N >> 15u)) * 2246822519u; N ^= N >> 13u; N *= 3266489917u; N ^= N >> 16u; return static_cast<float>(N & 16777215u) / 16777216.f; }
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
FLage Lage(FPoint P)
{
	if (!Fern(P)) return {P, 0.f, 1.f};
	if (P.X > kHausfern - kHausplatz)
	{
		const int I = static_cast<int>(std::lround((P.X - kHausfern) / kHausplatz)), J = static_cast<int>(std::lround(P.Y / kHausplatz)) + 90; const size_t Nr = static_cast<size_t>(std::clamp(J, 0, 999) * kHausreihe + std::clamp(I, 0, kHausreihe - 1)); if (Nr >= netz::Haeuser().size()) return {{0.f, 0.f}, 0.f, 1.f};
		const netz::FHaus& H = netz::Haeuser()[Nr]; const FPoint M = Hausmitte(static_cast<int>(Nr)); const float X = P.X - M.X, Y = P.Y - M.Y, C = std::cos(H.Dreh / kJeRad), S = std::sin(H.Dreh / kJeRad); return {{H.Ort.X + X * C - Y * S, H.Ort.Y + X * S + Y * C}, H.Dreh, 1.f};
	}
	const int X = static_cast<int>(std::floor((P.X - kFern) / kCellMeters + kCellsX * .5f)), Y = static_cast<int>(std::floor(P.Y / kCellMeters + kCellsY * .5f)); const FPoint M = Feldmitte(X, Y); const float DX = P.X - M.X, DY = P.Y - M.Y - kVorn;
	const netz::FAdresse* A = netz::Adresse(X, Y); if (!A) return {{DX, DY}, 0.f, 1.f};
	const float C = std::cos(A->Dreh / kJeRad), S = std::sin(A->Dreh / kJeRad); return {{A->Front.X + DX * C - DY * S, A->Front.Y + DX * S + DY * C}, A->Dreh, 1.f};
}
FPoint Plan(FPoint W)
{
	for (const netz::FAdresse& A : netz::Adressen())
	{
		const float DX = W.X - A.Front.X, DY = W.Y - A.Front.Y; if (std::fabs(DX) > 64.f || std::fabs(DY) > 64.f) continue;
		const float C = std::cos(A.Dreh / kJeRad), S = std::sin(A.Dreh / kJeRad), X = DX * C + DY * S, Y = DY * C - DX * S; if (std::fabs(X) > A.Breite * .5f + .5f || Y < -6.f || Y > A.Vorplatz + A.Tiefe + .5f) continue;
		const FPoint M = Feldmitte(A.CX, A.CY); return {M.X + X, M.Y + kVorn + Y};
	}
	return W;
}
FPoint Hausmitte(int Nr) { return {kHausfern + static_cast<float>(Nr % kHausreihe) * kHausplatz, static_cast<float>(Nr / kHausreihe - 90) * kHausplatz}; }
bool Steht(int X, int Y) { return netz::Adresse(X, Y) != nullptr; }
float Stadtweit(FPoint W) { return netz::Stadtweit(W); }
std::vector<FPoint> GebogenerWeg(const std::vector<FPoint>& Weg) { std::vector<FPoint> Aus; for (const FPoint& P : Weg) Aus.push_back(Lage(P).Ort); return Aus; }

const std::vector<FPier>& Piers()
{
	// Drei am Hafen und zwei bei den Speichern, alle in die Haldener Bucht. Die Kueste in NetzData.inl laeuft genau darum herum.
	static const std::vector<FPier> P = {{{1222.4f, 689.5f}, {1175.1f, 352.5f}, 60.f}, {{1399.4f, 659.5f}, {1375.f, 367.f}, 54.f}, {{1575.4f, 636.5f}, {1561.6f, 409.1f}, 62.f}, {{1157.3f, -127.6f}, {1146.7f, 74.5f}, 52.f}, {{1310.5f, -113.7f}, {1298.5f, 89.7f}, 58.f}}; return P;
}
const std::vector<FPoint>& Kueste() { return netz::Kueste(); }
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
		for (size_t I = 0; I < N; ++I) { const FPoint A = K[(I + N - 1) % N], B = K[(I + 1) % N]; const float L = std::max(std::hypot(B.X - A.X, B.Y - A.Y), .1f); const FPoint In{-(B.Y - A.Y) / L, (B.X - A.X) / L}; U.push_back({{K[I].X + In.X * 6.f, K[I].Y + In.Y * 6.f}, K[I], netz::Kai(static_cast<int>(I))}); }
		return U;
	}();
	return Linie;
}
bool Friedhof(int X, int Y)
{
	static const int Nr = [] { for (int I = 0; I < kLocations; ++I) if (Locations()[static_cast<size_t>(I)].Id == "friedhof") return I; return -1; }();
	return Nr >= 0 && Locations()[static_cast<size_t>(Nr)].CellX == X && Locations()[static_cast<size_t>(Nr)].CellY == Y;
}
constexpr float kGrabX = -8.4f, kGrabY = -13.2f; // links vom Weg, gleich hinter dem Tor
FGrab EigenesGrab() { return {-11.3f, kGrabY, 0.f, 1.15f, 2}; }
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
FPoint FriedhofWeg(FPoint A, FPoint B)
{
	const auto Drin = [](FPoint P) { return std::fabs(P.X) < 29.7f && P.Y > -29.6f && P.Y < 29.7f && !(std::fabs(P.X) < 2.55f && P.Y < -23.5f) && !(P.X > 17.f && P.Y < -19.6f); };
	const FPoint Aussen{0.f, -31.5f}, Innen{0.f, -20.5f}; const auto ImTor = [](FPoint P) { return std::fabs(P.X) < 2.55f && P.Y > -31.f && P.Y <= -23.5f; };
	const bool bA = Drin(A), bB = Drin(B); if (ImTor(A)) return ImTor(B) ? B : bB ? Innen : Aussen; // erst ganz durch das Tor, dann abbiegen
	if (bA == bB) return B;
	if (bA) { if (std::fabs(A.X) < 1.6f && A.Y < -19.f) return Aussen; return A.Y < -22.5f && std::fabs(A.X) > 2.5f ? FPoint{A.X, -20.5f} : Innen; }
	if (std::fabs(A.X) < 1.8f && A.Y > -33.f && A.Y < -22.f) return Innen;
	const float S = A.X < 0.f ? -1.f : 1.f; if (A.Y > 29.7f && std::fabs(A.X) < 30.5f) return {S * 31.5f, A.Y};
	return A.Y > -30.5f && std::fabs(A.X) > 29.7f ? FPoint{S * 31.5f, -31.8f} : Aussen;
}
static bool AmFriedhof(int Ort) { return Ort >= 0 && Ort < kLocations && Locations()[static_cast<size_t>(Ort)].Id == "friedhof"; }
FSitzbank Bank(int Ort)
{
	const FPoint C = Blockmitte(Ort); if (AmFriedhof(Ort)) return {{C.X + kGrabX, C.Y + kGrabY - 3.7f}, 90.f};
	return {{C.X + 4.1f, C.Y - 29.48f}, -90.f}; // in der Reihe der anderen Baenke am Bordstein, Blick zur Strasse
}
FPoint Treffpunkt(int Ort, EStep Schritt)
{
	if (Schritt == EStep::Sit) { const FSitzbank B = Bank(Ort); const float W = B.Blick * 3.14159265f / 180.f; return {B.Ort.X + .7f * std::cos(W), B.Ort.Y + .7f * std::sin(W)}; }
	if (AmFriedhof(Ort) && (Schritt == EStep::Talk || Schritt == EStep::Collect)) { const FPoint C = Blockmitte(Ort); return {C.X + kGrabX + 1.5f, C.Y + kGrabY - .9f}; }
	return Schritt == EStep::Enter ? Haustuer(Ort) : Doorstep(Ort);
}
FPoint Haustuer(int Ort) { const FLocation& L = Locations()[static_cast<size_t>(std::clamp(Ort, 0, kLocations - 1))]; const FPoint P = Vordertuer(L.CellX, L.CellY); return {P.X, P.Y - 1.1f}; }
FOrtshaus Feldhaus(int X, int Y, float Hoch)
{
	if (Friedhof(X, Y)) return {1400.f, 1500.f, 2300.f, 760.f};
	const netz::FAdresse* A = netz::Adresse(X, Y); if (!A) return {0.f, 1400.f, 1200.f, Hoch}; return {(kVorn + A->Vorplatz + A->Tiefe * .5f) * 100.f, A->Breite * 100.f, A->Tiefe * 100.f, Hoch};
}
FPoint Vordertuer(int X, int Y) { const FOrtshaus H = Feldhaus(X, Y, 0.f); const FPoint C = Feldmitte(X, Y); return {C.X, C.Y + (H.Y - H.D * .5f) * .01f}; }
FOrtshaus Ortshaus(const char* Ort, float Hoch) { for (const FLocation& L : Locations()) if (L.Id == Ort) return Feldhaus(L.CellX, L.CellY, Hoch); return {0.f, 1400.f, 1200.f, Hoch}; }
std::vector<FBaum> Baeume(int X, int Y)
{
	if (Friedhof(X, Y)) return {{-26.f, -18.f, 1.25f}, {-13.f, -20.f, .95f}, {-25.5f, -2.f, 1.1f}, {-12.f, 10.f, 1.2f}, {-26.f, 14.f, .9f}, {-20.f, 26.5f, 1.3f}, {13.f, -9.f, 1.05f}, {26.f, 2.f, 1.2f}, {12.f, 12.f, 1.1f}, {25.5f, 15.f, .95f}, {18.f, 26.5f, 1.25f}, {-3.f, 27.8f, .85f}};
	return {};
}
}
