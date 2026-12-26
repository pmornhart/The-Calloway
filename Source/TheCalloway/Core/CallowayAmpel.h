#pragma once
#include <cmath>
/** Ampeln: Alle laufen nach einer Uhr. Die kreuzende Richtung ist um einen halben Umlauf versetzt, jede zweite Kreuzung ebenso. */
namespace calloway::ampel
{
enum class EBild { Rot, RotGelb, Gruen, Gelb };
constexpr double kUmlauf = 30.;
/** Gruppe 0 oder 1. Laengs: Die Fahrt geht auf dem Plan in X-Richtung. */
inline int Gruppe(int X, int Y, bool bLaengs) { return (bLaengs ? 0 : 1) ^ ((X + Y) & 1); }
inline EBild Bild(double Sekunden, int Gruppe)
{
	const double T = std::fmod(Sekunden + (Gruppe ? kUmlauf * .5 : 0.), kUmlauf);
	return T < 1. ? EBild::RotGelb : T < 12. ? EBild::Gruen : T < 14. ? EBild::Gelb : EBild::Rot;
}
/** Haelt der Wagen? Rest: Weg bis zur Haltelinie in cm. Wer bei Gelb nicht mehr sanft bremsen kann, faehrt durch, wer die Linie hinter sich hat, auch. */
inline bool Haelt(EBild B, double Rest, double Tempo)
{
	if (B == EBild::Gruen || Rest < -20.) return false;
	return !(B == EBild::Gelb && Rest < Tempo * Tempo / 1800.);
}
/** So schnell darf er bei diesem Rest noch sein, damit er weich an der Linie steht. */
inline double Tempo(double Rest) { return Rest < 12. ? 0. : std::sqrt(1300. * (Rest - 8.)); }
}
