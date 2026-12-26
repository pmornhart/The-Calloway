#include "CallowayBruecke.h"
#include <algorithm>
#include <cmath>

namespace calloway::bruecke
{
namespace
{
	constexpr float kGrad = 57.2957795f, kPi = 3.14159265f, kPlanY = 80.f; // Querstrasse aus Asphalt, die im Westen auf die Uferstrasse stoesst
	/** Steigung an festen Stellen, dazwischen gleichmaessig. Die vorletzte Stelle ergibt sich aus der Hoehe des Wendeplatzes. */
	struct FStelle { float S, Steil, Hoch; };
	const std::vector<FStelle>& Verlauf()
	{
		static const std::vector<FStelle> V = []
		{
			std::vector<FStelle> P{{kAnfang, 0, 0}, {kAnfang + 30, kSteil, 0}, {270, kSteil, 0}, {kTurm1, .03f, 0}, {kTurm2, -.03f, 0}, {790, -kSteil, 0}};
			const auto Weiter = [](const FStelle& A, FStelle& B) { B.Hoch = A.Hoch + (B.S - A.S) * (A.Steil + B.Steil) * .5f; };
			for (size_t I = 1; I < P.size(); ++I) Weiter(P[I - 1], P[I]);
			const float Rest = P.back().Hoch - kKopfHoch - 15.f * kSteil, Ab = P.back().S + Rest / kSteil; P.push_back({Ab, -kSteil, 0}); Weiter(P[P.size() - 2], P.back()); P.push_back({Ab + 30, 0, 0}); Weiter(P[P.size() - 2], P.back());
			return P;
		}();
		return V;
	}
	/** Um die Insel: ein Bogen nach rechts hinaus, dann der grosse Kreis linksherum, dann ein Bogen zurueck in die Spur. Alle drei beruehren sich ohne Knick. */
	constexpr float kKreis = 14.f, kAus = 14.f, kHier = 26.f; float Winkel() { return std::acos((kFahrspur + kAus) / (kKreis + kAus)); } float Tor() { return (kKreis + kAus) * std::sin(Winkel()); }
}

const FAchse& Achse()
{
	static const FAchse A = [] { const FLage L = Biegung({-static_cast<float>(kCellsX) * kCellMeters * .5f, kPlanY}); const float W = (L.Dreh + 180.f) / kGrad; return FAchse{L.Ort, {std::cos(W), std::sin(W)}, {-std::sin(W), std::cos(W)}, L.Dreh + 180.f}; }();
	return A;
}
FPoint Punkt(float S, float Q) { const FAchse& A = Achse(); return {A.Ort.X + A.Vor.X * S + A.Rechts.X * Q, A.Ort.Y + A.Vor.Y * S + A.Rechts.Y * Q}; }
void Auf(FPoint W, float& S, float& Q) { const FAchse& A = Achse(); const float X = W.X - A.Ort.X, Y = W.Y - A.Ort.Y; S = X * A.Vor.X + Y * A.Vor.Y; Q = X * A.Rechts.X + Y * A.Rechts.Y; }
float Steigung(float S)
{
	const std::vector<FStelle>& V = Verlauf(); if (S <= V.front().S || S >= V.back().S) return 0.f;
	for (size_t I = 1; I < V.size(); ++I) if (S < V[I].S) return V[I - 1].Steil + (V[I].Steil - V[I - 1].Steil) * (S - V[I - 1].S) / (V[I].S - V[I - 1].S);
	return 0.f;
}
float Hoehe(float S)
{
	const std::vector<FStelle>& V = Verlauf(); if (S <= V.front().S) return 0.f;
	for (size_t I = 1; I < V.size(); ++I) if (S < V[I].S) return V[I - 1].Hoch + (S - V[I - 1].S) * (V[I - 1].Steil + Steigung(S)) * .5f;
	return V.back().Hoch;
}
bool Boden(FPoint W, float& Hoch)
{
	float S, Q; Auf(W, S, Q); Q = std::fabs(Q); if (S < kAnfang || S > kEnde || Q > (S < kKopf ? kHalb : kKopfHalb)) return false;
	const bool bInsel = std::hypot(S - kInselS, Q) < kInsel; Hoch = Hoehe(S) + ((S < kKopf && Q > kFahrbahn) || bInsel ? kBord : 0.f); return true;
}
bool ImWeg(FPoint W, float Rand) { float S, Q; Auf(W, S, Q); return S > -20.f && S < kEnde && std::fabs(Q) < kHalb + Rand; }
float Seil(float S)
{
	const float Unten = Hoehe((kTurm1 + kTurm2) * .5f) + 3.2f;
	if (S >= kTurm1 && S <= kTurm2) { const float T = (S - kTurm1) / (kTurm2 - kTurm1) * 2.f - 1.f; return Unten + (kTurmHoch - Unten) * T * T; }
	const float Fest = S < kTurm1 ? 64.f : kKopf - 8.f, Am = S < kTurm1 ? kTurm1 : kTurm2, T = (S - Fest) / (Am - Fest); if (T < 0.f || T > 1.f) return 0.f;
	const float Fuss = Hoehe(Fest) + 1.4f; return Fuss + (kTurmHoch - Fuss) * T - 22.f * T * (1.f - T); // haengt leicht durch
}

std::vector<FFlaeche> Netz(ENetz Welches)
{
	std::vector<FFlaeche> Alle; const FAchse& X = Achse(); const float Halle = kAnfang + 49.f; // bis hier steht die Rampe auf dem Boden, danach auf Pfeilern
	struct FEcke { float S, Q, Z; };
	const auto Setze = [&](FEcke A, FEcke B, FEcke C, FEcke D, float NS, float NQ, float NZ, float Art)
	{
		FFlaeche F{}; const FEcke E[4] = {A, B, C, D}; for (int I = 0; I < 4; ++I) { const FPoint P = Punkt(E[I].S, E[I].Q); F.P[I][0] = P.X * 100.f; F.P[I][1] = P.Y * 100.f; F.P[I][2] = E[I].Z * 100.f; F.Uv[I][0] = E[I].Q; F.Uv[I][1] = E[I].S; }
		const float L = std::sqrt(NS * NS + NQ * NQ + NZ * NZ); F.N[0] = (X.Vor.X * NS + X.Rechts.X * NQ) / L; F.N[1] = (X.Vor.Y * NS + X.Rechts.Y * NQ) / L; F.N[2] = NZ / L; F.A[0] = Art; F.Farbe[0] = F.Farbe[1] = F.Farbe[2] = 1.f; Alle.push_back(F);
	};
	std::vector<float> Reihe; for (float S = kAnfang; S < kKopf - 1.f; S += 4.f) Reihe.push_back(S);
	Reihe.push_back(kKopf);
	for (size_t I = 0; I + 1 < Reihe.size(); ++I)
	{
		const float S0 = Reihe[I], S1 = Reihe[I + 1], Z0 = Hoehe(S0), Z1 = Hoehe(S1), G = -(Z1 - Z0) / (S1 - S0); const bool bRampe = S1 <= Halle;
		if (Welches == ENetz::Fahrbahn)
		{
			Setze({S0, -kFahrbahn, Z0}, {S1, -kFahrbahn, Z1}, {S1, kFahrbahn, Z1}, {S0, kFahrbahn, Z0}, G, 0.f, 1.f, 0.f);
			for (const float K : {-1.f, 1.f}) { Setze({S0, K * kFahrbahn, Z0 + kBord}, {S1, K * kFahrbahn, Z1 + kBord}, {S1, K * kHalb, Z1 + kBord}, {S0, K * kHalb, Z0 + kBord}, G, 0.f, 1.f, 1.f); Setze({S0, K * kFahrbahn, Z0}, {S1, K * kFahrbahn, Z1}, {S1, K * kFahrbahn, Z1 + kBord}, {S0, K * kFahrbahn, Z0 + kBord}, 0.f, -K, 0.f, 3.f); }
			if (I == 0) for (const float K : {-1.f, 1.f}) Setze({S0, K * kFahrbahn, Z0}, {S0, K * kHalb, Z0}, {S0, K * kHalb, Z0 + kBord}, {S0, K * kFahrbahn, Z0 + kBord}, -1.f, 0.f, 0.f, 3.f);
		}
		else if (Welches == ENetz::Stahl && !bRampe)
		{
			for (const float K : {-1.f, 1.f}) { Setze({S0, K * kHalb, Z0 + kBord}, {S1, K * kHalb, Z1 + kBord}, {S1, K * kHalb, Z1 - 2.2f}, {S0, K * kHalb, Z0 - 2.2f}, 0.f, K, 0.f, 0.f); Setze({S0, K * (kHalb + .25f), Z0 - 2.f}, {S1, K * (kHalb + .25f), Z1 - 2.f}, {S1, K * (kHalb + .25f), Z1 - 2.4f}, {S0, K * (kHalb + .25f), Z0 - 2.4f}, 0.f, K, 0.f, 0.f); Setze({S0, K * kHalb, Z0 - 2.f}, {S1, K * kHalb, Z1 - 2.f}, {S1, K * (kHalb + .25f), Z1 - 2.f}, {S0, K * (kHalb + .25f), Z0 - 2.f}, 0.f, 0.f, 1.f, 0.f); }
			Setze({S0, -kHalb - .25f, Z0 - 2.4f}, {S1, -kHalb - .25f, Z1 - 2.4f}, {S1, kHalb + .25f, Z1 - 2.4f}, {S0, kHalb + .25f, Z0 - 2.4f}, 0.f, 0.f, -1.f, 0.f);
		}
		else if (Welches == ENetz::Beton && bRampe) for (const float K : {-1.f, 1.f}) Setze({S0, K * kHalb, Z0 + kBord}, {S1, K * kHalb, Z1 + kBord}, {S1, K * kHalb, -5.f}, {S0, K * kHalb, -5.f}, 0.f, K, 0.f, 0.f);
		if (Welches == ENetz::Beton && bRampe && Reihe[I + 2] > Halle) Setze({S1, -kHalb, Z1}, {S1, kHalb, Z1}, {S1, kHalb, -5.f}, {S1, -kHalb, -5.f}, 1.f, 0.f, 0.f, 0.f);
	}
	if (Welches == ENetz::Fahrbahn)
	{
		const float Z = kKopfHoch, M = kInselS; Setze({kKopf, -kKopfHalb, Z}, {kEnde, -kKopfHalb, Z}, {kEnde, kKopfHalb, Z}, {kKopf, kKopfHalb, Z}, 0.f, 0.f, 1.f, 2.f);
		for (int I = 0; I < 24; ++I) { const float A = static_cast<float>(I) * kPi / 12.f, B = A + kPi / 12.f, SA = M + std::cos(A) * kInsel, QA = std::sin(A) * kInsel, SB = M + std::cos(B) * kInsel, QB = std::sin(B) * kInsel; Setze({M, 0.f, Z + kBord}, {SA, QA, Z + kBord}, {SB, QB, Z + kBord}, {M, 0.f, Z + kBord}, 0.f, 0.f, 1.f, 3.f); Setze({SA, QA, Z}, {SB, QB, Z}, {SB, QB, Z + kBord}, {SA, QA, Z + kBord}, std::cos(A), std::sin(A), 0.f, 3.f); }
	}
	return Alle;
}

namespace
{
	/** Ruft fuer jedes Stueck Gelaender auf: von S0, Q0 nach S1, Q1, unten auf Z0 und Z1. */
	template <class T> void Zaunstuecke(T Stueck)
	{
		for (const float K : {-1.f, 1.f})
		{
			for (float S = kAnfang + 1.f; S < kKopf - .5f; S += 10.f) { const float E = std::min(S + 10.f, kKopf); Stueck(S, K * (kHalb - .2f), E, K * (kHalb - .2f), Hoehe(S) + kBord, Hoehe(E) + kBord); }
			for (float Q = kHalb; Q < kKopfHalb - 1.f; Q += 9.f) Stueck(kKopf + .2f, K * Q, kKopf + .2f, K * std::min(Q + 9.f, kKopfHalb - .2f), kKopfHoch, kKopfHoch);
			// An den Leitern bleibt eine Luecke
			float S = kKopf + .2f; for (const float L : {kKopf + 14.f, kKopf + 58.f, kEnde - 4.f}) { for (float A = S; A < L - 1.f; A += 10.f) Stueck(A, K * (kKopfHalb - .2f), std::min(A + 10.f, L - .7f), K * (kKopfHalb - .2f), kKopfHoch, kKopfHoch); S = L + .7f; }
		}
	}
}
std::vector<FTeil> Gelaender()
{
	std::vector<FTeil> T; const float Dreh = Achse().Dreh; Zaunstuecke([&](float S0, float Q0, float S1, float Q1, float Z0, float Z1)
	{
		const float Lang = std::hypot(S1 - S0, Q1 - Q0), Neig = std::atan2(Z1 - Z0, Lang) * kGrad, W = Dreh + std::atan2(Q1 - Q0, S1 - S0) * kGrad; const FPoint M = Punkt((S0 + S1) * .5f, (Q0 + Q1) * .5f); const float Z = (Z0 + Z1) * .5f;
		for (const float H : {.34f, .67f, 1.f}) T.push_back({ETeil::Stahl, M.X * 100.f, M.Y * 100.f, (Z + H) * 100.f, Lang * 100.f + 4.f, H > .9f ? 11.f : 5.f, H > .9f ? 7.f : 5.f, 2, W, Neig});
		const int N = std::max(1, static_cast<int>(Lang / 2.4f)); for (int I = 0; I < N; ++I) { const float A = (static_cast<float>(I) + .5f) / static_cast<float>(N); const FPoint P = Punkt(S0 + (S1 - S0) * A, Q0 + (Q1 - Q0) * A); T.push_back({ETeil::Stahl, P.X * 100.f, P.Y * 100.f, (Z0 + (Z1 - Z0) * A) * 100.f, 7.f, 7.f, 101.f, 2, W, 0.f}); }
	});
	return T;
}
std::vector<FTeil> Sperren()
{
	std::vector<FTeil> T; const float Dreh = Achse().Dreh; Zaunstuecke([&](float S0, float Q0, float S1, float Q1, float Z0, float Z1)
	{
		const float Lang = std::hypot(S1 - S0, Q1 - Q0); const FPoint M = Punkt((S0 + S1) * .5f, (Q0 + Q1) * .5f); T.push_back({ETeil::Stahl, M.X * 100.f, M.Y * 100.f, ((Z0 + Z1) * .5f - .4f) * 100.f, Lang * 100.f + 6.f, 26.f, (kGelaender + .4f) * 100.f, 0, Dreh + std::atan2(Q1 - Q0, S1 - S0) * kGrad, std::atan2(Z1 - Z0, Lang) * kGrad});
	});
	return T;
}

std::vector<FLaterne> Laternen()
{
	std::vector<FLaterne> L; for (float S = kLaternen; S < kKopf - 6.f; S += kLaternen) for (const int K : {-1, 1}) L.push_back({S, K}); return L;
}

std::vector<FTeil> Bauteile()
{
	std::vector<FTeil> T; const float Dreh = Achse().Dreh;
	// Laengs, quer, unten und Groessen in Metern
	const auto Setze = [&](ETeil F, float S, float Q, float Z, float L, float B, float H, float Neig = 0.f, int Art = 0) { const FPoint P = Punkt(S, Q); T.push_back({F, P.X * 100.f, P.Y * 100.f, Z * 100.f, L * 100.f, B * 100.f, H * 100.f, Art, Dreh, Neig}); };
	const auto Stab = [&](float S0, float Z0, float S1, float Z1, float Q, float Dick) { const float Lang = std::hypot(S1 - S0, Z1 - Z0); Setze(ETeil::Rohr, (S0 + S1) * .5f, Q, (Z0 + Z1 - Lang) * .5f, Dick, Dick, Lang, std::atan2(Z1 - Z0, S1 - S0) * kGrad - 90.f); };
	// Pylone: zwei Beine, die nach oben schmaler werden, auf breiten Fuessen im Wasser, dazwischen Riegel mit Kreuzen
	for (const float P : {kTurm1, kTurm2})
	{
		const float Deck = Hoehe(P); Setze(ETeil::Beton, P, 0.f, -9.f, 13.f, 34.f, 8.2f); Setze(ETeil::Beton, P, 0.f, -.8f, 10.f, 31.f, 1.6f);
		for (const float K : {-1.f, 1.f})
		{
			const float Q = K * 13.4f; Setze(ETeil::Stahl, P, Q, .8f, 5.4f, 3.6f, Deck - .8f); Setze(ETeil::Stahl, P, Q, Deck, 4.6f, 3.2f, 28.f); Setze(ETeil::Stahl, P, Q, Deck + 28.f, 3.9f, 2.9f, kTurmHoch - Deck - 28.f);
			Setze(ETeil::Stahl, P, Q, Deck + 27.6f, 5.2f, 3.9f, .8f); Setze(ETeil::Stahl, P, Q, kTurmHoch, 5.6f, 4.2f, 1.2f); Setze(ETeil::Stahl, P, Q, kTurmHoch + 1.2f, 3.2f, 2.4f, 1.6f); Setze(ETeil::Rotlicht, P, Q, kTurmHoch + 3.f, 1.3f, 1.3f, 1.3f);
		}
		Setze(ETeil::Stahl, P, 0.f, Deck - 4.6f, 4.2f, 24.f, 2.2f); // unter der Fahrbahn
		for (const float Z : {16.f, 34.f}) { Setze(ETeil::Stahl, P, 0.f, Deck + Z, 3.2f, 24.f, 2.6f); Setze(ETeil::Stahl, P, 0.f, Deck + Z - .5f, 3.7f, 24.f, .5f); }
		Setze(ETeil::Stahl, P, 0.f, kTurmHoch - 5.f, 3.4f, 24.f, 4.4f); Setze(ETeil::Stahl, P, 0.f, kTurmHoch - 6.f, 4.f, 24.f, .6f);
		// Stufen in den Ecken unter den Riegeln, daraus wird ein Bogen
		for (const float Z : {Deck + 15.5f, Deck + 33.5f, kTurmHoch - 6.f}) for (const float K : {-1.f, 1.f}) for (int I = 0; I < 3; ++I) Setze(ETeil::Stahl, P, K * (11.2f - static_cast<float>(I) * 1.5f), Z - (3.6f - static_cast<float>(I) * 1.2f), 2.4f, 1.5f, 3.6f - static_cast<float>(I) * 1.2f);
	}
	// Pfeiler der Vorlandbruecken: zwei Stuetzen auf einem Block, oben ein Balken
	const auto Pfeiler = [&](float S)
	{
		const float H = Hoehe(S) - 2.3f; Setze(ETeil::Beton, S, 0.f, -9.f, 5.f, 21.f, 6.4f); if (H < 1.6f) { Setze(ETeil::Beton, S, 0.f, -3.f, 2.2f, 19.f, H + 3.f); return; }
		for (const float K : {-1.f, 1.f}) Setze(ETeil::Beton, S, K * 6.8f, -3.f, 2.2f, 2.8f, H + 3.f - 1.5f);
		Setze(ETeil::Beton, S, 0.f, H - 1.5f, 2.8f, 20.4f, 1.5f);
	};
	for (float S = 90.f; S < kTurm1 - 20.f; S += 40.f) Pfeiler(S);
	for (float S = kTurm2 + 40.f; S < kKopf - 12.f; S += 40.f) Pfeiler(S);
	// Tragseile mit Haengern und Lichterkette. Die Haenger fassen am Rand der Fahrbahn an.
	const auto Kette = [&](float A, float B, int N)
	{
		for (int I = 0; I < N; ++I)
		{
			const float S0 = A + (B - A) * static_cast<float>(I) / static_cast<float>(N), S1 = A + (B - A) * static_cast<float>(I + 1) / static_cast<float>(N), Z0 = Seil(S0), Z1 = Seil(S1);
			for (const float K : {-1.f, 1.f})
			{
				Stab(S0, Z0, S1, Z1, K * kSeilQuer, .62f); const float D = Hoehe(S1); if (Z1 > D + 1.6f && I + 1 < N) Stab(S1, D - .6f, S1, Z1, K * kSeilQuer, .13f);
				if (I % 2 == 0) Setze(ETeil::Lampe, S1, K * kSeilQuer, Z1 + .35f, .42f, .42f, .42f, 0.f, 1);
			}
		}
	};
	Kette(64.f, kTurm1, 26); Kette(kTurm1, kTurm2, 40); Kette(kTurm2, kKopf - 8.f, 27);
	for (const float K : {-1.f, 1.f}) { Setze(ETeil::Beton, 61.f, K * 12.6f, -6.f, 11.f, 3.f, Hoehe(64.f) + 8.6f); Setze(ETeil::Beton, kKopf - 7.f, K * 12.6f, -9.f, 11.f, 3.f, kKopfHoch + 11.8f); } // dort sind die Seile verankert
	// Wendeplatz: Kaimauer rundum, Insel mit Blumenbeet und Mast
	Setze(ETeil::Beton, kInselS, 0.f, -9.f, kEnde - kKopf, kKopfHalb * 2.f, 9.f + kKopfHoch - .3f); Setze(ETeil::Rohr, kInselS, 0.f, kKopfHoch, .5f, .5f, 17.f); Setze(ETeil::Lampe, kInselS, 0.f, kKopfHoch + 17.f, 1.1f, 1.1f, 1.1f, 0.f, 1);
	// Hinten geht es nicht weiter: Betonteile und rotweisse Baken mit Blinklichtern, dahinter Baugeraet
	const float Z = kKopfHoch, Zu = kEnde - 5.f; for (float Q = -kKopfHalb + 2.f; Q <= kKopfHalb - 1.f; Q += 4.f) { Setze(ETeil::Beton, Zu, Q, Z, .7f, 3.7f, 1.f); Setze(ETeil::Holz, Zu + 2.2f, Q, Z, .16f, 3.9f, 2.9f); Setze(ETeil::Stahl, Zu + 2.f, Q - 1.95f, Z, .18f, .18f, 3.1f, 0.f, 1); if (std::fabs(Q) < 14.f) Setze(ETeil::Rotlicht, Zu - .1f, Q + 1.6f, Z + 1.95f, .28f, .28f, .28f); }
	for (const float Q : {-9.f, -3.f, 3.f, 9.f}) { Setze(ETeil::Bake, Zu - .6f, Q, Z + 1.05f, .12f, 5.2f, .38f); Setze(ETeil::Bake, Zu - .6f, Q, Z + 1.62f, .12f, 5.2f, .38f); for (const float K : {-2.3f, 2.3f}) Setze(ETeil::Stahl, Zu - .6f, Q + K, Z, .14f, .14f, 2.f, 0.f, 1); }
	return T;
}

float Runde() { static const float R = 2.f * (kInselS - Tor() - kHier) + 2.f * Winkel() * kAus + (kPi + 2.f * Winkel()) * kKreis + kPi * kFahrspur; return R; }
FFahrt Fahrt(float Weg)
{
	const float A = Winkel(), Lang = kInselS - Tor() - kHier, B1 = A * kAus, B2 = (kPi + 2.f * A) * kKreis, R = Runde(); Weg = std::fmod(std::fmod(Weg, R) + R, R);
	float S, Q, D, Bis = 0.f; const float Um = Lang + 2.f * B1 + B2; // Bis: Strecke zur naechsten engen Stelle
	if (Weg < Lang) { S = kHier + Weg; Q = kFahrspur; D = 0.f; Bis = std::min(Lang - Weg, Weg); }
	else if (Weg < Lang + B1) { D = (Weg - Lang) / kAus; S = kInselS - Tor() + std::sin(D) * kAus; Q = kFahrspur + kAus * (1.f - std::cos(D)); }
	else if (Weg < Lang + B1 + B2) { D = A - (Weg - Lang - B1) / kKreis; S = kInselS - std::sin(D) * kKreis; Q = std::cos(D) * kKreis; }
	else if (Weg < Um) { const float W = (Um - Weg) / kAus; D = kPi - W; S = kInselS - Tor() + std::sin(W) * kAus; Q = -kFahrspur - kAus * (1.f - std::cos(W)); }
	else if (Weg < Um + Lang) { const float W = Weg - Um; S = kInselS - Tor() - W; Q = -kFahrspur; D = kPi; Bis = std::min(Lang - W, W); }
	else { const float W = (Weg - Um - Lang) / kFahrspur; S = kHier - std::sin(W) * kFahrspur; Q = -std::cos(W) * kFahrspur; D = kPi - W; }
	return {Punkt(S, Q), Hoehe(S), D * kGrad + Achse().Dreh, Steigung(S) * std::cos(D), std::min(14.f, std::sqrt(4.5f * 4.5f + 4.4f * Bis))};
}
}
