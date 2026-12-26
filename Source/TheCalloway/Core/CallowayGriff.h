// Haltungen, die ueber die Laufanimation gelegt werden: Telefon, Waffe, Faustschlag, Winken. Ohne Unreal, geprueft von Tests/figur.cpp.
// Masse in cm. Raum wie im Unreal-Skelett: rechts = -X, vorn = +Y, oben = +Z.
#pragma once
#include <algorithm>
#include <cmath>

namespace calloway::griff
{
inline double Zwischen(double A, double B, double T) { return A + (B - A) * T; }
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
	OberarmL, UnterarmL, HandL, DaumenL1, DaumenL2, DaumenL3, ZeigeL1, ZeigeL2, ZeigeL3, MittelL1, MittelL2, MittelL3, RingL1, RingL2, RingL3, KleinL1, KleinL2, KleinL3, Brust,
	Becken, Bauch, Schluessel, SchluesselL, Schenkel, Wade, Fuss, Zehen, SchenkelL, WadeL, FussL, ZehenL, Anzahl };
inline const char* const Namen[Anzahl] = {"neck_01", "head", "upperarm_r", "lowerarm_r", "hand_r", "thumb_01_r", "thumb_02_r", "thumb_03_r", "index_01_r", "index_02_r", "index_03_r", "middle_01_r", "middle_02_r", "middle_03_r", "ring_01_r", "ring_02_r", "ring_03_r", "pinky_01_r", "pinky_02_r", "pinky_03_r",
	"upperarm_l", "lowerarm_l", "hand_l", "thumb_01_l", "thumb_02_l", "thumb_03_l", "index_01_l", "index_02_l", "index_03_l", "middle_01_l", "middle_02_l", "middle_03_l", "ring_01_l", "ring_02_l", "ring_03_l", "pinky_01_l", "pinky_02_l", "pinky_03_l", "spine_03",
	"pelvis", "spine_01", "clavicle_r", "clavicle_l", "thigh_r", "calf_r", "foot_r", "ball_r", "thigh_l", "calf_l", "foot_l", "ball_l"};

/** Einer der beiden Arme. Knochen(Oberarm) ist rechts Oberarm und links OberarmL. */
struct Arm { bool bRechts = true; EKnochen Knochen(EKnochen K) const { return bRechts ? K : static_cast<EKnochen>(K - Oberarm + OberarmL); } V Aussen() const { return {bRechts ? -1. : 1., 0, 0}; } V Flaeche(V F, V T) const { return bRechts ? Kreuz(F, T) : Kreuz(T, F); } };

/** Zwei Knochen von Anfang nach Ende: wo das Gelenk dazwischen liegt, wenn es nach Pol zeigt. */
inline V Knick(V Anfang, V Ende, V Pol, double L1, double L2)
{
	const V D = Eins(Ende - Anfang); const double L = std::clamp(Lang(Ende - Anfang), std::abs(L1 - L2) + 1., (L1 + L2) * .995), C = std::clamp((L1 * L1 + L * L - L2 * L2) / (2 * L1 * L), -1., 1.);
	return Anfang + D * (L1 * C) + Quer(Pol, D) * (L1 * std::sqrt(1 - C * C));
}
/**
 * Fester Koerper aus echten Massen der Figuren: Rumpf mit Jacke und Kopf. Nichts darf hindurchgreifen.
 * Tiefe() ist negativ, wenn ein Punkt darin steckt.
 */
