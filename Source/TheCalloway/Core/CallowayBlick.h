// Freie Sicht fuer die Filmkamera, ohne Unreal: Kein Arm, kein Kopf und kein Schirm darf gross vor der Linse stehen. Zentimeter, Z nach oben.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

namespace calloway::blick
{
struct P3 { double X = 0., Y = 0., Z = 0.; };
inline P3 operator+(P3 A, P3 B) { return {A.X + B.X, A.Y + B.Y, A.Z + B.Z}; }
inline P3 operator-(P3 A, P3 B) { return {A.X - B.X, A.Y - B.Y, A.Z - B.Z}; }
inline P3 operator*(P3 A, double M) { return {A.X * M, A.Y * M, A.Z * M}; }
inline double Mal(P3 A, P3 B) { return A.X * B.X + A.Y * B.Y + A.Z * B.Z; }
inline double Lang(P3 A) { return std::sqrt(Mal(A, A)); }
/** Ein Koerperteil: von A nach B, so dick wie Dick. */
struct FStab { P3 A, B; double Dick = 6.; };
/** Kleinster Abstand zweier Strecken. */
inline double Abstand(P3 A, P3 B, P3 C, P3 D)
{
	const P3 U = B - A, V = D - C, W = A - C; const double Uu = Mal(U, U), Uv = Mal(U, V), Vv = Mal(V, V), Uw = Mal(U, W), Vw = Mal(V, W), N = Uu * Vv - Uv * Uv;
	double S = N > 1e-6 ? std::clamp((Uv * Vw - Vv * Uw) / N, 0., 1.) : 0., T = Vv > 1e-6 ? (Uv * S + Vw) / Vv : 0.; T = std::clamp(T, 0., 1.); S = Uu > 1e-6 ? std::clamp((Uv * T - Uw) / Uu, 0., 1.) : 0.;
	return Lang(W + U * S - V * T);
}
/** Wie weit die Kamera ausweicht: gedreht um den, den sie zeigt, hoeher und naeher. */
struct FWahl { double Grad = 0., Hoch = 0., Nah = 1.; };
inline P3 Stelle(P3 Auge, P3 Ziel, FWahl W)
{
	const P3 D = Auge - Ziel; const double A = W.Grad * 3.14159265358979 / 180., C = std::cos(A), N = std::sin(A); return {Ziel.X + (D.X * C - D.Y * N) * W.Nah, Ziel.Y + (D.X * N + D.Y * C) * W.Nah, Ziel.Z + D.Z * W.Nah + W.Hoch};
}
constexpr double kLinse = 42., kRand = 7.;
/** Ist nichts vor der Linse und, wenn bLinie, nichts zwischen ihr und dem Gesicht? Geprueft wird auch ein Stueck links und rechts vom Gesicht. */
inline bool Frei(P3 Auge, P3 Ziel, const std::vector<FStab>& Teile, bool bLinie)
{
	const P3 D = Ziel - Auge; const double L = std::max(1., Lang(D)), Flach = std::max(1., std::hypot(D.X, D.Y)); const P3 Quer{-D.Y / Flach, D.X / Flach, 0.}, Ende = Auge + D * std::max(.2, 1. - 20. / L);
	for (const FStab& S : Teile)
	{
		if (Abstand(Auge, Auge, S.A, S.B) < kLinse + S.Dick) return false;
		if (bLinie) for (const double Q : {-10., 0., 10.}) if (Abstand(Auge, Ende + Quer * Q, S.A, S.B) < kRand + S.Dick) return false;
	}
	return true;
}
/** Bleibt bei der alten Wahl, solange sie gut ist. Sonst die kleinste Aenderung, die freie Sicht gibt. Gibt es keine, bleibt alles, wie es war. */
inline FWahl Suche(P3 Auge, P3 Ziel, const std::vector<FStab>& Teile, bool bLinie, FWahl Alt)
{
	if (Teile.empty() || Frei(Stelle(Auge, Ziel, Alt), Ziel, Teile, bLinie)) return Alt;
	for (const double Nah : {1., .84, .68, .54}) for (const double Hoch : {0., 16., 32.}) for (const double Grad : {0., 12., -12., 24., -24., 36., -36., 50., -50.})
		if (const FWahl W{Grad, Hoch, Nah}; Frei(Stelle(Auge, Ziel, W), Ziel, Teile, bLinie)) return W;
	return Alt;
}
}
