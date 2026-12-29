// Haltungen, die ueber die Laufanimation gelegt werden: Telefon, Waffe, Faustschlag, Winken. Ohne Unreal, geprueft von Tests/figur.cpp.
// Masse in cm. Raum wie im Unreal-Skelett: rechts = -X, vorn = +Y, oben = +Z.
#pragma once
#include <algorithm>
#include <cmath>
#include <string>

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

/** Halbe Drehung um die eigene Achse, fuer den Unterarm. Nahe 180 Grad laeuft sie weich auf null, sonst spraenge der Arm dort in einem Bild von einer Seite auf die andere. */
inline double Halb(double W) { constexpr double Pi = 3.14159265358979; W = std::remainder(W, 2 * Pi); const double A = std::abs(W); return std::copysign(std::min(A * .5, (Pi - A) * 2.4), W); }

enum EKnochen { Hals, Kopf, Oberarm, Unterarm, Hand, Daumen1, Daumen2, Daumen3, Zeige1, Zeige2, Zeige3, Mittel1, Mittel2, Mittel3, Ring1, Ring2, Ring3, Klein1, Klein2, Klein3,
	OberarmL, UnterarmL, HandL, DaumenL1, DaumenL2, DaumenL3, ZeigeL1, ZeigeL2, ZeigeL3, MittelL1, MittelL2, MittelL3, RingL1, RingL2, RingL3, KleinL1, KleinL2, KleinL3, Brust,
	Becken, Bauch, Schluessel, SchluesselL, Schenkel, Wade, Fuss, Zehen, SchenkelL, WadeL, FussL, ZehenL, Anzahl };
inline const char* const Namen[Anzahl] = {"neck_01", "head", "upperarm_r", "lowerarm_r", "hand_r", "thumb_01_r", "thumb_02_r", "thumb_03_r", "index_01_r", "index_02_r", "index_03_r", "middle_01_r", "middle_02_r", "middle_03_r", "ring_01_r", "ring_02_r", "ring_03_r", "pinky_01_r", "pinky_02_r", "pinky_03_r",
	"upperarm_l", "lowerarm_l", "hand_l", "thumb_01_l", "thumb_02_l", "thumb_03_l", "index_01_l", "index_02_l", "index_03_l", "middle_01_l", "middle_02_l", "middle_03_l", "ring_01_l", "ring_02_l", "ring_03_l", "pinky_01_l", "pinky_02_l", "pinky_03_l", "spine_03",
	"pelvis", "spine_01", "clavicle_r", "clavicle_l", "thigh_r", "calf_r", "foot_r", "ball_r", "thigh_l", "calf_l", "foot_l", "ball_l"};

inline const char* const TellerNamen[4] = {"palm_ring_r", "palm_pinky_r", "palm_ring_l", "palm_pinky_l"};
/** Einer der beiden Arme. Knochen(Oberarm) ist rechts Oberarm und links OberarmL. */
struct Arm { bool bRechts = true; EKnochen Knochen(EKnochen K) const { return bRechts ? K : static_cast<EKnochen>(K - Oberarm + OberarmL); } V Aussen() const { return {bRechts ? -1. : 1., 0, 0}; } V Flaeche(V F, V T) const { return bRechts ? Kreuz(F, T) : Kreuz(T, F); } };

/** Zwei Knochen von Anfang nach Ende: wo das Gelenk dazwischen liegt, wenn es nach Pol zeigt. */
inline V Knick(V Anfang, V Ende, V Pol, double L1, double L2, double Streck = .995)
{
	const V D = Eins(Ende - Anfang); const double L = std::clamp(Lang(Ende - Anfang), std::abs(L1 - L2) + 1., (L1 + L2) * Streck), C = std::clamp((L1 * L1 + L * L - L2 * L2) / (2 * L1 * L), -1., 1.);
	return Anfang + D * (L1 * C) + Quer(Pol, D) * (L1 * std::sqrt(1 - C * C));
}
/**
 * Fester Koerper aus echten Massen der Figuren: Rumpf mit Jacke und Kopf. Nichts darf hindurchgreifen.
 * Tiefe() ist negativ, wenn ein Punkt darin steckt.
 */
