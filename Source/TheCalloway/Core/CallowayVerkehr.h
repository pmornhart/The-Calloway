// Verkehr: abbiegen im Bogen, blinken, Abstand halten, Vorfahrt achten, an Hindernissen vorbei. Ohne Unreal, geprueft in Tests/verkehr_test.cpp. Laengen in cm auf dem geraden Stadtplan.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include "CallowayFahrt.h"

namespace calloway::verkehr
{
using fahrt::V2;
/** Rechte Spur: Abstand von der Strassenmitte. Ecke: so weit vor und nach der Kreuzungsmitte beginnt und endet der Bogen. */
constexpr double kSpur = 360., kEcke = 1150.;
/** Hoechstens so schnell durch den Bogen: rechts eng, links weit. */
constexpr double kRechts = 430., kLinks = 560.;
/** Ab hier blinkt er vor der Kreuzung. */
constexpr double kBlinkt = 3600.;
enum EWende { Geradeaus = 0, Rechts = 1, Links = 3 };

/** Richtung 0 bis 3: +X, +Y, -X, -Y. Rechts von +X liegt +Y wie auf der Karte. */
inline V2 Vorn(int Richtung) { static const V2 R[4] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}}; return R[Richtung & 3]; }
inline V2 Seite(int Richtung) { const V2 F = Vorn(Richtung); return {-F.Y, F.X}; }
/** Punkt auf der rechten Spur: Weit hinter der Kreuzungsmitte, negativ davor. */
inline V2 AufSpur(V2 Mitte, int Richtung, double Weit) { return Mitte + Vorn(Richtung) * Weit + Seite(Richtung) * kSpur; }

/** Der Weg ueber die Kreuzung ohne den Anfangspunkt. Gerade: nur das Ende. Sonst ein runder Bogen. */
inline std::vector<V2> Bogen(V2 Mitte, int Richtung, int Wende)
{
	const int Nach = (Richtung + Wende) & 3; const V2 A = AufSpur(Mitte, Richtung, -kEcke), B = AufSpur(Mitte, Nach, kEcke); if (Wende == Geradeaus) return {B};
	const double Radius = kEcke + (Wende == Rechts ? -kSpur : kSpur), Zug = Radius * .5523; const V2 P = A + Vorn(Richtung) * Zug, Q = B - Vorn(Nach) * Zug; std::vector<V2> Weg; const int N = Wende == Rechts ? 8 : 12;
	for (int I = 1; I <= N; ++I) { const double T = static_cast<double>(I) / N, U = 1. - T; Weg.push_back(A * (U * U * U) + P * (3 * U * U * T) + Q * (3 * U * T * T) + B * (T * T * T)); }
	return Weg;
}
/** Hoechsttempo auf dem Weg zum Bogen, damit er dort weich ankommt. */
inline double TempoVorBogen(double Rest, int Wende) { const double V = Wende == Rechts ? kRechts : kLinks; return Wende == Geradeaus ? 1e9 : std::sqrt(V * V + 2. * 330. * std::max(0., Rest)); }

/** Beschleunigung in cm/s2 wie bei einem ruhigen Fahrer. Luecke: von Stossstange zu Stossstange, Vor: Tempo des Vordermanns in Fahrtrichtung. Ohne Vordermann eine riesige Luecke. */
inline double Folge(double Tempo, double Wunsch, double Luecke, double Vor)
{
	constexpr double Anzug = 260., Sanft = 300., Steht = 230., Zeit = 1.2; // schaut weit voraus und bremst lieber frueh als hart
	const double Frei = 1. - std::pow(std::max(0., Tempo) / std::max(60., Wunsch), 4.); if (Luecke > 20000.) return std::clamp(Anzug * Frei, -900., Anzug);
	if (Luecke < Steht + 90. && Tempo < 60. && Vor < 40.) return -300.; // das letzte Stueck: stehen statt kriechen
	const double Soll = Steht + std::max(0., Tempo * Zeit + Tempo * (Tempo - Vor) / (2. * std::sqrt(Anzug * Sanft))), S = Soll / std::max(20., Luecke);
	return std::clamp(Anzug * (Frei - S * S), -2200., Anzug);
}

