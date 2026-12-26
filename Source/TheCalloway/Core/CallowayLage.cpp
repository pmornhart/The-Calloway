#include "CallowayLage.h"
#include <algorithm>
#include <cmath>
#include <complex>

namespace calloway
{
namespace
{
using FZahl = std::complex<double>;
constexpr double kHalbX = kCellsX * kCellMeters * .5, kHalbY = kCellsY * kCellMeters * .5;
FZahl Bieg(FZahl Z) { FZahl S = 0; for (int K = kBogen - 1; K >= 0; --K) S = (S + FZahl(kBogenRe[K], kBogenIm[K]) / static_cast<double>(K + 2)) * Z; return (S + 1.) * Z; }
FZahl Steil(FZahl Z) { FZahl S = 0; for (int K = kBogen - 1; K >= 0; --K) S = (S + FZahl(kBogenRe[K], kBogenIm[K])) * Z; return S + 1.; }
FPoint Meter(FZahl Z) { return {static_cast<float>(Z.real() * 1000.), static_cast<float>(Z.imag() * 1000.)}; }
FZahl Kilo(FPoint P) { return {static_cast<double>(P.X) / 1000., static_cast<double>(P.Y) / 1000.}; }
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

FLage Biegung(FPoint P) { const FZahl Z = Kilo(P), S = Steil(Z); return {Meter(Bieg(Z)), static_cast<float>(std::arg(S) * 57.29577951), static_cast<float>(std::abs(S))}; }
FLage Lage(FPoint P)
{
	const auto Mitte = [](float A, int Zahl) { return (std::floor(A / kCellMeters) + .5f) * kCellMeters + (Zahl % 2 ? kCellMeters * .5f : 0.f); };
	const FPoint M{Mitte(P.X, kCellsX), Mitte(P.Y, kCellsY)}; const float DX = P.X - M.X, DY = P.Y - M.Y;
	if (std::max(std::fabs(DX), std::fabs(DY)) > 30.5f) return Biegung(P);
	const FZahl Z = Kilo(M), S = Steil(Z); return {Meter(Bieg(Z) + S * FZahl(static_cast<double>(DX), static_cast<double>(DY)) / 1000.), static_cast<float>(std::arg(S) * 57.29577951), static_cast<float>(std::abs(S))};
}
FPoint Plan(FPoint W)
{
	const FZahl Ziel = Kilo(W); FZahl Z = Ziel;
	for (int I = 0; I < 8; ++I) { Z -= (Bieg(Z) - Ziel) / Steil(Z); Z = {std::clamp(Z.real(), -1.7, 1.7), std::clamp(Z.imag(), -1.4, 1.4)}; }
	return Meter(Z);
}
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
	// Vier lange am Hafen im Norden, zwei bei den Speichern im Osten
	static const std::vector<FPier> P = {{{40, -960}, {40, -1178}, 48}, {{200, -960}, {200, -1236}, 54}, {{360, -960}, {360, -1214}, 48}, {{520, -960}, {520, -1172}, 58}, {{1280, -200}, {1478, -200}, 50}, {{1280, 40}, {1512, 40}, 56}};
	return P;
}
const std::vector<FUfer>& Ufer()
{
	static const std::vector<FUfer> Linie = []
	{
		std::vector<FUfer> P; const double HX = kHalbX + 14., HY = kHalbY + 14., Umfang = 4. * (HX + HY);
		// Abstand vom Stadtrand zum Wasser: lange Wellen, an den Piers eine schmale Kaikante
		const auto Rand = [&](double S, double Ruhig) { const double T = S / Umfang * 6.283185307; const double W = 62. + 34. * std::sin(3. * T + .8) + 24. * std::sin(5. * T + 2.1) + 13. * std::sin(11. * T + 4.) + 6. * std::sin(23. * T); return 24. + (std::max(W, 8.) - 8.) * Ruhig; };
		double S = 0.;
		for (int Seite = 0; Seite < 4; ++Seite)
		{
			// 0 Norden nach Osten, 1 Osten nach Sueden, 2 Sueden nach Westen, 3 Westen nach Norden
			const double Lang = (Seite % 2 ? HY : HX) * 2., RX = Seite == 0 ? 1 : Seite == 2 ? -1 : 0, RY = Seite == 1 ? 1 : Seite == 3 ? -1 : 0, NX = RY, NY = -RX, AX = Seite == 0 || Seite == 3 ? -HX : HX, AY = Seite < 2 ? -HY : HY;
			struct FStich { double Von, Bis, Tief; }; std::vector<FStich> Stiche;
			for (const FPier& Q : Piers()) if ((Q.Fuss.X < static_cast<float>(kHalbX)) == (Seite == 0) && Seite < 2)
			{
				const double M = Seite == 0 ? static_cast<double>(Q.Fuss.X) + HX : static_cast<double>(Q.Fuss.Y) + HY, B = static_cast<double>(Q.Breite) * .5;
				Stiche.push_back({M - B, M + B, Seite == 0 ? -static_cast<double>(Q.Kopf.Y) - HY : static_cast<double>(Q.Kopf.X) - HX});
			}
			const auto Stelle = [&](double A, double Tief) { return Biegung({static_cast<float>(AX + RX * A + NX * Tief), static_cast<float>(AY + RY * A + NY * Tief)}).Ort; };
			const auto Setze = [&](double A, double Tief, bool bFrei = false) { P.push_back({Stelle(A, -16.), Stelle(A, Tief), Stelle(A, 13.), Stelle(A, Tief - 11.), bFrei && Tief > 40.}); };
			const auto Ruhe = [&](double A) { double R = 1.; for (const FStich& T : Stiche) { const double D = A < T.Von ? T.Von - A : A > T.Bis ? A - T.Bis : 0.; R = std::min(R, std::clamp((D - 60.) / 170., 0., 1.)); } return R * R * (3. - 2. * R); };
			size_t Naechster = 0; const int N = static_cast<int>(Lang / 20.);
			for (int I = 0; I <= N; ++I)
			{
				const double A = Lang * I / N; if (Naechster < Stiche.size() && A >= Stiche[Naechster].Von)
				{
					const FStich& T = Stiche[Naechster]; const double Kai = Rand(S + T.Von, 0.); Setze(T.Von, Kai);
					for (double D = Kai + 40.; D < T.Tief - 10.; D += 40.) Setze(T.Von, D);
					Setze(T.Von, T.Tief); Setze(T.Bis, T.Tief); for (double D = T.Tief - 40.; D > Kai + 10.; D -= 40.) Setze(T.Bis, D);
					Setze(T.Bis, Kai); ++Naechster; continue;
				}
				if (Naechster > 0 && A <= Stiche[Naechster - 1].Bis + 1.) continue;
				Setze(A, Rand(S + A, Ruhe(A)), true);
			}
			S += Lang; const double Eck = Rand(S, 1.);
			for (int I = 1; I < 7; ++I) { const double W = I / 7. * 1.570796327, CX = Seite == 0 || Seite == 1 ? HX : -HX, CY = Seite == 1 || Seite == 2 ? HY : -HY; const auto Bei = [&](double T) { return Biegung({static_cast<float>(CX + (NX * std::cos(W) + RX * std::sin(W)) * T), static_cast<float>(CY + (NY * std::cos(W) + RY * std::sin(W)) * T)}).Ort; }; P.push_back({Bei(-16.), Bei(Eck), Bei(13.), Bei(Eck - 11.), Eck > 40.}); }
		}
		return P;
	}();
	return Linie;
}
const std::vector<FPoint>& Kueste() { static const std::vector<FPoint> K = [] { std::vector<FPoint> P; for (const FUfer& U : Ufer()) P.push_back(U.Aussen); return P; }(); return K; }
bool AnLand(FPoint W)
{
	const std::vector<FPoint>& K = Kueste(); bool bIn = false;
	for (size_t I = 0, J = K.size() - 1; I < K.size(); J = I++) if ((K[I].Y > W.Y) != (K[J].Y > W.Y) && W.X < (K[J].X - K[I].X) * (W.Y - K[I].Y) / (K[J].Y - K[I].Y) + K[I].X) bIn = !bIn;
	return bIn;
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
bool Gruenseite(int X, int Y, int S) { const int NX = X + (S == 0 ? 1 : S == 2 ? -1 : 0), NY = Y + (S == 1 ? 1 : S == 3 ? -1 : 0); return Block(X, Y) == EBlock::Park && Block(NX, NY) == EBlock::Park; }
const std::vector<FBaum>& Uferbaeume()
{
	static const std::vector<FBaum> Alle = []
	{
		std::vector<FBaum> B; const std::vector<FUfer>& U = Ufer();
		for (size_t I = 0; I < U.size(); ++I)
		{
			// Zwischen zwei Uferpunkten: eine Reihe an der Strasse, dahinter locker verteilt
			const FUfer& P = U[I]; const FUfer& Q = U[(I + 1) % U.size()]; if (!P.bWiese || !Q.bWiese) continue;
			const float Tief = std::hypot(P.Wiese1.X - P.Wiese0.X, P.Wiese1.Y - P.Wiese0.Y); const int N = static_cast<int>(Tief / 9.f) + 1, Nr = static_cast<int>(I);
			for (int K = 0; K < N; ++K)
			{
				if (K > 0 && Los(Nr, K, 7) < .42f) continue;
				const float A = K ? .15f + .7f * Los(Nr, K, 8) : .5f, D = (3.f + static_cast<float>(K) * 9.f + (K ? 4.f * (Los(Nr, K, 9) - .5f) : 0.f)) / std::max(Tief, 1.f); if (D > .95f) continue;
				const auto Zwischen = [](FPoint M, FPoint E, float T) { return FPoint{M.X + (E.X - M.X) * T, M.Y + (E.Y - M.Y) * T}; };
				const FPoint O = Zwischen(Zwischen(P.Wiese0, P.Wiese1, D), Zwischen(Q.Wiese0, Q.Wiese1, D), A); bool bFrei = true; for (size_t J = B.size() > 14 ? B.size() - 14 : 0; J < B.size(); ++J) bFrei &= std::hypot(B[J].X - O.X, B[J].Y - O.Y) > 6.f;
				if (bFrei) B.push_back({O.X, O.Y, .8f + .6f * Los(Nr, K, 10)});
			}
		}
		return B;
	}();
	return Alle;
}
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
static FPoint Blockmitte(int Ort) { const FLocation& L = Locations()[static_cast<size_t>(std::clamp(Ort, 0, kLocations - 1))]; return {(static_cast<float>(L.CellX) + .5f - kCellsX * .5f) * kCellMeters, (static_cast<float>(L.CellY) + .5f - kCellsY * .5f) * kCellMeters}; }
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