struct Leib
{
	V Unten, Hoch1; Q DrehU, DrehO, DrehK; V KopfM; double Halb = 18, Tief = 14.5, Mass = 1;
	V Zum(V P, double& T, V& Lokal) const
	{
		const V A = Hoch1 - Unten; T = std::clamp(Punkt(P - Unten, A) / Punkt(A, A), -.10, 1.06); const Q R = Anteil(DrehO * Zurueck(DrehU), std::clamp(T, 0., 1.)) * DrehU;
		Lokal = Dreh(Zurueck(R), P - Unten - A * T); Lokal.Y -= 2.6 * Mass; Lokal.Z = 0; return Lokal;
	}
	double Rumpf(V P) const
	{
		double T; V L; Zum(P, T, L); const double Eng = T > .78 ? 1 - .62 * std::min(1., (T - .78) / .28) : 1, A = Halb * Eng, B = Tief * (T > .78 ? 1 - .45 * std::min(1., (T - .78) / .28) : 1);
		const double K = std::sqrt(L.X * L.X / (A * A) + L.Y * L.Y / (B * B)); if (K < 1e-6) return -B; return (K - 1) * K / std::sqrt(L.X * L.X / (A * A * A * A) + L.Y * L.Y / (B * B * B * B));
	}
	double KopfAb(V P) const { const V L = Dreh(Zurueck(DrehK), P - KopfM); const V H{8.6 * Mass, 11.5 * Mass, 11.5 * Mass}; const double K = Lang({L.X / H.X, L.Y / H.Y, L.Z / H.Z}); return (K - 1) * H.X; }
	double Tiefe(V P) const { return std::min(Rumpf(P), KopfAb(P)); }
	/** Schiebt einen Punkt so weit nach aussen, dass er Rand cm Platz hat. */
	V Raus(V P, double Rand) const
	{
		for (int I = 0; I < 6; ++I)
		{
			const double D = Rumpf(P); if (D >= Rand) break; constexpr double H = .2;
			const V G{Rumpf(P + V{H, 0, 0}) - Rumpf(P - V{H, 0, 0}), Rumpf(P + V{0, H, 0}) - Rumpf(P - V{0, H, 0}), Rumpf(P + V{0, 0, H}) - Rumpf(P - V{0, 0, H})}; P = P + Eins(G) * (Rand - D);
		}
		return P;
	}
};
template <class TSkelett> Leib Miss(const TSkelett& S)
{
	Leib L; L.Unten = S.Ort(Becken); L.Hoch1 = S.Ort(Hals); L.DrehU = S.Seit(Becken); L.DrehO = S.Seit(Brust); L.DrehK = S.Seit(Kopf);
	const double Arme = Lang(S.Ort(Unterarm) - S.Ort(Oberarm)) + Lang(S.Ort(Hand) - S.Ort(Unterarm)); L.Mass = std::clamp(Arme / 51.5, .8, 1.3); L.Halb = 17.4 * L.Mass; L.Tief = 14.2 * L.Mass; L.KopfM = S.Ort(Kopf) + Dreh(L.DrehK, V{0, 4.6, 7.6} * L.Mass); return L;
}
/** Wie weit ein Knochen dieser Dicke im Leib steckt, 0 = gar nicht. Ab: erst ab diesem Anteil, weil der Oberarm an der Schulter immer anliegt. */
inline double Steckt(const Leib& L, V A, V B, double Dick, double Ab = 0) { double M = 0; for (int I = 0; I <= 8; ++I) M = std::max(M, Dick - L.Tiefe(Misch(A, B, Ab + (1 - Ab) * I / 8.))); return M; }

/**
 * Stellt Ober- und Unterarm wie bei einem Menschen: Die Knochen behalten ihre Laenge, der Ellbogen beugt hoechstens 148 Grad und nie nach hinten durch,
 * die Hand bleibt vor dem Koerper, und der Ellbogen weicht so weit nach aussen aus, bis der Unterarm frei ist. Der Oberarm rollt mit, damit die Armbeuge innen bleibt.
 */
