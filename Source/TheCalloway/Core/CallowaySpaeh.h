// Beobachten: was Posten sehen und hoeren, wie ihr Verdacht steigt und wieder faellt, und wann die Zeit zaehlt. Ohne Unreal, siehe Tests/spaeh_test.cpp.
#pragma once
#include <algorithm>
#include <cmath>

namespace calloway::spaeh
{
/** So weit faellt ihnen ein Mensch auf (m), stehend und geduckt. Halbes Blickfeld in Grad: bis Scharf sehen sie alles, bis Rand immer weniger. */
constexpr double Weite = 23., WeiteGeduckt = 10., Scharf = 35., Rand = 65.;
/** Von so weit weg kann er zusehen, naeher als Nah zaehlt es nur, solange ihn keiner entdeckt hat (m). */
constexpr double Fern = 60., Nah = 10.;
/** So lange suchen sie hoechstens, danach winken sie ab und achten eine Weile auf nichts (s). */
constexpr double Geduld = 7., Ruhe = 9.;

/** Ein Posten sieht zu Lucian: Abstand, Winkel zwischen Blickrichtung und Lucian, nichts im Weg? */
struct FBlick { double Meter = 999, Winkel = 180; bool bFrei = false; };
/** Was Lucian gerade tut. Tempo in m/s. bLaut: Schuss oder Unfall. */
struct FTun { bool bGeduckt = false, bWagen = false, bLaut = false; double Tempo = 0; };

/** Anteil der Verdachtsanzeige je Sekunde, den ein Posten durch Hinsehen dazugibt. */
inline double Sieht(const FBlick& B, const FTun& T)
{
	const double Reich = T.bGeduckt || T.bWagen ? WeiteGeduckt : Weite, W = std::abs(B.Winkel); if (!B.bFrei || B.Meter >= Reich || W >= Rand) return 0;
	return .95 * std::pow(1 - B.Meter / Reich, 1.5) * std::clamp((Rand - W) / (Rand - Scharf), 0., 1.);
}
/** Dasselbe durch Hinhoeren, auch von hinten. Geduckt ist er leise. */
inline double Hoert(const FBlick& B, const FTun& T)
{
	if (T.bLaut && B.Meter < Fern) return 2.;
	if (T.bGeduckt) return 0;
	const double Reich = T.bWagen ? 9. : T.Tempo > 3.2 ? 9. : T.Tempo > .8 ? 3.5 : 0.; return B.Meter < Reich ? .5 * (1 - B.Meter / Reich) : 0;
}
inline double Reiz(const FBlick& B, const FTun& T) { return std::max(Sieht(B, T), Hoert(B, T)); }

enum EStufe { Ruhig, Gehoert, Gleich, Entdeckt };
struct FVerdacht
{
	double Wert = 0, Still = 9, Sucht = 0, Schonung = 0; bool bEntdeckt = false;
	/** true genau in dem Moment, in dem sie ihn bemerken. */
	bool Weiter(double Sekunden, double Staerke)
	{
		if (Schonung > 0) { Schonung -= Sekunden; Staerke = 0; }
		if (Staerke > 1e-6) { Wert = std::min(1., Wert + Staerke * Sekunden); Still = 0; }
		else if ((Still += Sekunden) > .7) Wert = std::max(0., Wert - .3 * Sekunden);
		if (!bEntdeckt) { if (Wert < 1) return false; bEntdeckt = true; Sucht = 0; return true; }
		if ((Sucht += Sekunden) > Geduld && Schonung <= 0) Schonung = Ruhe;
		if (Wert < .35) bEntdeckt = false;
		return false;
	}
	EStufe Stufe() const { return bEntdeckt ? Entdeckt : Wert >= .55 ? Gleich : Wert >= .12 ? Gehoert : Ruhig; }
};
/** Laeuft die Zeit? Zwischen 10 und 60 m immer, das war schon so. Naeher dran nur, solange sie ihn nicht entdeckt haben. */
inline bool Zaehlt(double Meter, bool bEntdeckt) { return Meter >= 0 && Meter <= Fern && (Meter >= Nah || !bEntdeckt); }
/** Balken „herausgefunden“: folgt der wahren Zeit, steht still, solange sie nach ihm suchen, und holt danach zuegig auf. */
inline double Balken(double Jetzt, double Wahr, bool bEntdeckt, double Sekunden) { return Wahr < Jetzt ? Wahr : bEntdeckt ? Jetzt : std::min(Wahr, Jetzt + .3 * Sekunden); }
}
