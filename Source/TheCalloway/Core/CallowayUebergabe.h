// Von Hand zu Hand: Beide greifen zu, erst dann laesst der eine los. Dazu der Griff in den Mantel, aus dem kleine Dinge kommen und in den sie wieder verschwinden.
// Nichts taucht einfach auf. Ohne Unreal, geprueft in Tests/figur.cpp. Raum der Figur: vorn +Y, links +X, oben +Z, in Zentimetern.
#pragma once
#include "CallowayGriff.h"

namespace calloway::griff
{
/** Treffpunkt zwischen zwei Leuten, im Raum dessen, der gerade greift. Achse zeigt vom Gebenden zum Nehmenden. */
struct FTreff { V Ort, Achse; bool bGeber = true, bSchirm = false; double Weit = 11.; }; // Weit: Abstand der beiden Haende am Gegenstand
/** Ab hier gehoert es dem anderen, und so lange dauert alles. */
constexpr double kWechsel = 1.45, kUebergabe = 2.7;
/** Wie weit die Hand schon dort ist: Der Gebende haelt es hin, der andere greift zu, beide halten kurz gemeinsam, dann laesst der erste los. */
inline double TreffMenge(bool bGeber, double T) { return bGeber ? Glatt(T / .85) * (1 - Glatt((T - 1.60) / .75)) : Glatt((T - .35) / .85) * (1 - Glatt((T - 1.70) / .95)); }
/** Fuehrt die rechte Hand zum Treffpunkt. Zurueck kommt, wo der Gegenstand liegt, waehrend beide ihn halten. */
template <class TSkelett> FLast Uebergib(TSkelett& S, const FTreff& X, double T)
{
	const V Oben{0, 0, 1}, R{-1, 0, 0}; const Arm A{true}; const double M = TreffMenge(X.bGeber, T); const V Zu = X.bGeber ? X.Achse : X.Achse * -1.; FLast L; V Griff, F, N;
	if (X.bSchirm) { Griff = X.Ort + Oben * (X.bGeber ? 0. : X.Weit); F = Eins(Quer(Zu + R * -.35, Oben)); N = A.Flaeche(F, Oben); L.Ort = X.Ort; L.Vorn = X.Achse; }
	else { Griff = X.Ort + X.Achse * (X.bGeber ? -.5 * X.Weit : .5 * X.Weit); F = Eins(Zu + Oben * .06); N = Quer(Oben * .9 - R * .42, F); L.Ort = X.Ort - X.Achse * (.5 * X.Weit); L.Vorn = X.Achse; }
	if (M <= 0) return L;
	const V Gelenk1 = X.bSchirm ? Griff - F * 7.8 - N * 2.6 : Griff - F * 12. - N * 2.6;
	// Reicht der Arm nicht, beugt er sich vor. Er schaut hin.
	const double Arm1 = Lang(S.Ort(Unterarm) - S.Ort(Oberarm)) + Lang(S.Ort(Hand) - S.Ort(Unterarm));
	for (int I = 0; I < 3; ++I) { const double Fehlt = std::clamp((Lang(Gelenk1 - S.Ort(Oberarm)) - .90 * Arm1) / 48., 0., .22); S.Drehe(Bauch, Um(R, .55 * Fehlt * M)); S.Drehe(Brust, Um(R, .55 * Fehlt * M) * Um(Oben, .22 * Fehlt * M)); S.Drehe(Hals, Um(R, -.8 * Fehlt * M)); }
	S.Drehe(Hals, Um(R, .07 * M)); S.Drehe(Kopf, Um(R, .13 * M));
	ArmZu(S, A, Gelenk1, R * .55 - Oben - V{0, 1, 0} * .3, F, X.bSchirm ? Oben : Daumen(A, F, N), M);
	const double Fest = X.bSchirm ? .86 : .30, Auf = X.bGeber ? Glatt((T - kWechsel - .05) / .20) : 1 - Glatt((T - 1.10) / .25); Finger(S, A, Fest - (Fest - .10) * Auf, Fest - (Fest - .06) * Auf, M); return L;
}
/** Zeit, in der etwas Kleines aus dem Mantel in die Hand kommt. Rueckwaerts abgespielt steckt er es ein. */
constexpr double kMantel = 1.0, kMantelSicht = .34, kBuchZeit = 2.0;
/** Hand unter das linke Revers und wieder heraus. Die Hand liegt danach dort, wo sie ohne diesen Griff auch waere. */
template <class TSkelett> void Mantel(TSkelett& S, double T, double Dauer = kMantel)
{
	const double M = Glatt(T / .28) * (1 - Glatt((T - .62) / (Dauer - .62))); if (M <= 0) return;
	const V R{-1, 0, 0}, Vorn{0, 1, 0}, Oben{0, 0, 1}; const double Mass = Miss(S).Mass, Raus = Glatt((T - .36) / .34); const V Rumpf = (S.Ort(Oberarm) + S.Ort(OberarmL)) * .5;
	const V Tasche = Rumpf + (R * 3.5 + Vorn * 19.5 - Oben * 19.) * Mass, Vor = Rumpf + (R * 15. + Vorn * 31. - Oben * 22.) * Mass, Quer0 = Eins(R * -.93 - Vorn * .22 + Oben * .06), F = Eins(Misch(Quer0, Eins(Vorn * .8 - R * .5), Raus));
	S.Drehe(Hals, Um(R, .08 * M)); S.Drehe(Kopf, Um(R, .14 * M));
	ArmZu(S, {true}, Misch(Tasche, Vor, Raus), Misch(R * .95 - Oben * .55 + Vorn * .25, R * .85 - Oben * .6 - Vorn * .4, Raus), F, Quer(Oben + R * .12, F), M); Finger(S, {true}, .18 + .14 * Glatt((T - .24) / .10), .18, M);
}
/** Wie ein Gegenstand in den Fingern der rechten Hand liegt. Weit > 0: am anderen Ende gefasst, wie nach einer Uebergabe. */
template <class TSkelett> FLast InHand(const TSkelett& S, double Weit = 0.)
{
	V F, N; const V M = Handmitte(S, {true}, F, N); FLast L; L.Ort = M + F * (4. + Weit); L.Vorn = Weit > 0. ? F * -1. : F; L.Oben = N; return L;
}
/** Notizbuch: aus dem Mantel, auf die linke Hand, aufgeschlagen, gelesen. T laeuft von 0 bis kBuchZeit und zum Einstecken wieder zurueck. Auf: 0 zugeklappt, 1 offen. */
struct FBuch { FLast Lage; double Auf = 0.; };
template <class TSkelett> FBuch Notizbuch(TSkelett& S, double T, double Zeit, bool bSchreibt, double Hoeher = 0.)
{
	FBuch E; const double M = Glatt((T - .62) / .62); FLast Auf1; if (M > 0) Auf1 = Notiere(S, M, Zeit, bSchreibt, Hoeher); else if (T <= 0) return E;
	Mantel(S, T, 1.5); const FLast In = InHand(S); const double Liegt = Glatt((T - .85) / .50); E.Lage.Ort = Misch(In.Ort, Auf1.Ort, Liegt) + V{0, 0, 1} * (3. * std::sin(3.14159 * Liegt));
	E.Lage.Vorn = Eins(Misch(In.Vorn, Auf1.Vorn, Liegt)); E.Lage.Oben = Quer(Misch(In.Oben, Auf1.Oben, Liegt), E.Lage.Vorn); E.Auf = Glatt((T - 1.38) / .55); return E;
}
}