/** Der Fuss auf dem Pedal: Gas und Bremse kommen weich, nur in der Not tritt er sofort zu. */
inline double Fuss(double Ist, double Soll, double DT) { return Soll < -650. ? Soll : Ist + (Soll - Ist) * (1. - std::exp(-(Soll < Ist ? 9. : 4.) * DT)); }

/** Linksabbieger: kommt jemand entgegen? Weit und Quer: wo der andere steht, von mir aus nach vorn und nach rechts. Gegen: Er faehrt mir entgegen, Tempo cm/s. */
inline bool Gegenverkehr(double Weit, double Quer, double Tempo) { return Weit > -100. && Weit < 2. * kEcke + 350. + std::max(0., Tempo) * 2.4 && Quer < -330. && Quer > -1150.; }
/** Kreuzung ohne Ampel: rechts vor links. Quer: wie weit rechts der andere ist, Weit: wie weit vorn. */
inline bool VonRechts(double Weit, double Quer, double Tempo) { return Weit > 200. && Weit < 2. * kEcke + 200. && Quer > 250. && Quer < kEcke + 450. + std::max(0., Tempo) * 1.5; }

/** An einem stehenden Hindernis vorbei. Quer: seine Mitte rechts von meiner Spur. Breit: halbe Breite von beiden zusammen. Ergebnis: Versatz nach rechts (negativ: links), 0 = kein Platz. Platz: so weit darf er nach rechts, bevor die parkenden Wagen kommen. */
inline double Vorbei(double Quer, double Breit = 215., double Platz = 240.)
{
	const double L = Quer - Breit - 95., R = Quer + Breit + 95.;
	if (R > 0. && R <= Platz) return R; // rechts ist noch Strasse, bevor die parkenden Wagen kommen
	return L < 0. && L >= -780. ? L : 0.;
}
/** Streift ein Wagen auf seinem Weg den anderen? Gerechnet mit dessen Ecken. Start: Mitte des Wagens auf seiner Spur, Weg(I): die N naechsten Punkte. L und B: halbe Laenge und Breite.
	Soll und Ist: Versatz nach rechts, den er haben will und gerade hat. Ergebnis: Weg ab der eigenen Wagenmitte bis zur Beruehrung, riesig: keine. */