template <class TSkelett> void ArmStelle(TSkelett& S, Arm A, V Ziel, V Pol, double Menge, double Rand = 3.4)
{
	const EKnochen Ober = A.Knochen(Oberarm), Unter = A.Knochen(Unterarm), Gelenk = A.Knochen(Hand); const Leib Fest = Miss(S); const double Voll = std::min(1., Menge * 3);
	const V Schulter = S.Ort(Ober), Ell0 = S.Ort(Unter), Hand0 = S.Ort(Gelenk); const double L1 = Lang(Ell0 - Schulter), L2 = Lang(Hand0 - Ell0);
	V Hin = Misch(Hand0, Ziel, Menge); Hin = Misch(Hin, Fest.Raus(Hin, Rand), Voll);
	const V D = Eins(Hin - Schulter); const double Eng = std::sqrt(L1 * L1 + L2 * L2 - 2 * L1 * L2 * std::cos(.56)), L = std::clamp(Lang(Hin - Schulter), Misch({Lang(Hand0 - Schulter), 0, 0}, {Eng, 0, 0}, Voll).X < Eng ? std::abs(L1 - L2) + 1. : Eng, (L1 + L2) * .992);
	const V Weg = Eins(Hand0 - Schulter), Pol0 = Ell0 - Schulter - Weg * Punkt(Ell0 - Schulter, Weg);
	const V P = Quer(Misch(Lang(Pol0) > .5 ? Eins(Pol0) : Eins(Pol), Eins(Pol), Menge), D); const double C = std::clamp((L1 * L1 + L * L - L2 * L2) / (2 * L1 * L), -1., 1.), H = std::sqrt(1 - C * C);
	V Seite = Kreuz(D, P); if (Punkt(Seite, A.Aussen() + V{0, .15, 0}) < 0) Seite = Seite * -1.;
	const V Ende = Schulter + D * L; const auto Ell = [&](double W) { return Schulter + (D * C + (P * std::cos(W) + Seite * std::sin(W)) * H) * L1; };
	const auto Fehl = [&](double W) { const V E = Ell(W); return std::max(Steckt(Fest, E, Ende, 3.2 * Fest.Mass), Steckt(Fest, Schulter, E, 3.0 * Fest.Mass, .55)); };
	double Winkel = 0;
	if (Fehl(0) > .05)
	{
		double Best = Fehl(0); constexpr double Schritt = .06; for (int I = 1; I <= 34; ++I) { const double W = I * Schritt, X = Fehl(W); if (X < Best - .02) { Best = X; Winkel = W; } if (X <= .05) { double U = W - Schritt, O = W; for (int K = 0; K < 7; ++K) { const double M = (U + O) * .5; (Fehl(M) <= .05 ? O : U) = M; } Winkel = O; break; } }
	}
	const V E = Ell(Winkel * Voll); S.Drehe(Ober, Von(Ell0 - Schulter, E - Schulter));
	// Armbeuge: Der Ellbogen ist ein Scharnier. Der Oberarm rollt, bis die Beuge dorthin zeigt, wohin der Unterarm klappt.
	const V Achse = Eins(E - Schulter), Beuge = Quer(Dreh(S.Seit(Ober), {0, 1, 0}), Achse), Klapp = Ende - E - Achse * Punkt(Ende - E, Achse); const double Knick1 = Lang(Klapp) / L2;
	if (Knick1 > .02) { const V Soll = Eins(Klapp); const double Roll = std::atan2(Punkt(Kreuz(Beuge, Soll), Achse), Punkt(Beuge, Soll)), Ganz = std::min(1., Knick1 / .5); S.Drehe(Ober, Um(Achse, std::clamp(Roll, -1.5, 1.5) * .75 * Ganz * Ganz * (3 - 2 * Ganz) * Menge)); }
	S.Drehe(Unter, Von(S.Ort(Gelenk) - S.Ort(Unter), Ende - S.Ort(Unter)));
}
/** Grenzen des Handgelenks: hoechstens 58 Grad Knick gegen den Unterarm. Was darueber geht, gibt die Hand nach. */
inline V Gelenkig(V F, V Unterarm1, double Menge, double Max = 1.01) { F = Eins(F); const V U = Eins(Unterarm1); const double W = std::acos(std::clamp(Punkt(F, U), -1., 1.)); return W <= Max ? F : Dreh(Von(F, U, (W - Max) / W * std::min(1., Menge * 3)), F); }

/** Speiche und Elle drehen sich hoechstens 95 Grad aus der Mitte (Daumen oben). Ist der Arm fast gestreckt, hilft die Schulter mit. */
inline V Drehbar(V T, V F, V ZurSchulter, V Unterarm1, double Menge)
{
	const V U = Eins(Unterarm1); T = Quer(T, F); const V Q0 = ZurSchulter - U * Punkt(ZurSchulter, U); const double Knick1 = Lang(Q0) / std::max(1e-6, Lang(ZurSchulter)); if (Knick1 < .05) return T;
	const V Null = Quer(Q0, F); const double W = std::atan2(Punkt(Kreuz(Null, T), F), Punkt(Null, T)), Max = 1.66 + 1.5 * std::clamp(1.25 - Knick1 * 1.8, 0., 1.);
	return std::abs(W) <= Max ? T : Dreh(Um(F, (W > 0 ? Max - W : -Max - W) * std::min(1., Menge * 3)), T);
}

