// Haltungen, die ueber die Laufanimation gelegt werden: Telefon, Waffe, Faustschlag, Winken. Ohne Unreal, geprueft von Tests/figur.cpp.
// Masse in cm. Raum wie im Unreal-Skelett: rechts = -X, vorn = +Y, oben = +Z.
#pragma once
#include <algorithm>
#include <cmath>

namespace calloway::griff
{
struct V { double X = 0, Y = 0, Z = 0; };
inline V operator+(V A, V B) { return {A.X + B.X, A.Y + B.Y, A.Z + B.Z}; }
inline V operator-(V A, V B) { return {A.X - B.X, A.Y - B.Y, A.Z - B.Z}; }
inline V operator*(V A, double S) { return {A.X * S, A.Y * S, A.Z * S}; }
inline double Punkt(V A, V B) { return A.X * B.X + A.Y * B.Y + A.Z * B.Z; }
inline V Kreuz(V A, V B) { return {A.Y * B.Z - A.Z * B.Y, A.Z * B.X - A.X * B.Z, A.X * B.Y - A.Y * B.X}; }
inline double Lang(V A) { return std::sqrt(Punkt(A, A)); }
inline V Eins(V A) { const double L = Lang(A); return L > 1e-9 ? A * (1. / L) : V{0, 0, 1}; }
inline V Quer(V A, V Achse) { return Eins(A - Achse * Punkt(A, Achse)); }
inline V Misch(V A, V B, double T) { return A + (B - A) * T; }

struct Q { double X = 0, Y = 0, Z = 0, W = 1; };
inline Q operator*(Q A, Q B) { return {A.W * B.X + A.X * B.W + A.Y * B.Z - A.Z * B.Y, A.W * B.Y - A.X * B.Z + A.Y * B.W + A.Z * B.X, A.W * B.Z + A.X * B.Y - A.Y * B.X + A.Z * B.W, A.W * B.W - A.X * B.X - A.Y * B.Y - A.Z * B.Z}; }
inline Q Zurueck(Q A) { return {-A.X, -A.Y, -A.Z, A.W}; }
inline V Dreh(Q R, V P) { const V U{R.X, R.Y, R.Z}, T = Kreuz(U, P) * 2.; return P + T * R.W + Kreuz(U, T); }
inline Q Um(V Achse, double Winkel) { const V A = Eins(Achse) * std::sin(Winkel / 2); return {A.X, A.Y, A.Z, std::cos(Winkel / 2)}; }
/** Kuerzeste Drehung von A nach B, davon der Anteil Teil. */
inline Q Von(V A, V B, double Teil = 1.)
{
	A = Eins(A); B = Eins(B); V Achse = Kreuz(A, B); const double S = Lang(Achse), C = Punkt(A, B);
	if (S < 1e-7) { if (C > 0) return {}; Achse = Kreuz(A, std::abs(A.Z) < .9 ? V{0, 0, 1} : V{1, 0, 0}); }
	return Um(Achse, std::atan2(S, C) * Teil);
}
/** Drehung, die das Achsenpaar (A1, A2) auf (B1, B2) legt. A2 und B2 stehen senkrecht auf A1 und B1. */
inline Q Paar(V A1, V A2, V B1, V B2)
{
	const Q Erst = Von(A1, B1); const V Ist = Dreh(Erst, A2);
	return Um(B1, std::atan2(Punkt(Kreuz(Ist, B2), Eins(B1)), Punkt(Ist, B2))) * Erst;
}
inline Q Anteil(Q R, double Teil) { if (R.W < 0) R = {-R.X, -R.Y, -R.Z, -R.W}; const V A{R.X, R.Y, R.Z}; const double S = Lang(A); return S < 1e-9 ? Q{} : Um(A, 2 * std::atan2(S, R.W) * Teil); }

enum EKnochen { Hals, Kopf, Oberarm, Unterarm, Hand, Daumen1, Daumen2, Daumen3, Zeige1, Zeige2, Zeige3, Mittel1, Mittel2, Mittel3, Ring1, Ring2, Ring3, Klein1, Klein2, Klein3,
	OberarmL, UnterarmL, HandL, DaumenL1, DaumenL2, DaumenL3, ZeigeL1, ZeigeL2, ZeigeL3, MittelL1, MittelL2, MittelL3, RingL1, RingL2, RingL3, KleinL1, KleinL2, KleinL3, Brust, Anzahl };
inline const char* const Namen[Anzahl] = {"neck_01", "head", "upperarm_r", "lowerarm_r", "hand_r", "thumb_01_r", "thumb_02_r", "thumb_03_r", "index_01_r", "index_02_r", "index_03_r", "middle_01_r", "middle_02_r", "middle_03_r", "ring_01_r", "ring_02_r", "ring_03_r", "pinky_01_r", "pinky_02_r", "pinky_03_r",
	"upperarm_l", "lowerarm_l", "hand_l", "thumb_01_l", "thumb_02_l", "thumb_03_l", "index_01_l", "index_02_l", "index_03_l", "middle_01_l", "middle_02_l", "middle_03_l", "ring_01_l", "ring_02_l", "ring_03_l", "pinky_01_l", "pinky_02_l", "pinky_03_l", "spine_03"};

/** Lage des Telefons: Mitte, Oben zeigt zur Oberkante, Schirm zeigt vom Bildschirm weg zum Betrachter. */
struct Telefon { V Mitte, Oben, Schirm; };

/**
 * Hebt das Telefon. Menge 0 = Arm wie in der Animation, 1 = ganz oben. Ohr 0 = vor dem Gesicht, 1 = am Ohr.
 * Skelett: V Ort(EKnochen) und void Drehe(EKnochen, Q), das den Knochen samt allem, was daran haengt, um seinen Ursprung dreht.
 */
template <class TSkelett> Telefon Greife(TSkelett& S, double Menge, double Ohr)
{
	const V Rechts{-1, 0, 0}, Vorn{0, 1, 0}, Oben{0, 0, 1}; const double Pi = 3.14159265358979, Grad = Pi / 180;
	// Kopf: erst nach unten zum Bildschirm, am Ohr leicht zum Telefon geneigt
	const auto Neige = [&](double Vor, double Seit) { return Von(Oben, Oben * std::cos(Vor) + Vorn * std::sin(Vor), Menge) * Von(Oben, Oben * std::cos(Seit) + Rechts * std::sin(Seit), Menge); };
	const Q H1 = Neige(9 * Grad * (1 - Ohr), 2 * Grad * Ohr), H2 = Neige(17 * Grad * (1 - Ohr), 4 * Grad * Ohr), H = H2 * H1;
	S.Drehe(Hals, H1); S.Drehe(Kopf, H2); const V K = S.Ort(Kopf); const auto AmKopf = [&](V P) { return Dreh(H, P); };

	// Wo das Telefon hin soll
	const V VorMitte = K + Rechts * 6.5 + Vorn * 31 - Oben * 15, Auge = K + AmKopf(Vorn * 9 + Oben * 8), VorN = Eins(Auge - VorMitte), VorU = Quer(Oben, VorN);
	const V OhrU = Eins(AmKopf(Rechts * .06 - Vorn * .50 + Oben * .86)), OhrN = Quer(AmKopf(Rechts * -.95 - Vorn * .26), OhrU), OhrMitte = K + AmKopf(Rechts * 9.3 + Vorn * 1.5 + Oben * 6.5) - OhrU * 5.2;
	const V N = Eins(Misch(VorN, OhrN, Ohr)), U = Quer(Misch(VorU, OhrU, Ohr), N), E = Kreuz(U, N); // E: weg vom Daumen, dorthin zeigen die Finger
	const V Mitte = Misch(VorMitte, OhrMitte, Ohr) + Rechts * (7 * std::sin(Pi * Ohr));

	// Hand dahinter: Knoechel knapp unter der Mitte, Handballen an der Daumenkante
	const V F = Eins(E * (.70 - .20 * Ohr) + U * (.66 + .20 * Ohr) + N * (.10 - .16 * Ohr)), T = Quer(U * .7 - E * .7, F);
	const V Knoechel = Mitte - E * (1.3 + .5 * Ohr) - U * (2.4 + 1.9 * Ohr) - N * 1.9; const V Gelenk = Knoechel - F * Lang(S.Ort(Mittel1) - S.Ort(Hand));

	// Arm: zwei Knochen, Ellbogen unten und etwas aussen
	const V Schulter = S.Ort(Oberarm), Ell0 = S.Ort(Unterarm), Hand0 = S.Ort(Hand); const double A = Lang(Ell0 - Schulter), B = Lang(Hand0 - Ell0);
	const V Ziel = Misch(Hand0, Gelenk, Menge); const V D = Eins(Ziel - Schulter); const double L = std::clamp(Lang(Ziel - Schulter), std::abs(A - B) + 1., (A + B) * .998);
	const V Weg = Eins(Hand0 - Schulter), Pol0 = Ell0 - Schulter - Weg * Punkt(Ell0 - Schulter, Weg), Pol1 = Rechts * (.40 + .45 * Ohr) - Vorn * (.25 - .50 * Ohr) - Oben * (1 + .4 * Ohr);
	const V Pol = Quer(Misch(Lang(Pol0) > .5 ? Eins(Pol0) : Eins(Pol1), Eins(Pol1), Menge), D); const double C = std::clamp((A * A + L * L - B * B) / (2 * A * L), -1., 1.);
	const V Ell = Schulter + D * (A * C) + Pol * (A * std::sqrt(1 - C * C));
	S.Drehe(Oberarm, Von(S.Ort(Unterarm) - Schulter, Ell - Schulter)); S.Drehe(Unterarm, Von(S.Ort(Hand) - S.Ort(Unterarm), Ziel - Ell));

	// Hand ausrichten, der Unterarm dreht sich mit, damit das Handgelenk nicht verwringt
	const auto Laengs = [&] { return Eins(S.Ort(Mittel1) - S.Ort(Hand)); }; const auto Quere = [&] { return Quer(S.Ort(Zeige1) - S.Ort(Klein1), Laengs()); };
	{
		const V Achse = Eins(S.Ort(Hand) - S.Ort(Unterarm)); const Q Ganz = Paar(Laengs(), Quere(), F, T); const double Roll = 2 * std::atan2(Ganz.X * Achse.X + Ganz.Y * Achse.Y + Ganz.Z * Achse.Z, Ganz.W);
		S.Drehe(Unterarm, Um(Achse, std::remainder(Roll, 2 * Pi) * .5 * Menge));
	}
	S.Drehe(Hand, Anteil(Paar(Laengs(), Quere(), F, T), Menge));
	const V F1 = Laengs(), T1 = Quere(), N1 = Kreuz(F1, T1), N0 = Kreuz(F, T); // N1: aus der Handflaeche heraus
	const auto Mit = [&](V P) { return F1 * Punkt(P, F) + T1 * Punkt(P, T) + N1 * Punkt(P, N0); };
	const Telefon Tel{S.Ort(Hand) + Mit(Mitte - Gelenk), Mit(U), Mit(N)}; const V EM = Mit(E);

	// Finger flach hinter dem Geraet, die Spitzen greifen um die Kante
	for (int I = 0; I < 4; ++I)
	{
		const auto B1 = static_cast<EKnochen>(Zeige1 + I * 3), B2 = static_cast<EKnochen>(B1 + 1), B3 = static_cast<EKnochen>(B1 + 2);
		const V Flach = Quer(Misch(Quer(S.Ort(B2) - S.Ort(B1), N1), F1, .5), N1); const auto Krumm = [&](double W) { return Flach * std::cos(W * Grad) + N1 * std::sin(W * Grad); };
		static const double Beuge[4][3] = {{-2, 12, 42}, {-3, 14, 58}, {-2, 18, 66}, {2, 26, 70}};
		S.Drehe(B1, Von(S.Ort(B2) - S.Ort(B1), Krumm(Beuge[I][0]), Menge)); const V Letzt = S.Ort(B3) - S.Ort(B2);
		S.Drehe(B2, Von(Letzt, Krumm(Beuge[I][1]), Menge)); S.Drehe(B3, Von(S.Ort(B3) - S.Ort(B2), Krumm(Beuge[I][2] - 12), Menge));
	}
	// Daumen: vor dem Gesicht ueber dem Bildschirm, am Ohr an der Kante
	const V Tipp = Misch(Tel.Mitte - EM * 1.6 + Tel.Oben * .2 + Tel.Schirm * 1.7, Tel.Mitte - EM * 4.4 + Tel.Oben * 1.6, Ohr);
	S.Drehe(Daumen1, Von(S.Ort(Daumen2) - S.Ort(Daumen1), Tipp - S.Ort(Daumen1), .45 * Menge)); S.Drehe(Daumen2, Von(S.Ort(Daumen3) - S.Ort(Daumen2), Tipp - S.Ort(Daumen2), .8 * Menge));
	S.Drehe(Daumen3, Von(S.Ort(Daumen3) - S.Ort(Daumen2), Tipp - S.Ort(Daumen3), .8 * Menge));
	return Tel;
}

/** Einer der beiden Arme. Knochen(Oberarm) ist rechts Oberarm und links OberarmL. */
struct Arm { bool bRechts = true; EKnochen Knochen(EKnochen K) const { return bRechts ? K : static_cast<EKnochen>(K - Oberarm + OberarmL); } V Aussen() const { return {bRechts ? -1. : 1., 0, 0}; } V Flaeche(V F, V T) const { return bRechts ? Kreuz(F, T) : Kreuz(T, F); } };

/** Bringt das Handgelenk nach Ziel, der Ellbogen zeigt nach Pol. F: wohin die Finger zeigen, T: wohin die Daumenseite zeigt. */
template <class TSkelett> void ArmZu(TSkelett& S, Arm A, V Ziel, V Pol, V F, V T, double Menge)
{
	const EKnochen Ober = A.Knochen(Oberarm), Unter = A.Knochen(Unterarm), Gelenk = A.Knochen(Hand), M1 = A.Knochen(Mittel1), Z1 = A.Knochen(Zeige1), K1 = A.Knochen(Klein1);
	const V Schulter = S.Ort(Ober), Ell0 = S.Ort(Unter), Hand0 = S.Ort(Gelenk); const double L1 = Lang(Ell0 - Schulter), L2 = Lang(Hand0 - Ell0);
	const V Hin = Misch(Hand0, Ziel, Menge), D = Eins(Hin - Schulter); const double L = std::clamp(Lang(Hin - Schulter), std::abs(L1 - L2) + 1., (L1 + L2) * .995);
	const V Weg = Eins(Hand0 - Schulter), Pol0 = Ell0 - Schulter - Weg * Punkt(Ell0 - Schulter, Weg);
	const V P = Quer(Misch(Lang(Pol0) > .5 ? Eins(Pol0) : Eins(Pol), Eins(Pol), Menge), D); const double C = std::clamp((L1 * L1 + L * L - L2 * L2) / (2 * L1 * L), -1., 1.);
	S.Drehe(Ober, Von(Ell0 - Schulter, D * C + P * std::sqrt(1 - C * C))); S.Drehe(Unter, Von(S.Ort(Gelenk) - S.Ort(Unter), Schulter + D * L - S.Ort(Unter)));
	F = Eins(F); T = Quer(T, F); const auto Laengs = [&] { return Eins(S.Ort(M1) - S.Ort(Gelenk)); }; const auto Quere = [&] { return Quer(S.Ort(Z1) - S.Ort(K1), Laengs()); };
	const V Achse = Eins(S.Ort(Gelenk) - S.Ort(Unter)); const Q Ganz = Paar(Laengs(), Quere(), F, T);
	S.Drehe(Unter, Um(Achse, std::remainder(2 * std::atan2(Ganz.X * Achse.X + Ganz.Y * Achse.Y + Ganz.Z * Achse.Z, Ganz.W), 6.28318530717958) * .5 * Menge));
	S.Drehe(Gelenk, Anteil(Paar(Laengs(), Quere(), F, T), Menge));
}
/** Kruemmt die Finger. Fest 1 = Faust, .8 = um einen Griff, 0 = gestreckt. Zeige: eigener Wert fuer den Zeigefinger. */
template <class TSkelett> void Finger(TSkelett& S, Arm A, double Fest, double Zeige, double Menge)
{
	const V F = Eins(S.Ort(A.Knochen(Mittel1)) - S.Ort(A.Knochen(Hand))), T = Quer(S.Ort(A.Knochen(Zeige1)) - S.Ort(A.Knochen(Klein1)), F), N = A.Flaeche(F, T); constexpr double Grad = 3.14159265358979 / 180;
	const auto Krumm = [&](double W) { return F * std::cos(W * Grad) + N * std::sin(W * Grad); };
	for (int I = 0; I < 4; ++I)
	{
		const EKnochen B1 = A.Knochen(static_cast<EKnochen>(Zeige1 + I * 3)), B2 = static_cast<EKnochen>(B1 + 1), B3 = static_cast<EKnochen>(B1 + 2); const double W = I == 0 ? Zeige : Fest;
		S.Drehe(B1, Von(S.Ort(B2) - S.Ort(B1), Krumm(68 * W), Menge)); const V Letzt = S.Ort(B3) - S.Ort(B2);
		S.Drehe(B2, Von(Letzt, Krumm(160 * W), Menge)); S.Drehe(B3, Von(S.Ort(B3) - S.Ort(B2), Krumm(215 * W), Menge));
	}
	const EKnochen D1 = A.Knochen(Daumen1), D2 = A.Knochen(Daumen2), D3 = A.Knochen(Daumen3); const V Tipp = S.Ort(A.Knochen(Zeige1)) + F * (1.5 - 1.5 * Fest) + N * (4.2 * Fest) - T * (2.2 * Fest);
	S.Drehe(D1, Von(S.Ort(D2) - S.Ort(D1), Tipp - S.Ort(D1), .4 * Menge)); S.Drehe(D2, Von(S.Ort(D3) - S.Ort(D2), Tipp - S.Ort(D2), .7 * Menge));
}

/** Lage der Waffe: Ort ist der Punkt ueber dem Griff am Abzug, Vorn zeigt aus dem Lauf. */
struct Waffe { V Ort, Vorn, Oben; };
/** Legt beidhaendig an. Richtung: wohin gezielt wird. Form wie im Spielkern, 2 bis 4 sind lange Waffen an der Schulter. */
template <class TSkelett> Waffe Ziele(TSkelett& S, double Menge, V Richtung, int Form)
{
	const V Oben{0, 0, 1}, R{-1, 0, 0}; const Arm Re{true}, Li{false}; const bool bLang = Form >= 2 && Form <= 4;
	// Der Oberkoerper dreht mit, aber nie weiter, als ein Mensch kann
	V Flach = Eins(V{Richtung.X, std::max(.35, Richtung.Y), 0}); const V D = Eins(Flach + Oben * std::clamp(Richtung.Z, -.7, .7)), Up = Quer(Oben, D), Seit = Kreuz(D, Up) * -1.;
	S.Drehe(Brust, Von({0, 1, 0}, Flach, .5 * Menge)); if (bLang) S.Drehe(Brust, Um(Oben, -.38 * Menge));
	S.Drehe(Kopf, Von({0, 1, 0}, D, .45 * Menge) * Um({0, 1, 0}, (bLang ? .20 : .06) * Menge));
	const V SR = S.Ort(Oberarm), SL = S.Ort(OberarmL), Mitte = (SR + SL) * .5;
	const V Ort = bLang ? SR + D * 30. - Seit * 5. + Up * 3. : Mitte + D * 47. + Seit * 5. + Up * 9., Griff = Ort - Up * 4.5; const double Ballen = Lang(S.Ort(Mittel1) - S.Ort(Hand));
	const V N = Seit * -1.; ArmZu(S, Re, Griff - D * (Ballen + .5) - N * 2.6, R * .8 - Oben, D - Up * .12, Up, Menge); Finger(S, Re, .72, .22, Menge);
	// Die Waffe folgt der Hand, auch wenn der Arm noch unterwegs ist
	const V F1 = Eins(S.Ort(Mittel1) - S.Ort(Hand)), T1 = Quer(S.Ort(Zeige1) - S.Ort(Klein1), F1), N1 = Kreuz(F1, T1); const V Vorn = Eins(F1 + T1 * .12), Hoch = Quer(T1, Vorn);
	const Waffe W{S.Ort(Hand) + Vorn * (Ballen + .5) + N1 * 2.6 + Hoch * 4.5, Vorn, Hoch};
	if (bLang)
	{
		const V Vorder = W.Ort + W.Vorn * (Form == 4 ? 39. : 40.) + W.Oben * .5, F = Eins(W.Vorn * .55 + Seit * .85), T = Kreuz(F, W.Oben);
		ArmZu(S, Li, Vorder - F * 6. - W.Oben * 3.2, Oben * -1. - R * .5, F, T, Menge); Finger(S, Li, .55, .55, Menge);
	}
	else { ArmZu(S, Li, W.Ort - W.Oben * 6.5 - W.Vorn * 6.2 - Seit * 5.2, Oben * -1. - R * .7, W.Vorn * .9 + Seit * .45, W.Oben, Menge); Finger(S, Li, .62, .62, Menge); }
	return W;
}

/** Faustschlag. Ablauf 0 bis 1: Deckung, Schlag, zurueck. */
template <class TSkelett> void Schlage(TSkelett& S, double Ablauf, bool bRechts)
{
	const auto Weich = [](double X) { X = std::clamp(X, 0., 1.); return X * X * (3 - 2 * X); };
	const double Menge = Weich(Ablauf / .16) * Weich((1 - Ablauf) / .30), Stoss = Weich((Ablauf - .16) / .20) * Weich((.86 - Ablauf) / .36);
	const V Vorn{0, 1, 0}, Oben{0, 0, 1}; const double Dreh1 = (bRechts ? 1. : -1.);
	S.Drehe(Brust, Um(Oben, Dreh1 * (.55 * Stoss - .22) * Menge) * Um({-1, 0, 0}, -.12 * Stoss * Menge)); const V K = S.Ort(Kopf);
	for (const bool bSeite : {true, false})
	{
		const Arm A{bSeite}; const double G = bSeite == bRechts ? Stoss : 0; const V Deckung = K + Vorn * 24. + A.Aussen() * 10. - Oben * 9., Treffer = K + Vorn * 66. + A.Aussen() * 1. - Oben * 4.;
		const V F = Eins(Misch(Eins(Vorn * .45 + Oben * .85 - A.Aussen() * .15), Vorn, G)), T = Misch(A.Aussen() * -.25 - Vorn * .7 + Oben * .5, A.Aussen() * -1., G);
		ArmZu(S, A, Misch(Deckung, Treffer, G), A.Aussen() * .7 - Oben, F, T, Menge); Finger(S, A, 1., 1., Menge);
	}
}
/** Freundlicher Gruss mit der rechten Hand. Zeit in Sekunden laesst die Hand wippen. */
template <class TSkelett> void Winke(TSkelett& S, double Menge, double Zeit)
{
	const V Vorn{0, 1, 0}, Oben{0, 0, 1}, R{-1, 0, 0}; const double W = .30 * std::sin(Zeit * 9.); const V F = Eins(Oben + R * (.12 + W) + Vorn * .10);
	S.Drehe(Kopf, Um(Vorn, .05 * Menge)); ArmZu(S, {true}, S.Ort(Oberarm) + R * (13. + 7. * W) + Vorn * 21. + Oben * 13., R * .7 - Oben * 1., F, Kreuz(Vorn, F), Menge); Finger(S, {true}, .10, .06, Menge);
}
}