struct FKasten { V2 Ort, Vorn; double L = 270., B = 95.; };
constexpr double kRand = 15., kDicht = 90.; // geparkte Wagen stehen dicht an der Spur, an denen muss er vorbeikommen
template <class TWeg> double Streift(V2 Start, int N, const TWeg& Weg, double L, double B, double Soll, double Ist, const FKasten& Er, double Weit)
{
	double Best = 1e9; const double Raum = B + kRand; const V2 R{-Er.Vorn.Y, Er.Vorn.X}; static const double Lang[] = {1, 1, 1, 0, 0, -1, -1, -1}, Quer[] = {-1, 0, 1, -1, 1, -1, 0, 1};
	// Steht die Mitte des anderen vor seiner, muss er ihn auch dann vorlassen, wenn sie sich schon halb nebeneinander befinden. Der Vordere faehrt.
	double Ab = L - 40.; for (int I = 0; I < N; ++I) { const V2 Q = Weg(I); const double Len = std::hypot(Q.X - Start.X, Q.Y - Start.Y); if (Len < 1.) continue; if (((Er.Ort.X - Start.X) * (Q.X - Start.X) + (Er.Ort.Y - Start.Y) * (Q.Y - Start.Y)) / Len > 30. && (Er.Vorn.X * (Q.X - Start.X) + Er.Vorn.Y * (Q.Y - Start.Y)) / Len > .5) Ab = 0.; break; }
	for (int K = 0; K < 8; ++K)
	{
		const V2 At = Er.Ort + Er.Vorn * (Er.L * Lang[K]) + R * (Er.B * Quer[K]); V2 P = Start; double Weg0 = 0.;
		for (int I = 0; I < N && Weg0 < std::min(Best, Weit); ++I)
		{
			const V2 Q = Weg(I), D{Q.X - P.X, Q.Y - P.Y}, To{At.X - P.X, At.Y - P.Y}; const double Len = std::hypot(D.X, D.Y); if (Len < 1.) continue;
			const double S = (To.X * D.X + To.Y * D.Y) / Len, C = (To.Y * D.X - To.X * D.Y) / Len, Vor = Weg0 + S;
			// Vorn zaehlt, was die Schnauze trifft. Was schon neben ihm steht, haelt ihn nicht auf.
			if (S >= -25. && S <= Len + 25. && Vor > Ab && Vor < Best && (std::abs(C - Soll) < Raum || (Vor < L + kDicht && std::abs(C - Ist) < Raum))) { Best = Vor; break; }
			Weg0 += Len; P = Q;
		}
	}
	return Best;
}
/** Platz hinter der eigenen Stossstange bis zu einem anderen Wagen, riesig: Der steht nicht im Weg. Hin: von mir zu ihm. */
inline double Dahinter(V2 Hin, V2 Vorn, double L, double B, V2 SeinVorn, double SeinL, double SeinB)
{
	const double C = std::abs(Vorn.X * SeinVorn.X + Vorn.Y * SeinVorn.Y), S = std::abs(Vorn.X * SeinVorn.Y - Vorn.Y * SeinVorn.X), Weit = -(Hin.X * Vorn.X + Hin.Y * Vorn.Y), Quer = std::abs(Vorn.X * Hin.Y - Vorn.Y * Hin.X);
	return Weit > 0. && Quer < B + SeinB * C + SeinL * S + kRand ? std::max(0., Weit - L - SeinL * C - SeinB * S) : 1e9;
}
/** Wie tief stecken zwei Wagen ineinander? 0: gar nicht. */
inline double Ueberdeckt(const FKasten& A, const FKasten& C)
{
	double Klein = 1e9; const V2 Hin{A.Ort.X - C.Ort.X, A.Ort.Y - C.Ort.Y};
	for (const FKasten* X : {&A, &C}) for (const V2 N : {X->Vorn, V2{-X->Vorn.Y, X->Vorn.X}})
	{
		const auto Halb = [&N](const FKasten& Y) { return std::abs(Y.Vorn.X * N.X + Y.Vorn.Y * N.Y) * Y.L + std::abs(Y.Vorn.X * N.Y - Y.Vorn.Y * N.X) * Y.B; };
		Klein = std::min(Klein, Halb(A) + Halb(C) - std::abs(Hin.X * N.X + Hin.Y * N.Y)); if (Klein <= 0.) return 0.;
	}
	return Klein;
}
/** Letzte Sperre, egal was der Fahrer vorhat: Wuerde ihn dieser Schritt in den anderen hinein- oder tiefer hineinschieben? Heraus darf er immer. */
inline bool Versperrt(FKasten Jetzt, FKasten Gleich, const FKasten& Er)
{
	Jetzt.L += 5.; Jetzt.B += 3.; Gleich.L += 5.; Gleich.B += 3.; const double Neu = Ueberdeckt(Gleich, Er); return Neu > 0. && Neu > Ueberdeckt(Jetzt, Er) + .01;
}
/** So schnell wandert er zur Seite: nie seitwaerts wie eine Krabbe. */
inline double Schwenk(double Ist, double Soll, double Tempo, double DT) { return fahrt::Naeher(Ist, Soll, std::min(260., std::max(0., Tempo) * .55) * DT); }

/** Kreuzung frei halten: Ist hinter ihr noch Platz fuer mich, samt Ueberweg? Stau: wie weit hinter der Ausfahrt der letzte Langsame steht (Wagenmitte, riesig: keiner). Drin: so viele fahren gerade noch in dieselbe Ausfahrt. */
constexpr double kPlatz = 1300., kReihe = 640.;
inline bool Ausfahrtfrei(double Stau, int Drin) { return Stau > kPlatz + kReihe * Drin; }

/** Blinker: gut anderthalbmal in der Sekunde. */
inline bool BlinktAn(double Sekunden) { return std::fmod(Sekunden, .68) < .37; }
/** Fussgaenger gehen nur in den ersten Sekunden Gruen los, dann sind sie drueben, bevor die anderen fahren. Seit: Sekunden im Umlauf ihrer Gruppe. */
inline bool FussgaengerGruen(double Seit) { return Seit >= .6 && Seit < 4.5; }
}