struct Leib
{
	V Unten, Hoch1; Q DrehU, DrehO, DrehK; V KopfM; double Halb = 18, Tief = 14.5, Mass = 1, Busen = 0;
	V Zum(V P, double& T, V& Lokal) const
	{
		const V A = Hoch1 - Unten; T = std::clamp(Punkt(P - Unten, A) / Punkt(A, A), -.10, 1.06); const Q R = Anteil(DrehO * Zurueck(DrehU), std::clamp(T, 0., 1.)) * DrehU;
		Lokal = Dreh(Zurueck(R), P - Unten - A * T); Lokal.Y -= 2.6 * Mass; Lokal.Z = 0; return Lokal;
	}
	double Rumpf(V P) const
	{
		double T; V L; Zum(P, T, L); const double Eng = T > .78 ? 1 - .62 * std::min(1., (T - .78) / .28) : 1, A = Halb * Eng, Vorn = L.Y > 0 && Busen > 0 ? Busen * std::exp(-(T - .62) * (T - .62) / .0225) : 0., B = Tief * (T > .78 ? 1 - .45 * std::min(1., (T - .78) / .28) : 1) + Vorn;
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
/** Gemessen an den Modellen: So viele cm ragt die Brust samt Jacke weiter vor als der Rumpf von Lucian. */
inline double Brustmass(const std::string& Figur)
{
	struct FZeile { const char* Name; double Vor; }; static constexpr FZeile Alle[] = {{"LeibF", 4.5}, {"Frau1", 4.9}, {"Frau2", 6.2}, {"Frau3", 7.5}, {"Frau4", 7.6}, {"Frau5", 6.6}, {"Gang2", 1.6}, {"Mann1", 2.6}, {"Mann3", 2.3}, {"Mann4", 5.4}};
	for (const FZeile& Z : Alle) if (Figur == Z.Name) return Z.Vor;
	return 0;
}
template <class TSkelett> Leib Miss(const TSkelett& S)
{
	Leib L; if constexpr (requires { S.Busen; }) L.Busen = S.Busen;
	 L.Unten = S.Ort(Becken); L.Hoch1 = S.Ort(Hals); L.DrehU = S.Seit(Becken); L.DrehO = S.Seit(Brust); L.DrehK = S.Seit(Kopf);
	const double Arme = Lang(S.Ort(Unterarm) - S.Ort(Oberarm)) + Lang(S.Ort(Hand) - S.Ort(Unterarm)); L.Mass = std::clamp(Arme / 51.5, .8, 1.3); L.Halb = 17.4 * L.Mass; L.Tief = 14.2 * L.Mass; L.KopfM = S.Ort(Kopf) + Dreh(L.DrehK, V{0, 4.6, 7.6} * L.Mass); return L;
}
/** Wie weit ein Knochen dieser Dicke im Leib steckt, 0 = gar nicht. Ab: erst ab diesem Anteil, weil der Oberarm an der Schulter immer anliegt. */
inline double Steckt(const Leib& L, V A, V B, double Dick, double Ab = 0) { double M = 0; for (int I = 0; I <= 8; ++I) M = std::max(M, Dick - L.Tiefe(Misch(A, B, Ab + (1 - Ab) * I / 8.))); return M; }

/**
 * Stellt Ober- und Unterarm wie bei einem Menschen: Die Knochen behalten ihre Laenge, der Ellbogen beugt hoechstens 148 Grad und nie nach hinten durch,
 * die Hand bleibt vor dem Koerper, und der Ellbogen weicht so weit nach aussen aus, bis der Unterarm frei ist. Der Oberarm rollt mit, damit die Armbeuge innen bleibt.
 * Weit weg geht zuerst die Schulter mit, und der Ellbogen bleibt immer etwas gebeugt (kStreck): Ein ganz durchgestreckter Arm sieht laenger aus, als er ist.
 */
constexpr double kStreck = .965, kWeich = .90;
/** So weit reicht ein Arm wirklich, wenn er Anteil (1 = ganz gestreckt) weit greifen soll: bis kWeich genau, danach immer zaeher bis kStreck. */
inline double Reicht(double Anteil, double Streck) { return Anteil <= kWeich ? Anteil : Streck > .98 ? std::min(Anteil, Streck) : Streck - (Streck - kWeich) * std::exp(-(Anteil - kWeich) / (Streck - kWeich)); }
template <class TSkelett> void ArmStelle(TSkelett& S, Arm A, V Ziel, V Pol, double Menge, double Rand = 3.4, double Streck = kStreck)
{
	{	// Schulter vor: bis 17 Grad, das sind rund 5 cm
		const EKnochen Blatt = A.bRechts ? Schluessel : SchluesselL; const V O = S.Ort(A.Knochen(Oberarm)), W = Ziel - O; const double Ganz = Lang(S.Ort(A.Knochen(Unterarm)) - O) + Lang(S.Ort(A.Knochen(Hand)) - S.Ort(A.Knochen(Unterarm))), Fehlt = Lang(W) / Ganz - kWeich;
		if (Fehlt > 0 && Menge > 0 && Streck < .98) { const V B = O - S.Ort(Blatt); S.Drehe(Blatt, Von(B, Misch(B, Eins(W) * Lang(B), std::min(.30, Fehlt * 1.6) * Menge))); }
	}
	const EKnochen Ober = A.Knochen(Oberarm), Unter = A.Knochen(Unterarm), Gelenk = A.Knochen(Hand); const Leib Fest = Miss(S); const double Voll = std::min(1., Menge * 3);
	const V Schulter = S.Ort(Ober), Ell0 = S.Ort(Unter), Hand0 = S.Ort(Gelenk); const double L1 = Lang(Ell0 - Schulter), L2 = Lang(Hand0 - Ell0);
	V Hin = Misch(Hand0, Ziel, Menge); Hin = Misch(Hin, Fest.Raus(Hin, Rand), Voll);
	const V D = Eins(Hin - Schulter); const double Eng = std::sqrt(L1 * L1 + L2 * L2 - 2 * L1 * L2 * std::cos(.56)), L = std::clamp(Lang(Hin - Schulter), Misch({Lang(Hand0 - Schulter), 0, 0}, {Eng, 0, 0}, Voll).X < Eng - 1e-6 ? std::abs(L1 - L2) + 1. : Eng, (L1 + L2) * std::max(Lang(Hand0 - Schulter) / (L1 + L2) * (1 - Voll), std::max(kWeich, Reicht(Lang(Hin - Schulter) / (L1 + L2), Streck))));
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
	const Q H1 = Neige(9 * Grad * (1 - Ohr), 2 * Grad * Ohr), H2 = Neige(17 * Grad * (1 - Ohr), 4 * Grad * Ohr);
	S.Drehe(Hals, H1); S.Drehe(Kopf, H2); const V K = S.Ort(Kopf); const Q KopfQ = S.Seit(Kopf); const auto AmKopf = [&](V P) { return Dreh(KopfQ, P); };

	// Wo das Telefon hin soll
	const V VorMitte = K + Rechts * 2 + Vorn * 31 - Oben * 17, Auge = K + AmKopf(Vorn * 9 + Oben * 8), VorN = Eins(Auge - VorMitte), VorU = Quer(Oben - Rechts * .04, VorN); // Oberkante leicht zur Mitte geneigt, wie man es wirklich haelt
	const V OhrU = Eins(AmKopf(Rechts * .06 - Vorn * .62 + Oben * .78)), OhrN = Quer(AmKopf(Rechts * -.95 - Vorn * .26), OhrU), OhrMitte = K + AmKopf(Rechts * 9.3 + Vorn * 2.4 + Oben * 2.5) - OhrU * 5.4; // unter der Hutkrempe, die Oberkante am Ohr
	const V N = Eins(Misch(VorN, OhrN, Ohr)), U = Quer(Misch(VorU, OhrU, Ohr), N), E = Kreuz(U, N); // E: weg vom Daumen, dorthin zeigen die Finger
	const V Mitte = Misch(VorMitte, OhrMitte, Ohr) + Rechts * (7 * std::sin(Pi * Ohr));

	// Hand dahinter: Knoechel knapp unter der Mitte, Handballen an der Daumenkante
	const V F = Eins(E * Zwischen(.53, .42, Ohr) + U * Zwischen(.85, .93, Ohr) + N * Zwischen(.05, .12, Ohr)), T = Quer(U * .7 - E * .7, F);
	const V Knoechel = Mitte - E * Zwischen(1.0, 1.2, Ohr) - U * Zwischen(4.7, 5, Ohr) - N * Zwischen(3.6, 4.2, Ohr); const V Gelenk = Knoechel - F * Lang(S.Ort(Mittel1) - S.Ort(Hand));

	// Arm: Ellbogen unten und etwas aussen
	ArmStelle(S, {true}, Gelenk, Rechts * Zwischen(.6, .35, Ohr) - Vorn * Zwischen(.35, -.25, Ohr) - Oben * Zwischen(1, 2, Ohr), Menge);

	// Hand ausrichten, der Unterarm dreht sich mit, damit das Handgelenk nicht verwringt
	const auto Laengs = [&] { return Eins(S.Ort(Mittel1) - S.Ort(Hand)); }; const auto Quere = [&] { return Quer(S.Ort(Zeige1) - S.Ort(Klein1), Laengs()); };
	{
		const V Achse = Eins(S.Ort(Hand) - S.Ort(Unterarm)); const Q Ganz = Paar(Laengs(), Quere(), F, T); const double Roll = 2 * std::atan2(Ganz.X * Achse.X + Ganz.Y * Achse.Y + Ganz.Z * Achse.Z, Ganz.W);
		S.Drehe(Unterarm, Um(Achse, Halb(Roll) * Menge));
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

/** Wohin die Zehen zeigen, im Bogenmass nach aussen. Aussen ist rechts -X und links +X. */
template <class TSkelett> double Fussaussen(const TSkelett& S, bool bRechts) { const V D = S.Ort(bRechts ? Zehen : ZehenL) - S.Ort(bRechts ? Fuss : FussL); return std::atan2(bRechts ? -D.X : D.X, D.Y); }
inline double Glatt(double X) { X = std::clamp(X, 0., 1.); return X * X * (3 - 2 * X); }
/** Wohin das Knie zeigt, wenn das Bein in Richtung Bein geht und die Zehen nach Zeh zeigen. Liegt das Bein fast waagerecht nach vorn (flacher Wagen), zeigt es nach oben. */
inline V Knierichtung(V Bein, V Zeh) { const double Liegt = Glatt((std::abs(Punkt(Bein, Zeh)) - .70) / .22); const V Lot = Quer(Zeh, Bein); return Liegt <= 0 ? Lot : Eins(Misch(Lot, Quer(Kreuz(Bein, Kreuz({0, 0, 1}, Zeh)), Bein), Liegt)); }
/**
 * Stellt einen Fuss nach Ziel. Aussen: so weit zeigen die Zehen nach aussen (Bogenmass, von geradeaus). Ferse hebt die Ferse. Menge blendet Fuss und Knie aus der Animation dorthin.
 * Das Knie ist ein Scharnier: Es zeigt immer dorthin, wohin der Fuss zeigt, und der Oberschenkel rollt mit. Sonst sehen die Beine krumm aus. Vorher: was das Becken schon gedreht hat.
 */
template <class TSkelett> void BeinZu(TSkelett& S, bool bRechts, V Ziel, Q Vorher, double Aussen, double Ferse, double Menge = 1.)
{
	const auto K = [bRechts](EKnochen X) { return bRechts ? X : static_cast<EKnochen>(X - Schenkel + SchenkelL); }; const V Hoch1{0, 0, 1};
	const Q Heim = Zurueck(Vorher), Sohle = Heim * S.Seit(K(Fuss)), Spitz = Heim * S.Seit(K(Zehen)); const V Z0 = Dreh(Heim, S.Ort(K(Zehen)) - S.Ort(K(Fuss))); const double Ist = std::atan2(bRechts ? -Z0.X : Z0.X, Z0.Y), Soll = Zwischen(Ist, Aussen, Menge), Sinn = bRechts ? 1. : -1.;
	double Beugt = 0; const V H = S.Ort(K(Schenkel)), Knie0 = S.Ort(K(Wade)), F0 = S.Ort(K(Fuss)), Zeh = Dreh(Um(Hoch1, Soll * Sinn), {0, 1, 0}), Weg = Eins(F0 - H), Beug0 = Knie0 - H - Weg * Punkt(Knie0 - H, Weg);
	Beugt = std::clamp((Lang(Beug0) - .5) / 2.5, 0., 1.); const V Vor1 = Knierichtung(Eins(Ziel - H), Zeh), Pol = Misch(Beugt > 0 ? Misch(Vor1, Eins(Beug0), Beugt) : Vor1, Vor1, Menge); const V Knie = Knick(H, Ziel, Pol, Lang(Knie0 - H), Lang(F0 - Knie0), .9992);
	S.Drehe(K(Schenkel), Von(Knie0 - H, Knie - H));
	{ const V A = Eins(Knie - H), Vorn1 = Quer(Dreh(S.Seit(K(Schenkel)), {0, 1, 0}), A), Hin = Quer(Vor1, A); S.Drehe(K(Schenkel), Um(A, std::clamp(std::atan2(Punkt(Kreuz(Vorn1, Hin), A), Punkt(Vorn1, Hin)), -1.5, 1.5) * Menge)); }
	S.Drehe(K(Wade), Von(S.Ort(K(Fuss)) - S.Ort(K(Wade)), Ziel - S.Ort(K(Wade))));
	const Q Seite = Um(Hoch1, (Soll - Ist) * Sinn), Heb = Um(Kreuz(Hoch1, Zeh), Ferse); // Die Sohle liegt am Ende flach, egal wie die Animation den Fuss gerade haelt
	const Q Flach = Um(Hoch1, Soll * Sinn); const auto Zu = [&](Q Alt) { return Anteil(Flach * Zurueck(Alt), Menge) * Alt; }; S.Drehe(K(Fuss), Heb * Zu(Seite * Sohle) * Zurueck(S.Seit(K(Fuss)))); S.Drehe(K(Zehen), Zu(Seite * Spitz) * Zurueck(S.Seit(K(Zehen))));
}
/** Vor einer Wand oder Mauer: Kein Schuh geht hinein. Punkt1 liegt auf ihr, Weg zeigt von ihr weg, beides im Raum der Figur. Hoch: bis hierhin reicht sie. */
template <class TSkelett> void VorWand(TSkelett& S, V Punkt1, V Weg, double Hoch)
{
	Weg.Z = 0; if (Lang(Weg) < .1) return; Weg = Eins(Weg);
	for (const bool bR : {true, false})
	{
		const V F = S.Ort(bR ? Fuss : FussL), Z = S.Ort(bR ? Zehen : ZehenL), K = S.Ort(bR ? Wade : WadeL), Spitz = Z + Eins(Z - F) * 7.; if (std::min(F.Z, Z.Z) > Hoch) continue;
		double Tief = std::max(Punkt(Punkt1 - Spitz, Weg), Punkt(Punkt1 - F, Weg) + 6.) + 1.5; if (K.Z < Hoch + 8.) Tief = std::max(Tief, .5 * (Punkt(Punkt1 - K, Weg) + 8.)); if (Tief <= 0) continue;
		const double M = std::min(1., Tief / 6.); BeinZu(S, bR, F + Weg * std::min(Tief, 45.), Q{}, .12, 0., M);
	}
}
/** Sicherer Stand: linker Fuss vorn und gerade, rechter hinten nach aussen, Knie weich, Becken nach rechts gedreht. Wippe und Schub bewegen den Koerper, Ferse hebt die rechte Ferse. */
template <class TSkelett> void Standfest(TSkelett& S, double Menge, double Weite, double Tief, double Drehung, V Schub, double Ferse)
{
	if (Menge <= 0) return;
	const V L0 = S.Ort(FussL), R0 = S.Ort(Fuss); const double Boden = std::min(L0.Z, R0.Z), Heb = 9. * std::sin(Ferse);
	S.Schiebe((Schub - V{0, 0, Tief}) * Menge); const Q B = Um({0, 0, 1}, Drehung * Menge); S.Drehe(Becken, B);
	BeinZu(S, false, Misch(L0, {10.5, Weite, Boden}, Menge), B, .02, 0., Menge); BeinZu(S, true, Misch(R0, {-12.5, -Weite * .9, Boden + Heb}, Menge), B, .62, Ferse * Menge, Menge);
}
/** Entspannt stehen: Fuesse unter der Huefte statt breitbeinig, Gewicht auf dem linken, fast gestreckten Bein, das rechte Knie locker, Zehen leicht nach aussen. */
template <class TSkelett> void Ruhestand(TSkelett& S, double Menge)
{
	if (Menge <= 0) return;
	const V L0 = S.Ort(FussL), R0 = S.Ort(Fuss); const double Mitte = (L0.X + R0.X) * .5, Halb = std::abs(L0.X - R0.X) * .5, Neu = std::min(Halb, std::max(8.2, Halb * .55)); if (Halb < 1.) return;
	// Die Fuesse stehen knapp nebeneinander, der rechte eine halbe Schuhlaenge weiter hinten oder vorn als vorher, aber nie im Ausfallschritt
	const double Vorn = (L0.Y + R0.Y) * .5, Schritt = std::clamp((R0.Y - L0.Y) * .5 + 1.5, -4., 4.); const V LZ{Mitte + Neu, Vorn - Schritt, L0.Z}, RZ{Mitte - Neu, Vorn + Schritt, R0.Z};
	// So hoch steht die Huefte, dass das Standbein fast gestreckt ist (rund 6 Grad), wie bei einem wachen Menschen
	const Q B = Um({0, 1, 0}, .022 * Menge); S.Drehe(Becken, B); S.Drehe(Bauch, Um({0, 1, 0}, -.030 * Menge)); const V H0 = S.Ort(SchenkelL) + V{Neu * .16, 0, 0}; const double Bein = (Lang(S.Ort(WadeL) - S.Ort(SchenkelL)) + Lang(S.Ort(FussL) - S.Ort(WadeL))) * .9987, Quer2 = (H0.X - LZ.X) * (H0.X - LZ.X) + (H0.Y - LZ.Y) * (H0.Y - LZ.Y), Auf = std::clamp(LZ.Z + std::sqrt(std::max(1., Bein * Bein - Quer2)) - H0.Z, -4., 6.); S.Schiebe(V{Neu * .16, 0, Auf} * Menge);
	BeinZu(S, false, Misch(L0, LZ, Menge), B, .12, 0., Menge); BeinZu(S, true, Misch(R0, RZ, Menge), B, .24, 0., Menge);
}
/**
 * Gerade Haltung: Die Bewegungen der Puppe gehen leicht gebueckt, mit rundem Ruecken und vorgeschobenem Kopf. Hier richten sich Bauch, Brust, Hals und Kopf wieder auf.
 * Die Drehung zur Seite bleibt, ebenso wohin die Arme haengen. Stolz: Brust heraus, Schultern zurueck, Kinn an den Hals. 0 heisst genau senkrecht.
 */
constexpr float kBankVorn = 25.f; // so weit vor der Mitte einer Bank stehen die Fuesse, wenn man sich setzt (cm)
template <class TSkelett> void Aufrecht(TSkelett& S, double Menge, double Stolz = 1)
{
	if (Menge <= 0) return;
	const V Oben{0, 0, 1}; const Q Arme[2] = {S.Seit(Oberarm), S.Seit(OberarmL)}; struct FTeil { EKnochen K; double Zurueck1; };
	for (const FTeil& T : {FTeil{Bauch, .015}, FTeil{Brust, .055}, FTeil{Hals, .125}, FTeil{Kopf, 0.}})
	{
		const Q L = S.Seit(T.K); const V Auf = Dreh(L, Oben), Vorn = Quer(Dreh(L, {0, 1, 0}), Oben); const double W = T.Zurueck1 * Stolz;
		S.Drehe(T.K, Anteil(Von(Auf, Oben * std::cos(W) - Vorn * std::sin(W)), Menge));
	}
	for (const bool bR : {true, false})
	{
		S.Drehe(bR ? Schluessel : SchluesselL, Um(Oben, (bR ? .075 : -.075) * Stolz * Menge)); const EKnochen O = bR ? Oberarm : OberarmL; S.Drehe(O, Anteil(Arme[bR ? 0 : 1] * Zurueck(S.Seit(O)), Menge));
	}
}
/**
 * Arme an den Koerper: Die Puppe traegt sie weit abgespreizt, bei unseren schlanken Figuren sieht das aus wie eine Schaufensterpuppe. Vor und zurueck schwingen sie weiter, nur zur Seite ist nach rund 9 Grad Schluss.
 * Geht dabei etwas in die Jacke, bleibt der Arm genau so weit draussen, wie er muss. Weit: im Laufen duerfen sie etwas mehr Platz haben.
 */
template <class TSkelett> void Anlegen(TSkelett& S, double Menge, double Weit = 0)
{
	if (Menge <= 0) return;
	const Leib Fest = Miss(S);
	for (const bool bR : {true, false})
	{
		const Arm A{bR}; const EKnochen Ober = A.Knochen(Oberarm), Unter = A.Knochen(Unterarm), Gelenk = A.Knochen(Hand); const V Aus = A.Aussen(), O = S.Ort(Ober), D0 = S.Ort(Unter) - O, U0 = S.Ort(Gelenk) - S.Ort(Unter); const double L1 = Lang(D0), L2 = Lang(U0), Haengt = Glatt((-D0.Z / L1 - .25) / .4) * Menge; if (Haengt <= 0) continue;
		// Den Anteil zur Seite deckeln, der Rest behaelt seine Richtung
		const auto Deckel = [&](V X, double Hoechst) { const V R = Eins(X); const double Seit = Punkt(R, Aus); if (Seit <= Hoechst) return R; return Aus * Hoechst + Eins(R - Aus * Seit) * std::sqrt(1 - Hoechst * Hoechst); };
		V D = Eins(D0), U = Eins(U0); const double Ist = Punkt(D, Aus);
		for (int I = 0; I <= 24; ++I)
		{
			const double H = .15 + Weit * .10 + I * .03; D = Deckel(D0, H); U = Deckel(U0, std::min(.10 + Weit * .06 + I * .03, H + .02)); const V E = O + D * L1, G = E + U * L2;
			if (H >= Ist || std::max(Steckt(Fest, E, G + U * 8., 3.6 * Fest.Mass), Steckt(Fest, O, E, 3.4 * Fest.Mass, .6)) <= .05) break;
		}
		S.Drehe(Ober, Von(D0, D, Haengt)); S.Drehe(Unter, Von(S.Ort(Gelenk) - S.Ort(Unter), Misch(Eins(U0), U, Haengt)));
	}
}
/** Steht jemand ruhig da, aber die Puppe streckt ein Bein weit weg? Dann haengt sie mitten in einer Bewegung fest. */
template <class TSkelett> bool Verrenkt(const TSkelett& S) { const V A = S.Ort(Fuss), B = S.Ort(FussL), H = (S.Ort(Schenkel) + S.Ort(SchenkelL)) * .5; return std::hypot(A.X - B.X, A.Y - B.Y) > 46. || std::abs(A.Z - B.Z) > 12. || std::max(std::hypot(A.X - H.X, A.Y - H.Y), std::hypot(B.X - H.X, B.Y - H.Y)) > 38.; }
/** So weit kommt ein Schritt voran (beide Beine einmal), in cm. Damit rutscht kein Schuh ueber den Boden. */
struct FSchritt { double Weite = 0, Stand = .6, Lauf = 0; };
inline FSchritt Schritt(double Tempo, double Bein) { FSchritt R; R.Lauf = Glatt((Tempo - 210) / 170); R.Stand = Zwischen(.60, .35 - .10 * Glatt((Tempo - 420) / 380), R.Lauf); R.Weite = Bein * std::min(.96, .42 + Tempo / 480) / R.Stand; return R; }
template <class TSkelett> double Beinlang(const TSkelett& S) { return Lang(S.Ort(WadeL) - S.Ort(SchenkelL)) + Lang(S.Ort(FussL) - S.Ort(WadeL)); }
/**
 * Eigenes Stehen, Gehen und Rennen. Springt ein, wenn die Bewegungen der Puppe fehlen: Dann stand die Figur bisher mit abgespreizten Armen da und rutschte ueber den Boden.
 * Weg: wohin sie geht (rechts = -X, vorn = +Y), Takt 0 bis 1: ein ganzer Schritt links und rechts, Geht 0 bis 1: 0 steht.
 */
template <class TSkelett> void Eigengang(TSkelett& S, V Weg, double Tempo, double Takt, double Zeit, double Geht)
{
	const V Oben{0, 0, 1}, R{-1, 0, 0}, Vorn{0, 1, 0}; constexpr double Pi = 3.14159265358979; Geht = std::clamp(Geht, 0., 1.); Weg.Z = 0; Weg = Lang(Weg) > .05 ? Eins(Weg) : Vorn;
	const double Bein = Beinlang(S); const FSchritt P = Schritt(Tempo, Bein); const double Lauf = P.Lauf, Halb = P.Weite * P.Stand; Takt -= std::floor(Takt);
	const V F0[2] = {S.Ort(Fuss), S.Ort(FussL)};
	if (Geht > 0)
	{	// Huefte: im Gehen am hoechsten ueber dem Standbein, im Rennen am tiefsten. Sie dreht mit dem vorderen Bein.
		const double Zwei = std::cos(4 * Pi * (Takt - P.Stand * .5)), Ueber = std::cos(2 * Pi * (Takt - P.Stand * .5)); S.Schiebe((Oben * (Zwischen(-2.2 + 1.2 * Zwei, -4.2 - 2.4 * Zwei, Lauf)) + Vorn * (Lauf * 1.5) + R * (Zwischen(1.7, .9, Lauf) * Ueber)) * Geht);
		const double Dreht = std::cos(2 * Pi * Takt) * Geht * Punkt(Weg, Vorn); S.Drehe(Becken, Um(Oben, .07 * Dreht)); S.Drehe(Bauch, Um(Oben, -.10 * Dreht) * Um(R, (.015 + .10 * Lauf) * Geht)); S.Drehe(Brust, Um(Oben, -(.06 + .07 * Lauf) * Dreht) * Um(R, .06 * Lauf * Geht)); S.Drehe(Kopf, Um(Oben, (.09 + .02 * Lauf) * Dreht) * Um(R, -.12 * Lauf * Geht));
		// Im Rennen landet der Fuss fast unter der Huefte und stoesst weit hinten ab, die Spur wird schmal. Vorher sass er beim Laufen in der Hocke.
		const double Spur = Zwischen(9., 7., Lauf), Gerade = std::abs(Punkt(Weg, Vorn)), Vorn1 = Zwischen(.44, Zwischen(.46, .36, Lauf), std::max(0., Punkt(Weg, Vorn))), Mitte = (S.Ort(Schenkel).Y + S.Ort(SchenkelL).Y) * .5;
		for (const bool bR : {true, false})
		{
			double T = Takt + (bR ? 0 : .5); T -= std::floor(T); const V H = S.Ort(bR ? Schenkel : SchenkelL); double Vor, Hoch = 0, Ferse = 0; const double Zeh = Lang(S.Ort(bR ? Zehen : ZehenL) - F0[bR ? 0 : 1]);
			if (T < P.Stand)
			{	// steht: genau so schnell nach hinten, wie der Koerper nach vorn geht. Zum Schluss rollt er ueber den Ballen ab.
				const double A = T / P.Stand; Vor = Halb * (Vorn1 - A); Ferse = Zwischen(.75, .95, Lauf) * Glatt((A - .55) / .45) - .22 * (1 - Lauf) * (1 - Glatt(A / .16));
			}
			else
			{
				const double A = (T - P.Stand) / (1 - P.Stand); Vor = Halb * Zwischen(Vorn1 - 1, Vorn1, Glatt(A) * .6 + A * .4); Hoch = Zwischen(9., 27. + 14. * Glatt((Tempo - 420) / 380), Lauf) * std::pow(std::sin(Pi * std::pow(A, .8)), 1.3); Ferse = Zwischen(.75, .95, Lauf) * (1 - Glatt(A / .75)) - .22 * (1 - Lauf) * Glatt((A - .7) / .3);
			}
			const double Roll = std::max(0., Ferse); const V Ziel = V{Zwischen(Zwischen(H.X, F0[bR ? 0 : 1].X, .45), bR ? -Spur : Spur, Gerade * Gerade), Mitte, F0[bR ? 0 : 1].Z} + Weg * Vor + Oben * (Hoch + Zeh * std::sin(Roll)) + Vorn * (Zeh * (1 - std::cos(Roll)));
			BeinZu(S, bR, Misch(F0[bR ? 0 : 1], Ziel, Geht), {}, .10, Ferse * Geht, 1.);
		}
	}
	// Atem und Gewicht, damit er im Stehen nicht einfriert
	const double Ruhig = 1 - Geht; S.Drehe(Brust, Um(R, .012 * std::sin(Zeit * 1.45) * Ruhig) * Um(Oben, .015 * std::sin(Zeit * .37) * Ruhig)); S.Drehe(Kopf, Um(Oben, .05 * std::sin(Zeit * .29 + 1) * Ruhig) * Um(R, .015 * std::sin(Zeit * .47) * Ruhig));
	// Arme gegengleich zu den Beinen, im Laufen angewinkelt
	for (const bool bR : {true, false})
	{
		const Arm A{bR}; const V Aus = A.Aussen(), O = S.Ort(A.Knochen(Oberarm)); const double Mass = Miss(S).Mass, Schwung = -std::cos(2 * Pi * (Takt + (bR ? 0 : .5))) * Geht * std::max(.35, std::abs(Punkt(Weg, Vorn))), L = Lauf * Geht, Atmet = .5 * std::sin(Zeit * 1.45 + (bR ? 0 : .4)) * Ruhig;
		const V Hin = O + (Aus * (Zwischen(8.5, 5.5 - 3. * std::max(0., Schwung), L) + Atmet * .4) + Vorn * (Zwischen(5. + 15. * Schwung, 9. + 20. * Schwung, L) + Atmet) - Oben * Zwischen(48.5 - 3.5 * Schwung * Schwung - std::max(0., Schwung) * 2., 23. - 11. * Schwung, L)) * Mass;
		ArmZu(S, A, Hin, Vorn * -1. + Aus * (.25 - .17 * L) - Oben * (.35 * L), Eins(Vorn * Zwischen(.10 + .25 * Schwung, .85, L) - Oben * Zwischen(1., .10 - .55 * Schwung, L) - Aus * (.12 * L)), Eins(Vorn * Zwischen(1., .25, L) + Oben * L), 1.); Finger(S, A, Zwischen(.30, .62, L), Zwischen(.22, .55, L), 1.);
	}
}
/** Ein Treffer: Der Kopf fliegt herum, Schultern und Rumpf folgen, die Knie geben kurz nach. Seite 1 = von links nach rechts, Zeit in Sekunden seit dem Treffer. */
template <class TSkelett> void Getroffen(TSkelett& S, double Zeit, double Wucht, double Seite, double Stand)
{
	if (Zeit < 0 || Zeit > .9 || Wucht <= 0) return;
	const auto Weich = [](double X) { X = std::clamp(X, 0., 1.); return X * X * (3 - 2 * X); }; const auto Stoss = [&](double Ab) { return Weich((Zeit - Ab) / .07) * (1 - Weich((Zeit - Ab - .07) / .55)) * Wucht; };
	const V Oben{0, 0, 1}, R{-1, 0, 0}; const double K = Stoss(0), B = Stoss(.04), H = Stoss(.08);
	if (Stand > 0) { const V L0 = S.Ort(FussL), R0 = S.Ort(Fuss); S.Schiebe(V{-Seite * 1.5, -5., -3.} * (H * Stand)); BeinZu(S, false, L0, {}, Fussaussen(S, false), 0.); BeinZu(S, true, R0, {}, Fussaussen(S, true), 0.); }
	S.Drehe(Bauch, Um(Oben, -Seite * .10 * B) * Um(R, -.10 * B)); S.Drehe(Brust, Um(Oben, -Seite * .24 * B) * Um(R, -.12 * B)); S.Drehe(Hals, Um(Oben, -Seite * .20 * K) * Um(R, -.06 * K)); S.Drehe(Kopf, Um(Oben, -Seite * .38 * K) * Um(R, -.10 * K) * Um({0, 1, 0}, Seite * .14 * K));
}

/** Bringt das Handgelenk nach Ziel, der Ellbogen zeigt nach Pol. F: wohin die Finger zeigen, T: wohin die Daumenseite zeigt. */
template <class TSkelett> void ArmZu(TSkelett& S, Arm A, V Ziel, V Pol, V F, V T, double Menge, double Knickt = 1.01, double Streck = kStreck)
{
	const EKnochen Unter = A.Knochen(Unterarm), Gelenk = A.Knochen(Hand), M1 = A.Knochen(Mittel1), Z1 = A.Knochen(Zeige1), K1 = A.Knochen(Klein1);
	ArmStelle(S, A, Ziel, Pol, Menge, 3.4, Streck); F = Gelenkig(F, S.Ort(Gelenk) - S.Ort(Unter), Menge, Knickt);
	T = Drehbar(T, F, S.Ort(A.Knochen(Oberarm)) - S.Ort(Unter), S.Ort(Gelenk) - S.Ort(Unter), Menge); const auto Laengs = [&] { return Eins(S.Ort(M1) - S.Ort(Gelenk)); }; const auto Quere = [&] { return Quer(S.Ort(Z1) - S.Ort(K1), Laengs()); };
	const V Achse = Eins(S.Ort(Gelenk) - S.Ort(Unter)); const Q Ganz = Paar(Laengs(), Quere(), F, T);
	S.Drehe(Unter, Um(Achse, Halb(2 * std::atan2(Ganz.X * Achse.X + Ganz.Y * Achse.Y + Ganz.Z * Achse.Z, Ganz.W)) * Menge));
	S.Drehe(Gelenk, Anteil(Paar(Laengs(), Quere(), F, T), Menge));
}
/** Kruemmt die Finger. Fest 1 = Faust, .8 = um einen Griff, 0 = gestreckt. Zeige: eigener Wert fuer den Zeigefinger. */
template <class TSkelett> void Finger(TSkelett& S, Arm A, double Fest, double Zeige, double Menge)
{
	const V F = Eins(S.Ort(A.Knochen(Mittel1)) - S.Ort(A.Knochen(Hand))), T = Quer(S.Ort(A.Knochen(Zeige1)) - S.Ort(A.Knochen(Klein1)), F), N = A.Flaeche(F, T); constexpr double Grad = 3.14159265358979 / 180;
	const auto Krumm = [&](double W) { return F * std::cos(W * Grad) + N * std::sin(W * Grad); };
	for (int I = 0; I < 4; ++I)
	{
		const EKnochen B1 = A.Knochen(static_cast<EKnochen>(Zeige1 + I * 3)), B2 = static_cast<EKnochen>(B1 + 1), B3 = static_cast<EKnochen>(B1 + 2);
		// Lockere Hand: Zum kleinen Finger hin krummer und leicht gefaechert, wie bei jedem Menschen. Im festen Griff liegen alle gleich.
		static const double Kaskade[4] = {-.03, 0, .045, .085}, Faecher[4] = {.10, .02, -.05, -.13}; const double Locker = std::clamp((.55 - Fest) / .3, 0., 1.), W = (I == 0 ? Zeige : Fest) + Kaskade[I] * Locker; const V Quer1 = T * (Faecher[I] * Locker);
		S.Drehe(B1, Von(S.Ort(B2) - S.Ort(B1), Krumm(68 * W) + Quer1, Menge)); const V Letzt = S.Ort(B3) - S.Ort(B2);
		S.Drehe(B2, Von(Letzt, Krumm(160 * W), Menge)); S.Drehe(B3, Von(S.Ort(B3) - S.Ort(B2), Krumm(215 * W), Menge));
	}
	const EKnochen D1 = A.Knochen(Daumen1), D2 = A.Knochen(Daumen2), D3 = A.Knochen(Daumen3); const V Tipp = S.Ort(A.Knochen(Zeige1)) + F * (1.5 - 1.5 * Fest) + N * (4.2 * Fest) - T * (2.2 * Fest);
	S.Drehe(D1, Von(S.Ort(D2) - S.Ort(D1), Tipp - S.Ort(D1), .4 * Menge)); S.Drehe(D2, Von(S.Ort(D3) - S.Ort(D2), Tipp - S.Ort(D2), .7 * Menge));
}

/**
 * Der Hut als fester Koerper, aus denselben Formeln wie hut("Fedora") in Tools/requisiten_bauen.py. Raum des Huts: vorn +Y, links +X, oben +Z, Mitte der Krempe im Ursprung.
 * W: Winkel ab vorn nach links. Q: 0 an der Krone, 1 am Rand.
 */
namespace hut
{
constexpr double Laengs = 1.051, Breit = .938, KroneL = 10.1, KroneB = 8.3, Krempe = 4.9, KrempeB = 4.51, Dick = .30;
inline double Hoch(double W, double Q1) { const double C = std::cos(W), S = std::sin(W); return -2.7 * std::pow(Q1, 1.5) * std::pow(std::max(0., C), 1.3) + 2.4 * std::pow(Q1, 1.7) * std::pow(std::max(0., -C), .9) + .9 * Q1 * Q1 * S * S * (1 - .5 * C); }
inline V Punkt1(double W, double Q1) { return {(KroneB + KrempeB * Q1) * Breit * std::sin(W), (KroneL + Krempe * Q1) * Laengs * std::cos(W), Hoch(W, std::max(0., Q1))}; }
/** Abstand eines Punkts zum Filz. Negativ: darin. */
inline double Abstand(V P)
{
	const double X = P.X / Breit, Y = P.Y / Laengs; double U = -.95, O = 6; for (int I = 0; I < 30; ++I) { const double M = (U + O) / 2, A = X / (KroneB + KrempeB * M), B = Y / (KroneL + Krempe * M); (A * A + B * B > 1 ? U : O) = M; }
	const double Q1 = (U + O) / 2, W = std::atan2(X / (KroneB + KrempeB * Q1), Y / (KroneL + Krempe * Q1)), Weit = Q1 * 4.6;
	if (Q1 < 0) return P.Z > 11.5 ? P.Z - 11.5 : P.Z < 0 ? -P.Z : Weit; // Krone
	const double Rand = std::max(0., Q1 - 1) * 4.6, H = P.Z - Hoch(W, std::min(1., Q1)), Filz = Lang({Rand, H, 0}) - Dick; return P.Z > .3 && P.Z < 11.5 ? std::min(Filz, Weit - .25) : Filz;
}
}
/**
 * Schliesst eine Hand um die Krempe: Die Finger liegen oben auf dem Filz, der Daumen haelt von unten dagegen. Jeder Finger beugt sich, bis er den Filz beruehrt, und keiner geht hindurch.
 * Schluss 0: Hand offen und bereit, 1: Griff. Die Finger folgen einander, wie bei einem echten Griff. Druck: leichtes Nachfassen beim Tragen.
 */
template <class TSkelett> void KrempeFassen(TSkelett& S, Arm A, V Mitte, Q Lage, double Schluss, double Menge, double Druck = 0)
{
	constexpr double Grad = 3.14159265358979 / 180; const auto Weich1 = [](double X) { X = std::clamp(X, 0., 1.); return X * X * (3 - 2 * X); }; const Q Heim = Zurueck(Lage); const auto Weg = [&](V P) { return hut::Abstand(Dreh(Heim, P - Mitte)); };
	const V F = Eins(S.Ort(A.Knochen(Mittel1)) - S.Ort(A.Knochen(Hand))), T = Quer(S.Ort(A.Knochen(Zeige1)) - S.Ort(A.Knochen(Klein1)), F), N = A.Flaeche(F, T); V Kuppe[2]; double Ring = 0;
	for (int I = 0; I < 4; ++I)
	{
		static const double Dick[4] = {.78, .80, .76, .68}, Mitte1[4] = {44, 50, 52, 48}, Faecher[4] = {.07, .02, -.03, -.09};
		const EKnochen B1 = A.Knochen(static_cast<EKnochen>(Zeige1 + I * 3)), B2 = static_cast<EKnochen>(B1 + 1), B3 = static_cast<EKnochen>(B1 + 2); const double Glied[3] = {Lang(S.Ort(B2) - S.Ort(B1)), Lang(S.Ort(B3) - S.Ort(B2)), Lang(S.Ort(B3) - S.Ort(B2)) * .88};
		const double Zu = Weich1(Schluss * 1.24 - .08 * I), Offen = 1 - Zu; const V Flach = Quer(F + T * (Faecher[I] * (1 + .8 * Offen)), N), Von1 = S.Ort(B1); const auto Krumm = [&](double W) { return Flach * std::cos(W * Grad) + N * std::sin(W * Grad); };
		const double P2 = Zwischen(26 + 3 * I, Mitte1[I] + 2.5 * Druck, Zu), P3 = P2 + Zwischen(15, 24 + 1.5 * Druck, Zu); // Beugung der vorderen Gelenke gegen das Grundgelenk
		const auto Platz = [&](double W) { double M = 1e9; V P = Von1; const double Wi[3] = {W, W + P2, W + P3}; for (int J = 0; J < 3; ++J) { const V E = P + Krumm(Wi[J]) * Glied[J]; for (int K = J ? 0 : 3; K <= 6; ++K) M = std::min(M, Weg(Misch(P, E, K / 6.)) - Dick[I]); P = E; } return M; };
		double U = -42, O = I == 3 ? Ring + 9 : 62; /* der kleine Finger ragt ueber den Rand: er folgt dem Ringfinger */ if (Platz(U) > 0) { double W = U; while (W < O && Platz(W + 2) > 0) W += 2; U = W; O = std::min(O, W + 2); for (int K = 0; K < 8; ++K) { const double M = (U + O) / 2; (Platz(M) > 0 ? U : O) = M; } }
		Ring = U; const double W = U - (Offen * (13 + 1.5 * I) + (1 - Menge) * 22); // offen: vor dem Filz, nie hindurch
		S.Drehe(B1, Von(S.Ort(B2) - S.Ort(B1), Krumm(W), Menge)); S.Drehe(B2, Von(S.Ort(B3) - S.Ort(B2), Krumm(W + P2), Menge)); S.Drehe(B3, Von(S.Spitze(B2, B3), Krumm(W + P3), Menge)); if (I < 2) Kuppe[I] = S.Ort(B3) + Krumm(W + P3) * Glied[2];
	}
	// Daumen: Kuppe von unten gegen Zeige- und Mittelfinger, das Gelenk knickt nach aussen, vom Filz weg
	const EKnochen D1 = A.Knochen(Daumen1), D2 = A.Knochen(Daumen2), D3 = A.Knochen(Daumen3); const double Zu = Weich1(Schluss * 1.25 - .25), L1 = Lang(S.Ort(D2) - S.Ort(D1)), L2 = Lang(S.Ort(D3) - S.Ort(D2)), L3 = L2 * .92;
	const V Lok = Dreh(Heim, Misch(Kuppe[0], Kuppe[1], .35) - Mitte); const double W0 = std::atan2(Lok.X / (hut::KroneB + 3.), Lok.Y / (hut::KroneL + 3.)) , Tief = Zwischen(4.6, hut::Dick + .74, Zu);
	const V Unten = Dreh(Lage, V{0, 0, -1.}), Basis = S.Ort(D1), Rand1 = Mitte + Dreh(Lage, hut::Punkt1(W0 + .05, Zwischen(1.25, .84, Zu)) - V{0, 0, Tief});
	// Ist der Hut noch weit weg, liegt der Daumen locker neben dem Zeigefinger, statt nach oben zum Hut zu zeigen
	const double Fern = (1 - Zu) * Weich1((Lang(Rand1 - Basis) - (L1 + L2 + L3) * .95) / 7.); const V Ziel = Misch(Rand1, S.Ort(A.Knochen(Zeige1)) + F * 1.2 + N * 3.4 + T * .6, Fern), Pol = Unten * .8 - F * .5 + T * .35;
	const V Knie1 = Basis + Eins(Misch(Eins(S.Ort(D2) - Basis), Eins(Ziel + Unten * 1.6 - F * 1.2 - Basis), .75)) * L1; S.Drehe(D1, Von(S.Ort(D2) - Basis, Knie1 - Basis, Menge));
	const V E2 = S.Ort(D2), Knie2 = Knick(E2, Ziel, Pol, L2, L3); S.Drehe(D2, Von(S.Ort(D3) - E2, Knie2 - E2, Menge)); S.Drehe(D3, Von(S.Spitze(D2, D3), Ziel - S.Ort(D3), Menge));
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
/**
 * Woelbt die Handflaeche: Ring- und kleiner Finger ziehen ihren Teil der Hand nach innen, wie die Mittelhandknochen bei einem echten Menschen. Hohl 1 = hohle Hand, negativ = flach gestreckt.
 * Die Knochen beginnen im Handgelenk, deshalb bleiben alle Laengen gleich. Figuren ohne diese Knochen bleiben, wie sie sind.
 */
template <class TSkelett> void Handteller(TSkelett& S, Arm X, double Hohl)
{
	if (S.Teller(X.bRechts, 0) < 0 || S.Teller(X.bRechts, 1) < 0) return;
	const V M = S.Ort(X.Knochen(Hand)), F = Eins(S.Ort(X.Knochen(Mittel1)) - M), D = Quer(S.Ort(X.Knochen(Zeige1)) - S.Ort(X.Knochen(Klein1)), F), N = X.Flaeche(F, D);
	for (int I = 0; I < 2; ++I)
	{
		const double W = std::clamp(Hohl, -.35, 1.) * (I ? .26 : .13); const Q R = Von(F, F * std::cos(W) + N * std::sin(W)); S.DreheNr(S.Teller(X.bRechts, I), R);
		const EKnochen B1 = X.Knochen(I ? Klein1 : Ring1); const V Weg = M + Dreh(R, S.Ort(B1) - M) - S.Ort(B1); for (int K = 0; K < 3; ++K) S.SchiebeNr(S.Knochen(static_cast<EKnochen>(B1 + K)), Weg); S.Drehe(B1, R);
	}
}
/**
 * Lebendige Haende: Die Handflaeche ist kein Brett am Unterarm. Das Gelenk schwingt der Bewegung nach, federt aus, haengt locker und atmet mit, die Finger laufen noch etwas spaeter hinterher.
 * Kommt ganz zuletzt ueber jede Haltung. Frei: 1 = die Hand ist leer, 0 = sie haelt etwas oder liegt auf, dann bleibt sie genau dort, wo sie zufasst.
 */
struct FHandleben { struct FHandweg { V Alt, Tempo; double Knick = 0, KnickV = 0, Seit = 0, SeitV = 0, Fern = 0, Frei = 0; }; FHandweg Weg[2]; bool bDa = false; };
template <class TSkelett> void Lebe(TSkelett& S, FHandleben& H, double Sekunden, double Zeit, double Samen, double FreiR, double FreiL)
{
	const Q Zum = Zurueck(S.Seit(Brust)); Sekunden = std::clamp(Sekunden, 0., .1); const bool bNeu = !H.bDa || Sekunden <= 0; H.bDa = true;
	for (const bool bR : {true, false})
	{
		const Arm X{bR}; FHandleben::FHandweg& W = H.Weg[bR ? 0 : 1]; const V HandO = S.Ort(X.Knochen(Hand)), Ell = S.Ort(X.Knochen(Unterarm)), Lokal = Dreh(Zum, HandO - S.Ort(Brust)); const double Soll = std::clamp(bR ? FreiR : FreiL, 0., 1.);
		if (bNeu) { W = {}; W.Alt = Lokal; W.Frei = Soll; }
		W.Frei += (Soll - W.Frei) * std::min(1., Sekunden * 7);
		if (Sekunden > 1e-5) { V T = (Lokal - W.Alt) * (1 / Sekunden); if (Lang(T) > 260) T = Eins(T) * 260.; W.Tempo = W.Tempo + (T - W.Tempo) * std::min(1., Sekunden * 14); } W.Alt = Lokal;
		const V F = Eins(S.Ort(X.Knochen(Mittel1)) - HandO), D = Quer(S.Ort(X.Knochen(Zeige1)) - S.Ort(X.Knochen(Klein1)), F), N = X.Flaeche(F, D), U = Eins(HandO - Ell), Fahrt = Dreh(S.Seit(Brust), W.Tempo);
		// Die Finger bleiben hinter der Bewegung zurueck. Dazu haengt eine lockere Hand etwas durch, am meisten bei waagerechtem Unterarm.
		const double P = Zeit + Samen * 7 + (bR ? 0 : 2.3), Flach = std::sqrt(std::max(0., 1 - U.Z * U.Z)), Haengt = std::clamp(-N.Z, -1., 1.) * Flach * .20 + .07;
		const double KSoll = std::clamp(-Punkt(Fahrt, N) * .0085, -.62, .62) + Haengt + .045 * std::sin(P * .71) + .025 * std::sin(P * 1.63 + 1), SSoll = std::clamp(-Punkt(Fahrt, D) * .0042, -.26, .26) + .03 * std::sin(P * .53 + 2);
		const int Schritte = 1 + static_cast<int>(Sekunden / .012); const double Dt = Sekunden / Schritte; if (bNeu) { W.Knick = KSoll; W.Seit = SSoll; W.Fern = KSoll; }
		for (int I = 0; I < Schritte; ++I) { W.KnickV += ((KSoll - W.Knick) * 210. - W.KnickV * 15.) * Dt; W.Knick += W.KnickV * Dt; W.SeitV += ((SSoll - W.Seit) * 190. - W.SeitV * 17.) * Dt; W.Seit += W.SeitV * Dt; W.Fern += (W.Knick - W.Fern) * std::min(1., Dt * 9); }
		const double M = Glatt(W.Frei); if (M <= 1e-3) continue;
		const double K = std::clamp(W.Knick, -.75, .75) * M, Q1 = std::clamp(W.Seit, -.3, .3) * M; V Neu = Eins(F * std::cos(K) + N * std::sin(K)); Neu = Eins(Neu * std::cos(Q1) + D * std::sin(Q1));
		const double Vorher = std::acos(std::clamp(Punkt(F, U), -1., 1.)); Neu = Gelenkig(Neu, U, 1., std::max(1.01, Vorher)); S.Drehe(X.Knochen(Hand), Von(F, Neu));
		// Finger: ziehen nach und kruemmen sich einzeln, nie alle gleich
		const V F2 = Eins(S.Ort(X.Knochen(Mittel1)) - HandO), D2 = Quer(S.Ort(X.Knochen(Zeige1)) - S.Ort(X.Knochen(Klein1)), F2);
		double Krumm1 = 0;
		for (int I = 0; I < 4; ++I)
		{
			const EKnochen B1 = X.Knochen(static_cast<EKnochen>(Zeige1 + I * 3)), B2 = static_cast<EKnochen>(B1 + 1); const V R1 = Eins(S.Ort(B2) - S.Ort(B1));
			const double Rest = std::acos(std::clamp(Punkt(R1, F2), -1., 1.)), A = std::clamp((W.Fern * .55 + (.03 + .015 * I) * std::sin(P * (.61 + .07 * I) + I * 1.3)) * M, -std::min(.30, Rest), std::max(0., std::min(.35, 1.2 - Rest)));
			Krumm1 += Rest * .25; for (const EKnochen B : {B1, B2}) { const V R2 = Eins(S.Ort(static_cast<EKnochen>(B + 1)) - S.Ort(B)), H2 = X.Flaeche(R2, Quer(D2, R2)); S.Drehe(B, Von(R2, R2 * std::cos(A * (B == B1 ? .7 : .5)) + H2 * std::sin(A * (B == B1 ? .7 : .5)))); }
		}
		Handteller(S, X, (std::min(1., Krumm1 / .75) * .75 + W.Fern * .7 + .10 * std::sin(P * .47)) * M);
	}
}
/** Haende vor dem Koerper uebereinander, die rechte liegt auf der linken: so steht man am Grab. */
template <class TSkelett> void Andacht(TSkelett& S, double Menge)
{
	const V Vorn{0, 1, 0}, Oben{0, 0, 1}; const V Mitte = (S.Ort(Oberarm) + S.Ort(OberarmL)) * .5, Schoss = Mitte - Oben * 54. + Vorn * 17.;
	for (const bool bR : {false, true})
	{
		const Arm X{bR}; const V A = X.Aussen(), F = Eins(A * -.62 - Oben * .78 + Vorn * .06); // Finger zeigen schraeg nach unten zur Mitte
		ArmZu(S, X, Schoss + A * 6.5 + Vorn * (bR ? 3.4 : 0.) + Oben * 5., A * .9 - Vorn * .35 - Oben * .2, F, Quer(Oben * .7 - A * .3 + Vorn * .25, F), Menge); Finger(S, X, bR ? .34 : .28, .25, Menge);
	}
}
/** Aufgespannter Regenschirm in der rechten Faust. Ort: wo die Faust den Stock haelt, Oben: wohin der Stock zeigt. */
struct FStock { V Ort, Oben; };
template <class TSkelett> FStock Beschirmt(TSkelett& S, double Menge, double Zeit)
{
	const V Vorn{0, 1, 0}, Oben{0, 0, 1}, R{-1, 0, 0}; const double Wind = .02 * std::sin(Zeit * .9) + .008 * std::sin(Zeit * 2.3);
	const V Stock = Eins(Oben - Vorn * (.17 + Wind) - R * (.10 - Wind)), Faust = S.Ort(Kopf) + R * 11. + Vorn * 23. - Oben * 41., F = Quer(Vorn - R * .45, Stock), N = Arm{true}.Flaeche(F, Stock);
	ArmZu(S, {true}, Faust - F * 7.8 - N * 2.6, R * .55 - Oben * 1. - Vorn * .3, F, Stock, Menge); Finger(S, {true}, .86, .84, Menge);
	// Der Stock folgt der Hand, sonst schwebt er neben der Faust, solange sie noch unterwegs ist
	const V F1 = Eins(S.Ort(Mittel1) - S.Ort(Hand)), T1 = Quer(S.Ort(Zeige1) - S.Ort(Klein1), F1); return {S.Ort(Hand) + F1 * 7.8 + Arm{true}.Flaeche(F1, T1) * 2.6, Eins(Misch(T1, Stock, .5))};
}
/** Weg durch feste Punkte. Zu jedem Zeitpunkt gibt es einen Ort, dazwischen geht es weich weiter. */
template <class TWert> struct Marke { double Wann; TWert Wert; };
template <class TWert, size_t Zahl> TWert Bahn(const Marke<TWert> (&M)[Zahl], double T)
{
	if (T <= M[0].Wann) return M[0].Wert;
	for (size_t I = 1; I < Zahl; ++I) if (T <= M[I].Wann) return M[I - 1].Wert + (M[I].Wert - M[I - 1].Wert) * Glatt((T - M[I - 1].Wann) / std::max(1e-6, M[I].Wann - M[I - 1].Wann));
	return M[Zahl - 1].Wert;
}

/** Nachladen: was gerade zu sehen ist. Neu haelt die linke Hand, Alt faellt zu Boden. Mass: Laenge laut Vorn, Breite, Hoehe laut Oben. bRund: Trommel, die Achse zeigt nach Vorn. */
struct FLaden { Waffe W, Neu, Alt; bool bNeu = false, bAlt = false, bRund = false; V Mass; };
/**
 * Laedt nach, waehrend die Waffe vor dem Koerper bleibt. T 0 bis 1 ist der ganze Ablauf, Sekunden seine Dauer (nur fuer den Fall des alten Magazins).
 * Magazin raus, Griff an die Huefte, neues hinein, Verschluss ziehen. Revolver: Huelsen ausstossen, Schnelllader. Flinte: aufklappen, zwei Patronen. Karabiner: Ladestreifen von oben, rechte Hand am Verschluss.
 */
template <class TSkelett> FLaden Lade(TSkelett& S, double Menge, V Richtung, int Form, double T, double Stand = 0, double Sekunden = 1)
{
	T = std::clamp(T, 0., 1.); FLaden L; L.W = Ziele(S, Menge, Richtung, Form, Stand); const double E = Glatt(T / .15) * (1 - Glatt((T - .84) / .16)) * Menge; if (E <= 1e-4) return L;
	const Arm Re{true}, Li{false}; const V Oben{0, 0, 1}; const bool bLang = Form >= 2 && Form <= 4, bAltes = Form != 2 && Form != 3; const V D = Eins(V{L.W.Vorn.X, L.W.Vorn.Y, 0}), R = Kreuz(D, Oben) * -1.;
	if (bLang) { S.Drehe(Brust, Um(Oben, -.42 * E)); S.Drehe(Kopf, Um(Oben, .34 * E)); } // die linke Schulter geht zurueck, sonst ist zwischen ihr und der Waffe kein Platz fuer den Arm
	S.Drehe(Kopf, Um(R, .20 * E) * Um(Oben, .06 * E)); const V SR = S.Ort(Oberarm), Mitte = (SR + S.Ort(OberarmL)) * .5;
	// Die rechte Hand holt die Waffe heran und kippt sie so, dass die linke gut herankommt
	const double Kipp = Form == 1 ? Zwischen(.75, -.30, Glatt((T - .20) / .20)) * (1 - Glatt((T - .72) / .10)) : Form == 2 ? -.42 * Glatt((T - .10) / .12) * (1 - Glatt((T - .80) / .09)) + .06 : Form == 3 ? .10 : Form == 4 ? .26 : .38, Neig = Form == 1 ? .25 : bLang ? .16 : .34;
	const double Stoss = Glatt((T - .66) / .035) * (1 - Glatt((T - .70) / .05)); // das neue Magazin schlaegt an
	const V Vorn1 = Eins(D * std::cos(Kipp) + Oben * std::sin(Kipp) - R * (bLang ? .20 : .16)), Hoch1 = Quer(Oben * std::cos(Neig) + R * std::sin(Neig), Vorn1), Ort1 = (bLang ? SR + D * (Form == 4 ? 31. : 37.) - R * 4. - Oben * (Form == 4 ? 17. : 19.) : Mitte + D * 34. + R * 6. - Oben * 12.) + Oben * (1.2 * Stoss);
	const double Ballen = Lang(S.Ort(Mittel1) - S.Ort(Hand)), Riegel = Form == 3 ? Glatt((T - .74) / .05) * (1 - Glatt((T - .85) / .07)) : 0, Zug3 = Glatt((T - .78) / .035) * (1 - Glatt((T - .82) / .035));
	{
		const V N = Kreuz(Vorn1, Hoch1), Griff = Ort1 - Hoch1 * 4.5 - Vorn1 * (Ballen + .5) - N * 2.6;
		ArmZu(S, Re, Griff + (Vorn1 * (8. - 6. * Zug3) - N * 5. + Hoch1 * 6.) * Riegel, R * .7 - Oben, Vorn1 - Hoch1 * .12, Hoch1, E, 1.22); if (Riegel > 0) Finger(S, Re, .50, .40, Riegel);
	}
	const V F1 = Eins(S.Ort(Mittel1) - S.Ort(Hand)), T1 = Quer(S.Ort(Zeige1) - S.Ort(Klein1), F1), N1 = Kreuz(F1, T1); L.W.Vorn = Eins(F1 + T1 * .12); L.W.Oben = Quer(T1, L.W.Vorn); L.W.Ort = S.Ort(Hand) + L.W.Vorn * (Ballen + .5) + N1 * 2.6 + L.W.Oben * 4.5;
	if (Riegel > 0) { L.W.Vorn = Eins(Misch(L.W.Vorn, Vorn1, Riegel)); L.W.Oben = Quer(Misch(L.W.Oben, Hoch1, Riegel), L.W.Vorn); L.W.Ort = Misch(L.W.Ort, Ort1, Riegel); } // die Linke haelt, die Rechte ist am Verschluss
	const V WV = L.W.Vorn, WO = L.W.Oben, WR = Kreuz(WV, WO) * -1.;
	// Wo das Teil sitzt, wohin man es herauszieht und wie die linke Hand es haelt. Rel: Mitte des Teils von der Faust aus.
	V Sitzt, Zug, F, N, Rel; switch (Form)
	{
	case 1: Sitzt = L.W.Ort - WV * 1. + WO * 2.4 - WR * 3.4; Zug = Eins(WV * -.9 - WR * .5); F = WR * .7 + WV * .6 + WO * .25; N = WO * .55 + WR * .8 - WV * .3; Rel = WV * 3.5 + WO * 1.5; L.Mass = {3.4, 3.4, 3.4}; L.bRund = true; break;
	case 2: Sitzt = L.W.Ort - WV * 1. + WO * 5.2; Zug = Eins(WV * -.35 + WO * .55 - WR * .7); F = WR * .75 + WV * .5; N = WO * -1.; Rel = WV * 4. - WO * 1.5; L.Mass = {6.5, 4.2, 2.}; break;
	case 3: Sitzt = L.W.Ort + WV * 9. + WO * 6.6; Zug = WO; F = WR * .75 + WV * .5; N = WO * -1.; Rel = WO * -2.; L.Mass = {7., 1.4, 4.5}; break;
	case 4: Sitzt = L.W.Ort + WV * 13. - WO * 4.5; Zug = Eins(WR * -1. - WO * .35); F = WR * .85 + WV * .35; N = WO; Rel = WO * 7.6; L.Mass = {8., 13., 13.}; L.bRund = true; break;
	default: Sitzt = L.W.Ort - WO * 4.5 - WV * 1.4; Zug = WO * -1. - WV * .15; F = WR * .75 + WV * .45 + WO * .35; N = Kreuz(WO, Eins(F)); Rel = WO * 6.8; L.Mass = {3., 2., 11.}; break;
	}
	F = Eins(F); N = Quer(N, F); const V Tw = Kreuz(F, N); const double BL = Lang(S.Ort(MittelL1) - S.Ort(HandL)) * .95;
	const V An = Sitzt - Rel, Raus = An + Zug * 12., Fh = Eins(Oben * -.86 + D * .42 + R * .05), Nh = Quer(R, Fh), Th = Kreuz(Fh, Nh); const V Tasche = S.Ort(SchenkelL) + Dreh(S.Seit(Becken), {8.5, 6., 7.}) + Fh * 2.;
	const V Schlitten = Form == 1 ? L.W.Ort + WV * 4. + WO * 2. - WR * 3.6 : Form == 2 ? L.W.Ort + WV * 24. - WO * 4. : Form == 3 ? L.W.Ort + WV * 24. - WO * 3.6 : L.W.Ort + (WV * (Form == 4 ? 5. : -.5) + WO * 6.6), Fs = Eins(Form == 1 ? WV * .5 + WO * .6 + WR * .3 : bLang && Form != 4 ? WV * .72 + WR * .62 + WO * .1 : WR * .92 + WV * .25), Ns = Quer(Form == 1 ? WR : bLang && Form != 4 ? WO * .88 + WR * .35 : WO * -1., Fs), Ts = Kreuz(Fs, Ns), Hin = Form == 1 || Form == 2 || Form == 3 ? V{} : WV * -4.2;
	V C, Fz, Tz; double Fest;
	const auto Lauf1 = [&](const V& A, const V& B, double Ab, double Bis) { return Misch(A, B, Glatt((T - Ab) / (Bis - Ab))); };
	if (T < .30 && bAltes) { C = T < .15 ? An : Lauf1(An, Raus, .15, .245); Fz = F; Tz = Tw; if (T > .245) { C = Lauf1(Raus, Tasche, .245, .42); Fz = Lauf1(F, Fh, .245, .40); Tz = Lauf1(Tw, Th, .245, .40); } Fest = T < .25 ? .60 : Zwischen(.60, .22, (T - .25) / .05); }
	else if (T < .45) { const V Los = bAltes ? Raus : Form == 2 ? Schlitten : L.W.Ort + WV * 26. - WO * 4.; const double Ab = bAltes ? .245 : Form == 2 ? .17 : .04; C = Lauf1(Los, Tasche, Ab, .42); Fz = Lauf1(bAltes ? F : Fs, Fh, Ab, .40); Tz = Lauf1(bAltes ? Tw : Ts, Th, Ab, .40); Fest = Zwischen(.22, .58, Glatt((T - .39) / .05)); }
	else if (T < .71) { C = T < .63 ? Lauf1(Tasche, Raus, .45, .63) + (D * 11. - R * 5.) * std::sin(3.14159265358979 * Glatt((T - .45) / .18)) : Lauf1(Raus, An, .63, .69); Fz = Lauf1(Fh, F, .45, .62); Tz = Lauf1(Th, Tw, .45, .62); Fest = .58; }
	else { const double Bis = Form == 2 ? .84 : Form >= 3 ? .80 : .775, Unter = std::sin(3.14159265358979 * Glatt((T - .71) / (Bis - .71))); C = Lauf1(An, Schlitten, .71, Bis) + (Form == 1 ? WR * -5. : bLang && Form != 4 ? WO * -4. : WO * 5.) * Unter + Hin * (Glatt((T - .795) / .035) * (1 - Glatt((T - .835) / .03))); Fz = Lauf1(F, Fs, .71, Bis); Tz = Lauf1(Tw, Ts, .71, Bis); Fest = .58 - .30 * Unter; }
	Fz = Eins(Fz); Tz = Quer(Tz, Fz); const V Nz = Kreuz(Tz, Fz); const double EL = Glatt(T / .13) * (1 - Glatt((T - .85) / .15)) * Menge;
	ArmZu(S, Li, C - Fz * BL - Nz * 2.6, R * -.55 - Oben - D * .15, Fz, Tz, EL, 1.15); Finger(S, Li, Fest, Fest * .92, EL);
	// Das neue Teil sitzt fest in der Hand und rutscht am Ende genau in die Waffe
	const V F2 = Eins(S.Ort(MittelL1) - S.Ort(HandL)), T2 = Quer(S.Ort(ZeigeL1) - S.Ort(KleinL1), F2), N2 = Kreuz(T2, F2); const auto Mit = [&](V P) { return F2 * Punkt(P, F) + T2 * Punkt(P, Tw) + N2 * Punkt(P, N); };
	if (T > .435 && T < .72) { const double Passt = Glatt((T - .61) / .05); L.bNeu = true; L.Neu.Ort = Misch(S.Ort(HandL) + F2 * BL + N2 * 2.6 + Mit(Rel), Sitzt + Zug * (12. * (1 - Glatt((T - .63) / .06))), Passt); L.Neu.Vorn = Eins(Misch(Mit(WV), WV, Passt)); L.Neu.Oben = Quer(Misch(Mit(WO), WO, Passt), L.Neu.Vorn); }
	if (bAltes && Form != 1 && T > .12 && T < .80)
	{
		const double Fall = std::max(0., T - .255) * Sekunden; L.bAlt = true; L.Alt.Ort = (T < .15 ? Sitzt : Sitzt + Zug * (12. * Glatt((T - .15) / .095))) - Oben * (490. * Fall * Fall) + D * (18. * Fall); L.Alt.Vorn = Dreh(Um(R, 4. * Fall), WV); L.Alt.Oben = Dreh(Um(R, 4. * Fall), WO);
		if (L.Alt.Ort.Z < 1.5) { L.Alt.Ort.Z = 1.5; L.Alt.Oben = L.bRund ? L.Alt.Oben : Quer(D, Oben); L.Alt.Vorn = L.bRund ? Oben : Oben * -1.; if (L.bRund) L.Alt.Oben = Quer(D, L.Alt.Vorn); }
	}
	return L;
}

/** Absprung: Er geht kurz in die Knie, die Arme holen nach hinten aus. Menge 1 ist der tiefste Punkt, Kraft 0 bis 1 wie tief. */
template <class TSkelett> void Absprung(TSkelett& S, double Menge, double Kraft = 1)
{
	if (Menge <= 0) return;
	const V R{-1, 0, 0}, Vorn{0, 1, 0}, Oben{0, 0, 1}; const double Mass = Miss(S).Mass, T = Menge * Kraft; const V L0 = S.Ort(FussL), R0 = S.Ort(Fuss); const double AL = Fussaussen(S, false), AR = Fussaussen(S, true);
	S.Schiebe(V{0, -6., -17.} * T); BeinZu(S, false, L0, {}, AL, 0., T); BeinZu(S, true, R0, {}, AR, 0., T);
	S.Drehe(Bauch, Um(R, .26 * T)); S.Drehe(Brust, Um(R, .14 * T)); S.Drehe(Hals, Um(R, -.14 * T)); S.Drehe(Kopf, Um(R, -.18 * T));
	for (const bool bR : {true, false}) { const Arm A{bR}; const V Aus = A.Aussen(); ArmZu(S, A, S.Ort(A.Knochen(Oberarm)) + (Aus * 12. - Vorn * 17. - Oben * 42.) * Mass, Aus * .4 - Vorn - Oben * .1, Oben * -1. - Vorn * .30, Vorn * .9 - Aus * .2, T); Finger(S, A, .34, .28, T); }
}
/**
 * In der Luft. Steig: 1 springt gerade ab, 0 oben, -1 faellt schnell. Lauf 0: aus dem Stand, die Arme schwingen nach vorn hoch, die Beine strecken sich, ziehen an und strecken sich wieder dem Boden entgegen.
 * Lauf 1: ein grosser Schritt, ein Bein voraus, das andere hinten, die Arme gegengleich. bLinksVor: welches Bein voraus ist.
 */
template <class TSkelett> void InDerLuft(TSkelett& S, double Menge, double Steig, double Zeit = 0, double Lauf = 0, bool bLinksVor = true)
{
	if (Menge <= 0) return;
	const V R{-1, 0, 0}, Vorn{0, 1, 0}, Oben{0, 0, 1}; const double Auf = Glatt(std::clamp(Steig, 0., 1.)), Ab = Glatt(std::clamp(-Steig, 0., 1.)), Top = 1 - Auf - Ab, Mass = Miss(S).Mass;
	const auto Drei = [&](double A, double M, double B) { return A * Auf + M * Top + B * Ab; }; const auto Weich = [&](double Stand1, double Lauf1) { return Stand1 + (Lauf1 - Stand1) * Lauf; };
	S.Drehe(Bauch, Um(R, Weich(Drei(-.02, .14, .12), Drei(.06, .12, .10)) * Menge)); S.Drehe(Brust, Um(R, Drei(-.03, .07, .06) * Menge)); S.Drehe(Kopf, Um(R, Drei(-.02, .02, .10) * Menge));
	for (const bool bR : {false, true})
	{
		const bool bVor = bR != bLinksVor; const V H = S.Ort(bR ? Schenkel : SchenkelL), F0 = S.Ort(bR ? Fuss : FussL); const double Bein = Lang(S.Ort(bR ? Wade : WadeL) - H) + Lang(F0 - S.Ort(bR ? Wade : WadeL));
		const double Nah = Weich(bVor ? Drei(.965, .84, .95) : Drei(.955, .79, .93), bVor ? Drei(.80, .82, .955) : Drei(.965, .84, .86)), Vor1 = Weich(bVor ? Drei(.03, .20, .16) : Drei(-.06, .06, .05), bVor ? Drei(.52, .62, .40) : Drei(-.46, -.46, -.10)), Zeh = Weich(Drei(.80, .42, .10), bVor ? Drei(.20, .15, -.05) : Drei(.90, .75, .35));
		BeinZu(S, bR, Misch(F0, H + Eins(Oben * -1. + Vorn * Vor1 + R * (bR ? .05 : -.05)) * (Bein * Nah), Menge), {}, .14, Zeh * Menge, Menge);
	}
	for (const bool bR : {true, false})
	{
		const Arm A{bR}; const V Aus = A.Aussen(); const bool bVor = bR == bLinksVor; const double W = std::sin(Zeit * 5. + (bR ? 0 : 1.1)) * 1.2; // der Arm gegenueber geht mit dem Bein nach vorn
		const double Z = Weich(Drei(33., 22., 15.), bVor ? Drei(28., 27., 20.) : Drei(-18., -15., 2.)) + W, X = Weich(Drei(9., 19., 25.), bVor ? Drei(6., 9., 19.) : Drei(14., 18., 24.)), T = Weich(Drei(10., 27., 29.), bVor ? Drei(20., 21., 27.) : Drei(36., 34., 32.));
		const V Ziel = S.Ort(A.Knochen(Oberarm)) + (Aus * X + Vorn * Z - Oben * T) * Mass, Unten1 = Oben * -1.;
		ArmZu(S, A, Ziel, Aus * .55 - Vorn * .7 - Oben * .8, Misch(Vorn * .85 + Aus * .10 + Oben * .10, Unten1 * .75 + Aus * .35 + Vorn * .3, std::clamp((T - 14.) / 18., 0., 1.)), Oben * .8 + Vorn * .5 - Aus * .1, Menge); Finger(S, A, Drei(.30, .22, .14), Drei(.24, .16, .10), Menge);
	}
}
/** Wo etwas Getragenes sitzt: Griffpunkt, Richtung nach vorn und nach oben. */
struct FLast { V Ort, Vorn{0, 1, 0}, Oben{0, 0, 1}; };
/** Daumenseite, wenn die Finger nach F und die Handflaeche nach N zeigen sollen. */
inline V Daumen(Arm A, V F, V N) { return A.bRechts ? Kreuz(N, F) : Kreuz(F, N); }
template <class TSkelett> V Handmitte(const TSkelett& S, Arm A, V& F, V& N) { F = Eins(S.Ort(A.Knochen(Mittel1)) - S.Ort(A.Knochen(Hand))); N = Eins(A.Flaeche(F, Quer(S.Ort(A.Knochen(Zeige1)) - S.Ort(A.Knochen(Klein1)), F))); return S.Ort(A.Knochen(Hand)) + F * 8. + N * 2.6; }
/** Traegt eine Kiste vor dem Bauch, beide Haende an den Seiten. Breit: halbe Breite der Kiste. */
template <class TSkelett> FLast Trage(TSkelett& S, double Menge, double Breit = 22.)
{
	const V R{-1, 0, 0}, Vorn{0, 1, 0}, Oben{0, 0, 1}; const double Mass = Miss(S).Mass; S.Drehe(Bauch, Um(R, -.05 * Menge)); S.Drehe(Brust, Um(R, -.04 * Menge));
	const V Mitte = (S.Ort(Oberarm) + S.Ort(OberarmL)) * .5 + (Vorn * 35. - Oben * 37.) * Mass; V P[2];
	for (const bool bR : {true, false})
	{
		const Arm A{bR}; const V Aus = A.Aussen(), F = Eins(Vorn * .86 - Oben * .42 - Aus * .06), N = Quer(Aus * -1., F); V F1, N1;
		ArmZu(S, A, V{0, Mitte.Y, Mitte.Z} + Aus * (Breit + 2.6) - F * 8., Aus * .55 - Vorn * .75 - Oben * .7, F, Daumen(A, F, N), Menge); Finger(S, A, .22, .18, Menge); P[bR] = Handmitte(S, A, F1, N1);
	}
	FLast L; L.Ort = (P[0] + P[1]) * .5 - Oben * 12.; return L;
}
/** Haelt etwas in der rechten Hand. Reich 0: Der Arm haengt, 1: Er haelt es jemandem hin. bGriff: haengt an einem Griff wie ein Koffer, sonst liegt es in den Fingern. */
template <class TSkelett> FLast Halte(TSkelett& S, double Menge, double Reich, bool bGriff, double Weiter = 0.)
{
	const Arm A{true}; const V R{-1, 0, 0}, Vorn{0, 1, 0}, Oben{0, 0, 1}, Schulter = S.Ort(Oberarm); const double Mass = Miss(S).Mass, W = Glatt(Reich);
	const V Unten1 = Schulter + (R * (bGriff ? 13. : 9.) + Vorn * 2. - Oben * (bGriff ? 47. : 45.)) * Mass, Hin = Schulter + (R * -3. + Vorn * (37. + Weiter) - Oben * (19. - .3 * Weiter)) * Mass; // Weiter: im Sitzen muss er sich ueber den Tisch strecken
	if (Weiter > 0.) { S.Drehe(Bauch, Um(R, .10 * W * Menge)); S.Drehe(Brust, Um(R, .08 * W * Menge)); }
	const V F = Eins(Misch(Oben * -1. + Vorn * .10, Vorn + Oben * .10, W)), N = Quer(R * -1., F); S.Drehe(Brust, Um(Oben, .10 * W * Menge));
	ArmZu(S, A, Misch(Unten1, Hin, W) - Oben * (std::sin(W * 3.14159) * 3.), R * .5 - Vorn * .9 - Oben * (.2 + .6 * W), F, Daumen(A, F, N), Menge); Finger(S, A, bGriff ? .86 : .30, bGriff ? .84 : .24, Menge);
	V F1, N1; const V M = Handmitte(S, A, F1, N1); FLast L; L.Ort = M; if (bGriff) return L; L.Ort = M + F1 * 4.; L.Vorn = F1; L.Oben = N1; return L;
}
/** Halbe Laenge, halbe Breite und Dicke des aufgeschlagenen Buchs, wie handbuch() in Tools/beute_bauen.py. */
constexpr double kBuchLang = 7.5, kBuchBreit = 10.3, kBuchDick = 1.25;
/** Tiefster (oben = false) oder hoechster Punkt einer Hand ueber dem Buchdeckel, nur dort, wo das Buch ist. Mit der Dicke der Finger. */
template <class TSkelett> double BuchHoehe(const TSkelett& S, Arm A, const FLast& L, bool bHoechster)
{
	const V Quer1 = Kreuz(L.Oben, L.Vorn); double M = bHoechster ? -99. : 99.; const auto Nimm = [&](V P, double Dick) { const V D = P - L.Ort; if (std::abs(Punkt(D, L.Vorn)) > kBuchLang + Dick || std::abs(Punkt(D, Quer1)) > kBuchBreit + Dick) return; const double H = Punkt(D, L.Oben); M = bHoechster ? std::max(M, H + Dick) : std::min(M, H - Dick); };
	const auto Strecke = [&](V P, V E, double Dick) { for (int I = 0; I <= 5; ++I) Nimm(Misch(P, E, I / 5.), Dick); };
	for (int I = 0; I < 5; ++I)
	{
		const EKnochen B1 = A.Knochen(I < 4 ? static_cast<EKnochen>(Zeige1 + I * 3) : Daumen1), B2 = A.Knochen(I < 4 ? static_cast<EKnochen>(Zeige2 + I * 3) : Daumen2), B3 = A.Knochen(I < 4 ? static_cast<EKnochen>(Zeige3 + I * 3) : Daumen3); const double Dick = I == 4 ? .95 : .80;
		Strecke(S.Ort(A.Knochen(Hand)), S.Ort(B1), 1.3); Strecke(S.Ort(B1), S.Ort(B2), Dick); Strecke(S.Ort(B2), S.Ort(B3), Dick); Strecke(S.Ort(B3), S.Spitze(B2, B3), Dick);
	}
	return M;
}
/** Schreibt etwas auf: links das Notizbuch, rechts schreibt er, der Blick geht hinunter. Ohne bSchreibt liest er nur: Die Rechte liegt auf der Seite und streicht ab und zu darueber. Das Buch liegt auf der linken Hand, nie darin. */
template <class TSkelett> FLast Notiere(TSkelett& S, double Menge, double Zeit, bool bSchreibt = true, double Hoeher = 0.)
{
	const V R{-1, 0, 0}, Vorn{0, 1, 0}, Oben{0, 0, 1}; const double Mass = Miss(S).Mass, Schaut = .5 + .5 * std::tanh(3. * std::sin(Zeit * .9)); // zwischendurch schaut er hoch
	S.Drehe(Hals, Um(R, .16 * Schaut * Menge)); S.Drehe(Kopf, Um(R, .24 * Schaut * Menge));
	const V Buch = (S.Ort(Oberarm) + S.Ort(OberarmL)) * .5 + (Vorn * 33. - Oben * (27. - Hoeher) - R * 3.) * Mass, Nach = Eins(Oben - Vorn * .35); FLast L;
	{	// Linke Hand flach darunter. Erst liegt die Hand, dann kommt das Buch obendrauf.
		const Arm A{false}; const V F = Quer(R * .75 + Vorn * .65, Nach), N = Nach; ArmZu(S, A, Buch - F * 9. - N * 3., A.Aussen() * .6 - Oben - Vorn * .2, F, Daumen(A, F, N), Menge); Finger(S, A, .07, .05, Menge);
		V F1, N1; L.Ort = Handmitte(S, A, F1, N1); L.Oben = N1; L.Vorn = Quer(Vorn, N1); L.Ort = L.Ort + L.Oben * std::clamp(BuchHoehe(S, A, L, true), -3., 6.);
	}
	const Arm A{true}; const V Rechts = Kreuz(L.Vorn, L.Oben) * (Punkt(Kreuz(L.Vorn, L.Oben), R) < 0 ? -1. : 1.);
	// Rechte Hand immer ueber der Seite, Handflaeche nach unten
	const double B = std::pow(.5 + .5 * std::sin(Zeit * .8), 12.), Z = Zeit * 7.; const V F = bSchreibt ? Quer(L.Vorn * .72 - Rechts * .55, L.Oben) : Quer(L.Vorn * .80 - Rechts * .50, L.Oben), N = Eins(L.Oben * -1. + Rechts * (bSchreibt ? -.35 : -.05));
	const V Spitze = L.Ort + L.Oben * kBuchDick + (bSchreibt ? Rechts * (4. + 3. * std::sin(Zeit * 1.3)) + L.Vorn * (.6 * std::sin(Z)) + L.Oben * (.4 + .4 * std::sin(Z * 1.7)) : Rechts * (7. - 8. * B) - L.Vorn * 1.5 + L.Oben * (.2 + 1.2 * B));
	const V F1 = Eins(F - L.Oben * (bSchreibt ? .30 : .16)); const double Fest = bSchreibt ? .50 : .16;
	ArmZu(S, A, Spitze - F1 * (bSchreibt ? 13. : 16.) + L.Oben * (bSchreibt ? 6.4 : 3.6), R * .7 - Oben - Vorn * .2, F1, Daumen(A, F1, Quer(N, F1)), Menge); Finger(S, A, Fest, bSchreibt ? .36 : .12, Menge);
	return L;
}
/** Drueckt eine Tuer auf: flache Hand an der Stange. Punkt: wo sie aufliegt, Rein: wohin es geht, beides im Raum der Figur. */
template <class TSkelett> void Druecke(TSkelett& S, bool bRechts, V Punkt1, V Rein, double Menge)
{
	if (Menge <= 0) return;
	const Arm A{bRechts}; const V Oben{0, 0, 1}, Vorn{0, 1, 0}, Aus = A.Aussen(); Rein = Eins(Rein);
	const V F = Eins(Quer(Oben - Aus * .25, Rein) + Rein * .22); S.Drehe(Bauch, Um({-1, 0, 0}, .05 * Menge)); S.Drehe(Brust, Um(Oben, (bRechts ? .10 : -.10) * Menge));
	ArmZu(S, A, Punkt1 - F * 8.2 - Rein * 2.4, Aus * .55 - Oben - Vorn * .15, F, Quer(Aus * -1., F), Menge); Finger(S, A, .26, .20, Menge);
}
/** Schwimmen: Zug 0 tritt er aufrecht Wasser, 1 krault er flach nach vorn. Zeit laeuft mit dem Tempo, eine Runde je 2 pi. Das Becken bleibt, wo es ist, nur beim Wassertreten sinkt es tiefer. */
template <class TSkelett> void Schwimmen(TSkelett& S, double Menge, double Zug, double Zeit)
{
	if (Menge <= 0) return;
	const V R{-1, 0, 0}, Vorn{0, 1, 0}, Oben{0, 0, 1}; const double Mass = Miss(S).Mass, Neig = (.16 + 1.14 * Zug) * Menge, Roll = .20 * Zug * std::sin(Zeit) * Menge;
	S.Schiebe(Oben * (-44. * (1 - Zug) * Menge)); const Q Lage = Um(R, Neig) * Um(Oben, Roll); S.Drehe(Becken, Lage);
	const V Kopfwaerts = Dreh(Lage, Oben), Bauchwaerts = Dreh(Lage, Vorn), Seit = Dreh(Lage, R);
	S.Drehe(Hals, Um(R, -.42 * Zug * Menge)); S.Drehe(Kopf, Um(R, -.40 * Zug * Menge));
	for (const bool bR : {false, true})
	{	// Beine: beim Kraulen kleine schnelle Schlaege aus der Huefte, beim Wassertreten ruehren sie im Kreis
		const V H = S.Ort(bR ? Schenkel : SchenkelL), F0 = S.Ort(bR ? Fuss : FussL); const double Bein = Lang(S.Ort(bR ? Wade : WadeL) - H) + Lang(F0 - S.Ort(bR ? Wade : WadeL)), P = Zeit * (1 + 2 * Zug) + (bR ? 0 : 3.14159), Aus = bR ? 1. : -1.;
		const V Schlag = Kopfwaerts * -1. + Bauchwaerts * (.15 * std::sin(P)), Ruehr = Kopfwaerts * -1. + Bauchwaerts * (.30 + .16 * std::sin(P)) + Seit * (Aus * (.12 + .10 * std::cos(P)));
		const V Ziel = H + Eins(Misch(Ruehr, Schlag, Zug)) * (Bein * (.80 + .16 * Zug)); BeinZu(S, bR, Misch(F0, Ziel, Menge), Lage, .14, (.30 + .75 * Zug) * Menge, Menge);
		const EKnochen F = bR ? Fuss : FussL; const V Zeh = Eins(S.Ort(bR ? Zehen : ZehenL) - S.Ort(F)); S.Drehe(F, Anteil(Von(Zeh, Eins(Kopfwaerts * -1. - Bauchwaerts * .1)), Zug * Menge)); // Fuesse gestreckt
	}
	for (const bool bR : {true, false})
	{	// Arme: vorn eintauchen, unter dem Bauch durchziehen, mit hohem Ellbogen ueber dem Wasser wieder nach vorn
		const Arm A{bR}; const V Aus = A.Aussen(), Neben = Seit * (bR ? 1. : -1.); const double P = Zeit + (bR ? 0 : 3.14159), C = std::cos(P), N = std::sin(P), Weit = 47. - 9. * std::max(0., -N) - 5. * std::max(0., N);
		const V Schulter = S.Ort(A.Knochen(Oberarm)), Kraul = Schulter + (Kopfwaerts * (C * Weit) + Bauchwaerts * (N * Weit * .82) + Neben * (6. + 12. * std::max(0., -N))) * Mass;
		const V Treten = Schulter + (Vorn * (30. + 5. * std::cos(Zeit * 1.3 + (bR ? 0 : .9))) + Aus * (17. + 13. * std::sin(Zeit * 1.3)) - Oben * 20.) * Mass;
		const V Ziel = Misch(Treten, Kraul, Zug), Pol = Misch(Aus * .8 - Oben * .6, Neben * .8 - Bauchwaerts * .7, Zug), Zeigt = Misch(Vorn * .8 + Aus * .2, Eins(Kopfwaerts * C + Bauchwaerts * N + Kopfwaerts * .25), Zug), Flach = Misch(Oben * -1., Bauchwaerts * C - Kopfwaerts * N, Zug);
		ArmZu(S, A, Ziel, Pol, Zeigt, Flach, Menge); Finger(S, A, .10, .06, Menge);
	}
}
/** Aus dem Wasser die Leiter hinauf: Haende und Fuesse greifen abwechselnd nach. Teil 0 unten bis 1 oben. */
template <class TSkelett> void Leiter(TSkelett& S, double Menge, double Teil)
{
	if (Menge <= 0) return;
	const V R{-1, 0, 0}, Vorn{0, 1, 0}, Oben{0, 0, 1}; const double Mass = Miss(S).Mass, W = Teil * 12.566;
	S.Drehe(Bauch, Um(R, .10 * Menge)); S.Drehe(Kopf, Um(R, -.22 * Menge));
	for (const bool bR : {false, true})
	{
		const double Heb = .5 + .5 * std::sin(W + (bR ? 0 : 3.14159)); const V H = S.Ort(bR ? Schenkel : SchenkelL), F0 = S.Ort(bR ? Fuss : FussL); const double Bein = Lang(S.Ort(bR ? Wade : WadeL) - H) + Lang(F0 - S.Ort(bR ? Wade : WadeL));
		BeinZu(S, bR, Misch(F0, H + Oben * (-Bein * (.93 - .34 * Heb)) + Vorn * (12. + 9. * Heb), Menge), {}, .10, .15 * Menge, Menge);
		const Arm A{!bR}; const V Schulter = S.Ort(A.Knochen(Oberarm)); ArmZu(S, A, Schulter + (Vorn * 36. + Oben * (-8. + 30. * Heb) - A.Aussen() * 3.) * Mass, A.Aussen() * .6 - Oben, Vorn * .4 + Oben * .8, Vorn * .9 - A.Aussen() * .3, Menge); Finger(S, A, .95, .95, Menge);
	}
}
/** Landung: Die Knie federn, der Oberkoerper geht mit nach vorn, dann richtet er sich auf. Zeit in Sekunden seit dem Aufsetzen, Wucht 0 bis 1. */
constexpr double LandeZeit = .55;
template <class TSkelett> void Landung(TSkelett& S, double Zeit, double Wucht)
{
	if (Zeit < 0 || Zeit >= LandeZeit || Wucht <= 0) return;
	const V R{-1, 0, 0}; const double M = Glatt(Zeit / .10) * (1 - Glatt((Zeit - .12) / (LandeZeit - .12))), T = M * std::clamp(Wucht, 0., 1.); const V L0 = S.Ort(FussL), R0 = S.Ort(Fuss); const double AL = Fussaussen(S, false), AR = Fussaussen(S, true);
	S.Schiebe(V{0, -5., -15.} * T); BeinZu(S, false, L0, {}, AL, 0., 1. * T); BeinZu(S, true, R0, {}, AR, 0., 1. * T);
	S.Drehe(Bauch, Um(R, .26 * T)); S.Drehe(Brust, Um(R, .12 * T)); S.Drehe(Hals, Um(R, -.12 * T)); S.Drehe(Kopf, Um(R, -.14 * T));
}

/**
 * Geducktes Gehen und Hocken in der Deckung. Tief 0 bis 1: gebueckt schleichen bis hinter einem Wagen hocken. Stand 1: Die Fuesse stellen sich versetzt hin, links vorn, rechts auf dem Ballen; 0: sie laufen weiter wie in der Animation.
 * Die Huefte sinkt gerade zwischen den Fuessen, der Ruecken bleibt lang, der Blick geht nach vorn.
 */
template <class TSkelett> void Geduckt(TSkelett& S, double Menge, double Tief, double Stand)
{
	if (Menge <= 0) return;
	const V R{-1, 0, 0}; const double T = Zwischen(.62, 1., std::clamp(Tief, 0., 1.)), Mass = Miss(S).Mass; const V L0 = S.Ort(FussL), R0 = S.Ort(Fuss); const double Boden = std::min(L0.Z, R0.Z), AL = Fussaussen(S, false), AR = Fussaussen(S, true), M = Menge * std::clamp(Stand, 0., 1.), Heb = 8.5 * T * M;
	S.Schiebe(V{0, -9., -40. * T} * (Menge * Mass));
	BeinZu(S, false, Misch(L0, V{11.5, 19. * Mass, Boden}, M), {}, Zwischen(AL, .10, M), 0., Menge); BeinZu(S, true, Misch(R0, V{-12.5, -20. * Mass, Boden + Heb}, M), {}, Zwischen(AR, .24, M), .62 * T * M, Menge);
	S.Drehe(Bauch, Um(R, .34 * T * Menge)); S.Drehe(Brust, Um(R, .20 * T * Menge)); S.Drehe(Hals, Um(R, -.14 * T * Menge)); S.Drehe(Kopf, Um(R, -.24 * T * Menge));
}
/**
 * Einen Wagen von Hand schieben: weit nach vorn gelegt, beide Handflaechen flach auf dem Rand des Kofferraumdeckels, die Arme fast gestreckt, der Schub kommt aus den Beinen.
 * Die Handgelenke liegen genau bei kSchubWeit vor und kSchubHoch ueber dem Punkt, an dem die Figur steht. Stand 1: Ausfallschritt, 0: die Beine laufen weiter wie in der Animation, nur laenger und tiefer. Armweg 0 bis 1: wie weit die Haende schon am Blech sind.
 */
constexpr double kSchubWeit = 70., kSchubHoch = 104.8;
template <class TSkelett> void Anschieben(TSkelett& S, double Menge, double Armweg, double Stand, double Zeit)
{
	if (Menge <= 0) return;
	const V R{-1, 0, 0}, Vorn{0, 1, 0}, Oben{0, 0, 1}; const double Mass = Miss(S).Mass; const V L0 = S.Ort(FussL), R0 = S.Ort(Fuss); const double Boden = std::min(L0.Z, R0.Z), St = std::clamp(Stand, 0., 1.), Druck = .5 + .5 * std::sin(Zeit * 2.3);
	// Unter der Last wird der Schritt laenger, die Fuesse bleiben hinter der Huefte, denn nur von hinten schiebt man
	const auto Tritt = [&](V P, bool bR) { const double Y = P.Y * 1.08 - 17. * Mass, Hint = -52. * Mass; const V Geht{P.X * .92, Y < Hint ? Hint + (Y - Hint) * .3 : Y, P.Z}, Steht{bR ? -11.5 : 10.5, (bR ? -46. : 2.) * Mass, Boden}; return Misch(Geht, Steht, St); }; const V LZ = Tritt(L0, false), RZ = Tritt(R0, true);
	const auto Hacke = [&](V P) { return .75 * Glatt((-P.Y - 16. * Mass) / (30. * Mass)); }; const double HL = Hacke(LZ), HR = Hacke(RZ);
	S.Schiebe(V{0, 3. + 1.5 * Druck * St, -13. * Mass} * Menge); const Q B = Um(R, .34 * Menge); S.Drehe(Becken, B);
	BeinZu(S, false, Misch(L0, LZ + Oben * (9. * std::sin(HL)), Menge), B, .10, HL * Menge, Menge); BeinZu(S, true, Misch(R0, RZ + Oben * (9. * std::sin(HR)), Menge), B, .14, HR * Menge, Menge);
	S.Drehe(Bauch, Um(R, .16 * Menge)); S.Drehe(Brust, Um(R, (.10 + .02 * Druck) * Menge)); S.Drehe(Hals, Um(R, -.16 * Menge)); S.Drehe(Kopf, Um(R, -.20 * Menge));
	const double A = Glatt(Armweg) * Menge; if (A <= 0) return;
	for (const bool bR : {true, false})
	{
		const Arm X{bR}; const V Aus = X.Aussen(), F = Eins(Vorn + Oben * .10 + Aus * .10), Ziel{Aus.X * 21., kSchubWeit, kSchubHoch};
		ArmZu(S, X, Ziel + (Oben * 9. - Vorn * 5.) * (1 - Glatt(Armweg)), Aus * .75 - Oben * .75, F, Quer(Aus * -1. + Vorn * .1, F), A); Finger(S, X, .07, .05, A);
	}
}
/** Handschellen: beide Arme hinter dem Ruecken, die Handgelenke uebereinander, die Schultern gehen zurueck, der Kopf senkt sich etwas. */
template <class TSkelett> void Gefesselt(TSkelett& S, double Menge)
{
	if (Menge <= 0) return;
	const V R{-1, 0, 0}, Vorn{0, 1, 0}, Oben{0, 0, 1}; const double Mass = Miss(S).Mass; S.Drehe(Brust, Um(R, -.06 * Menge)); S.Drehe(Kopf, Um(R, .14 * Menge));
	const V Mitte = (S.Ort(Schenkel) + S.Ort(SchenkelL)) * .5;
	for (const bool bR : {true, false})
	{	// Der Weg fuehrt aussen um die Huefte herum, nie durch den Bauch
		const Arm A{bR}; const V Aus = A.Aussen(), Seite = Mitte + (Aus * 30. - Vorn * 4. + Oben * 8.) * Mass, Hinten = Mitte + (Aus * 5.5 - Vorn * (bR ? 23. : 19.5) + Oben * (bR ? 9. : 12.)) * Mass; const double G = Glatt((Menge - .35) / .65);
		const V Ziel = Misch(S.Ort(A.Knochen(Hand)), Misch(Seite, Hinten, G), Glatt(Menge / .4)); S.Drehe(bR ? Schluessel : SchluesselL, Um(Oben, (bR ? -1. : 1.) * .10 * G));
		ArmZu(S, A, Ziel, Aus * .75 - Vorn * .85 - Oben * .2, Misch(Oben * -1. + Aus * .1, Eins(Aus * -.62 - Oben * .78), G), Misch(Vorn, Aus * -.78 + Oben * .62, G), Menge); Finger(S, A, .42, .36, Menge);
	}
}
/** Platz im Wagen, im Raum der Figur: vorn +Y, links +X, Boden der Strasse bei Z = 0. Huefte ist das Hueftgelenk im Sitzen, Griff der Tuergriff aussen, Angel die Drehachse der Tuer. Kante und Dach: Unter- und Oberkante des Seitenfensters. */
struct FSitz { V Huefte{0, 0, 62}, Lenkrad{0, 45, 94}, Neig{0, -.90, .44}, Griff{58, -14, 90}, Angel{56, 66, 90}; double Kranz = 18.5, Boden = 26, Auf = 1.05, Kante = 98, Dach = 150, Himmel = 170, Lehne = .16, Wand[7] = {}; /* Innenseite der Tuer: Abstand von der Huefte zur Seite in 65, 75 ... 125 cm Hoehe */ bool bLinks = true, bLenkt = true; };
/** Wie weit die Tuer beim Einsteigen offen ist, 0 bis 1. Beim Aussteigen laeuft T rueckwaerts. */
inline double Tuer(double T) { return Glatt((T - .13) / .20) * (1 - .62 * Glatt((T - .50) / .26)) * (1 - Glatt((T - .79) / .12)); }
/** Ein Punkt der Tuer, wenn sie so weit offen ist. Teil 1: am Griff, 0: an der Angel. Innen: so weit auf der Innenseite. */
inline V Tuerpunkt(const FSitz& P, double Offen, double Teil, double Innen, double Hoch)
{
	const double Sinn = P.bLinks ? 1. : -1.; const Q D = Um({0, 0, 1}, Sinn * P.Auf * Offen); const V Weg = P.Griff - P.Angel; return P.Angel + Dreh(D, V{Weg.X * Teil - Sinn * Innen, Weg.Y * Teil, Weg.Z * Teil + Hoch});
}
/** Wie weit die Innenseite der geschlossenen Tuer hinter der Linie von der Angel zum Griff liegt. Ohne Masse: Sonst. */
inline double Innenwand(const FSitz& P, double Teil, double Hoch, double Sonst)
{
	const V W = P.Angel + (P.Griff - P.Angel) * Teil; const double H = std::clamp((W.Z + Hoch - 65.) / 10., 0., 5.999); const int I = static_cast<int>(H); const double A = P.Wand[I], B = P.Wand[I + 1];
	return A <= 0. || B <= 0. ? Sonst : std::abs(W.X) - (A + (B - A) * (H - I));
}
/** Stellt den ganzen Koerper: Huefte, Drehung nach rechts, Beugung nach vorn, Neigung nach links, beide Fuesse mit der Richtung der Zehen (nach rechts gedreht). */
struct FHaltung { V Huefte; double Dreh1 = 0, Beug = 0, Seit = 0, Nick = 0; /* Kopf einziehen */ V FL, FR; double ZL = -.12, ZR = .12; };
template <class TSkelett> void KoerperZu(TSkelett& S, const FHaltung& H)
{
	const V R{-1, 0, 0}, Oben{0, 0, 1}; const V Mitte = (S.Ort(Schenkel) + S.Ort(SchenkelL)) * .5; S.Schiebe(H.Huefte - Mitte); const Q B = Um(Oben, H.Dreh1) * Um(R, H.Beug * .25); S.Drehe(Becken, B); S.Schiebe(H.Huefte - (S.Ort(Schenkel) + S.Ort(SchenkelL)) * .5);
	const V R1 = Dreh(Um(Oben, H.Dreh1), R), V1 = Dreh(Um(Oben, H.Dreh1), {0, 1, 0}); S.Drehe(Bauch, Um(R1, H.Beug * .45) * Um(V1, H.Seit * .5)); S.Drehe(Brust, Um(R1, H.Beug * .30) * Um(V1, H.Seit * .5)); S.Drehe(Hals, Um(R1, H.Beug * -.10 + H.Nick)); S.Drehe(Kopf, Um(R1, H.Beug * -.45 - H.Nick * .25) * Um(V1, H.Seit * -.7));
	BeinZu(S, false, H.FL, B, -H.ZL, 0.); BeinZu(S, true, H.FR, B, H.ZR, 0.);
}
/** Scheitelhoehe ueber der Huefte im Sitzen, wenn sich KoerperZu so weit zuruecklehnt und den Kopf so weit einzieht. */
template <class TSkelett> double Scheitel(const TSkelett& S, double Beug, double Nick)
{
	const double A = Lang(S.Ort(Bauch) - (S.Ort(Schenkel) + S.Ort(SchenkelL)) * .5), B = Lang(S.Ort(Brust) - S.Ort(Bauch)), C = Lang(S.Ort(Hals) - S.Ort(Brust)), D = Lang(S.Ort(Kopf) - S.Ort(Hals)); const double Kopf1 = 18.5 * (A + B + C + D) / 69.6, Vor = .9 * Beug + Nick;
	return A * std::cos(.25 * Beug) + B * std::cos(.70 * Beug) + C * std::cos(Beug) + D * std::cos(Vor) + Kopf1 * std::max(std::cos(.45 * Beug + .75 * Nick), .5);
}
/** So sitzt man im Wagen: Beine nach vorn, der rechte Fuss am Gas, der Ruecken an der Lehne. Unter einem niedrigen Dach liegt man flacher, damit der Kopf Platz hat. Wer dafuer zu gross ist, rutscht tiefer in den Sitz und zieht den Kopf ein. */
template <class TSkelett> FHaltung ImSitz(const TSkelett& S, const FSitz& P)
{
	FHaltung H; H.Huefte = P.Huefte; const double Rest = P.Himmel - 2. - P.Huefte.Z, Platz = Rest - 3.5, Hoch = std::clamp((Scheitel(S, 0., 0.) / 88. - 1.02) / .10, 0., 1.), Meist = P.bLenkt || Hoch <= 0. ? 0. : .66 + .26 * Hoch; double Beug = std::min(.68, std::max(P.Lehne, std::acos(std::clamp(Rest / 93., .5, 1.))));
	while (Beug < Meist && Scheitel(S, -Beug, 0.) > Platz) Beug += .01;
	const double Tiefer = std::clamp(Scheitel(S, -Beug, 0.) - Platz, 0., P.bLenkt ? 0. : 5. * Hoch); while (Hoch > 0. && !P.bLenkt && H.Nick < .9 && Scheitel(S, -Beug, H.Nick) - Tiefer > Platz) H.Nick += .01;
	H.Beug = -Beug; H.Huefte = H.Huefte + V{0, P.bLenkt ? 0. : Tiefer * 1.4 * Hoch, -Tiefer};
	const double Weit = std::clamp((27.5 - (P.Huefte.Z - P.Boden - 8.5)) * .75, -8., 16.); H.FL = P.Huefte + V{12.5, 60. + Weit, 0}; H.FR = P.Huefte + V{P.bLenkt ? -7.5 : -12.5, (P.bLenkt ? 64. : 60.) + Weit, 0}; H.FL.Z = H.FR.Z = P.Boden + 8.5; H.ZL = -.14; H.ZR = .10; return H;
}
/** Haende im Sitzen: am Lenkrad auf Viertel vor drei, sie gehen beim Lenken mit. Ohne Lenkrad auf den Oberschenkeln. Lenk -1 links bis 1 rechts. */
template <class TSkelett> void SitzHand(TSkelett& S, const FSitz& P, bool bRechts, double Lenk, double Menge)
{
	if (Menge <= 0) return;
	const Arm A{bRechts}; const V Aus = A.Aussen(), Vorn{0, 1, 0}, Oben{0, 0, 1};
	if (!P.bLenkt)
	{
		const V Auf = Misch(S.Ort(bRechts ? Schenkel : SchenkelL), S.Ort(bRechts ? Wade : WadeL), .50) + Oben * 11.; ArmZu(S, A, Auf + Aus * 1., Aus * .8 - Vorn * .6 - Oben * .4, Vorn * .92 - Aus * .38 - Oben * .10, Aus * -.9 - Vorn * .3 + Oben * .25, Menge, 1.01, .992); Finger(S, A, .26, .20, Menge); return;
	}
	const V N = Eins(P.Neig), Hoch = Quer(Oben, N), Seit = Aus - N * Punkt(Aus, N); const double W = .10 + (bRechts ? -1. : 1.) * std::clamp(Lenk, -1., 1.) * .85; const V Ab = Seit * std::cos(W) + Hoch * std::sin(W), Laengs = Hoch * std::cos(W) - Seit * std::sin(W), Fass = P.Lenkrad + Ab * P.Kranz; // Laengs: am Kranz entlang nach oben
	// Die Handflaeche liegt aussen am Kranz, die Finger greifen von vorn darum, der Daumen liegt obenauf
	const V F = Eins(N * -.80 + Ab * -.28 + Laengs * .42), T = Quer(Laengs + N * .25, F), Fl = A.Flaeche(F, T); const double B = Lang(S.Ort(A.Knochen(Mittel1)) - S.Ort(A.Knochen(Hand)));
	ArmZu(S, A, Fass - F * (B * .92) - Fl * 2.9, Aus * .55 - Oben - Vorn * .10, F, T, Menge, 1.01, .992); Finger(S, A, .74, .70, Menge);
}
/** Sitzt am Steuer oder daneben. Lenk -1 bis 1. Telefon 0 bis 1 hebt das Handy mit der rechten Hand, Ohr 0 vor dem Gesicht, 1 am Ohr. Die linke lenkt dann allein. */
template <class TSkelett> Telefon AmSteuer(TSkelett& S, const FSitz& P, double Lenk, double Telefon1 = 0, double Ohr = 1, double Zeit = 0)
{
	FHaltung H = ImSitz(S, P); H.Beug += .008 * std::sin(Zeit * 1.5); H.Seit = -.05 * Lenk; KoerperZu(S, H); S.Drehe(Kopf, Um({0, 0, 1}, 0.16 * Lenk + .02 * std::sin(Zeit * .4)));
	SitzHand(S, P, false, Lenk, 1.); SitzHand(S, P, true, Lenk, 1.); return Telefon1 > 0 ? Greife(S, std::min(1., Telefon1 / .6), Ohr * Glatt((Telefon1 - .5) / .5)) : Telefon{};
}
/** Unterhaltung im Sitzen, nach AmSteuer. Hin 0 bis 1: schaut zum anderen hinueber. Rede 0 bis 1: spricht selbst, nickt mit und redet mit der inneren Hand. Wer lenkt, laesst beide Haende am Lenkrad und schaut nur kurz hinueber. */
template <class TSkelett> void RedeImWagen(TSkelett& S, const FSitz& P, double Hin, double Rede, double Zeit, bool bHandFrei = true)
{
	const double s = P.bLinks ? 1. : -1.; const double Blick = Hin * (P.bLenkt ? .30 : .44), Nick = Rede * (.045 * std::sin(Zeit * 2.3) + .03 * std::sin(Zeit * 3.9 + 1.)), Neige = Rede * .05 * std::sin(Zeit * 1.3 + .6);
	const auto Kopfdreh = [&](double M) { return Um({0, 0, 1}, s * Blick * M) * Um({-1, 0, 0}, Nick * M) * Um({0, 1, 0}, Neige * M); }; S.Drehe(Hals, Kopfdreh(.4)); S.Drehe(Kopf, Kopfdreh(.6));
	if (P.bLenkt || !bHandFrei || Rede <= 0) return;
	const bool bRechts = P.bLinks; const Arm A{bRechts}; const V Aus = A.Aussen(), Vorn{0, 1, 0}, Oben{0, 0, 1}; // die Hand zur Wagenmitte hin, da ist Platz
	const double Takt = .5 + .5 * std::sin(Zeit * 2.3 - .5), Auf = Rede * Glatt(std::min(1., .55 + .45 * std::sin(Zeit * .8)));
	const V Schoss = Misch(S.Ort(bRechts ? Schenkel : SchenkelL), S.Ort(bRechts ? Wade : WadeL), .42);
	ArmZu(S, A, Schoss + Oben * (17. + 3.5 * Takt) + Vorn * 2. + Aus * (1. + 2. * Takt), Aus * .8 - Vorn * .6 - Oben * .5, Vorn * .88 - Aus * .16 + Oben * .34, Oben * .84 - Aus * .5 - Vorn * .2, Auf); Finger(S, A, .22 + .12 * Takt, .16, Auf);
}
/** Bewusstlos am Steuer: Der Oberkoerper sinkt nach vorn, bis Stirn oder Brust am Lenkrad liegen, der Kopf kippt zur Seite, die Haende rutschen vom Kranz in den Schoss. An 0 sitzt noch, 1 liegt. Seite -1 oder 1: wohin der Kopf rollt. Atem 0 bis 1. Ohne Lenkrad sinkt er nur in sich zusammen. */
template <class TSkelett> void Schlaff(TSkelett& S, const FSitz& P, double An, double Seite = 1, double Atem = 0, double Zeit = 0, double Lenk = 0)
{
	An = std::clamp(An, 0., 1.); FHaltung H = ImSitz(S, P); const V R{-1, 0, 0}, Oben{0, 0, 1}; const V Mitte = (S.Ort(Schenkel) + S.Ort(SchenkelL)) * .5; const double Von1 = H.Beug;
	// Wie weit kann er nach vorn? Kopf und Brust als Kugeln gegen die Scheibe des Lenkrads, in der Ebene durch die Mitte
	const V Teile[5] = {S.Ort(Becken) - Mitte, S.Ort(Bauch) - Mitte, S.Ort(Brust) - Mitte, S.Ort(Hals) - Mitte, S.Ort(Kopf) - Mitte}; const V Rad = P.Lenkrad - P.Huefte, Auf = Quer(Oben, Eins(P.Neig)) * P.Kranz;
	const auto Weit = [](V X, V A, V B) { X.X = A.X = B.X = 0; const V D = B - A; return Lang(X - A - D * std::clamp(Punkt(X - A, D) / Punkt(D, D), 0., 1.)); };
	const auto Frei1 = [&](double B)
	{
		const double W[5] = {B * .25, B * .70, B, B * 1. + .25, B + .55}; V O = Dreh(Um(R, W[0]), Teile[0]); V X[5]; X[0] = O; for (int I = 1; I < 5; ++I) X[I] = X[I - 1] + Dreh(Um(R, W[I - 1]), Teile[I] - Teile[I - 1]);
		const V Kopf1 = X[4] + Dreh(Um(R, W[4]), {0, 2.5, 8.}), Brust1 = X[2] + Dreh(Um(R, W[2]), {0, 1., 9.}), Bauch1 = X[1] + Dreh(Um(R, W[1]), {0, 1., 8.}); const V A = Rad - Auf, C = Rad + Auf;
		return std::min({Weit(Kopf1, A, C) - 11., Weit(Brust1, A, C) - 13., Weit(Bauch1, A, C) - 13.});
	};
	double Bis1 = P.bLenkt ? 1.05 : .30; if (P.bLenkt) { Bis1 = Von1; while (Bis1 < 1.05 && Frei1(Bis1 + .01) > 0) Bis1 += .01; }
	const double Eng = Glatt((85. - (P.Himmel - P.Huefte.Z)) / 6.); Bis1 = Zwischen(Bis1, Von1 - .05, Eng); // unter einem ganz flachen Dach kommt er nicht nach vorn: Er bleibt liegen, das Kinn sinkt auf die Brust
	H.Beug = Zwischen(Von1, Bis1, An) + .010 * Atem * An * std::sin(Zeit * 1.7); H.Seit = -.05 * Lenk * (1 - An) - Seite * (.07 + .07 * Eng) * An; KoerperZu(S, H);
	const double Rest1 = std::max(0., H.Beug) * An; S.Drehe(Hals, Um(R, .10 * Rest1 + .25 * An) * Um({0, 1, 0}, Seite * .10 * An)); S.Drehe(Kopf, Um(Oben, -Seite * .30 * An + .16 * Lenk * (1 - An)) * Um(R, .45 * Rest1 + (.30 + .14 * Eng) * An) * Um({0, 1, 0}, Seite * .16 * An));
	SitzHand(S, P, false, Lenk, 1.); SitzHand(S, P, true, Lenk, 1.); if (!P.bLenkt || An <= 0) return;
	for (const bool bRechts : {false, true})
	{	// eine Hand bleibt auf dem Schenkel liegen, die andere rutscht daneben auf den Sitz
		const Arm A{bRechts}; const V Aus = A.Aussen(), Vorn{0, 1, 0}; const bool bInnen = bRechts == P.bLinks; const double Los = Glatt((An - (bInnen ? .10 : .22)) / .78);
		const V Bein = Misch(S.Ort(bRechts ? Schenkel : SchenkelL), S.Ort(bRechts ? Wade : WadeL), bInnen ? .52 : .46), Ziel = bInnen ? Bein + Aus * 12.5 + Oben * 1. : Bein + Oben * 11. + Aus * 1.;
		ArmZu(S, A, Ziel, Aus * .7 - Vorn * .7 - Oben * .3, bInnen ? Vorn * .9 - Oben * .38 : Vorn * .92 - Aus * .38 - Oben * .10, bInnen ? Aus * -.25 + Oben * .6 - Vorn * .1 : Aus * -.9 - Vorn * .3 + Oben * .25, Los); Finger(S, A, .34, .24, Los);
	}
}
/** Kurzschliessen: Er beugt sich etwas vor, beide Haende arbeiten unter der Lenksaeule an den Kabeln, der Blick geht hinunter. An 0 sitzt noch normal, 1 ist mitten dabei. */
template <class TSkelett> void Kurzschluss(TSkelett& S, const FSitz& P, double An, double Zeit = 0)
{
	An = std::clamp(An, 0., 1.); Schlaff(S, P, 0., 1., 0., Zeit); if (!P.bLenkt || An <= 0) return;
	const V R{-1, 0, 0}, Vorn{0, 1, 0}, Oben{0, 0, 1}; const double Tief = Glatt(An), Ruck = std::sin(Zeit * 5.3) * std::sin(Zeit * 1.9);
	S.Drehe(Brust, Um(R, .07 * Tief)); S.Drehe(Hals, Um(R, .16 * Tief)); S.Drehe(Kopf, Um(R, (.24 + .02 * std::sin(Zeit * 1.1)) * Tief) * Um(Oben, .06 * std::sin(Zeit * .7) * Tief));
	const V N = Eins(P.Neig), Unten = P.Lenkrad - Quer(Oben, N) * P.Kranz; // unterster Punkt am Kranz
	for (const bool bRechts : {false, true})
	{	// erst zu sich heran, dann unter dem Kranz hindurch nach vorn
		const Arm A{bRechts}; const V Aus = A.Aussen(), Vor = Unten - Vorn * 13. - Oben * 2. + Aus * 13., Kabel = Unten + Vorn * (bRechts ? -4. : -5.) - Oben * 6.5 + Aus * (4.6 + 1.0 * (bRechts ? Ruck : 0.)) + Oben * (bRechts ? .6 * Ruck : 0.);
		const double G = Glatt((An - .35) / .65), M = Glatt(An / .5); ArmZu(S, A, Misch(Vor, Kabel - Vorn * 6., G), Aus * .8 - Vorn * .6 - Oben * .5, Vorn * .88 - Aus * .34 + Oben * .30, Aus * -.72 + Oben * .5 - Vorn * .3, M, 1.01, .992); Finger(S, A, .52 + .08 * (bRechts ? Ruck : -Ruck), .46, M);
	}
}
/** Zum eigenen Fenster hin positiv, 0 ist geradeaus. */
inline double Schusswinkel(const FSitz& P, V Richtung) { return std::atan2(Richtung.X * (P.bLinks ? 1. : -1.), Richtung.Y); }
/** Welche Hand schiesst: 1 die linke, -1 die rechte. Aus dem eigenen Fenster die aeussere, sonst am Steuer die innere, daneben die rechte. Vorher: die Hand von eben, damit sie an der Grenze nicht hin und her wechselt. */
inline int SchussHand(const FSitz& P, V Richtung, int Vorher = 0)
{
	const int Aussen = P.bLinks ? 1 : -1, Innen = P.bLenkt ? -Aussen : -1; const double W = Schusswinkel(P, Richtung), Halt = Vorher == 0 || Aussen == Innen ? 0. : Vorher == Aussen ? -.14 : .14; return W > .62 + Halt || W < -2.35 + Halt ? Aussen : Innen;
}
/**
 * Schiesst im Sitzen aus dem Wagen: aus dem eigenen Fenster, nach vorn ueber das Lenkrad durch die Scheibe oder quer zur anderen Seite. Seite wie SchussHand, An 0 bis 1 hebt die Waffe.
 * Am Steuer lenkt die andere Hand weiter, daneben stuetzt sie die Waffe. Nur kurze Waffen: Form 0, 1, 5, daneben auch 4 mit dem Kolben an der Schulter. Am Steuer passt sie nicht in eine Hand. Der Arm bleibt zwischen Tuerkante und Dach, weiter nach hinten zielt niemand.
 */
template <class TSkelett> Waffe AmSteuerZiele(TSkelett& S, const FSitz& P, double Lenk, V Richtung, int Seite, double An, int Form = 0, double Zeit = 0)
{
	An = std::clamp(An, 0., 1.); const double s = P.bLinks ? 1. : -1.; const Arm A{Seite < 0}, B{Seite >= 0}; const bool bAussen = (Seite > 0) == P.bLinks; const V Oben{0, 0, 1}; Richtung = Eins(Richtung);
	double W = Schusswinkel(P, Richtung); if (bAussen && W < -2.35) W += 6.28318530717958; W = bAussen ? std::clamp(W, P.bLenkt ? .20 : -1.60, Form == 4 ? 1.70 : 1.95) : std::clamp(W, -1.55, .75); const double Neig = std::clamp(std::asin(std::clamp(Richtung.Z, -1., 1.)), -.32, .40);
	const V Flach{std::sin(W) * s, std::cos(W), 0}, D = Flach * std::cos(Neig) + Oben * std::sin(Neig), Up = Quer(Oben, D); const double Raus = bAussen ? Glatt((W - .30) / .45) : 0., Heb = Glatt(An / .75), Zwei = P.bLenkt ? 0. : 1.;
	FHaltung H = ImSitz(S, P); H.Beug += .008 * std::sin(Zeit * 1.5) + .10 * Heb * (1 - Raus); H.Seit = -.05 * Lenk + s * .07 * Raus * Heb; H.Dreh1 = -s * .22 * Zwei * (bAussen ? std::max(0., W) : std::min(0., W)) * Heb; KoerperZu(S, H);
	const Q Zu = Um(Oben, -s * std::clamp(W * (Zwei > 0 ? .55 : .32) + (Form == 4 ? .40 * Glatt((bAussen ? W + .5 : -W - .1) / .8) * (bAussen ? 1. : -1.) : 0.), bAussen || Zwei <= 0 ? -.62 : -1., 1.) * Heb); S.Drehe(Bauch, Anteil(Zu, .5)); S.Drehe(Brust, Anteil(Zu, .5)); const Q Kopf1 = Von({0, 1, 0}, D, .5 * Heb); S.Drehe(Hals, Anteil(Kopf1, .4)); S.Drehe(Kopf, Anteil(Kopf1, .6)); if (Heb < 1) S.Drehe(Kopf, Um(Oben, (-.16 * Lenk + .02 * std::sin(Zeit * .4)) * (1 - Heb)));
	SitzHand(S, P, A.bRechts, Lenk, 1.); SitzHand(S, P, B.bRechts, Lenk, 1.);
	const V Schulter = S.Ort(A.Knochen(Oberarm)); const double Mass = (Lang(S.Ort(A.Knochen(Unterarm)) - Schulter) + Lang(S.Ort(A.Knochen(Hand)) - S.Ort(A.Knochen(Unterarm)))) / 51.5, Ballen = Lang(S.Ort(A.Knochen(Mittel1)) - S.Ort(A.Knochen(Hand)));
	// Drinnen: ueber dem Lenkrad, zur anderen Seite kuerzer, damit der Nebenmann Platz hat. Draussen: die Hand kommt knapp ueber die Tuerkante hinaus.
	const double Kranz1 = P.bLenkt ? P.Lenkrad.Z + P.Kranz * std::sqrt(std::max(0., 1 - Eins(P.Neig).Z * Eins(P.Neig).Z)) + 8.5 : 0., Quer1 = Glatt((-W - .35) / .9);
	V Drin = V{Schulter.X * Zwischen(.45, 1., Quer1), Schulter.Y, Schulter.Z} + Flach * (Zwischen(44., Zwei > 0 && !bAussen ? 34. : 38., Quer1) * Mass); Drin.Y = std::max(Drin.Y, P.Huefte.Y + 27.); Drin.Z = std::clamp(Schulter.Z + 3. + 14. * std::sin(Neig), Kranz1 > 0 ? Zwischen(Kranz1, Schulter.Z - 6., Quer1) : Schulter.Z - 8., std::max(Kranz1, P.Dach - 14.));
	const double Weit = std::clamp(W, .55, 1.80); V Aus = Schulter + V{std::sin(Weit) * s, std::cos(Weit), 0} * ((Zwei > 0 ? 34. : 47.) * Mass); Aus.Z = std::clamp(Schulter.Z - 1. + 18. * std::sin(Neig), P.Kante + 8.5, std::max(P.Kante + 9., P.Dach - 13.));
	if (Form == 4 && Zwei > 0) { const V Schaft = Schulter + D * (33.5 - Ballen) - A.Aussen() * 1.5 + Up * 1.; Drin = Schaft; Aus = {Schaft.X, Schaft.Y, std::max(Schaft.Z, P.Kante + 7.)}; } // Kolben an der Schulter
	const V Ziel = Misch(Drin, Aus, Raus), Brust1{Schulter.X * .75, Schulter.Y + 27. * Mass, std::max(Schulter.Z - 6., Kranz1 - 5.)};
	// Erst vor die Brust, dann ins Ziel: So bleibt der Arm ueber der Tuerkante
	const double Hin = Glatt((An - .30) / .70), Los = Glatt(An / .50); const V Pol = A.Aussen() * Zwischen(.75, .15, Raus) - Oben * Zwischen(.65, .40, Raus) - V{0, .85 * Raus, 0}, D1 = Eins(Misch(Eins(V{Flach.X * .4, 1., .35}), D, Hin)), Up1 = Quer(Oben, D1);
	ArmZu(S, A, Misch(Brust1, Ziel, Hin), Pol, D1 - Up1 * .10, Up1, Los, 1.22, .992); Finger(S, A, .72, .22, Los);
	const V F1 = Eins(S.Ort(A.Knochen(Mittel1)) - S.Ort(A.Knochen(Hand))), T1 = Quer(S.Ort(A.Knochen(Zeige1)) - S.Ort(A.Knochen(Klein1)), F1), Vorn = Eins(F1 + T1 * .12), Hoch = Quer(T1, Vorn); const Waffe G{S.Ort(A.Knochen(Hand)) + Vorn * (Ballen + .5) + A.Flaeche(F1, T1) * 2.6 + Hoch * 4.5, Vorn, Hoch};
	if (Zwei > 0 && Los > 0)
	{
		const V Vor = S.Ort(B.Knochen(Oberarm)) + V{-B.Aussen().X * 6., 32. * Mass, -6.}; const double Hin2 = Glatt((An - .40) / .60);
		const V Seit = Eins(Kreuz(G.Vorn, G.Oben)) * (A.bRechts ? -1. : 1.); const double Ballen1 = Lang(S.Ort(B.Knochen(Mittel1)) - S.Ort(B.Knochen(Hand))); const double Quer2 = Raus * Glatt((Hin2 - .35) / .65); const V Pol1 = Oben * (Quer2 * (Form == 4 ? 1. : 1.3) - 1.) + B.Aussen() * .4 + V{0, (Form == 4 ? 1.2 : .8) * Quer2, 0}; // quer vor der Brust: der Ellbogen kommt nach vorn hoch
		if (Form == 4) { const V F = Eins(G.Vorn * .94 + Seit * .30 + G.Oben * .10); ArmZu(S, B, Misch(Vor, G.Ort + G.Vorn * (27. - 12. * Raus) - G.Oben * 4.4 - F * (Ballen1 + .3) - Seit * 2.4, Hin2), Pol1, F, Quer(G.Oben, F), Los, 1.01, .992); Finger(S, B, Zwischen(.3, .72, Hin2), Zwischen(.25, .66, Hin2), Los); }
		else { ArmZu(S, B, Misch(Vor, G.Ort - G.Oben * 6.5 - G.Vorn * 6.2 - Seit * 5.2, Hin2), Pol1, G.Vorn * .9 + Seit * .45, G.Oben, Los, 1.01, .992); Finger(S, B, Zwischen(.3, .62, Hin2), Zwischen(.25, .62, Hin2), Los); }
	}
	return G;
}
/** Wie tief der Tuergriff liegt und wie flach das Dach ist, 0 bis 1. In flache Wagen steigt man langsamer ein (Dauer). */
inline double Tiefe(const FSitz& P) { return std::clamp((86. - P.Griff.Z) / 16., 0., 1.); }
inline double Flachheit(const FSitz& P) { return std::clamp((100. - (P.Himmel - P.Huefte.Z)) / 20., 0., 1.); }
/** Hoehe des Griffs innen, gemessen vom Griff aussen: in Reichweite der Hand, wenn man sitzt. */
inline double Innengriff(const FSitz& P) { return std::clamp(P.Huefte.Z + 24. - P.Griff.Z, -14., 14.); }
inline double Dauer(const FSitz& P) { return 1. + .3 * std::max(Tiefe(P), Flachheit(P)); }
/** Wo die Figur neben der Tuer steht, bevor sie einsteigt, und wie weit sie sich nach rechts dreht. */
inline V Einstieg(const FSitz& P) { return P.Griff + V{(P.bLinks ? 1. : -1.) * (30. + 4. * std::clamp((P.Griff.Z - 86.) / 10., 0., 1.)), -20., -P.Griff.Z}; }
inline double Einstiegsdrehung(const FSitz& P) { return P.bLinks ? 1.15 : -1.15; }
/**
 * Einsteigen, T 0 bis 1: Hand an den Griff, Tuer auf, einen Schritt zurueck, das innere Bein hinein, setzen, das aeussere Bein nachziehen, Tuer zuziehen, Haende ans Lenkrad. Rueckwaerts ist es das Aussteigen.
 * Die Figur wird im Raum des Wagens bewegt, S steht vorher ganz normal im Ursprung. Stand: Hoehe des Hueftgelenks im Stehen.
 */
template <class TSkelett> void Einsteigen(TSkelett& S, double T, const FSitz& P)
{
	T = std::clamp(T, 0., 1.); const double s = P.bLinks ? 1. : -1., Hoch = (S.Ort(Schenkel).Z + S.Ort(SchenkelL).Z) * .5 - .6, Knoechel = std::min(S.Ort(Fuss).Z, S.Ort(FussL).Z); const FHaltung Sitz = ImSitz(S, P); const V St = Einstieg(P);
	const double Tief = Tiefe(P), Flach = Flachheit(P); // tiefer Griff und flaches Dach: weiter buecken
	const double Ober = std::clamp((P.Griff.Z - 86.) / 10., 0., 1.); // hoher Griff: aufrechter bleiben
	const V H0{St.X, St.Y - 8. * Tief, Hoch - 11. * Tief}, H1{St.X + s * 3., St.Y - 9., Hoch - 1. - 9. * Tief}, H2{P.Huefte.X + s * 50., P.Huefte.Y - 2., P.Huefte.Z + 25.}, H3{P.Huefte.X + s * 13., P.Huefte.Y - 1., P.Huefte.Z + 4.};
	FHaltung H; { const Marke<V> K[] = {{.12, H0}, {.30, H1}, {.38, H1}, {.54, H2}, {.68, H3}, {.80, Sitz.Huefte}}; H.Huefte = Bahn(K, T); }
	const double Dr = Einstiegsdrehung(P); { const Marke<double> K[] = {{.14, Dr}, {.32, Dr * .72}, {.40, Dr * .55}, {.56, Dr * .30}, {.78, 0.}}; H.Dreh1 = Bahn(K, T); }
	{ const Marke<double> K[] = {{.0, .04}, {.10, .34 + .46 * Tief - .20 * Ober}, {.235, .26 + .66 * Tief - .12 * Ober}, {.31, .10 + .15 * Tief}, {.38, .12}, {.54, .80 + .20 * Flach}, {.62, .62 + .15 * Flach}, {.82, Sitz.Beug}}; H.Beug = Bahn(K, T); } H.Nick = Sitz.Nick * Glatt((T - .50) / .28);
	// Unter der Dachkante durch: Erst setzt er sich, der Oberkoerper neigt sich dabei nach draussen, dann kommt der Kopf tief nach. Grosse Leute und flache Daecher brauchen mehr davon.
	const double Eng = std::clamp((P.Huefte.Z + Scheitel(S, 0., 0.) - P.Dach) / 30., .1, 1.6);
	{ const Marke<double> K[] = {{.42, 0.}, {.53, s * (.30 + .20 * Eng)}, {.64, s * (.30 + .20 * Eng)}, {.73, s * (.20 + .25 * Eng)}, {.88, s * .13}, {.96, 0.}}; H.Seit = Bahn(K, T); }
	{ const double Weg = Glatt((T - .40) / .10) * (1. - Glatt((T - .66) / .14)); H.Beug += .10 * Eng * Weg; H.Nick += .40 * Eng * Glatt((T - .42) / .28) * (1. - Glatt((T - .77) / .13));
		// Wo es immer noch nicht reicht, neigt er sich so weit zur Tuer, bis der Scheitel unter dem Himmel bleibt
		const double Lot = Scheitel(S, H.Beug, H.Nick), Frei = P.Himmel - 3. - H.Huefte.Z, Not = Glatt((T - .44) / .24) * std::min(.80, 1.6 * std::acos(std::clamp(Frei / std::max(Lot, 1.), .3, 1.))); H.Seit = s * std::max(s * H.Seit, Not); }
	// Fuesse: innen ist das Bein auf der Seite des Wagens
	const V Quer0 = Dreh(Um({0, 0, 1}, Dr), {1, 0, 0}), Quer1 = Dreh(Um({0, 0, 1}, Dr * .55), {1, 0, 0}); const V Aus0 = V{H0.X, H0.Y, Knoechel} + Quer0 * (s * 9.), Inn0 = V{H0.X, H0.Y, Knoechel} - Quer0 * (s * 9.), Aus1 = V{H1.X, H1.Y, Knoechel} + Quer1 * (s * 9.) + V{s * -4., 0, 0}, Inn1 = V{H1.X, H1.Y, Knoechel} - Quer1 * (s * 9.);
	const V InnZ = P.bLinks ? Sitz.FR : Sitz.FL, AusZ = P.bLinks ? Sitz.FL : Sitz.FR, InnM{P.Huefte.X + s * 24., P.Huefte.Y + 40., P.Boden + 12.}, InnK{P.Huefte.X + s * 48., P.Huefte.Y + 14., P.Boden + 24.}, AusK{P.Huefte.X + s * 46., P.Huefte.Y + 44., P.Boden + 14.};
	const Marke<V> KI[] = {{.13, Inn0}, {.17, Misch(Inn0, Inn1, .5) + V{0, 0, 5.}}, {.21, Inn1}, {.35, Inn1}, {.45, InnK}, {.54, InnM}, {.62, InnM}, {.78, InnZ}}, KA[] = {{.22, Aus0}, {.26, Misch(Aus0, Aus1, .5) + V{0, 0, 5.}}, {.30, Aus1}, {.575, Aus1}, {.72, AusK}, {.83, AusZ}};
	const V Innen = Bahn(KI, T), Aussen = Bahn(KA, T); const double ZI = P.bLinks ? Sitz.ZR : Sitz.ZL, ZA = P.bLinks ? Sitz.ZL : Sitz.ZR; double DI, DA; { const Marke<double> K[] = {{.13, Dr}, {.21, Dr * .75}, {.38, Dr * .75}, {.52, Dr * .15 + ZI}, {.78, ZI}}; DI = Bahn(K, T); } { const Marke<double> K[] = {{.22, Dr}, {.30, Dr * .6}, {.585, Dr * .6}, {.74, ZA}}; DA = Bahn(K, T); }
	H.FL = P.bLinks ? Aussen : Innen; H.FR = P.bLinks ? Innen : Aussen; H.ZL = P.bLinks ? DA : DI; H.ZR = P.bLinks ? DI : DA; KoerperZu(S, H);
	// Die aeussere Hand oeffnet am Griff, fuehrt die Tuer beim Hinsetzen mit und zieht sie von innen zu
	const Arm A{!P.bLinks}, I{P.bLinks}; const double Offen = Tuer(T), Um1 = s * P.Auf * Offen; const Q D = Um({0, 0, 1}, Um1); const V Raus = Dreh(D, V{s, 0, 0}), Laengs = Dreh(D, Eins(V{0, P.Griff.Y - P.Angel.Y, 0})), Vorn{0, 1, 0}, Oben{0, 0, 1}; const double B = Lang(S.Ort(A.Knochen(Mittel1)) - S.Ort(A.Knochen(Hand)));
	const double Griff1 = Glatt(T / .10) * (1 - Glatt((T - .222 + .02 * Tief) / .07)), Zieh = Glatt((T - .64) / .13) * (1 - Glatt((T - .915) / .08)), Rand = Glatt((T - .38) / .08) * (1 - Glatt((T - .62) / .10));
	if (Griff1 > 0) { const V F = Eins(Raus * -.75 - Laengs * .55 + Oben * .10), T1 = Quer(Oben, F); ArmZu(S, A, Tuerpunkt(P, Offen, 1., 0., 0.) + Raus * 2.5 - F * (B * 1.05), Dreh(Um(Oben, H.Dreh1), A.Aussen()) * .8 + Raus * .2 - Oben, F, T1, Griff1); Finger(S, A, .25 + .37 * Glatt((T - .08) / .05) * (1 - Glatt((T - .235) / .03)), .22 + .36 * Glatt((T - .08) / .05), Griff1); }
	if (Rand > 0) { const V F = Eins(Raus * .85 + Vorn * .45 + Oben * .25), T1 = Quer(Oben + Vorn * .3, F); ArmZu(S, A, Tuerpunkt(P, Offen, .80, Innenwand(P, .80, 12., 1.) + 7., 12.) - F * B, A.Aussen() * .6 - Oben, F, T1, Rand); Finger(S, A, .42, .40, Rand); }
	if (Zieh > 0) { const V F = Eins(Raus * .60 + Vorn * .75 + Oben * .05), T1 = Quer(Oben, F); ArmZu(S, A, Tuerpunkt(P, Offen, .78, Innenwand(P, .78, Innengriff(P), 2.) + 5., Innengriff(P)) - F * B, A.Aussen() * .5 - Oben, F, T1, Zieh); Finger(S, A, .30 + .34 * Glatt((T - .74) / .05), .30 + .30 * Glatt((T - .74) / .05), Zieh); }
	SitzHand(S, P, I.bRechts, 0., Glatt((T - .56) / .20)); SitzHand(S, P, A.bRechts, 0., Glatt((T - .915) / .085));
}
}
