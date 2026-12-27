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