/** Lage des Telefons: Mitte, Oben zeigt zur Oberkante, Schirm zeigt vom Bildschirm weg zum Betrachter. */
struct Telefon { V Mitte, Oben, Schirm; };
/** Abstand eines Punkts zum Gehaeuse (7,2 x 14,8 x 0,8 cm), 0 = darin. */
inline double Abstand(const Telefon& T, V P)
{
	const V D = P - T.Mitte, E = Kreuz(T.Oben, T.Schirm); const auto Ueber = [](double W, double Halb) { return std::max(0., std::abs(W) - Halb); };
	return Lang({Ueber(Punkt(D, T.Schirm), .40), Ueber(Punkt(D, E), 3.6), Ueber(Punkt(D, T.Oben), 7.4)});
}
/** Bleibt ein Fingerglied dieser Dicke ausserhalb des Gehaeuses? */
inline bool Frei(const Telefon& T, V Von1, V Bis, double Dick, double Ab = 0.) { for (int I = 0; I <= 8; ++I) if (Abstand(T, Misch(Von1, Bis, Ab + (1. - Ab) * I / 8.)) < Dick) return false; return true; }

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
	const V VorMitte = K + Rechts * 2 + Vorn * 31 - Oben * 17, Auge = K + AmKopf(Vorn * 9 + Oben * 8), VorN = Eins(Auge - VorMitte), VorU = Quer(Oben - Rechts * .04, VorN); // Oberkante leicht zur Mitte geneigt, wie man es wirklich haelt
	const V OhrU = Eins(AmKopf(Rechts * .06 - Vorn * .50 + Oben * .86)), OhrN = Quer(AmKopf(Rechts * -.95 - Vorn * .26), OhrU), OhrMitte = K + AmKopf(Rechts * 9.3 + Vorn * 1.0 + Oben * 3.6) - OhrU * 5.2;
	const V N = Eins(Misch(VorN, OhrN, Ohr)), U = Quer(Misch(VorU, OhrU, Ohr), N), E = Kreuz(U, N); // E: weg vom Daumen, dorthin zeigen die Finger
	const V Mitte = Misch(VorMitte, OhrMitte, Ohr) + Rechts * (7 * std::sin(Pi * Ohr));

	// Hand dahinter: Knoechel knapp unter der Mitte, Handballen an der Daumenkante
	const V F = Eins(E * Zwischen(.53, .40, Ohr) + U * Zwischen(.85, .93, Ohr) + N * Zwischen(.05, .12, Ohr)), T = Quer(U * .7 - E * .7, F);
	const V Knoechel = Mitte - E * Zwischen(1.0, 1.2, Ohr) - U * Zwischen(4.7, 5, Ohr) - N * Zwischen(3.6, 4.2, Ohr); const V Gelenk = Knoechel - F * Lang(S.Ort(Mittel1) - S.Ort(Hand));

	// Arm: Ellbogen unten und etwas aussen
	ArmStelle(S, {true}, Gelenk, Rechts * Zwischen(.6, .35, Ohr) - Vorn * Zwischen(.35, -.25, Ohr) - Oben * Zwischen(1, 2, Ohr), Menge);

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

	// Finger geschlossen am Ruecken. Jedes Glied beugt sich nur, bis es das Geraet beruehrt: nichts steckt darin, und die Spitzen fassen von selbst um die Kante.
	for (int I = 0; I < 4; ++I)
	{
		static const double Dick[4] = {.90, .94, .88, .78}, Weit[3] = {30, 90, 95};
		const auto B1 = static_cast<EKnochen>(Zeige1 + I * 3), B2 = static_cast<EKnochen>(B1 + 1), B3 = static_cast<EKnochen>(B1 + 2);
		const V Flach = Quer(Misch(Quer(S.Ort(B2) - S.Ort(B1), N1), F1, .9), N1); const auto Krumm = [&](double W) { return Flach * std::cos(W * Grad) + N1 * std::sin(W * Grad); };
		const double Glied[3] = {Lang(S.Ort(B2) - S.Ort(B1)), Lang(S.Ort(B3) - S.Ort(B2)), Lang(S.Ort(B3) - S.Ort(B2)) * .85}; double Winkel = -26; V Von1 = S.Ort(B1);
		double Beuge[3];
		for (int J = 0; J < 3; ++J)
		{
			// Der gestreckte Rest des Fingers muss frei bleiben, sonst liefe das naechste Glied ins Geraet
			double Rest = 0; for (int M = J; M < 3; ++M) Rest += Glied[M];
			const double Ende = (J ? Winkel : 0.) + Weit[J]; double W = Winkel;
			while (W + 2 <= Ende && Frei(Tel, Von1, Von1 + Krumm(W + 2) * Rest, Dick[I], J ? 0. : .2)) W += 2;
			// Kein Brett: Die vorderen Gelenke bleiben etwas offen, dafuer kruemmt sich der Finger zur Spitze hin
			if (J < 2) W -= (J ? 7 : 20) * (1. + .12 * (I - 1));
			Beuge[J] = Winkel = W; Von1 = Von1 + Krumm(W) * Glied[J];
		}
		S.Drehe(B1, Von(S.Ort(B2) - S.Ort(B1), Krumm(Beuge[0]), Menge)); const V Letzt = S.Ort(B3) - S.Ort(B2);
		S.Drehe(B2, Von(Letzt, Krumm(Beuge[1]), Menge)); S.Drehe(B3, Von(S.Spitze(B2, B3), Krumm(Beuge[2]), Menge));
	}
	// Daumen: aussen um die Kante herum und mit der Spitze auf den Bildschirm, am Ohr an der Kante entlang
	const auto Am = [&](double Quer1, double Hoch, double Vor) { return Tel.Mitte + EM * Quer1 + Tel.Oben * Hoch + Tel.Schirm * Vor; };
	const V Z1 = Misch(Am(-5.8, -4.6, 2.4), Am(-5.3, -2.6, .5), Ohr), Z2 = Misch(Am(-4.7, -2.4, 2.9), Am(-4.6, .6, .7), Ohr), Tipp = Misch(Am(-1.2, .4, 1.2), Am(-4.1, 3.2, .6), Ohr);
	S.Drehe(Daumen1, Von(S.Ort(Daumen2) - S.Ort(Daumen1), Z1 - S.Ort(Daumen1), Menge)); S.Drehe(Daumen2, Von(S.Ort(Daumen3) - S.Ort(Daumen2), Z2 - S.Ort(Daumen2), Menge));
	S.Drehe(Daumen3, Von(S.Spitze(Daumen2, Daumen3), Tipp - S.Ort(Daumen3), Menge));
	return Tel;
}

