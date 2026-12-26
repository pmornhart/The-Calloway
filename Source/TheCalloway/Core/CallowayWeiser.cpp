#include "CallowayWeiser.h"
#include "CallowayNetz.h"
#include "CallowayRing.h"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <queue>
#include <utility>

namespace calloway::weiser
{
namespace
{
constexpr float kSchritt = 12.f, kFern = 1.e9f; // Punkte auf den Bahnen, Meter auseinander
/** Zeit je Meter, 1 ist eine gewoehnliche Strasse. */
constexpr float kAutobahn = .5f, kRampe = .75f, kLand = .85f;
struct FKante { int Nach; float Kosten; bool bSchnell; };
/** Eine Fahrbahn als Kette von Punkten. Vor, Zurueck: Nummern der Punkte je Richtung, leer wo es die Richtung nicht gibt. Name: Ausfahrt, wenn es eine Rampe hinunter ist. */
struct FKette { std::vector<int> Vor, Zurueck; std::vector<float> S; float Kosten = 1.f; bool bSchnell = false; };
struct FNetz { std::vector<FPoint> P; std::vector<float> Z; std::vector<std::vector<FKante>> K; std::vector<int> Ausfahrt; std::vector<FKette> Strassen, Bahnen; };
float Weite(FPoint A, FPoint B) { return std::hypot(A.X - B.X, A.Y - B.Y); }

const FNetz& Netz()
{
	static const FNetz Fertig = []
	{
		FNetz N; const auto Punkt = [&N](FPoint P, float Z) { N.P.push_back(P); N.Z.push_back(Z); N.K.emplace_back(); N.Ausfahrt.push_back(-1); return static_cast<int>(N.P.size()) - 1; };
		const auto Hin = [&N](int A, int B, float Mal, bool bSchnell) { N.K[static_cast<size_t>(A)].push_back({B, Weite(N.P[static_cast<size_t>(A)], N.P[static_cast<size_t>(B)]) * Mal, bSchnell}); };
		// Die Stadt: Kreuzungen und alle Knicke dazwischen
		for (const netz::FKnoten& K : netz::Knoten()) Punkt(K.P, 0.f);
		constexpr float kRang[] = {9.f, 1.25f, 1.1f, 1.f, .92f, .86f};
		for (const netz::FStrasse& G : netz::Strassen())
		{
			FKette C; C.Kosten = kRang[G.Rang]; C.S = G.S; C.Vor.push_back(G.A); for (size_t I = 1; I + 1 < G.P.size(); ++I) C.Vor.push_back(Punkt(G.P[I], 0.f)); C.Vor.push_back(G.B); C.Zurueck = C.Vor;
			for (size_t I = 1; I < C.Vor.size(); ++I) { Hin(C.Vor[I - 1], C.Vor[I], C.Kosten, false); Hin(C.Vor[I], C.Vor[I - 1], C.Kosten, false); } N.Strassen.push_back(std::move(C));
		}
		// Draussen: Autobahn je Richtung eine Kette, Rampen in einer Richtung, alles andere in beiden
		const std::vector<ring::FBahn>& B = ring::Bahnen(); std::vector<int> Richtung(B.size(), 0), Seite(B.size(), 0);
		for (int I = 0; I < static_cast<int>(ring::Stellen().size()); ++I) for (const bool bRechts : {true, false}) for (const bool bVor : {true, false}) if (const int R = ring::Rampe(I, bRechts, bVor); R >= 0) { Richtung[static_cast<size_t>(R)] = bRechts ? 1 : -1; Seite[static_cast<size_t>(R)] = bRechts == bVor ? 1 : -1; } // Seite 1: hinunter
		for (size_t C = 0; C < B.size(); ++C)
		{
			const ring::FBahn& R = B[C]; FKette K; K.bSchnell = R.Art == ring::EBahn::Ring; K.Kosten = K.bSchnell ? kAutobahn : R.Art == ring::EBahn::Rampe ? kRampe : kLand; std::vector<size_t> Wahl; float Zuletzt = -kFern;
			for (size_t I = 0; I < R.P.size(); ++I) if (I + 1 == R.P.size() || R.P[I].S >= Zuletzt + kSchritt) { Wahl.push_back(I); Zuletzt = R.P[I].S; }
			for (const size_t I : Wahl) K.S.push_back(R.P[I].S);
			const auto Lege = [&](float Quer, bool bAnders) { std::vector<int> V; for (const size_t I : Wahl) { const float Rand = R.bRund ? 1.f : std::clamp(std::min(R.P[I].S, R.Lang() - R.P[I].S) / 60.f, 0.f, 1.f); V.push_back(Punkt(ring::Quer(R.P[I], Quer * Rand), R.P[I].Z)); } for (size_t I = 1; I < V.size(); ++I) { if (bAnders) Hin(V[I], V[I - 1], K.Kosten, K.bSchnell); else Hin(V[I - 1], V[I], K.Kosten, K.bSchnell); } if (R.bRund) { if (bAnders) Hin(V.front(), V.back(), K.Kosten, K.bSchnell); else Hin(V.back(), V.front(), K.Kosten, K.bSchnell); } return V; };
			if (K.bSchnell) { K.Vor = Lege(4.3f, false); K.Zurueck = Lege(-4.3f, true); }
			else if (R.Art == ring::EBahn::Rampe) { if (Richtung[C] >= 0) K.Vor = Lege(0.f, false); else K.Zurueck = Lege(0.f, true); if (Seite[C] > 0) for (const int I : Richtung[C] >= 0 ? K.Vor : K.Zurueck) N.Ausfahrt[static_cast<size_t>(I)] = static_cast<int>(C); }
			else { K.Vor = Lege(0.f, false); for (size_t I = 1; I < K.Vor.size(); ++I) Hin(K.Vor[I], K.Vor[I - 1], K.Kosten, false); if (R.bRund) Hin(K.Vor.front(), K.Vor.back(), K.Kosten, false); K.Zurueck = K.Vor; }
			N.Bahnen.push_back(std::move(K));
		}
		// Enden anschliessen: an jede andere Bahn und jede Stadtstrasse, die sie auf gleicher Hoehe beruehren
		for (size_t C = 0; C < B.size(); ++C)
		{
			if (B[C].bRund) continue;
			const FKette K = N.Bahnen[C]; for (const bool bAnfang : {true, false})
			{
				const ring::FSchnitt& X = bAnfang ? B[C].P.front() : B[C].P.back(); std::vector<int> Hinaus, Hinein; // Hinaus: von hier in die Bahn, Hinein: aus der Bahn hierher
				if (!K.Vor.empty()) (bAnfang ? Hinaus : Hinein).push_back(bAnfang ? K.Vor.front() : K.Vor.back());
				if (!K.Zurueck.empty()) (bAnfang ? Hinein : Hinaus).push_back(bAnfang ? K.Zurueck.front() : K.Zurueck.back());
				const auto Bei = [&](const std::vector<int>& Kette) { int Best = -1; float D = 9.5f + kSchritt * .6f; for (const int I : Kette) if (std::fabs(N.Z[static_cast<size_t>(I)] - X.Z) < 2.f) if (const float W = Weite(N.P[static_cast<size_t>(I)], X.M); W < D) { D = W; Best = I; } return Best; };
				const auto An = [&](int I) { if (I < 0) return; for (const int H : Hinein) if (H != I) Hin(H, I, 1.f, false); for (const int H : Hinaus) if (H != I) Hin(I, H, 1.f, false); };
				for (size_t O = 0; O < B.size(); ++O)
				{
					if (O == C) continue;
					bool bNah = false; for (const ring::FSchnitt& Y : B[O].P) if (Weite(Y.M, X.M) < 9.5f && std::fabs(Y.Z - X.Z) < 2.f) { bNah = true; break; } if (!bNah) continue;
					const FKette& T = N.Bahnen[O]; if (B[O].Art == ring::EBahn::Ring && B[C].Art == ring::EBahn::Rampe) { An(Bei(Richtung[C] >= 0 ? T.Vor : T.Zurueck)); continue; }
					if (!T.Vor.empty()) An(Bei(T.Vor));
					if (!T.Zurueck.empty() && T.Zurueck != T.Vor) An(Bei(T.Zurueck));
				}
				if (std::fabs(X.Z) < 2.f) if (const netz::FNah G = netz::Nah(X.M, 9.5f, true); G.Strasse >= 0)
				{
					// der naehere Punkt der Strasse zu beiden Seiten der Stelle
					const FKette& T = N.Strassen[static_cast<size_t>(G.Strasse)]; size_t I = 1; while (I + 1 < T.S.size() && T.S[I] < G.S) ++I; An(T.Vor[I - 1]); An(T.Vor[I]);
				}
			}
		}
		return N;
	}();
	return Fertig;
}
/** Wo man auf dem Netz steht: Kette, Stelle, Mitte der Fahrbahn und wie viel es kostet, dorthin zu kommen. */
struct FAuf { const FKette* K; float S, Umweg; FPoint P; bool bVor, bZurueck; };
std::vector<FAuf> Finde(FPoint P, float Hoch, bool bWagen)
{
	std::vector<FAuf> V; const FNetz& N = Netz();
	if (const netz::FNah G = netz::Nah(P, 6000.f, true); G.Strasse >= 0) { const netz::FStrasse& T = netz::Strassen()[static_cast<size_t>(G.Strasse)]; V.push_back({&N.Strassen[static_cast<size_t>(G.Strasse)], G.S, std::max(0.f, G.Weit - T.Halb) * 3.f + std::max(0.f, std::fabs(Hoch) - 1.5f) * 60.f, netz::Bei(T, G.S).P, true, true}); }
	if (ring::FAuf A; ring::Naechste(P, Hoch, 600.f, A))
	{
		// Auf der rechten Spur liegt neben einer Auffahrt die Rampe naeher als die Mitte der Autobahn. Wer noch oben faehrt, ist auf der Autobahn.
		if (ring::Bahnen()[static_cast<size_t>(A.Bahn)].Art == ring::EBahn::Rampe) for (int C = 0; C < ring::kAutobahnen; ++C)
		{
			const ring::FBahn& B = ring::Bahnen()[static_cast<size_t>(C)]; float D = ring::kHalb + 4.f; const ring::FSchnitt* X = nullptr; for (const ring::FSchnitt& Y : B.P) if (std::fabs(Y.Z - Hoch) < 1.5f) if (const float W = Weite(Y.M, P); W < D) { D = W; X = &Y; }
			if (X) if (const float Q = (P.X - X->M.X) * X->R.X + (P.Y - X->M.Y) * X->R.Y; std::fabs(Q) < 7.4f) A = {C, X->S, Q, X->Z};
		}
		const FKette& K = N.Bahnen[static_cast<size_t>(A.Bahn)]; const ring::FBahn& B = ring::Bahnen()[static_cast<size_t>(A.Bahn)]; const bool bRampe = B.Art == ring::EBahn::Rampe, bNurWagen = K.bSchnell || bRampe; const ring::FSchnitt X = ring::Schnitt(B, A.S);
		if (bWagen || !bNurWagen || V.empty() || Hoch > 4.f) V.push_back({&K, A.S, std::max(0.f, Weite(P, X.M) - X.Re) * 3.f + std::max(0.f, std::fabs(Hoch - A.Hoch) - 1.5f) * 60.f, K.bSchnell ? ring::Quer(X, A.Q >= 0.f ? 4.3f : -4.3f) : X.M, !K.Vor.empty() && (!K.bSchnell || A.Q >= 0.f), !K.Zurueck.empty() && (!K.bSchnell || A.Q < 0.f)});
	}
	// Losgefahren wird auf der Strasse, an der man steht. Eine zweite zaehlt nur, wenn sie genauso nah ist.
	if (V.size() == 2 && std::fabs(V[0].Umweg - V[1].Umweg) > 25.f) V.erase(V.begin() + (V[0].Umweg > V[1].Umweg ? 0 : 1));
	return V;
}
}
FWeg Weg(FPoint Von, float Hoch, FPoint Nach, float NachHoch, bool bWagen)
{
	FWeg W; const FNetz& N = Netz(); const std::vector<FAuf> A = Finde(Von, Hoch, bWagen), Z = Finde(Nach, NachHoch, bWagen); if (A.empty() || Z.empty()) return W;
	std::vector<float> D(N.P.size(), kFern), Ende(N.P.size(), kFern); std::vector<int> Vater(N.P.size(), -1), Los(N.P.size(), -1), Zuletzt(N.P.size(), -1); std::vector<char> Schnell(N.P.size(), 0);
	using FEintrag = std::pair<float, int>; std::priority_queue<FEintrag, std::vector<FEintrag>, std::greater<FEintrag>> Offen;
	// Nachbarn einer Stelle in einer Kette: der letzte Punkt davor und der erste danach
	const auto Dahinter = [](const FKette& K, float S) { size_t I = 1; while (I + 1 < K.S.size() && K.S[I] < S) ++I; return I; };
	for (size_t I = 0; I < A.size(); ++I)
	{
		const FKette& K = *A[I].K; const size_t J = Dahinter(K, A[I].S); const auto Start = [&](int P, float Weit) { const float M = A[I].Umweg + Weit * K.Kosten; if (M < D[static_cast<size_t>(P)]) { D[static_cast<size_t>(P)] = M; Los[static_cast<size_t>(P)] = static_cast<int>(I); Schnell[static_cast<size_t>(P)] = K.bSchnell; Offen.push({M, P}); } };
		if (A[I].bVor) Start(K.Vor[J], std::max(0.f, K.S[J] - A[I].S));
		if (A[I].bZurueck) Start(K.Zurueck[J - 1], std::max(0.f, A[I].S - K.S[J - 1]));
	}
	float Best = kFern; int BestP = -1, BestZ = -1; bool bDirekt = false;
	for (size_t I = 0; I < Z.size(); ++I)
	{
		const FKette& K = *Z[I].K; const size_t J = Dahinter(K, Z[I].S); const auto Schluss = [&](int P, float Weit) { const float M = Z[I].Umweg + Weit * K.Kosten; if (M < Ende[static_cast<size_t>(P)]) { Ende[static_cast<size_t>(P)] = M; Zuletzt[static_cast<size_t>(P)] = static_cast<int>(I); } };
		if (!K.Vor.empty()) Schluss(K.Vor[J - 1], std::max(0.f, Z[I].S - K.S[J - 1]));
		if (!K.Zurueck.empty()) Schluss(K.Zurueck[J], std::max(0.f, K.S[J] - Z[I].S));
		// beide im selben Stueck: ohne Umweg ueber einen Punkt
		for (const FAuf& X : A) if (X.K == Z[I].K && Dahinter(K, X.S) == J && (Z[I].S >= X.S ? X.bVor : X.bZurueck)) if (const float M = X.Umweg + Z[I].Umweg + std::fabs(X.S - Z[I].S) * K.Kosten; M < Best) { Best = M; bDirekt = true; W.P = {X.P, Z[I].P}; }
	}
	while (!Offen.empty())
	{
		const auto [M, P] = Offen.top(); Offen.pop(); if (M >= Best) break; if (M > D[static_cast<size_t>(P)]) continue;
		if (const float E = M + Ende[static_cast<size_t>(P)]; E < Best) { Best = E; BestP = P; BestZ = Zuletzt[static_cast<size_t>(P)]; bDirekt = false; }
		for (const FKante& K : N.K[static_cast<size_t>(P)])
		{
			if (!bWagen && (K.bSchnell || N.Ausfahrt[static_cast<size_t>(K.Nach)] >= 0) && Hoch < 4.f) continue;
			const float L = M + K.Kosten; if (L < D[static_cast<size_t>(K.Nach)] - .001f) { D[static_cast<size_t>(K.Nach)] = L; Vater[static_cast<size_t>(K.Nach)] = P; Schnell[static_cast<size_t>(K.Nach)] = K.bSchnell; Offen.push({L, K.Nach}); }
		}
	}
	if (!bDirekt)
	{
		if (BestP < 0) { W.P.clear(); return W; }
		std::vector<int> Kette; for (int P = BestP; P >= 0; P = Vater[static_cast<size_t>(P)]) Kette.push_back(P);
		std::reverse(Kette.begin(), Kette.end()); W.P = {A[static_cast<size_t>(Los[static_cast<size_t>(Kette[0])])].P}; float M = 0.f; bool bOben = false;
		for (const int P : Kette)
		{
			const FPoint X = N.P[static_cast<size_t>(P)]; const float L = Weite(W.P.back(), X); M += L; if (Schnell[static_cast<size_t>(P)]) { W.Autobahn += L; bOben = true; }
			if (const int R = N.Ausfahrt[static_cast<size_t>(P)]; R >= 0 && W.Ausfahrt.empty() && (bOben || W.P.size() == 1)) { W.Ausfahrt = ring::Bahnen()[static_cast<size_t>(R)].Name; W.Bis = bOben ? M : 0.f; }
			if (L > .05f) W.P.push_back(X);
		}
		W.P.push_back(Z[static_cast<size_t>(BestZ)].P);
	}
	for (size_t I = 1; I < W.P.size(); ++I) W.Meter += Weite(W.P[I - 1], W.P[I]);
	return W;
}
std::vector<FPfeil> Pfeile(const std::vector<FPoint>& Weg, size_t Viele)
{
	constexpr float kPfeil = 3.f, kRund = 8.f, kAnfang = 6.f; std::vector<FPfeil> Aus; std::vector<float> S(Weg.size(), 0.f);
	for (size_t I = 1; I < Weg.size(); ++I) S[I] = S[I - 1] + std::hypot(Weg[I].X - Weg[I - 1].X, Weg[I].Y - Weg[I - 1].Y);
	const float Ganz = S.empty() ? 0.f : S.back(); if (Ganz < kAnfang * 2.f) return Aus;
	const auto Bei = [&](float X) { X = std::clamp(X, 0.f, Ganz); size_t I = 1; while (I + 1 < S.size() && S[I] < X) ++I; const float L = S[I] - S[I - 1], T = L > .001f ? (X - S[I - 1]) / L : 0.f; return FPoint{Weg[I - 1].X + (Weg[I].X - Weg[I - 1].X) * T, Weg[I - 1].Y + (Weg[I].Y - Weg[I - 1].Y) * T}; };
	// Mittelt den Weg ueber ein Stueck davor und dahinter: gerade Strecken bleiben genau, aus Ecken werden Boegen
	const auto Rund = [&](float X)
	{
		const float W = std::max(1.f, std::min({kRund, X, Ganz - X})); FPoint M{0.f, 0.f}; constexpr int N = 16; for (int I = 0; I < N; ++I) { const FPoint Q = Bei(X + W * ((static_cast<float>(I) + .5f) / static_cast<float>(N) * 2.f - 1.f)); M.X += Q.X / static_cast<float>(N); M.Y += Q.Y / static_cast<float>(N); }
		const FPoint A = Bei(X - W), B = Bei(X + W); const float L = std::hypot(B.X - A.X, B.Y - A.Y); return FPfeil{M, L > .01f ? FPoint{(B.X - A.X) / L, (B.Y - A.Y) / L} : FPoint{0.f, 0.f}};
	};
	// Nummern zaehlen vom Ziel: jede dritte liegt immer, die anderen nur in der Kurve
	for (int K = static_cast<int>((Ganz - kAnfang) / kPfeil); K >= 2 && Aus.size() < Viele; --K)
	{
		const float X = Ganz - static_cast<float>(K) * kPfeil; const FPfeil F = Rund(X); if (F.V.X == 0.f && F.V.Y == 0.f) continue;
		if (K % 3 != 0) { const FPfeil V = Rund(X - 2.f), N = Rund(X + 2.f); if (V.V.X * N.V.X + V.V.Y * N.V.Y > .995f) continue; }
		Aus.push_back(F);
	}
	return Aus;
}
}
