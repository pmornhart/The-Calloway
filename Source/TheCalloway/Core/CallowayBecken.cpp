#include "CallowayBecken.h"
#include "CallowayBruecke.h"
#include <algorithm>
#include <cmath>

namespace calloway::wasser
{
bool ImWasser(FPoint W)
{
	float S, Q; bruecke::Auf(W, S, Q); if (S > bruecke::kKopf && S < bruecke::kEnde && std::fabs(Q) < bruecke::kKopfHalb) return false;
	return !AnLand(W);
}
const std::vector<FLeiter>& Leitern()
{
	static const std::vector<FLeiter> Alle = []
	{
		std::vector<FLeiter> L; const std::vector<FPoint>& K = Kueste(); float Weg = 30.f;
		const auto Setze = [&L](FPoint Rand, FPoint Hin, float Hoch)
		{
			const FLeiter N{{Rand.X - Hin.X * .75f, Rand.Y - Hin.Y * .75f}, {Rand.X + Hin.X * 1.5f, Rand.Y + Hin.Y * 1.5f}, std::atan2(Hin.Y, Hin.X) * 57.2957795f, Hoch};
			if (!ImWasser(N.Wasser) || ImWasser(N.Land)) return false;
			L.push_back(N); return true;
		};
		for (size_t I = 0; I < K.size(); ++I)
		{
			const FPoint A = K[I], B = K[(I + 1) % K.size()]; const float D = std::hypot(B.X - A.X, B.Y - A.Y); Weg += D; if (Weg < 38.f || D < 2.f) continue;
			const FPoint M{(A.X + B.X) * .5f, (A.Y + B.Y) * .5f}; if (bruecke::ImWeg(M, 6.f)) continue;
			for (const float Seite : {1.f, -1.f}) if (Setze(M, {-(B.Y - A.Y) / D * Seite, (B.X - A.X) / D * Seite}, 0.f)) { Weg = 0.f; break; }
		}
		// Drueben am Wendeplatz an beiden Seiten und hinten
		const bruecke::FAchse& X = bruecke::Achse(); for (const float S : {bruecke::kKopf + 14.f, bruecke::kKopf + 58.f}) for (const float Q : {-1.f, 1.f}) Setze(bruecke::Punkt(S, Q * bruecke::kKopfHalb), {-X.Rechts.X * Q, -X.Rechts.Y * Q}, bruecke::kKopfHoch);
		return L;
	}();
	return Alle;
}
int Naechste(FPoint W, float* Weit)
{
	const std::vector<FLeiter>& L = Leitern(); int Best = -1; float Nah = 1.e9f; for (size_t I = 0; I < L.size(); ++I) { const float D = std::hypot(L[I].Wasser.X - W.X, L[I].Wasser.Y - W.Y); if (D < Nah) { Nah = D; Best = static_cast<int>(I); } }
	if (Weit) *Weit = Nah;
	return Best;
}
const std::vector<FStreif>& Landstreifen()
{
	static const std::vector<FStreif> Alle = []
	{
		constexpr float kReihe = 8.f, kStufe = 4.f; std::vector<FStreif> V; const std::vector<FPoint>& K = Kueste(); float X0 = 1.e9f, X1 = -1.e9f, Y0 = 1.e9f, Y1 = -1.e9f;
		for (const FPoint& P : K) { X0 = std::min(X0, P.X); X1 = std::max(X1, P.X); Y0 = std::min(Y0, P.Y); Y1 = std::max(Y1, P.Y); }
		// Je Reihe die Strecken, auf denen kein Stueck Ufer in die Reihe hineinragt
		for (float Y = Y0; Y < Y1; Y += kReihe)
		{
			std::vector<std::pair<float, float>> Zu; for (size_t I = 0; I < K.size(); ++I)
			{
				const FPoint A = K[I], B = K[(I + 1) % K.size()]; const float Unten = Y - .5f, Oben = Y + kReihe + .5f; if (std::max(A.Y, B.Y) < Unten || std::min(A.Y, B.Y) > Oben) continue;
				const auto Bei = [&](float H) { return std::fabs(B.Y - A.Y) < 1.e-4f ? A.X : A.X + (B.X - A.X) * std::clamp((H - A.Y) / (B.Y - A.Y), 0.f, 1.f); }; float P = Bei(Unten), Q = Bei(Oben); if (std::fabs(B.Y - A.Y) < 1.e-4f) { P = A.X; Q = B.X; }
				Zu.push_back({std::min(P, Q) - .5f, std::max(P, Q) + .5f});
			}
			std::sort(Zu.begin(), Zu.end()); float Ab = X0; const auto Setze = [&](float A, float B) { if (B - A > kStufe && AnLand({(A + B) * .5f, Y + kReihe * .5f})) V.push_back({A, Y, B, Y + kReihe}); };
			for (const auto& Z : Zu) { if (Z.first > Ab) Setze(Ab, Z.first); Ab = std::max(Ab, Z.second); }
			Setze(Ab, X1);
		}
		return V;
	}();
	return Alle;
}
std::vector<FStueck> Bruestung()
{
	std::vector<FStueck> V; const std::vector<FPoint>& K = Kueste(); constexpr float kLuecke = .9f;
	for (size_t I = 0; I < K.size(); ++I)
	{
		const FPoint A = K[I], B = K[(I + 1) % K.size()]; const float D = std::hypot(B.X - A.X, B.Y - A.Y); if (D < .1f) continue;
		std::vector<std::pair<float, float>> Offen; for (const FLeiter& L : Leitern())
		{
			if (L.Hoch > .1f) continue;
			const FPoint R{L.Wasser.X * (2.f / 3.f) + L.Land.X / 3.f, L.Wasser.Y * (2.f / 3.f) + L.Land.Y / 3.f}; const float T = ((R.X - A.X) * (B.X - A.X) + (R.Y - A.Y) * (B.Y - A.Y)) / D, Ab = std::fabs((R.X - A.X) * (B.Y - A.Y) - (R.Y - A.Y) * (B.X - A.X)) / D;
			if (Ab < .3f && T > 0.f && T < D) Offen.push_back({T - kLuecke, T + kLuecke});
		}
		std::sort(Offen.begin(), Offen.end()); float Ab = 0.f; const auto Setze = [&](float P, float Q)
		{
			const int N = std::max(1, static_cast<int>(std::ceil((Q - P) / 6.f))); for (int J = 0; J < N && Q - P > .3f; ++J) { const float U = (P + (Q - P) * static_cast<float>(J) / static_cast<float>(N)) / D, W = (P + (Q - P) * static_cast<float>(J + 1) / static_cast<float>(N)) / D; const FStueck S{{A.X + (B.X - A.X) * U, A.Y + (B.Y - A.Y) * U}, {A.X + (B.X - A.X) * W, A.Y + (B.Y - A.Y) * W}}; if (!bruecke::ImWeg({(S.Von.X + S.Bis.X) * .5f, (S.Von.Y + S.Bis.Y) * .5f}, 0.f)) V.push_back(S); }
		};
		for (const auto& O : Offen) { Setze(Ab, O.first); Ab = O.second; }
		Setze(Ab, D);
	}
	return V;
}
FSinken Sinken(float T)
{
	T = std::max(T, 0.f); const float Ein = std::exp(-T * 1.6f), Voll = std::clamp((T - kTreibt) / kSinkt, 0.f, 1.f), Glatt = Voll * Voll * (3.f - 2.f * Voll);
	const float Wippe = std::sin(T * 2.6f) * (.10f + .45f * Ein) * (1.f - Voll); // taucht ein, kommt hoch, schaukelt aus
	return {.45f + .35f * std::min(1.f, T / kTreibt) + Wippe + 7.f * Voll * Voll, -4.f * std::min(1.f, T / kTreibt) - 34.f * Glatt, 3.f * std::sin(T * 1.7f) * (1.f - Voll) + 9.f * Glatt, Voll >= 1.f};
}
FKlettern Klettern(float T)
{
	T = std::clamp(T / kKlettern, 0.f, 1.f); const float A = std::clamp(T / .72f, 0.f, 1.f), B = std::clamp((T - .60f) / .40f, 0.f, 1.f); return {B * B * (3.f - 2.f * B), A * A * (3.f - 2.f * A)}; // erst hoch, dann nach vorn
}
}