/** Stellt einen Fuss nach Ziel. Aussen dreht die Zehen zur Seite, Ferse hebt die Ferse (beides Bogenmass). Vorher: was das Becken schon gedreht hat. */
template <class TSkelett> void BeinZu(TSkelett& S, bool bRechts, V Ziel, Q Vorher, double Dreh1, double Ferse)
{
	const auto K = [bRechts](EKnochen X) { return bRechts ? X : static_cast<EKnochen>(X - Schenkel + SchenkelL); };
	const V H = S.Ort(K(Schenkel)), Knie0 = S.Ort(K(Wade)), F0 = S.Ort(K(Fuss)); const V Knie = Knick(H, Ziel, Dreh(Um({0, 0, 1}, Dreh1), {0, 1, 0}), Lang(Knie0 - H), Lang(F0 - Knie0));
	const Q R1 = Von(Knie0 - H, Knie - H); S.Drehe(K(Schenkel), R1); const Q R2 = Von(S.Ort(K(Fuss)) - S.Ort(K(Wade)), Ziel - S.Ort(K(Wade))); S.Drehe(K(Wade), R2);
	const Q Hoch = Um({1, 0, 0}, -Ferse), Seite = Um({0, 0, 1}, Dreh1); S.Drehe(K(Fuss), Seite * Hoch * Zurueck(R2 * R1 * Vorher)); S.Drehe(K(Zehen), Seite * Zurueck(Hoch) * Zurueck(Seite));
}
/** Sicherer Stand: linker Fuss vorn, Knie weich, Becken nach rechts gedreht. Wippe und Schub bewegen den Koerper, Ferse hebt die rechte Ferse. */
template <class TSkelett> void Standfest(TSkelett& S, double Menge, double Weite, double Tief, double Drehung, V Schub, double Ferse)
{
	if (Menge <= 0) return;
	const V L0 = S.Ort(FussL), R0 = S.Ort(Fuss); const double Boden = std::min(L0.Z, R0.Z), Heb = 9. * std::sin(Ferse);
	S.Schiebe((Schub - V{0, 0, Tief}) * Menge); const Q B = Um({0, 0, 1}, Drehung * Menge); S.Drehe(Becken, B);
	BeinZu(S, false, Misch(L0, {10.5, Weite, Boden}, Menge), B, .22 * Menge, 0.); BeinZu(S, true, Misch(R0, {-12.5, -Weite * .9, Boden + Heb}, Menge), B, .75 * Menge, Ferse * Menge);
}
/** Entspannt stehen: Fuesse unter der Huefte statt breitbeinig, Gewicht auf dem linken Bein, das rechte Knie locker, Zehen leicht nach aussen. */
template <class TSkelett> void Ruhestand(TSkelett& S, double Menge)
{
	if (Menge <= 0) return;
	const V L0 = S.Ort(FussL), R0 = S.Ort(Fuss); const double Mitte = (L0.X + R0.X) * .5, Halb = std::abs(L0.X - R0.X) * .5, Neu = std::min(Halb, std::max(7.5, Halb * .55)); if (Halb < 1.) return;
	S.Schiebe(V{Neu * .16, 0, -.7} * Menge); const Q B = Um({0, 1, 0}, .022 * Menge); S.Drehe(Becken, B); S.Drehe(Bauch, Um({0, 1, 0}, -.030 * Menge));
	BeinZu(S, false, Misch(L0, {Mitte + Neu, L0.Y, L0.Z}, Menge), B, .10 * Menge, 0.); BeinZu(S, true, Misch(R0, {Mitte - Neu, R0.Y + 3., R0.Z}, Menge), B, -.22 * Menge, 0.);
}
/** Ein Treffer: Der Kopf fliegt herum, Schultern und Rumpf folgen, die Knie geben kurz nach. Seite 1 = von links nach rechts, Zeit in Sekunden seit dem Treffer. */
template <class TSkelett> void Getroffen(TSkelett& S, double Zeit, double Wucht, double Seite, double Stand)
{
	if (Zeit < 0 || Zeit > .9 || Wucht <= 0) return;
	const auto Weich = [](double X) { X = std::clamp(X, 0., 1.); return X * X * (3 - 2 * X); }; const auto Stoss = [&](double Ab) { return Weich((Zeit - Ab) / .07) * (1 - Weich((Zeit - Ab - .07) / .55)) * Wucht; };
	const V Oben{0, 0, 1}, R{-1, 0, 0}; const double K = Stoss(0), B = Stoss(.04), H = Stoss(.08);
	if (Stand > 0) { const V L0 = S.Ort(FussL), R0 = S.Ort(Fuss); S.Schiebe(V{-Seite * 1.5, -5., -3.} * (H * Stand)); BeinZu(S, false, L0, {}, 0., 0.); BeinZu(S, true, R0, {}, 0., 0.); }
	S.Drehe(Bauch, Um(Oben, -Seite * .10 * B) * Um(R, -.10 * B)); S.Drehe(Brust, Um(Oben, -Seite * .24 * B) * Um(R, -.12 * B)); S.Drehe(Hals, Um(Oben, -Seite * .20 * K) * Um(R, -.06 * K)); S.Drehe(Kopf, Um(Oben, -Seite * .38 * K) * Um(R, -.10 * K) * Um({0, 1, 0}, Seite * .14 * K));
}

