#include "CallowayNetz.h"
#include "CallowayRing.h"
#include "CallowayLage.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iterator>
#include <queue>

namespace calloway::netz
{
namespace
{
#include "NetzData.inl"
template <size_t N> constexpr size_t Zahl(const short (&)[N]) { return N; }
FPoint Punkt(const short* W) { return {static_cast<float>(W[0]) * .1f, static_cast<float>(W[1]) * .1f}; }
struct FMass { float Halb, Weg; int Rang; }; constexpr FMass kMasse[] = {{2.4f, 1.3f, 1}, {1.7f, .3f, 0}, {4.4f, 2.2f, 2}, {5.2f, 1.6f, 2}, {6.f, 2.8f, 3}, {6.f, 3.2f, 4}, {6.6f, 4.4f, 4}, {9.8f, 4.8f, 5}};
const char* const kBezirkstil[] = {"villen", "galerie", "oper", "speicher", "theater", "altstadt", "turm", "hafen", "kessel", "bahnhof", "casino", "kanal"};
}
bool Umschlossen(const std::vector<FPoint>& K, FPoint W) { bool bIn = false; for (size_t I = 0, J = K.size() - 1; I < K.size(); J = I++) if ((K[I].Y > W.Y) != (K[J].Y > W.Y) && W.X < (K[J].X - K[I].X) * (W.Y - K[I].Y) / (K[J].Y - K[I].Y) + K[I].X) bIn = !bIn; return bIn; }
const std::vector<FStrasse>& Strassen()
{
	static const std::vector<FStrasse> Alle = []
	{
		std::vector<FStrasse> V; size_t P = 0; for (size_t I = 0; I + 4 < Zahl(kStrassenkopf); I += 5)
		{
			const short* K = kStrassenkopf + I; const FMass& M = kMasse[K[2]]; FStrasse G{K[0], K[1], static_cast<EKlasse>(K[2]), M.Halb, M.Weg, M.Rang, kStrassennamen[K[3]], {}, {}}; float S = 0.f;
			for (int J = 0; J < K[4]; ++J, P += 2) { const FPoint Q = Punkt(kStrassenpunkte + P); if (!G.P.empty()) { const float L = std::hypot(Q.X - G.P.back().X, Q.Y - G.P.back().Y); if (L < .05f) { G.P.back() = Q; continue; } S += L; } G.P.push_back(Q); G.S.push_back(S); } if (G.A != G.B) V.push_back(std::move(G)); // kleine Schlaufen fuehren nirgends hin
		}
		return V;
	}();
	return Alle;
}
const std::vector<FKnoten>& Knoten()
{
	static const std::vector<FKnoten> Alle = [] { std::vector<FKnoten> V; for (size_t I = 0; I + 1 < Zahl(kKnotenpunkte); I += 2) V.push_back({Punkt(kKnotenpunkte + I), {}}); for (size_t I = 0; I < Strassen().size(); ++I) for (const int K : {Strassen()[I].A, Strassen()[I].B}) V[static_cast<size_t>(K)].Arme.push_back(static_cast<int>(I)); return V; }();
	return Alle;
}
FStelle Bei(const FStrasse& G, float S)
{
	size_t I = static_cast<size_t>(std::upper_bound(G.S.begin(), G.S.end(), S) - G.S.begin()); I = std::clamp<size_t>(I, 1, G.S.size() - 1); const FPoint A = G.P[I - 1], B = G.P[I]; const float L = G.S[I] - G.S[I - 1], T = (S - G.S[I - 1]) / L;
	return {{A.X + (B.X - A.X) * T, A.Y + (B.Y - A.Y) * T}, {(B.X - A.X) / L, (B.Y - A.Y) / L}};
}
namespace
{
/** Stuecke der Strassen in Kaesten von 64 Metern, damit das Suchen schnell geht. */
constexpr float kKasten = 64.f, kX0 = -2560.f, kY0 = -2304.f; constexpr int kKB = 80;
struct FStueck { int G, I; };
int Kasten(float A, float Null) { return std::clamp(static_cast<int>((A - Null) / kKasten), 0, kKB - 1); }
const std::vector<std::vector<FStueck>>& Kaesten()
{
	static const std::vector<std::vector<FStueck>> Alle = []
	{
		std::vector<std::vector<FStueck>> V(static_cast<size_t>(kKB * kKB)); for (size_t G = 0; G < Strassen().size(); ++G) for (size_t I = 1; I < Strassen()[G].P.size(); ++I)
		{
			const FPoint A = Strassen()[G].P[I - 1], B = Strassen()[G].P[I]; for (int Y = Kasten(std::min(A.Y, B.Y), kY0); Y <= Kasten(std::max(A.Y, B.Y), kY0); ++Y) for (int X = Kasten(std::min(A.X, B.X), kX0); X <= Kasten(std::max(A.X, B.X), kX0); ++X) V[static_cast<size_t>(X + Y * kKB)].push_back({static_cast<int>(G), static_cast<int>(I)});
		}
		return V;
	}();
	return Alle;
}
}
FNah Nah(FPoint W, float Weit, bool bAuto)
{
	FNah N; N.Weit = Weit; const int MX = Kasten(W.X, kX0), MY = Kasten(W.Y, kY0);
	for (int R = 0; R < kKB; ++R)
	{
		if (R > 1 && static_cast<float>(R - 1) * kKasten > N.Weit) break;
		for (int Y = std::max(0, MY - R); Y <= std::min(kKB - 1, MY + R); ++Y) for (int X = std::max(0, MX - R); X <= std::min(kKB - 1, MX + R); ++X)
		{
			if (std::max(std::abs(X - MX), std::abs(Y - MY)) != R) continue;
			for (const FStueck& K : Kaesten()[static_cast<size_t>(X + Y * kKB)])
			{
				const FStrasse& G = Strassen()[static_cast<size_t>(K.G)]; if (bAuto && G.Klasse == EKlasse::Treppe) continue;
				const size_t I = static_cast<size_t>(K.I); const FPoint A = G.P[I - 1], B = G.P[I]; const float L = G.S[I] - G.S[I - 1], VX = (B.X - A.X) / L, VY = (B.Y - A.Y) / L, T = std::clamp((W.X - A.X) * VX + (W.Y - A.Y) * VY, 0.f, L), DX = W.X - A.X - VX * T, DY = W.Y - A.Y - VY * T, D = std::hypot(DX, DY);
				if (D < N.Weit) N = {K.G, G.S[I - 1] + T, DX * -VY + DY * VX >= 0.f ? D : -D, D};
			}
		}
	}
	return N;
}
const std::vector<FBlock>& Bloecke()
{
	static const std::vector<FBlock> Alle = [] { std::vector<FBlock> V; size_t P = 0; for (size_t I = 0; I + 2 < Zahl(kBlockkopf);) { FBlock B{kBlockkopf[I], static_cast<EBlockart>(kBlockkopf[I + 1]), {}}; const int N = kBlockkopf[I + 2]; I += 3; for (int R = 0; R < N; ++R) { std::vector<FPoint> K; for (int J = 0; J < kBlockkopf[I]; ++J, P += 2) K.push_back(Punkt(kBlockpunkte + P)); ++I; B.Ringe.push_back(std::move(K)); } V.push_back(std::move(B)); } return V; }();
	return Alle;
}
namespace
{
/** Steht das Haus auf einer Landstrasse oder unter der Autobahn? */
bool UnterStrasse(const FHaus& H)
{
	const float A = H.Dreh / 57.2957795f, C = std::cos(A), S = std::sin(A); for (float X = -.5f; X < .51f; X += .125f) for (float Y = -.5f; Y < .51f; Y += .125f) if (ring::ImWeg({H.Ort.X + C * X * H.W - S * Y * H.D, H.Ort.Y + S * X * H.W + C * Y * H.D}, .6f)) return true;
	return false;
}
}
const std::vector<FHaus>& Haeuser()
{
	static const std::vector<FHaus> Alle = [] { std::vector<FHaus> V; for (size_t I = 0; I + 6 < Zahl(kHaeuserreihe); I += 7) { const short* K = kHaeuserreihe + I; const FHaus H{Punkt(K), static_cast<float>(K[2]) * .1f, static_cast<float>(K[3]) * .1f, static_cast<float>(K[4]) * .1f, static_cast<float>(K[5]) * .1f, K[6] / 2, K[6] % 2 == 1}; if (!UnterStrasse(H)) V.push_back(H); } return V; }();
	return Alle;
}
const std::vector<FAdresse>& Adressen()
{
	static const std::vector<FAdresse> Alle = [] { std::vector<FAdresse> V; for (size_t I = 0; I + 8 < Zahl(kAdressen); I += 9) { const short* K = kAdressen + I; V.push_back({K[0], K[1], Punkt(K + 2), static_cast<float>(K[4]) * .1f, static_cast<float>(K[5]) * .1f, static_cast<float>(K[6]) * .1f, static_cast<float>(K[7]) * .1f, K[8] != 0}); } return V; }();
	return Alle;
}
const FAdresse* Adresse(int X, int Y)
{
	static const std::vector<int> Wo = [] { std::vector<int> V(static_cast<size_t>(kCellsX * kCellsY), -1); for (size_t I = 0; I < Adressen().size(); ++I) V[static_cast<size_t>(Adressen()[I].CX + Adressen()[I].CY * kCellsX)] = static_cast<int>(I); return V; }();
	if (X < 0 || Y < 0 || X >= kCellsX || Y >= kCellsY) return nullptr;
	const int I = Wo[static_cast<size_t>(X + Y * kCellsX)]; return I < 0 ? nullptr : &Adressen()[static_cast<size_t>(I)];
}
const std::vector<FBaumstelle>& Baeume() { static const std::vector<FBaumstelle> Alle = [] { std::vector<FBaumstelle> V; for (size_t I = 0; I + 2 < Zahl(kStadtbaeume); I += 3) V.push_back({Punkt(kStadtbaeume + I), static_cast<float>(kStadtbaeume[I + 2]) * .01f}); return V; }(); return Alle; }
const std::vector<FParkweg>& Parkwege() { static const std::vector<FParkweg> Alle = [] { std::vector<FParkweg> V; size_t P = 0; for (size_t I = 0; I + 1 < Zahl(kParkwegkopf); I += 2) { FParkweg W{static_cast<float>(kParkwegkopf[I + 1]) * .1f, {}}; for (int J = 0; J < kParkwegkopf[I]; ++J, P += 2) W.P.push_back(Punkt(kParkwegpunkte + P)); V.push_back(std::move(W)); } return V; }(); return Alle; }
const std::vector<std::vector<FPoint>>& Kanaele() { static const std::vector<std::vector<FPoint>> Alle = [] { std::vector<std::vector<FPoint>> V; size_t P = 0; for (size_t I = 0; I < Zahl(kKanalkopf); ++I) { std::vector<FPoint> K; for (int J = 0; J < kKanalkopf[I]; ++J, P += 2) K.push_back(Punkt(kKanalpunkte + P)); V.push_back(std::move(K)); } return V; }(); return Alle; }
namespace
{
	/** Das Gleisfeld ist ein gebogenes Band. S laeuft an seiner linken Laengsseite entlang (vom freien Ende zum Bahnhof), Q von dort quer ins Feld. So folgen alle Gleise der Kurve. */
	struct FFeldlage
	{
		std::vector<FPoint> Rand; std::vector<float> S{0.f}; float Breit = 0.f, Seite = 1.f;
		FPoint Auf(float X) const { size_t I = 1; while (I + 1 < S.size() && S[I] < X) ++I; const float K = (X - S[I - 1]) / std::max(.01f, S[I] - S[I - 1]); return {Rand[I - 1].X + (Rand[I].X - Rand[I - 1].X) * K, Rand[I - 1].Y + (Rand[I].Y - Rand[I - 1].Y) * K}; }
		FPoint Richtung(float X) const { const FPoint A = Auf(X - 14.f), B = Auf(X + 14.f); const float D = std::max(.01f, std::hypot(B.X - A.X, B.Y - A.Y)); return {(B.X - A.X) / D, (B.Y - A.Y) / D}; }
		FPoint Ort(float X, float Q) const { const FPoint P = Auf(X), L = Richtung(X); return {P.X - L.Y * Q * Seite, P.Y + L.X * Q * Seite}; }
		float Dreh(float X) const { const FPoint L = Richtung(X); return std::atan2(L.Y, L.X) * 57.29578f; }
	};
	const FFeldlage& Feldlage()
	{
		static const FFeldlage Lage = []
		{
			FFeldlage R; const std::vector<FPoint>& F = Gleise(); const size_t N = F.size(); size_t E = 0; // die laengste Kante ist das freie Ende
			for (size_t I = 0; I < N; ++I) if (const float D = std::hypot(F[(I + 1) % N].X - F[I].X, F[(I + 1) % N].Y - F[I].Y); D > R.Breit) { R.Breit = D; E = I; }
			R.Rand.push_back(F[E]); for (size_t K = 1; K < N; ++K)
			{
				const FPoint P = F[(E + N - K) % N], V = R.Rand.back(); const float D = std::hypot(P.X - V.X, P.Y - V.Y); if (D < 1.f) continue;
				if (R.Rand.size() > 1) { const FPoint U = R.Rand[R.Rand.size() - 2]; const float D0 = std::hypot(V.X - U.X, V.Y - U.Y); if (((P.X - V.X) * (V.X - U.X) + (P.Y - V.Y) * (V.Y - U.Y)) / (D * D0) < .8f) break; } // hier biegt der Rand zum Bahnhof ab
				R.Rand.push_back(P); R.S.push_back(R.S.back() + D);
			}
			const FPoint A = F[E], B = F[(E + 1) % N], L = R.Richtung(5.f); R.Seite = -L.Y * (B.X - A.X) + L.X * (B.Y - A.Y) > 0.f ? 1.f : -1.f; return R;
		}();
		return Lage;
	}
	bool GleisFrei(const FFeldlage& F, float S, float Q, float Halb, float Breit)
	{
		const int N = std::max(1, static_cast<int>(std::ceil(Halb / 2.f)));
		for (int I = -N; I <= N; ++I) for (const float B : {-Breit, 0.f, Breit}) { const FPoint P = F.Ort(S + Halb * static_cast<float>(I) / static_cast<float>(N), Q + B); if (!Umschlossen(Gleise(), P) || AufBelag(P) || ImKanal(P)) return false; }
		return true;
	}
	float GleisQuer(int R) { return 2.8f + static_cast<float>(R) * kGleisAbstand; }
	int GleisZahl(const FFeldlage& F) { return static_cast<int>((F.Breit - 5.f) / kGleisAbstand) + 1; }
}
const std::vector<FGleisstueck>& Gleisstuecke()
{
	static const std::vector<FGleisstueck> Alle = []
	{
		std::vector<FGleisstueck> V; if (Gleise().size() < 3) return V; const FFeldlage& F = Feldlage(); const int Weit = static_cast<int>(F.S.back() / kGleisStueck) + 4;
		for (int R = 0; R < GleisZahl(F); ++R)
		{
			const float Q = GleisQuer(R); const auto Frei = [&](int K) { return GleisFrei(F, (static_cast<float>(K) + .5f) * kGleisStueck, Q, 2.f, 1.5f); }; bool bVor = false, bJetzt = Frei(0);
			for (int K = 0; K <= Weit; ++K)
			{
				const bool bNach = Frei(K + 1); const float S = static_cast<float>(K) * kGleisStueck; const FPoint A = F.Ort(S, Q), B = F.Ort(S + kGleisStueck, Q);
				if (bJetzt && (bVor || bNach)) V.push_back({{(A.X + B.X) * .5f, (A.Y + B.Y) * .5f}, std::atan2(B.Y - A.Y, B.X - A.X) * 57.29578f, std::hypot(B.X - A.X, B.Y - A.Y), !bVor || !bNach, R % 5 != 4});
				bVor = bJetzt; bJetzt = bNach;
			}
		}
		return V;
	}();
	return Alle;
}
const std::vector<FBahngut>& Bahngut()
{
	static const std::vector<FBahngut> Alle = []
	{
		std::vector<FBahngut> V; if (Gleise().size() < 3) return V; const FFeldlage& F = Feldlage(); const auto Los = [](int A, int B) { return static_cast<int>(((static_cast<unsigned>(A + 500) * 7919u) ^ (static_cast<unsigned>(B + 500) * 104729u)) >> 4 & 1023u); };
		const float Schritt = kWagenLang + .7f; const int Weit = static_cast<int>(F.S.back() / Schritt) + 1;
		for (int R = 0; R < GleisZahl(F); ++R)
		{
			const float Q = GleisQuer(R); const int Reihe = R % 5; // je fuenf Gleise: Gueter, leer, Reisezug, leer, Masten. In den leeren kommt man mit dem Wagen durch.
			if (Reihe == 0 || Reihe == 2) for (int K = 0; K <= Weit; ++K)
			{	// alle fuenf Wagen eine Luecke zum Queren, bei jedem Gleis an derselben Stelle
				if (K % 6 == 5 || Los(R, K / 6) % 100 > (Reihe == 2 ? 44 : 80)) continue;
				const float S = (static_cast<float>(K) + .7f) * Schritt;
				if (GleisFrei(F, S, Q, kWagenLang * .5f + 1.5f, 1.8f)) V.push_back({F.Ort(S, Q), F.Dreh(S), Reihe == 2 ? EBahngut::Reisewagen : EBahngut::Flachwagen, Los(R * 31 + K, K) % 4});
			}
			if (Reihe != 4) continue;
			for (int K = 0; K <= Weit; ++K)
			{
				const float S = 12.f + static_cast<float>(K) * 34.f; if (!GleisFrei(F, S, Q, 1.f, 1.f)) continue;
				V.push_back({F.Ort(S, Q), F.Dreh(S), K % 2 == 0 ? EBahngut::Lichtmast : EBahngut::Fahrmast, 0});
				if (GleisFrei(F, S + 9.f, Q, 1.f, 1.f)) V.push_back({F.Ort(S + 9.f, Q), F.Dreh(S + 9.f), EBahngut::Signal, Los(R, K) % 3});
			}
		}
		for (const FGleisstueck& G : Gleisstuecke()) if (G.bEnde && G.bSchiene) { bool bNah = false; for (const FBahngut& B : V) bNah |= std::hypot(B.P.X - G.P.X, B.P.Y - G.P.Y) < (B.Art == EBahngut::Prellbock ? 3.f : 11.f); if (!bNah) V.push_back({G.P, G.Dreh, EBahngut::Prellbock, 0}); }
		return V;
	}();
	return Alle;
}
const std::vector<FPoint>& Gleise() { static const std::vector<FPoint> V = [] { std::vector<FPoint> K; for (size_t I = 0; I + 1 < Zahl(kGleispunkte); I += 2) K.push_back(Punkt(kGleispunkte + I)); return K; }(); return V; }
const std::vector<FPoint>& Kueste() { static const std::vector<FPoint> V = [] { std::vector<FPoint> K; for (size_t I = 0; I + 1 < Zahl(kKuestenpunkte); I += 2) K.push_back(Punkt(kKuestenpunkte + I)); return K; }(); return V; }
const FBoden& Platte() { static const FBoden B = [] { FBoden V; for (size_t I = 0; I + 1 < Zahl(kPlattenpunkte); I += 2) V.P.push_back(Punkt(kPlattenpunkte + I)); V.Ecken.assign(std::begin(kPlattenecken), std::end(kPlattenecken)); return V; }(); return B; }
const std::vector<FBoden>& Belag()
{
	static const std::vector<FBoden> Alle = []
	{
		std::vector<FBoden> V; size_t P = 0, E = 0; for (size_t I = 0; I + 1 < Zahl(kBodenkopf); I += 2) { FBoden B; for (int J = 0; J < kBodenkopf[I]; ++J, P += 2) B.P.push_back(Punkt(kBodenpunkte + P)); B.Ecken.assign(kBodenecken + E, kBodenecken + E + kBodenkopf[I + 1]); E += static_cast<size_t>(kBodenkopf[I + 1]); V.push_back(std::move(B)); }
		return V;
	}();
	return Alle;
}
namespace
{
	/** Findet das Dreieck unter einem Punkt ueber ein Raster von 16 Metern. */
	struct FDreiecke
	{
		static constexpr float kMasche = 16.f; static constexpr int kNX = 320, kNY = 300; std::vector<FPoint> D; std::vector<std::vector<int>> F = std::vector<std::vector<int>>(static_cast<size_t>(kNX * kNY));
		void Dazu(const FBoden& B)
		{
			const auto Am = [](float A, float Null, int N) { return std::clamp(static_cast<int>((A - Null) / kMasche), 0, N - 1); };
			for (size_t I = 0; I + 2 < B.Ecken.size(); I += 3)
			{
				const FPoint P = B.P[static_cast<size_t>(B.Ecken[I])], Q = B.P[static_cast<size_t>(B.Ecken[I + 1])], R = B.P[static_cast<size_t>(B.Ecken[I + 2])]; const int Nr = static_cast<int>(D.size()); D.insert(D.end(), {P, Q, R});
				for (int Y = Am(std::min({P.Y, Q.Y, R.Y}), kY0, kNY); Y <= Am(std::max({P.Y, Q.Y, R.Y}), kY0, kNY); ++Y) for (int X = Am(std::min({P.X, Q.X, R.X}), kX0, kNX); X <= Am(std::max({P.X, Q.X, R.X}), kX0, kNX); ++X) F[static_cast<size_t>(X + Y * kNX)].push_back(Nr);
			}
		}
		bool Trifft(FPoint W) const
		{
			const int X = static_cast<int>(std::floor((W.X - kX0) / kMasche)), Y = static_cast<int>(std::floor((W.Y - kY0) / kMasche)); if (X < 0 || Y < 0 || X >= kNX || Y >= kNY) return false;
			const auto Seite = [W](FPoint A, FPoint C) { return (C.X - A.X) * (W.Y - A.Y) - (C.Y - A.Y) * (W.X - A.X); };
			for (const int I : F[static_cast<size_t>(X + Y * kNX)]) { const FPoint* P = &D[static_cast<size_t>(I)]; const float U = Seite(P[0], P[1]), V = Seite(P[1], P[2]), T = Seite(P[2], P[0]); if ((U >= 0.f && V >= 0.f && T >= 0.f) || (U <= 0.f && V <= 0.f && T <= 0.f)) return true; }
			return false;
		}
	};
}
bool AufPlatte(FPoint W) { static const FDreiecke D = [] { FDreiecke V; V.Dazu(Platte()); return V; }(); return D.Trifft(W); }
bool AufBelag(FPoint W) { static const FDreiecke D = [] { FDreiecke V; for (const FBoden& B : Belag()) V.Dazu(B); return V; }(); return D.Trifft(W); }
float Parkreihe(const FStrasse& G) { return G.Klasse == EKlasse::Neben ? G.Halb + .1f : G.Rang >= 3 ? G.Halb - .95f : 0.f; }
bool AufFahrbahn(FPoint P, float Rand)
{
	// Raster von 40 Metern mit allen Strassenstuecken, die hineinreichen
	constexpr float kMasche = 40.f; constexpr int kN = 130; const auto Zelle = [](float V) { return std::clamp(static_cast<int>(std::floor(V / kMasche)) + kN / 2, 0, kN - 1); };
	struct FStueck { FPoint A, B; float Halb; };
	static const std::vector<std::vector<FStueck>> Alle = [&]
	{
		std::vector<std::vector<FStueck>> V(static_cast<size_t>(kN * kN));
		for (const FStrasse& G : Strassen()) for (size_t I = 1; I < G.P.size(); ++I)
		{
			const FPoint A = G.P[I - 1], B = G.P[I]; const float R = G.Halb + 3.f;
			for (int Y = Zelle(std::min(A.Y, B.Y) - R); Y <= Zelle(std::max(A.Y, B.Y) + R); ++Y) for (int X = Zelle(std::min(A.X, B.X) - R); X <= Zelle(std::max(A.X, B.X) + R); ++X) V[static_cast<size_t>(X + Y * kN)].push_back({A, B, G.Halb});
		}
		return V;
	}();
	for (const FStueck& T : Alle[static_cast<size_t>(Zelle(P.X) + Zelle(P.Y) * kN)])
	{
		const float DX = T.B.X - T.A.X, DY = T.B.Y - T.A.Y, L = DX * DX + DY * DY, K = L < .01f ? 0.f : std::clamp(((P.X - T.A.X) * DX + (P.Y - T.A.Y) * DY) / L, 0.f, 1.f);
		if (std::hypot(P.X - T.A.X - DX * K, P.Y - T.A.Y - DY * K) < T.Halb + std::min(Rand, 3.f)) return true;
	}
	return false;
}
const std::vector<FLaternenplatz>& Laternenplaetze()
{
	static const std::vector<FLaternenplatz> Alle = []
	{
		std::vector<FLaternenplatz> V; const std::vector<FStrasse>& Alle0 = Strassen(); for (size_t G0 = 0; G0 < Alle0.size(); ++G0)
		{
			const FStrasse& G = Alle0[G0]; if (G.Klasse == EKlasse::Treppe || G.Lang() < 14.f) continue;
			const float Raum = G.Lang() - 12.f, Schritt = G.Rang < 2 ? 34.f : 27.f; const int N = std::max(1, static_cast<int>(std::lround(Raum / Schritt)));
			for (int I = 0; I < N; ++I) for (const float Seite : {1.f, -1.f}) if (G.Klasse == EKlasse::Boulevard || (I + static_cast<int>(G0)) % 2 == (Seite > 0.f ? 0 : 1))
			{
				// Steht der Fuss auf einer Kreuzung, rueckt er ein Stueck die Strasse hinunter. Ist nirgends Gehweg, faellt die Laterne weg. Gassen haben keinen, dort steht sie am Rand.
				const float S = 6.f + (static_cast<float>(I) + .5f) * Raum / static_cast<float>(N), Q = Seite * (G.Halb + (G.Rang < 2 ? std::min(.5f, G.Weg * .5f) : .6f));
				for (const float Ab : {0.f, 3.f, -3.f, 6.f, -6.f, 9.f, -9.f, 12.f, -12.f})
				{
					if (S + Ab < 3.f || S + Ab > G.Lang() - 3.f) continue;
					const FStelle B = Bei(G, S + Ab); const FPoint P{B.P.X - B.V.Y * Q, B.P.Y + B.V.X * Q};
					if ((AufBelag(P) || G.Klasse == EKlasse::Gasse) && !AufFahrbahn(P, .1f)) { V.push_back({P, {B.V.Y * Seite, -B.V.X * Seite}, static_cast<int>(G0)}); break; }
				}
			}
		}
		return V;
	}();
	return Alle;
}
bool Kai(int I) { return I >= 0 && static_cast<size_t>(I) < Zahl(kKaien) && kKaien[I] != 0; }
bool ImKanal(FPoint P) { if (P.X < -1460.f || P.X > -440.f || P.Y < -420.f || P.Y > 560.f) return false; bool bIn = false; for (const std::vector<FPoint>& K : Kanaele()) if (Umschlossen(K, P)) bIn = !bIn; return bIn; }
/** Im Block, aber nicht in einem seiner Loecher: Der Saum aussen herum schliesst die ganze Stadt ein. */
static bool ImBlock(const FBlock& B, FPoint P) { if (!Umschlossen(B.Ringe[0], P)) return false; for (size_t I = 1; I < B.Ringe.size(); ++I) if (Umschlossen(B.Ringe[I], P)) return false; return true; }
float Stadtweit(FPoint W)
{
	// Raster von 16 Metern: 0 in Bloecken und auf Strassen, aussen der Abstand, dazwischen gemischt
	constexpr float kMasche = 16.f; constexpr int kNX = 320, kNY = 300;
	static const std::vector<float> F = []
	{
		std::vector<float> A(static_cast<size_t>(kNX * kNY), 1.e9f); const auto Am = [&A](int X, int Y) -> float& { return A[static_cast<size_t>(X + Y * kNX)]; };
		for (const FStrasse& G : Strassen()) for (float S = 0.f; S < G.Lang(); S += 8.f) { const FPoint P = Bei(G, S).P; const int X = static_cast<int>((P.X - kX0) / kMasche), Y = static_cast<int>((P.Y - kY0) / kMasche); for (int I = 0; I < 2; ++I) for (int J = 0; J < 2; ++J) Am(X + I, Y + J) = 0.f; }
		for (const FBlock& B : Bloecke())
		{
			float X0 = 1.e9f, X1 = -1.e9f, Y0 = 1.e9f, Y1 = -1.e9f; for (const FPoint& P : B.Ringe[0]) { X0 = std::min(X0, P.X); X1 = std::max(X1, P.X); Y0 = std::min(Y0, P.Y); Y1 = std::max(Y1, P.Y); }
			for (int Y = static_cast<int>((Y0 - kY0) / kMasche); Y <= static_cast<int>((Y1 - kY0) / kMasche) + 1; ++Y) for (int X = static_cast<int>((X0 - kX0) / kMasche); X <= static_cast<int>((X1 - kX0) / kMasche) + 1; ++X) if (ImBlock(B, {kX0 + static_cast<float>(X) * kMasche, kY0 + static_cast<float>(Y) * kMasche})) Am(X, Y) = 0.f;
		}
		const float D = kMasche, Q = kMasche * 1.41421356f;
		for (int Y = 1; Y < kNY; ++Y) { for (int X = 1; X + 1 < kNX; ++X) Am(X, Y) = std::min({Am(X, Y), Am(X - 1, Y) + D, Am(X, Y - 1) + D, Am(X - 1, Y - 1) + Q, Am(X + 1, Y - 1) + Q}); }
		for (int Y = kNY - 2; Y >= 0; --Y) for (int X = kNX - 2; X >= 1; --X) Am(X, Y) = std::min({Am(X, Y), Am(X + 1, Y) + D, Am(X, Y + 1) + D, Am(X + 1, Y + 1) + Q, Am(X - 1, Y + 1) + Q});
		return A;
	}();
	const float X = std::clamp((W.X - kX0) / kMasche, 1.f, static_cast<float>(kNX) - 2.01f), Y = std::clamp((W.Y - kY0) / kMasche, 1.f, static_cast<float>(kNY) - 2.01f); const int IX = static_cast<int>(X), IY = static_cast<int>(Y); const float U = X - static_cast<float>(IX), V = Y - static_cast<float>(IY); const size_t I = static_cast<size_t>(IX + IY * kNX);
	return (F[I] * (1.f - U) + F[I + 1] * U) * (1.f - V) + (F[I + static_cast<size_t>(kNX)] * (1.f - U) + F[I + static_cast<size_t>(kNX) + 1] * U) * V;
}
int Bezirk(FPoint W)
{
	// Raster von 16 Metern: Bezirk des Blocks, dann waechst jeder fuenf Schritte nach aussen
	constexpr float kMasche = 16.f; constexpr int kNX = 320, kNY = 300;
	static const std::vector<signed char> F = []
	{
		std::vector<signed char> A(static_cast<size_t>(kNX * kNY), -1);
		for (const FBlock& B : Bloecke())
		{
			float X0 = 1.e9f, X1 = -1.e9f, Y0 = 1.e9f, Y1 = -1.e9f; for (const FPoint& P : B.Ringe[0]) { X0 = std::min(X0, P.X); X1 = std::max(X1, P.X); Y0 = std::min(Y0, P.Y); Y1 = std::max(Y1, P.Y); }
			for (int Y = static_cast<int>((Y0 - kY0) / kMasche); Y <= static_cast<int>((Y1 - kY0) / kMasche) + 1; ++Y) for (int X = static_cast<int>((X0 - kX0) / kMasche); X <= static_cast<int>((X1 - kX0) / kMasche) + 1; ++X) if (ImBlock(B, {kX0 + static_cast<float>(X) * kMasche, kY0 + static_cast<float>(Y) * kMasche})) A[static_cast<size_t>(X + Y * kNX)] = static_cast<signed char>(B.Bezirk);
		}
		for (int M = 0; M < 5; ++M) { const std::vector<signed char> V = A; for (int Y = 1; Y + 1 < kNY; ++Y) for (int X = 1; X + 1 < kNX; ++X) { const size_t I = static_cast<size_t>(X + Y * kNX); if (V[I] < 0) for (const size_t J : {I - 1, I + 1, I - static_cast<size_t>(kNX), I + static_cast<size_t>(kNX)}) if (V[J] >= 0) { A[I] = V[J]; break; } } }
		return A;
	}();
	const int X = static_cast<int>(std::floor((W.X - kX0) / kMasche + .5f)), Y = static_cast<int>(std::floor((W.Y - kY0) / kMasche + .5f)); return X < 0 || Y < 0 || X >= kNX || Y >= kNY ? -1 : F[static_cast<size_t>(X + Y * kNX)];
}
FWeg Weg(FPoint Von, FPoint Nach)
{
	const FNah A = Nah(Von, 6000.f, true), B = Nah(Nach, 6000.f, true); FWeg W; if (A.Strasse < 0 || B.Strasse < 0) return W;
	const auto Kosten = [](const FStrasse& G) { constexpr float kRang[] = {9.f, 1.25f, 1.1f, 1.f, .92f, .86f}; return kRang[G.Rang]; }; const FStrasse &GA = Strassen()[static_cast<size_t>(A.Strasse)], &GB = Strassen()[static_cast<size_t>(B.Strasse)];
	const auto Dazu = [&W](FPoint P) { if (!W.P.empty()) { const float D = std::hypot(P.X - W.P.back().X, P.Y - W.P.back().Y); if (D < .05f) return; W.Meter += D; } W.P.push_back(P); };
	const auto Stueck = [&](const FStrasse& G, float S0, float S1) { Dazu(Bei(G, S0).P); if (S0 <= S1) { for (size_t I = 0; I < G.P.size(); ++I) if (G.S[I] > S0 && G.S[I] < S1) Dazu(G.P[I]); } else for (size_t I = G.P.size(); I-- > 0;) if (G.S[I] < S0 && G.S[I] > S1) Dazu(G.P[I]); Dazu(Bei(G, S1).P); };
	std::vector<float> D(Knoten().size(), 1.e9f); std::vector<int> Ueber(Knoten().size(), -1); using FEintrag = std::pair<float, int>; std::priority_queue<FEintrag, std::vector<FEintrag>, std::greater<FEintrag>> Offen;
	const auto Los = [&](int K, float M) { if (M < D[static_cast<size_t>(K)]) { D[static_cast<size_t>(K)] = M; Offen.push({M, K}); } }; Los(GA.A, A.S * Kosten(GA)); Los(GA.B, (GA.Lang() - A.S) * Kosten(GA));
	while (!Offen.empty()) { const auto [M, K] = Offen.top(); Offen.pop(); if (M > D[static_cast<size_t>(K)]) continue; for (const int G : Knoten()[static_cast<size_t>(K)].Arme) { const FStrasse& T = Strassen()[static_cast<size_t>(G)]; const int N = T.A == K ? T.B : T.A; const float L = M + T.Lang() * Kosten(T); if (L < D[static_cast<size_t>(N)] - .001f) { Ueber[static_cast<size_t>(N)] = G; Los(N, L); } } }
	const float EA = D[static_cast<size_t>(GB.A)] + B.S * Kosten(GB), EB = D[static_cast<size_t>(GB.B)] + (GB.Lang() - B.S) * Kosten(GB);
	if (A.Strasse == B.Strasse && std::fabs(A.S - B.S) * Kosten(GA) <= std::min(EA, EB)) { Stueck(GA, A.S, B.S); return W; }
	int K = EA <= EB ? GB.A : GB.B; const int Ende = K; std::vector<int> Kette; while (Ueber[static_cast<size_t>(K)] >= 0) { const int G = Ueber[static_cast<size_t>(K)]; Kette.push_back(G); const FStrasse& T = Strassen()[static_cast<size_t>(G)]; K = T.A == K ? T.B : T.A; }
	Stueck(GA, A.S, K == GA.A && (K != GA.B || A.S < GA.Lang() * .5f) ? 0.f : GA.Lang()); for (size_t I = Kette.size(); I-- > 0;) { const FStrasse& T = Strassen()[static_cast<size_t>(Kette[I])]; const bool bHin = T.A == K; Stueck(T, bHin ? 0.f : T.Lang(), bHin ? T.Lang() : 0.f); K = bHin ? T.B : T.A; }
	Stueck(GB, Ende == GB.A ? 0.f : GB.Lang(), B.S); return W;
}
std::vector<FTeil> Bauteile(const FHaus& A, int Nr)
{
	const std::string Id = kBezirkstil[A.Bezirk]; const unsigned Z = static_cast<unsigned>(Nr + 1) * 2654435761u; const FHausform F = Haus(Id, 0.f, 0.f, A.W * 100.f, A.D * 100.f, A.H * 100.f, WandartFuer(Id, Z), Id == "villen" && !A.bHinten, Z);
	const float W = A.Dreh / 57.2957795f, C = std::cos(W), S = std::sin(W); std::vector<FTeil> V = F.Teile; for (FTeil& T : V) { const float X = T.X, Y = T.Y; T.X = A.Ort.X * 100.f + X * C - Y * S; T.Y = A.Ort.Y * 100.f + X * S + Y * C; T.Dreh += A.Dreh; } return V;
}
const std::vector<FTeil>& Sockel()
{
	static const std::vector<FTeil> Alle = []
	{
		std::vector<FTeil> V; const auto Lege = [&V](FPoint M, float Dreh, float Breite, float Tiefe)
		{
			const float W = Dreh / 57.2957795f, C = std::cos(W), S = std::sin(W); bool bOffen = false; const int NX = std::max(2, static_cast<int>(std::ceil(Breite))), NY = std::max(2, static_cast<int>(std::ceil(Tiefe)));
			for (int I = 0; I <= NY && !bOffen; ++I) for (int J = 0; J <= NX; ++J) { const float X = Breite * (static_cast<float>(J) / static_cast<float>(NX) - .5f), Y = Tiefe * (static_cast<float>(I) / static_cast<float>(NY) - .5f); const FPoint P{M.X + C * X - S * Y, M.Y + S * X + C * Y}; if (!AufPlatte(P) && AnLand(P) && !ImKanal(P)) { bOffen = true; break; } }
			if (bOffen) V.push_back({ETeil::Beton, M.X * 100.f, M.Y * 100.f, -261.f, Breite * 100.f, Tiefe * 100.f, 260.f, 0, Dreh});
		};
		constexpr float kVor = 6.f, kRand = 2.f;
		for (const FAdresse& A : Adressen()) { const float W = A.Dreh / 57.2957795f, Hin = A.Vorplatz + A.Tiefe + kRand, M = (Hin - kVor) * .5f; Lege({A.Front.X - std::sin(W) * M, A.Front.Y + std::cos(W) * M}, A.Dreh, A.Breite + 2.f * kRand, Hin + kVor); }
		for (const FHaus& H : Haeuser()) Lege(H.Ort, H.Dreh, H.W + .8f, H.D + .8f);
		return V;
	}(); return Alle;
}
FHaus Ortshaus(const FAdresse& A)
{
	const float W = A.Dreh / 57.2957795f, T = A.Vorplatz + A.Tiefe * .5f; return {{A.Front.X - std::sin(W) * T, A.Front.Y + std::cos(W) * T}, A.Dreh, A.Breite, A.Tiefe, A.bFrei ? 14.f : 11.f, DistrictAt(A.CX, A.CY), false};
}
}

