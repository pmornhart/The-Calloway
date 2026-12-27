// Der gerufene Wagen: wo am Strassenrand Platz ist und auf welchem Weg ihn jemand vorfaehrt.
// Meter in der echten Stadt, ohne Unreal, geprueft in Tests/fluss_test.cpp.
#pragma once
#include "CallowayFluss.h"
#include <algorithm>
#include <cmath>
#include <cstddef>

namespace calloway::bringen
{
/** Plaetze am Rand alle sieben Meter, dazwischen stehen Baenke, Tonnen und Hydranten. An den Kreuzungen bleibt alles frei. */
constexpr float kTakt = 7.f;
struct FReihe { float Von = 0.f; int Zahl = 0; };
inline FReihe Reihe(int Strasse)
{
	const netz::FStrasse& G = netz::Strassen()[static_cast<size_t>(Strasse)]; if (G.Rang < 1 || G.Lang() < 26.f) return {};
	const auto Raum = [Strasse](int Knoten)
	{
		const std::vector<int>& Arme = netz::Knoten()[static_cast<size_t>(Knoten)].Arme;
		for (size_t A = 0; A < Arme.size(); ++A) if (Arme[A] == Strasse) return fluss::Ecke(Knoten, static_cast<int>(A)) + fluss::kLinie + 4.f;
		return 10.f;
	};
	const float Von = Raum(G.A), Bis = G.Lang() - Raum(G.B); if (Bis <= Von) return {};
	return {Von, std::min(static_cast<int>(std::floor((Bis - Von) / kTakt)) + 1, 120)};
}
/** So weit rechts der Mitte steht er: mit den Reifen am Bordstein, nie so weit auf dem Gehweg, dass er eine Bank beruehrt. */
inline float Quer(const netz::FStrasse& G)
{
	const float Rand = std::max(G.Halb - 1.1f, 0.f), Park = netz::Parkreihe(G); return Park > 0.f ? std::min(Park, G.Halb - .75f) : Rand;
}
/** S: Meter seit dem Anfang der Strasse. Fahrt: Strasse und Richtung, in die er schaut. */
struct FPlatz { fluss::FFahrt Fahrt; float S = 0.f, Q = 0.f; FPoint Ort, Vorn; bool Da() const { return Fahrt.Da(); } };
inline FPlatz Stelle(fluss::FFahrt F, float S, float Q)
{
	const netz::FStelle B = netz::Bei(netz::Strassen()[static_cast<size_t>(F.Strasse)], S); const float W = F.bVor ? 1.f : -1.f; const FPoint V{B.V.X * W, B.V.Y * W};
	return {F, S, Q, {B.P.X - V.Y * Q, B.P.Y + V.X * Q}, V};
}
/** Der Platz, der diesem Ort am naechsten liegt. Um: so viele Plaetze weiter in Fahrtrichtung. Da() ist falsch, wenn es dort keinen gibt. */
inline FPlatz Platz(FPoint Wo, int Um = 0)
{
	const netz::FNah N = netz::Nah(Wo, 6000.f, true); if (N.Strasse < 0) return {};
	const netz::FStrasse& G = netz::Strassen()[static_cast<size_t>(N.Strasse)]; const fluss::FFahrt F{N.Strasse, N.Q >= 0.f}; const FReihe R = Reihe(N.Strasse);
	if (R.Zahl < 1) { if (Um != 0) return {}; const float Rand = std::min(14.f, G.Lang() * .5f); return Stelle(F, std::clamp(N.S, Rand, G.Lang() - Rand), Quer(G)); }
	const int I = std::clamp(static_cast<int>(std::lround((N.S - R.Von) / kTakt)), 0, R.Zahl - 1) + (F.bVor ? Um : -Um); if (I < 0 || I >= R.Zahl) return {};
	return Stelle(F, R.Von + kTakt * static_cast<float>(I), Quer(G));
}
/** Auf den letzten Metern zieht er weich nach rechts an den Bordstein. */
constexpr float kEinlenken = 15.f;
/** Der Weg dorthin, rund Weit Meter lang, erst auf der Fahrspur, am Ende genau auf dem Platz. Leer: Dorthin fuehrt keine Spur. */
inline std::vector<FPoint> Weg(const FPlatz& Ziel, float Weit)
{
	if (!Ziel.Da() || !fluss::Faehrt(fluss::Auf(Ziel.Fahrt))) return {};
	const netz::FStrasse& G = fluss::Auf(Ziel.Fahrt); const float Lang = G.Lang(), Spur = fluss::Spur(G), Bis = Ziel.Fahrt.bVor ? Ziel.S : Lang - Ziel.S, Ecke = fluss::Ecke(Ziel.Fahrt.bVor ? G.A : G.B, fluss::Startarm(Ziel.Fahrt));
	if (Bis - Ecke < 9.f) return {}; // zu dicht hinter der Kreuzung, dort kaeme er quer an
	// Von hinten nach vorn: erst die Strassen sammeln, ueber die er kommt, moeglichst geradeaus
	std::vector<fluss::FFahrt> Kette{Ziel.Fahrt}; float Rest = Weit - (Bis - Ecke);
	for (int Runde = 0; Runde < 30 && Rest > 0.f; ++Runde)
	{
		const fluss::FFahrt Nach = Kette.back(); const int Knoten = Nach.bVor ? fluss::Auf(Nach).A : fluss::Auf(Nach).B; const netz::FStelle Hin = netz::Bei(fluss::Auf(Nach), Nach.bVor ? 0.f : fluss::Auf(Nach).Lang());
		fluss::FFahrt Best; float Gerade = -.4f; // nie aus einer Kehre heraus
		for (const int I : netz::Knoten()[static_cast<size_t>(Knoten)].Arme)
		{
			const netz::FStrasse& H = netz::Strassen()[static_cast<size_t>(I)]; if (I == Nach.Strasse || !fluss::Faehrt(H) || H.A == H.B) continue;
			const fluss::FFahrt V{I, H.B == Knoten}; if (std::find(Kette.begin(), Kette.end(), V) != Kette.end()) continue;
			const netz::FStelle An = netz::Bei(H, V.bVor ? H.Lang() : 0.f); const float D = (An.V.X * Hin.V.X + An.V.Y * Hin.V.Y) * (V.bVor == Nach.bVor ? 1.f : -1.f); if (D > Gerade) { Gerade = D; Best = V; }
		}
		if (!Best.Da()) break;
		Kette.push_back(Best); Rest -= fluss::Auf(Best).Lang();
	}
	std::vector<FPoint> W; std::reverse(Kette.begin(), Kette.end()); const float Kurz = Rest < 0.f ? -Rest : 0.f; // so viel vom Anfang faellt weg
	for (size_t I = 0; I + 1 < Kette.size(); ++I)
	{
		const std::vector<FPoint> A = fluss::Spurweg(Kette[I], I == 0 ? std::min(Kurz, fluss::Auf(Kette[0]).Lang() - fluss::Ecke(fluss::Ziel(Kette[0]), fluss::Zielarm(Kette[0])) - 2.f) : 0.f), B = fluss::Bogen(Kette[I], Kette[I + 1]); W.insert(W.end(), A.begin(), A.end()); W.insert(W.end(), B.begin(), B.end());
	}
	const float Ab = std::min(Kette.size() == 1 ? std::max(Ecke, Ecke + Kurz) : Ecke, Bis); const int N = std::max(2, static_cast<int>((Bis - Ab) / 1.5f));
	for (int I = 0; I <= N; ++I)
	{
		const float S = Ab + (Bis - Ab) * static_cast<float>(I) / static_cast<float>(N), Lenk = std::min(kEinlenken, std::max(1.f, Bis - Ab)), T = std::clamp(1.f - (Bis - S) / Lenk, 0.f, 1.f), U = T * T * (3.f - 2.f * T);
		const FPlatz P = Stelle(Ziel.Fahrt, Ziel.Fahrt.bVor ? S : Lang - S, Spur + (Ziel.Q - Spur) * U); if (!W.empty() && std::hypot(P.Ort.X - W.back().X, P.Ort.Y - W.back().Y) < .3f && I < N) continue; W.push_back(P.Ort);
	}
	// Sehr kurze Strassen zwischen zwei Ecken: Punkte, die ein Stueck zurueckfuehren wuerden, fallen weg. Der Platz selbst bleibt.
	for (int Runde = 0; Runde < 60; ++Runde)
	{
		size_t Weg0 = 0; for (size_t I = 1; I + 1 < W.size() && Weg0 == 0; ++I)
		{
			const FPoint A{W[I].X - W[I - 1].X, W[I].Y - W[I - 1].Y}, B{W[I + 1].X - W[I].X, W[I + 1].Y - W[I].Y}; const float L = std::hypot(A.X, A.Y) * std::hypot(B.X, B.Y);
			if (L < 1e-4f || (A.X * B.X + A.Y * B.Y) / L < .62f) Weg0 = I;
		}
		if (Weg0 == 0) break;
		W.erase(W.begin() + static_cast<std::ptrdiff_t>(Weg0));
	}
	return W;
}
/** Tempo in cm/s, Rest: cm bis zum Ziel oder bis zu dem, was im Weg steht. Bremst sanft und rollt die letzten Zentimeter aus. */
inline double Tempo(double Rest) { return Rest <= 2. ? 0. : std::clamp(std::sqrt(2. * 260. * Rest), 25., 1150.); }
}