/** Bringt das Handgelenk nach Ziel, der Ellbogen zeigt nach Pol. F: wohin die Finger zeigen, T: wohin die Daumenseite zeigt. */
template <class TSkelett> void ArmZu(TSkelett& S, Arm A, V Ziel, V Pol, V F, V T, double Menge, double Knickt = 1.01)
{
	const EKnochen Unter = A.Knochen(Unterarm), Gelenk = A.Knochen(Hand), M1 = A.Knochen(Mittel1), Z1 = A.Knochen(Zeige1), K1 = A.Knochen(Klein1);
	ArmStelle(S, A, Ziel, Pol, Menge); F = Gelenkig(F, S.Ort(Gelenk) - S.Ort(Unter), Menge, Knickt);
	T = Drehbar(T, F, S.Ort(A.Knochen(Oberarm)) - S.Ort(Unter), S.Ort(Gelenk) - S.Ort(Unter), Menge); const auto Laengs = [&] { return Eins(S.Ort(M1) - S.Ort(Gelenk)); }; const auto Quere = [&] { return Quer(S.Ort(Z1) - S.Ort(K1), Laengs()); };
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
/** Legt beidhaendig an. Richtung: wohin gezielt wird. Form wie im Spielkern, 2 bis 4 sind lange Waffen an der Schulter. Stand 1: Die Beine stehen mit im Anschlag, 0: sie laufen weiter. */
template <class TSkelett> Waffe Ziele(TSkelett& S, double Menge, V Richtung, int Form, double Stand = 0)
{
	const V Oben{0, 0, 1}, R{-1, 0, 0}; const Arm Re{true}, Li{false}; const bool bLang = Form >= 2 && Form <= 4;
	// Der Oberkoerper dreht mit, aber nie weiter, als ein Mensch kann. Bei langen Waffen steht die linke Schulter vorn.
	V Flach = Eins(V{Richtung.X, std::max(.35, Richtung.Y), 0}); const V D = Eins(Flach + Oben * std::clamp(Richtung.Z, -.7, .7)), Up = Quer(Oben, D), Seit = Kreuz(D, Up) * -1.;
	const double Seite = bLang ? .62 : .10, Huefte = (bLang ? .34 : .08) * Stand * Menge; Standfest(S, Stand * Menge, bLang ? 19. : 13., 5., bLang ? .34 : .08, {0, 2, 0}, 0.);
	const Q Zu = Von({0, 1, 0}, Flach, (bLang && Flach.X < 0 ? .9 : .5) * Menge), Quer1 = Um(Oben, (Seite * Menge - Huefte) * .5), Beug = Um(R, (bLang ? .13 : .08) * Menge);
	S.Drehe(Bauch, Quer1 * Beug); S.Drehe(Brust, Zu * Quer1);
	// Schultern hoch an die Waffe, Kopf ueber den Lauf
	S.Drehe(Schluessel, Um(Flach, (bLang ? .16 : .05) * Menge) * Um(Oben, -.10 * Menge)); S.Drehe(SchluesselL, Um(Flach, -.05 * Menge) * Um(Oben, (bLang ? -.16 : .10) * -1. * Menge));
	const Q KopfHin = Von({0, 1, 0}, D, .5 * Menge) * Um(Oben, -Seite * Menge * .92); S.Drehe(Hals, Anteil(KopfHin, .5)); S.Drehe(Kopf, Anteil(KopfHin, .5) * Um(Flach, (bLang ? -.20 : -.05) * Menge) * Um(R, (bLang ? -.07 : -.03) * Menge));
	const V SR = S.Ort(Oberarm), SL = S.Ort(OberarmL), Mitte = (SR + SL) * .5; const double Kolben = Form == 2 || Form == 3 ? 38. : 34.;
	const V Ort = bLang ? SR + D * Kolben - Seit * 5.5 + Up * 6.5 : Mitte + D * 54. + Seit * 4. + Up * 11., Griff = Ort - Up * 4.5; const double Ballen = Lang(S.Ort(Mittel1) - S.Ort(Hand));
	const V N = Seit * -1.; ArmZu(S, Re, Griff - D * (Ballen + .5) - N * 2.6, R * (bLang ? .75 : .45) - Oben, D - Up * .12, Up, Menge, 1.22); Finger(S, Re, .72, .22, Menge);
	// Die Waffe folgt der Hand, auch wenn der Arm noch unterwegs ist
	const V F1 = Eins(S.Ort(Mittel1) - S.Ort(Hand)), T1 = Quer(S.Ort(Zeige1) - S.Ort(Klein1), F1), N1 = Kreuz(F1, T1); const V Vorn = Eins(F1 + T1 * .12), Hoch = Quer(T1, Vorn);
	const Waffe W{S.Ort(Hand) + Vorn * (Ballen + .5) + N1 * 2.6 + Hoch * 4.5, Vorn, Hoch};
	const double BallenL = Lang(S.Ort(MittelL1) - S.Ort(HandL));
	if (Form == 4)
	{	// Trommelwaffe: die Linke umfasst den vorderen Griff
		const V Vorder = W.Ort + W.Vorn * 27. - W.Oben * 4.4, F = Eins(W.Vorn * .94 + Seit * .30 + W.Oben * .10), T = Quer(W.Oben, F);
		ArmZu(S, Li, Vorder - F * (BallenL + .3) - Seit * 2.4, Oben * -1. - R * .35, F, T, Menge); Finger(S, Li, .72, .66, Menge);
	}
	else if (bLang)
	{	// Flinte und Karabiner liegen vorn in der offenen linken Hand
		const V Vorder = W.Ort + W.Vorn * (Form == 2 ? 32. : 28.) - W.Oben * .8, F = Eins(W.Vorn * .72 + Seit * .62 + W.Oben * .16), T = Kreuz(F, W.Oben);
		ArmZu(S, Li, Vorder - F * (BallenL * .8) - W.Oben * 3.4, Oben * -1. - R * .3, F, T, Menge); Finger(S, Li, .48, .46, Menge);
	}
	else { ArmZu(S, Li, W.Ort - W.Oben * 6.5 - W.Vorn * 6.2 - Seit * 5.2, Oben * -1. - R * .45, W.Vorn * .9 + Seit * .45, W.Oben, Menge); Finger(S, Li, .62, .62, Menge); }
	return W;
}

/**
 * Boxen. Deckung 0 bis 1: Faeuste oben, Kinn unten. Ablauf 0 bis 1: ausholen, Schlag, zurueck in die Deckung, ab 1 nur Deckung.
 * Links ist der schnelle gerade Schlag, rechts der harte mit Huefte und Schulter. Stand 1: Die Beine boxen mit, 0: sie laufen weiter.
 */
template <class TSkelett> void Schlage(TSkelett& S, double Deckung, double Ablauf, bool bRechts, double Stand = 0, double Zeit = 0, double Weite = 999)
{
	if (Deckung <= 0) return;
	const auto Weich = [](double X) { X = std::clamp(X, 0., 1.); return X * X * (3 - 2 * X); }; const V Vorn{0, 1, 0}, Oben{0, 0, 1}, R{-1, 0, 0};
	const double Aus = Weich(Ablauf / .15) * (1 - Weich((Ablauf - .15) / .13)), Stoss = Weich((Ablauf - .13) / .23) * (1 - Weich((Ablauf - .44) / .50)), Hart = bRechts ? Stoss : 0, Wipp = std::sin(Zeit * 5.5);
	// Seitlich zum Gegner, beim rechten Schlag dreht der ganze Koerper durch
	const double Grund1 = .50, Koerper = bRechts ? Grund1 + .14 * Aus - .98 * Stoss : Grund1 - .10 * Aus + .26 * Stoss, Becken1 = Koerper * .5 + .05;
	Standfest(S, Stand * Deckung, 17., 7. + .8 * Wipp + 1.5 * Stoss, Becken1, V{0, -2. - 2. * Aus + 8. * Stoss, 0}, .12 + .55 * Hart);
	const Q Drall = Um(Oben, (Koerper - Becken1 * Stand) * .5 * Deckung);
	S.Drehe(Bauch, Drall * Um(R, (.09 + .07 * Stoss) * Deckung)); S.Drehe(Brust, Drall * Um(R, (.11 + .06 * Stoss) * Deckung));
	const Q Blick = Um(Oben, -Koerper * Deckung * .94); S.Drehe(Hals, Anteil(Blick, .5) * Um(R, -.02 * Deckung)); S.Drehe(Kopf, Anteil(Blick, .5) * Um(R, (-.09 - .12 * Stoss) * Deckung));
	const V K = S.Ort(Kopf);
	for (const bool bSeite : {true, false})
	{
		const Arm A{bSeite}; const double G = bSeite == bRechts ? Stoss : 0, H = bSeite == bRechts ? Aus : 0; const V Aussen = A.Aussen();
		S.Drehe(A.Knochen(Oberarm) == Oberarm ? Schluessel : SchluesselL, Um(Oben, (bSeite ? -1. : 1.) * (.06 + .22 * G) * Deckung) * Um(Vorn, (bSeite ? 1. : -1.) * (.08 + .10 * G) * Deckung));
		const EKnochen Ob = A.Knochen(Oberarm), Un = A.Knochen(Unterarm), Ha = A.Knochen(Hand); const double L1 = Lang(S.Ort(Un) - S.Ort(Ob)), L2 = Lang(S.Ort(Ha) - S.Ort(Un)), LH = Lang(S.Ort(A.Knochen(Mittel1)) - S.Ort(Ha));
		// Vordere Hand etwas weiter vorn, hintere am Kinn. Die Faust fliegt gerade auf das Gesicht gegenueber zu.
		const V Wache = K + Vorn * ((bSeite ? 15.5 : 24.) - 5. * H + .6 * Wipp) + Aussen * (bSeite ? 11. : 9.5) - Oben * ((bSeite ? 5. : 4.) + .7 * Wipp + 2. * H), Treffer = V{K.X, std::clamp(Weite, K.Y + 38., K.Y + 80.), K.Z} + Aussen * 1.5 - Oben * 5.; // Weite: so weit vorn ist das Kinn des anderen
		const V Faust = Misch(Wache, Treffer, G), Schulter = S.Ort(Ob), Pol = Misch(Aussen * .42 - Oben - Vorn * .15, Aussen * .9 - Oben * .75, G); V F = Eins(Faust - Knick(Schulter, Faust, Pol, L1, L2 + LH));
		const V T = Misch(Aussen * -.35 - Vorn * .75 + Oben * .35, Aussen * -1. + Oben * .25, G); // Handruecken dreht im Flug nach oben
		ArmZu(S, A, Faust - F * LH, Pol, F, T, Deckung); Finger(S, A, 1., 1., Deckung);
	}
}
/** Verletzt: Der linke Arm liegt angewinkelt vor dem Bauch und wird geschont, der Oberkoerper sackt etwas zusammen. Zeit laesst schwer atmen. */
template <class TSkelett> void Verletzt(TSkelett& S, double Menge, double Zeit)
{
	if (Menge <= 0) return;
	const V Vorn{0, 1, 0}, Oben{0, 0, 1}, R{-1, 0, 0}; const double Atem = std::sin(Zeit * 3.4) * .02;
	S.Drehe(Bauch, Um(R, (.07 + Atem) * Menge)); S.Drehe(Brust, Um(R, (.09 + Atem) * Menge) * Um(Vorn, .05 * Menge)); S.Drehe(Kopf, Um(R, .10 * Menge));
	const Arm A{false}; const double M = Miss(S).Mass; const V Schulter = S.Ort(OberarmL), Ziel = Schulter + (R * 17. + Vorn * 21. - Oben * 29.) * M;
	ArmZu(S, A, Ziel, R * -.45 - Vorn * .25 - Oben * 1., Eins(R * 1. + Vorn * .25 + Oben * .12), Oben + Vorn * .25, Menge); Finger(S, A, .42, .36, Menge);
}
/** Freundlicher Gruss mit der rechten Hand. Zeit in Sekunden laesst die Hand wippen. */
template <class TSkelett> void Winke(TSkelett& S, double Menge, double Zeit)
{
	const V Vorn{0, 1, 0}, Oben{0, 0, 1}, R{-1, 0, 0}; const double W = .30 * std::sin(Zeit * 9.); const V F = Eins(Oben + R * (.12 + W) + Vorn * .10);
	S.Drehe(Kopf, Um(Vorn, .05 * Menge)); ArmZu(S, {true}, S.Ort(Oberarm) + R * (13. + 7. * W) + Vorn * 21. + Oben * 13., R * .7 - Oben * 1., F, Kreuz(Vorn, F), Menge); Finger(S, {true}, .10, .06, Menge);
}
}