namespace calloway
{
FPage Page(int I) { I = std::clamp(I, 0, kPages - 1); const FPoint P = netz::Punkt(netz::kSeiten + I * 2); return {I / kPagesPerDistrict, P.X, P.Y}; }
FPoint NearestRoad(FPoint P) { P = Lage(P).Ort; const netz::FNah N = netz::Nah(P, 6000.f, true); return N.Strasse < 0 ? P : netz::Bei(netz::Strassen()[static_cast<size_t>(N.Strasse)], N.S).P; }
std::vector<FPoint> Route(FPoint Von, FPoint Nach) { return netz::Weg(Lage(Von).Ort, Lage(Nach).Ort).P; }
float RouteMeters(int A, int B)
{
	if (A < 0 || B < 0 || A >= kLocations || B >= kLocations || A == B) return 0.f;
	static std::vector<float> Tafel(static_cast<size_t>(kLocations * kLocations), -1.f); float& M = Tafel[static_cast<size_t>(std::min(A, B) * kLocations + std::max(A, B))]; if (M < 0.f) M = netz::Weg(Lage(Doorstep(std::min(A, B))).Ort, Lage(Doorstep(std::max(A, B))).Ort).Meter; return M;
}
namespace netz
{
const std::vector<FFuellung>& Fuellungen()
{
	static const std::vector<FFuellung> Alle = []
	{
		constexpr FPoint kMass[kFuellungen] = {{15.6f, 11.6f}, {43.f, 25.f}, {11.9f, 8.9f}, {23.4f, 15.2f}, {16.3f, 16.5f}, {3.7f, 2.8f}, {7.f, 7.f}, {6.2f, 3.2f}, {12.8f, 8.8f}};
		std::vector<FFuellung> V; for (size_t I = 0; I + 3 < Zahl(kFuellung); I += 4) { const int Art = kFuellung[I + 3]; V.push_back({Punkt(kFuellung + I), static_cast<float>(kFuellung[I + 2]) * .1f, static_cast<EFuellung>(Art), kMass[Art].X, kMass[Art].Y}); }
		return V;
	}();
	return Alle;
}
const std::vector<FHafengut>& Hafengut()
{
	static const std::vector<FHafengut> Alle = []
	{
		constexpr FPoint kMass[] = {{6.06f, 2.44f}, {6.06f, 2.44f}, {6.06f, 2.44f}, {1.3f, 1.3f}, {.52f, .52f}, {15.f, 4.8f}, {.6f, 1.7f}};
		std::vector<FHafengut> V; for (size_t I = 0; I + 3 < Zahl(kHafengut); I += 4) { const int Art = kHafengut[I + 3] % 10; V.push_back({Punkt(kHafengut + I), static_cast<float>(kHafengut[I + 2]) * .1f, Art, 1 + kHafengut[I + 3] / 10, kMass[Art].X, kMass[Art].Y}); }
		return V;
	}();
	return Alle;
}
bool Frei(FPoint P, float Rand)
{
	// Raster von 40 Metern mit allen Haeusern, die hineinreichen
	constexpr float kMasche = 40.f; constexpr int kN = 130; const auto Zelle = [](float V) { return std::clamp(static_cast<int>(std::floor(V / kMasche)) + kN / 2, 0, kN - 1); };
	static const std::vector<std::vector<FHaus>> Alle = [&]
	{
		std::vector<std::vector<FHaus>> V(static_cast<size_t>(kN * kN)); const auto Dazu = [&](const FHaus& H) { const float R = std::hypot(H.W, H.D) * .5f + 4.f; for (int Y = Zelle(H.Ort.Y - R); Y <= Zelle(H.Ort.Y + R); ++Y) for (int X = Zelle(H.Ort.X - R); X <= Zelle(H.Ort.X + R); ++X) V[static_cast<size_t>(X + Y * kN)].push_back(H); };
		for (const FHaus& H : Haeuser()) Dazu(H);
		for (const FAdresse& A : Adressen()) if (!Friedhof(A.CX, A.CY)) Dazu(Ortshaus(A));
		for (const FHafengut& G : Hafengut()) if (G.Art < 4) Dazu({G.P, G.Dreh, G.Lang, G.Breit, 2.6f, 0, false});
		for (const FFuellung& G : Fuellungen()) if (G.Art != EFuellung::Bolzplatz) Dazu({G.P, G.Dreh, G.Lang, G.Breit, 2.6f, 0, false}); // ueber den Bolzplatz darf man laufen
		return V;
	}();
	if (ImKanal(P) || !AnLand(P)) return false;
	for (const float X : {-Rand, Rand}) if (ImKanal({P.X + X, P.Y}) || ImKanal({P.X, P.Y + X}) || !AnLand({P.X + X, P.Y}) || !AnLand({P.X, P.Y + X})) return false;
	for (const FHaus& H : Alle[static_cast<size_t>(Zelle(P.X) + Zelle(P.Y) * kN)])
	{
		const float A = H.Dreh / 57.2957795f, X = P.X - H.Ort.X, Y = P.Y - H.Ort.Y; if (std::fabs(X * std::cos(A) + Y * std::sin(A)) < H.W * .5f + Rand && std::fabs(Y * std::cos(A) - X * std::sin(A)) < H.D * .5f + Rand) return false;
	}
	return true;
}
FPoint Freistelle(FPoint P, float Rand, float Weit)
{
	if (Frei(P, Rand)) return P;
	for (float R = 1.f; R <= Weit; R += 1.f) for (int I = 0; I < 24; ++I) { const float A = static_cast<float>(I) * .2617994f; const FPoint Q{P.X + std::cos(A) * R, P.Y + std::sin(A) * R}; if (Frei(Q, Rand)) return Q; }
	return P;
}
}
}
