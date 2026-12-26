// Deckung: wo man sich an einen Wagen oder eine Wand hocken kann und ob dazwischen etwas Schuesse aufhaelt. Ohne Unreal, siehe Tests/deckung_test.cpp.
#pragma once
#include <algorithm>
#include <cmath>

namespace calloway::deckung
{
/** So weit steht die Mitte der Figur von der Kante weg, und so weit reicht der Griff nach Deckung (cm). */
constexpr double Abstand = 46., Reichweite = 210.;
/** Platz an einem Kasten, gerechnet von seiner Mitte: Ort und die Richtung weg von der Kante. */
struct FPlatz { double X = 0, Y = 0, NX = 0, NY = 0, Weg = 1e9; bool bDa = false; };

/** Naechster Platz an einem Kasten mit den halben Massen L und B. Wer drinsteckt, kommt an der naechsten Seite heraus. */
inline FPlatz AnKasten(double X, double Y, double L, double B, double Reich = Reichweite)
{
	const double DX = std::abs(X) - L, DY = std::abs(Y) - B, SX = X < 0 ? -1. : 1., SY = Y < 0 ? -1. : 1.; FPlatz P; if (std::hypot(std::max(0., DX), std::max(0., DY)) > Reich) return P;
	// Rand: An der Ecke soll noch die ganze Schulter hinter dem Blech sein
	const auto Rand = [](double V, double H) { const double R = std::max(0., H - 24.); return std::clamp(V, -R, R); };
	if (DX > DY) { P.X = SX * (L + Abstand); P.Y = Rand(Y, B); P.NX = SX; } else { P.X = Rand(X, L); P.Y = SY * (B + Abstand); P.NY = SY; }
	P.Weg = std::hypot(P.X - X, P.Y - Y); P.bDa = true; return P;
}
/** Geht die Strecke von A nach E durch den Kasten? */
inline bool Schneidet(double AX, double AY, double EX, double EY, double L, double B)
{
	double Von = 0, Bis = 1; const double D[2] = {EX - AX, EY - AY}, O[2] = {AX, AY}, H[2] = {L, B};
	for (int I = 0; I < 2; ++I)
	{
		if (std::abs(D[I]) < 1e-9) { if (std::abs(O[I]) > H[I]) return false; continue; }
		double T1 = (-H[I] - O[I]) / D[I], T2 = (H[I] - O[I]) / D[I]; if (T1 > T2) std::swap(T1, T2); Von = std::max(Von, T1); Bis = std::min(Bis, T2); if (Von > Bis) return false;
	}
	return true;
}
/** Trifft ein Schuss einen Menschen? Seitlich: Abstand der Schusslinie von der Koerpermitte, Hoch: Hoehe ueber den Fuessen, dort wo sie vorbeigeht. */
inline bool TrifftMensch(double Seitlich, double Hoch, bool bGeduckt = false) { return Seitlich < 30. && Hoch > 2. && Hoch < (bGeduckt ? 135. : 184.); }
}
