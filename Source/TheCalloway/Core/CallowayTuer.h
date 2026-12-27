// Drehtueren von Laeden und Haeusern: Man drueckt sie auf, sie weichen vor einem weg, danach zieht ein Tuerschliesser sie sanft zu.
// Ohne Unreal, geprueft in Tests/tuer_test.cpp.
#pragma once
#include <algorithm>
#include <cmath>

namespace calloway::tuer
{
constexpr double kWeit = 1.48;   // 85 Grad, weiter schluege der Fluegel an die Laibung
constexpr double kKoerper = 26., kBauch = 21., kArm = 44.; // halbe Schulterbreite, Koerper nach vorn, Hand vor dem Koerper (cm)
constexpr double kGriffHoch = 112., kGriffAb = 8.4, kGriffVor = 8.2; // Stange: Hoehe, Abstand vom freien Rand, Abstand vom Blatt

/** Ein Mensch, vom Fluegel aus gesehen. U: laengs des geschlossenen Fluegels ab der Angel. V: quer dazu, plus ist drinnen. TU, TV: Tempo in cm/s. */
struct FGeher { double U = 0, V = 0, TU = 0, TV = 0; };
/** Ein Fluegel. Winkel in Bogenmass, plus geht nach innen auf. */
struct FBlatt { double Winkel = 0, Tempo = 0; bool bGing = false, bFiel = false; };

/** So weit muss der Fluegel offen sein, damit dieser Mensch in Richtung R (1 hinein, -1 hinaus) durchpasst. bHand: solange er die Hand daran hat. */
inline double Platz(const FGeher& G, double Breit, double R)
{
	const double S = G.V * R, T = G.TV * R; if (G.U < -kKoerper || G.U > Breit + kKoerper) return 0;
	double W = 0;
	// Die Hand drueckt voraus. Wer nur davorsteht, macht nichts auf.
	if (T > 14. || std::abs(S) < 30.) { const double H = S + kArm + std::clamp(T, 0., 500.) * .13; if (H > 0 && S < 46.) W = std::atan2(H, std::max(G.U, Breit * .62)); }
	// Der Koerper: Die Ecke, die der Angel am naechsten ist, muss vorbei
	const double K = S + kBauch, Innen = std::max(G.U - kKoerper, 5.); if (K > 0 && std::hypot(S - kBauch, Innen) < Breit + 4. && S - kBauch < Breit) W = std::max(W, std::atan2(K, Innen));
	return std::min(W, kWeit);
}
/** Ein Bild weiter. bZu: abgeschlossen. */
inline void Weiter(FBlatt& B, const FGeher* Leute, int Zahl, double Breit, double Dt, bool bZu)
{
	Dt = std::clamp(Dt, 0., .05); B.bGing = B.bFiel = false; const bool bWarZu = B.Winkel == 0; double R = B.Winkel > 0 ? 1 : -1; bool bKommt = true;
	if (std::abs(B.Winkel) < .05)
	{	// Geschlossen: Wer zuerst kommt, bestimmt die Richtung. Sie geht immer von ihm weg.
		double Nah = 1e9; bKommt = false; for (int I = 0; I < Zahl; ++I) for (const double Q : {1., -1.}) if (const double S = Leute[I].V * Q; S < 24. && Platz(Leute[I], Breit, Q) > 0 && std::abs(S) < Nah && (Leute[I].TV * Q > 0 || S < 0)) { Nah = std::abs(S); R = Q; bKommt = true; }
	}
	double Soll = 0; bool bHalt = false;
	if (!bZu && bKommt) for (int I = 0; I < Zahl; ++I)
	{
		const FGeher& G = Leute[I]; Soll = std::max(Soll, Platz(G, Breit, R));
		// Steht jemand auf der Seite, zu der sie aufgeht, haelt er sie fest, bis er durch ist
		if (G.U > -kKoerper && G.U < Breit + kKoerper && G.V * R > 0 && G.V * R < Breit + 30. && G.TV * R < 0) bHalt = true;
	}
	double W = B.Winkel * R, T = B.Tempo * R;
	if (bHalt && W > .5) Soll = std::max(Soll, std::min(kWeit, W + .8 * Dt * 4));
	if (Soll > W)
	{
		const double Will = std::min(8., (Soll - W) * 15. + .25); T += std::clamp(Will - T, -70. * Dt, 70. * Dt); W = std::min(W + std::max(T, 0.) * Dt, kWeit);
		if (W >= Soll) T = std::min(T, 1.6);
	}
	else if (W > 0)
	{	// Schwung laeuft aus, dann zieht der Schliesser: erst zuegig, unter 15 Grad langsam, zum Schluss rastet das Schloss ein
		const double Will = W > .30 ? -.95 : W > .05 ? -.38 - .57 * std::pow((W - .05) / .25, 2) : -.55; T += std::clamp(Will - T, -(T > 0 ? 9. : 2.6) * Dt, 4. * Dt); W += T * Dt;
		if (W < Soll) { W = Soll; T = 0; } if (W >= kWeit) { W = kWeit; T = std::min(T, 0.); }
		if (W <= 0) { W = T = 0; B.bFiel = true; }
	}
	else T = 0;
	B.Winkel = W * R; B.Tempo = T * R; if (W == 0) B.Winkel = B.Tempo = 0; B.bGing = bWarZu && W > 0;
}
/** Wo die Hand aufliegt: an der Stange, auf der Seite, von der gedrueckt wird. Vor zeigt in den Fluegel hinein. */
struct FGriff { double U = 0, V = 0, VorU = 0, VorV = 1; bool bDa = false; };
inline FGriff Hand(const FBlatt& B, const FGeher& G, double Breit)
{
	FGriff H; const double R = B.Winkel != 0 ? (B.Winkel > 0 ? 1. : -1.) : (G.V < 0 ? 1. : -1.), S = G.V * R, C = std::cos(B.Winkel), N = std::sin(B.Winkel);
	H.VorU = -N * R; H.VorV = C * R; H.U = C * (Breit - kGriffAb) - H.VorU * kGriffVor; H.V = N * (Breit - kGriffAb) - H.VorV * kGriffVor;
	const double DU = H.U - G.U, DV = (H.V - G.V) * R; H.bDa = S > -118. && S < 34. && G.TV * R > 14. && DV > 6. && std::abs(DU) < 52. && std::hypot(DU, DV) < 112. && G.U > -10. && G.U < Breit + 45.; return H;
}
/** So schnell geht man hoechstens durch eine Tuer. Abstand V zur Tuerlinie, Seit zur Mitte der Oeffnung. */
inline double Tempo(double Seit, double V, double Halb, double Sonst) { return std::abs(Seit) > Halb + 10. || std::abs(V) > 150. ? Sonst : std::min(Sonst, 185. + std::max(0., std::abs(V) - 60.) * 2.4); }
}
