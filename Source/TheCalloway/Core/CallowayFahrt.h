// Fahren und Unfaelle: Wagen als starre Koerper mit Gewicht, Reifen, Drehung und Stoessen, dazu Truemmer, die fallen, abprallen und liegen bleiben.
// Ohne Unreal, geprueft in Tests/fahrt_test.cpp. Masse in Zentimetern, Sekunden und Kilogramm, Winkel im Bogenmass, X vorn, Y rechts, Z oben.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace calloway::fahrt
{
struct V2 { double X = 0, Y = 0; };
inline V2 operator+(V2 A, V2 B) { return {A.X + B.X, A.Y + B.Y}; }
inline V2 operator-(V2 A, V2 B) { return {A.X - B.X, A.Y - B.Y}; }
inline V2 operator*(V2 A, double S) { return {A.X * S, A.Y * S}; }
inline double Punkt(V2 A, V2 B) { return A.X * B.X + A.Y * B.Y; }
inline double Kreuz(V2 A, V2 B) { return A.X * B.Y - A.Y * B.X; }
inline double Lang(V2 A) { return std::sqrt(Punkt(A, A)); }
inline V2 Eins(V2 A) { const double L = Lang(A); return L > 1e-9 ? A * (1 / L) : V2{1, 0}; }
/** Geschwindigkeit durch Drehung W an der Stelle R. */
inline V2 Dreht(double W, V2 R) { return {-W * R.Y, W * R.X}; }
inline double Naeher(double Ist, double Soll, double Schritt) { return Ist + std::clamp(Soll - Ist, -Schritt, Schritt); }

struct FWagen
{
	V2 Ort, Tempo;
	double Yaw = 0, Drall = 0; // Blick und Drehgeschwindigkeit
	double HalbL = 236, HalbB = 92, Masse = 1500;
	V2 Vorn() const { return {std::cos(Yaw), std::sin(Yaw)}; }
	V2 Rechts() const { return {-std::sin(Yaw), std::cos(Yaw)}; }
	double Traege() const { return Masse * (HalbL * HalbL + HalbB * HalbB) / 3; }
	double Fahrt() const { return Punkt(Tempo, Vorn()); }
	double Rutscht() const { return Punkt(Tempo, Rechts()); }
	std::array<V2, 4> Ecken() const { const V2 F = Vorn() * HalbL, R = Rechts() * HalbB; return {Ort + F - R, Ort + F + R, Ort - F + R, Ort - F - R}; }
};

/** Was der Fahrer will. Spitze in cm/s, Anzug in cm/s^2, Wende in Grad je Sekunde. Traege ueber 1: Die Lenkung antwortet schwammig. Nass 0 bis 1: Strasse. Heck: 1 brav, darueber kommt es leichter. */
struct FPedal { double Gas = 0, Lenk = 0; bool bBremse = false; double Spitze = 2200, Anzug = 1050, Wende = 92, Haftung = 1, Traege = 1, Nass = 0, Heck = 1; };
/** Wie sich ein Wagen anfuehlt, Reihenfolge wie die Formen. Spitze und Anzug kommen aus dem Spielkern und bleiben, wie sie sind. */
struct FArt { double Heck, Traege, Weich; };
inline FArt Art(int Form)
{
	static constexpr FArt Alle[] = {{1., 1., 1.}, {1.12, .92, .85}, {1.3, .82, .62}, {.85, .96, 1.18}, {1.18, .86, .74}}; // Limousine, Coupe, Supersportwagen, Kompaktwagen, Sportwagen mit Heckmotor
	return Alle[Form >= 0 && Form < 5 ? Form : 0];
}
/** Wie sehr der Wagen gerade rutscht statt rollt: 0 haftet, 1 haengt voll im Rutschen. */
inline double Rutscher(double Seit) { const double X = std::clamp((std::abs(Seit) - 170) / 420, 0., 1.); return X * X * (3 - 2 * X); }

/** Ein Schritt Fahren: Motor, Bremse, Reifen. Die Reifen halten nur bis zu einer Grenze. Dahinter greifen sie schlechter als davor, deshalb rutscht er weiter, bis er sich gerade zieht. Die Handbremse laesst das Heck ausbrechen, Gegenlenken faengt es. */
inline void Fahre(FWagen& W, const FPedal& P, double DT)
{
	double Vor = W.Fahrt(), Seit = W.Rutscht(); const double Anteil = std::min(1., std::abs(Vor) / P.Spitze), Los = Rutscher(Seit);
	if (P.bBremse) Vor = Naeher(Vor, 0, 1500 * (1 - .3 * std::abs(P.Lenk) - .25 * Los) * P.Haftung * DT); // quer blockieren nur die Hinterraeder, er behaelt Schwung
	else if (P.Gas * Vor < 0) Vor += P.Gas * 2400 * P.Haftung * DT;
	else if (std::abs(P.Gas) > .01) { const double Neu = Vor + P.Gas * P.Anzug * (1 - Anteil * .75) * DT; Vor = std::abs(Neu) < std::abs(Vor) ? Neu : std::clamp(Neu, std::min(Vor, -700.), std::max(Vor, P.Spitze)); }
	else Vor = Naeher(Vor, 0, 420 * DT);
	if (std::abs(Vor) > P.Spitze) Vor = Naeher(Vor, Vor > 0 ? P.Spitze : -P.Spitze, 900 * DT);
	// Seitenfuehrung: erst haften die Reifen, dann rutschen sie. Naesse nimmt etwas davon weg.
	const double Seite = (P.bBremse ? 620 / P.Heck : 1750) * (1 - .16 * P.Nass) * (1 - (P.bBremse ? 0. : .36 * P.Heck) * Los); Seit = Naeher(Seit, 0, Seite * P.Haftung * DT);
	const double Rueck = Vor < 0 ? -1 : 1, Griff = std::min(1., std::abs(Vor) / 500) * (1 - .47 * Anteil) * (P.bBremse ? 1.45 * std::sqrt(P.Heck) : 1), Fang = P.Lenk * Seit > 0 ? 1 + .35 * Los : 1; // Gegenlenken greift kraeftiger
	// Im Rutschen zieht sich der Wagen dorthin gerade, wohin er wirklich faehrt. Mit angezogener Handbremse kaum.
	const double Gerade = std::atan2(Seit, std::max(std::abs(Vor), 250.)) * Los * (P.bBremse ? .5 : 2.2), Soll = (P.Lenk * P.Wende * 3.14159265358979 / 180 * Griff * Fang + Gerade) * Rueck;
	const double Wild = std::max(0., std::abs(W.Drall) - 2.2); // nach einem Schlag dreht er sich erst einmal weiter
	W.Drall = Naeher(W.Drall, Soll, (Wild > 0 ? 3.4 : (10.5 - 3. * Anteil) / P.Traege) * P.Haftung * DT); // je schneller, desto schwerer liegt er in der Hand
	W.Tempo = W.Vorn() * Vor + W.Rechts() * Seit; if (Lang(W.Tempo) < 2 && std::abs(P.Gas) < .01) W.Tempo = {};
	W.Yaw += W.Drall * DT; W.Ort = W.Ort + W.Tempo * DT;
}
/** Das Lenkrad: Bei Tempo geht es ruhiger hinueber, zurueck und beim Gegenlenken schnell. */
inline double Lenkrad(double Ist, double Soll, double Tempo, double DT)
{
	const double Schnell = std::clamp(std::abs(Tempo) / 2200, 0., 1.), Rate = std::abs(Soll) < std::abs(Ist) || Soll * Ist < 0 ? 11. : 9.5 - 2.8 * Schnell; return Ist + (Soll - Ist) * (1 - std::exp(-Rate * DT));
}
/** Aufbau: Soll fuer Nicken und Neigen aus den Kraeften. Laengs und Quer in cm/s2, vorn hoch und links hoch sind positiv. */
inline double Nicken(double Laengs, double Weich) { return std::clamp(Laengs * 2.1e-5, -.046, .030) * Weich; }
inline double Neigen(double Quer, double Weich) { return std::clamp(-Quer * 2.7e-5, -.050, .050) * Weich; }

/** Ohne Fahrer oder nach einem Unfall: rutscht und dreht sich, bis die Reifen ihn festhalten. */
inline void Rolle(FWagen& W, double DT)
{
	const double Vor = Naeher(W.Fahrt(), 0, 780 * DT), Seit = Naeher(W.Rutscht(), 0, 980 * DT); W.Drall = Naeher(W.Drall, 0, 3.0 * DT);
	W.Tempo = W.Vorn() * Vor + W.Rechts() * Seit; W.Yaw += W.Drall * DT; W.Ort = W.Ort + W.Tempo * DT;
}

/** Der Fahrer ist weg: Niemand lenkt oder bremst. Die Reifen halten die Spur, der Motor bremst sanft, und der Wagen zieht langsam zur Seite (Zieh: rad je cm Weg). */
inline void RolltAus(FWagen& W, double Zieh, double DT)
{
	const double Vor = Naeher(W.Fahrt(), 0, 260 * DT), Seit = Naeher(W.Rutscht(), 0, 1500 * DT); W.Drall = Naeher(W.Drall, std::clamp(Zieh * Vor, -.5, .5), 2.6 * DT);
	W.Tempo = W.Vorn() * Vor + W.Rechts() * Seit; if (Lang(W.Tempo) < 2) { W.Tempo = {}; W.Drall = 0; }
	W.Yaw += W.Drall * DT; W.Ort = W.Ort + W.Tempo * DT;
}

/** Wie schwer eine Ohnmacht wird, in Sekunden. Wucht: Tempoaenderung beim Aufprall in cm/s, Wurf 0 bis 1: Pech oder Glueck. 0: Er bleibt wach. Unter gut 30 km/h passiert nie etwas. */
inline double Ohnmacht(double Wucht, double Wurf) { const double Hart = std::clamp((Wucht - 850) / 900, 0., 1.); return Wucht > 850 && Wurf < .25 + .65 * Hart ? 7 + 10 * Hart + 4 * Wurf : 0; }

/** Lucian wird schwarz vor Augen: 0 klar bis 1 schwarz, T Sekunden nach dem Aufprall. Erst weg, dann blinzelt er sich in zwei Anlaeufen zurueck. */
constexpr double SchwarzZeit = 4.6;
inline double Schwarz(double T)
{
	if (T <= 0 || T >= SchwarzZeit) return 0;
	const auto Weich = [](double X) { X = std::clamp(X, 0., 1.); return X * X * (3 - 2 * X); }; const double Auf = 1 - Weich((T - 1.7) / (SchwarzZeit - 1.7));
	return T < .18 ? T / .18 : std::clamp(Auf + .45 * Weich((T - 2.3) / .4) * (1 - Weich((T - 2.8) / .5)), 0., 1.);
}

/** Stoss an Stelle Wo gegen etwas Schweres oder Leichtes. N zeigt vom Hindernis zum Wagen, Tempo2 und Masse2 gehoeren dem Hindernis (Masse2 0: steht unverrueckbar). Rueckgabe: Wucht als Tempoaenderung in cm/s. */
inline double Stoss(FWagen& A, V2 Wo, V2 N, double Masse2 = 0, V2 Tempo2 = {}, double Prall = .18, double Reib = .35)
{
	const V2 R = Wo - A.Ort; const double Nah = Punkt(A.Tempo + Dreht(A.Drall, R) - Tempo2, N); if (Nah >= 0) return 0;
	const double RN = Kreuz(R, N), Leicht2 = Masse2 > 0 ? 1 / Masse2 : 0, K = 1 / A.Masse + RN * RN / A.Traege() + Leicht2, J = -(1 + Prall) * Nah / K;
	const V2 T{-N.Y, N.X}; const double RT = Kreuz(R, T), KT = 1 / A.Masse + RT * RT / A.Traege() + Leicht2;
	A.Tempo = A.Tempo + N * (J / A.Masse); A.Drall += RN * J / A.Traege();
	const double Quer = Punkt(A.Tempo + Dreht(A.Drall, R) - Tempo2, T), JT = std::clamp(-Quer / KT, -Reib * J, Reib * J); A.Tempo = A.Tempo + T * (JT / A.Masse); A.Drall += RT * JT / A.Traege();
	return J / A.Masse;
}
/** Zwei Wagen. N zeigt von B nach A. */
inline double Stoss(FWagen& A, FWagen& B, V2 Wo, V2 N, double Prall = .16, double Reib = .35)
{
	const V2 RA = Wo - A.Ort, RB = Wo - B.Ort; const auto Rel = [&] { return A.Tempo + Dreht(A.Drall, RA) - B.Tempo - Dreht(B.Drall, RB); }; const double Nah = Punkt(Rel(), N); if (Nah >= 0) return 0;
	const auto Wehr = [&](V2 D) { const double X = Kreuz(RA, D), Y = Kreuz(RB, D); return 1 / A.Masse + 1 / B.Masse + X * X / A.Traege() + Y * Y / B.Traege(); };
	const auto Gib = [&](V2 J) { A.Tempo = A.Tempo + J * (1 / A.Masse); A.Drall += Kreuz(RA, J) / A.Traege(); B.Tempo = B.Tempo - J * (1 / B.Masse); B.Drall -= Kreuz(RB, J) / B.Traege(); };
	const double J = -(1 + Prall) * Nah / Wehr(N); Gib(N * J); const V2 T{-N.Y, N.X}; Gib(T * std::clamp(-Punkt(Rel(), T) / Wehr(T), -Reib * J, Reib * J));
	return J / std::min(A.Masse, B.Masse);
}

/** Beruehrung: N zeigt zum ersten Wagen, Tief ist die Ueberschneidung. */
struct FKontakt { bool bDa = false; V2 N, Wo; double Tief = 0; };
/** Kasten gegen Kasten. */
inline FKontakt Beruehrt(const FWagen& A, const FWagen& B)
{
	FKontakt K; const V2 D = A.Ort - B.Ort, Achsen[4] = {A.Vorn(), A.Rechts(), B.Vorn(), B.Rechts()}; double Best = 1e9;
	const auto Weite = [](const FWagen& W, V2 X) { return std::abs(Punkt(W.Vorn(), X)) * W.HalbL + std::abs(Punkt(W.Rechts(), X)) * W.HalbB; };
	for (const V2& X : Achsen) { const double Tief = Weite(A, X) + Weite(B, X) - std::abs(Punkt(D, X)); if (Tief <= 0) return K; if (Tief < Best) { Best = Tief; K.N = Punkt(D, X) < 0 ? X * -1 : X; } }
	// Beruehrpunkt: Mitte aller Ecken, die im anderen stecken
	const auto Innen = [](const FWagen& W, V2 P) { const V2 R = P - W.Ort; return std::abs(Punkt(R, W.Vorn())) <= W.HalbL + 1 && std::abs(Punkt(R, W.Rechts())) <= W.HalbB + 1; };
	V2 Summe; int Zahl = 0; for (const V2& P : A.Ecken()) if (Innen(B, P)) { Summe = Summe + P; ++Zahl; } for (const V2& P : B.Ecken()) if (Innen(A, P)) { Summe = Summe + P; ++Zahl; }
	K.Wo = Zahl ? Summe * (1. / Zahl) : A.Ort - K.N * (Weite(A, K.N) - Best / 2); K.bDa = true; K.Tief = Best; return K;
}
/** Kasten gegen etwas Rundes: Laterne, Baum, Mensch. */
inline FKontakt Beruehrt(const FWagen& A, V2 Mitte, double Radius)
{
	FKontakt K; const V2 R = Mitte - A.Ort, F = A.Vorn(), S = A.Rechts(); const double X = Punkt(R, F), Y = Punkt(R, S), CX = std::clamp(X, -A.HalbL, A.HalbL), CY = std::clamp(Y, -A.HalbB, A.HalbB); const V2 Rand = A.Ort + F * CX + S * CY, Weg = Rand - Mitte; const double L = Lang(Weg);
	if (L >= Radius) return K;
	K.bDa = true; if (L > 1e-6) { K.N = Weg * (1 / L); K.Wo = Rand; K.Tief = Radius - L; return K; }
	const double TX = A.HalbL - std::abs(X), TY = A.HalbB - std::abs(Y); K.N = TX < TY ? F * (X > 0 ? -1. : 1.) : S * (Y > 0 ? -1. : 1.); K.Tief = std::min(TX, TY) + Radius; K.Wo = Mitte; return K;
}
/** Wo der Wagen eine Wand beruehrt, deren Richtung N bekannt ist: die vorderste Ecke, bei flachem Aufprall die Mitte der Kante. */
inline V2 Kante(const FWagen& A, V2 N)
{
	V2 Summe; double Best = 1e9, Teil = 0; for (const V2& P : A.Ecken()) Best = std::min(Best, Punkt(P, N));
	for (const V2& P : A.Ecken()) { const double G = std::max(0., 1 - (Punkt(P, N) - Best) / 26); Summe = Summe + P * G; Teil += G; } return Summe * (1 / Teil);
}

/** Federung: Hoehe und Neigung folgen dem Boden unter den vier Raedern und schwingen kurz nach. */
struct FFeder
{
	double Hoch = 0, Nick = 0, Roll = 0, VH = 0, VN = 0, VR = 0;
	/** Boden: vorn links, vorn rechts, hinten links, hinten rechts. Achse: Abstand der Achsen, Spur: Abstand der Raeder. */
	void Schritt(const double (&Boden)[4], double Achse, double Spur, double Nicken, double Neigen, double DT)
	{
		const double H = (Boden[0] + Boden[1] + Boden[2] + Boden[3]) / 4, N = std::atan2((Boden[0] + Boden[1] - Boden[2] - Boden[3]) / 2, Achse) + Nicken, R = std::atan2((Boden[0] + Boden[2] - Boden[1] - Boden[3]) / 2, Spur) + Neigen;
		const auto Zieh = [DT](double& X, double& V, double Soll, double K, double D) { const int Teile = 1 + static_cast<int>(DT / .012); const double S = DT / Teile; for (int I = 0; I < Teile; ++I) { V += (K * (Soll - X) - D * V) * S; X += V * S; } };
		Zieh(Hoch, VH, H, 210, 17); Zieh(Nick, VN, N, 130, 11); Zieh(Roll, VR, R, 120, 10);
	}
};

// ------------------------------------------------------------ Truemmer
struct V3 { double X = 0, Y = 0, Z = 0; };
inline V3 operator+(V3 A, V3 B) { return {A.X + B.X, A.Y + B.Y, A.Z + B.Z}; }
inline V3 operator-(V3 A, V3 B) { return {A.X - B.X, A.Y - B.Y, A.Z - B.Z}; }
inline V3 operator*(V3 A, double S) { return {A.X * S, A.Y * S, A.Z * S}; }
inline double Punkt(V3 A, V3 B) { return A.X * B.X + A.Y * B.Y + A.Z * B.Z; }
inline V3 Kreuz(V3 A, V3 B) { return {A.Y * B.Z - A.Z * B.Y, A.Z * B.X - A.X * B.Z, A.X * B.Y - A.Y * B.X}; }
struct Q4 { double X = 0, Y = 0, Z = 0, W = 1; };
inline Q4 Mal(Q4 A, Q4 B) { return {A.W * B.X + A.X * B.W + A.Y * B.Z - A.Z * B.Y, A.W * B.Y - A.X * B.Z + A.Y * B.W + A.Z * B.X, A.W * B.Z + A.X * B.Y - A.Y * B.X + A.Z * B.W, A.W * B.W - A.X * B.X - A.Y * B.Y - A.Z * B.Z}; }
inline V3 Dreh(Q4 Q, V3 P) { const V3 U{Q.X, Q.Y, Q.Z}, T = Kreuz(U, P) * 2.; return P + T * Q.W + Kreuz(U, T); }

/** Vier Reifen, Reihenfolge wie die Raeder: vorn links, vorn rechts, hinten links, hinten rechts. Nach einem Treffer ist die Luft in etwa einer Sekunde heraus:
	Die Ecke haengt, der Wagen zieht hinueber, wird langsamer und schwammig. Auf der blanken Felge faehrt er trotzdem weiter. */
struct FReifen
{
	static constexpr double kRadius = 37.5, kHalbBreit = 15., kTief = 8.; // Rad, halbe Breite samt etwas Nachsicht beim Zielen, so tief sackt eine Ecke
	double Luft[4] = {1, 1, 1, 1}; bool Loch[4] = {};
	bool Heil() const { return !(Loch[0] || Loch[1] || Loch[2] || Loch[3]); }
	double Platt(int I) const { return 1 - Luft[I]; }
	double Summe() const { return Platt(0) + Platt(1) + Platt(2) + Platt(3); }
	/** Welches Rad trifft die Strecke A bis B zuerst? Im Raum des Wagens, Boden bei 0. -1: keines. */
	static int Getroffen(V3 A, V3 B, double Vorn, double Hinten, double Spur)
	{
		int Best = -1; double Frueh = 2; const V3 D = B - A;
		for (int I = 0; I < 4; ++I)
		{
			const double X = I < 2 ? Vorn : Hinten, Y = I % 2 ? Spur : -Spur; double S0 = 0, S1 = 1; // Teil der Strecke zwischen den Flanken
			if (std::abs(D.Y) > 1e-9) { const double P = (Y - kHalbBreit - A.Y) / D.Y, Q = (Y + kHalbBreit - A.Y) / D.Y; S0 = std::max(S0, std::min(P, Q)); S1 = std::min(S1, std::max(P, Q)); } else if (std::abs(A.Y - Y) > kHalbBreit) continue;
			if (S0 > S1) continue;
			const double Q = D.X * D.X + D.Z * D.Z, S = Q > 1e-9 ? std::clamp(((X - A.X) * D.X + (kRadius - A.Z) * D.Z) / Q, S0, S1) : S0, DX = A.X + D.X * S - X, DZ = A.Z + D.Z * S - kRadius;
			if (DX * DX + DZ * DZ < kRadius * kRadius && S < Frueh) { Frueh = S; Best = I; }
		}
		return Best;
	}
	/** true: Der war noch heil. */
	bool Stich(int I) { if (I < 0 || I > 3 || Loch[I]) return false; Loch[I] = true; return true; }
	void Weiter(double DT) { for (int I = 0; I < 4; ++I) if (Loch[I]) Luft[I] = std::max(0., Luft[I] - DT * (.5 + 1.1 * Luft[I])); }
	/** So viel von seinem Hoechsttempo schafft er noch. */
	double Tempo() const { return 1 / (1 + .36 * Summe()); }
	/** Dahin zieht er: 1 waere voll nach rechts gelenkt. Vorn viel, hinten wenig. */
	double Zug() const { return .17 * (Platt(1) - Platt(0)) + .06 * (Platt(3) - Platt(2)); }
	/** Der Ruck, wenn der Reifen platzt: Drehung in rad/s. */
	static double Ruck(int I, double Fahrt) { return (I % 2 ? 1. : -1.) * (I < 2 ? .55 : .3) * std::min(1., std::abs(Fahrt) / 1800); }
	/** Was die Raeder aus dem machen, was der Fahrer will. */
	void Wirke(FPedal& P, double Fahrt) const
	{
		if (Heil()) return;
		const double Vorne = Platt(0) + Platt(1), Alle = Summe();
		P.Spitze *= Tempo(); P.Anzug *= 1 - .09 * Alle; P.Haftung *= 1 - .085 * Alle; P.Lenk = std::clamp(P.Lenk * (1 - .16 * Vorne) + Zug() * std::min(1., std::abs(Fahrt) / 500), -1., 1.); P.Traege *= 1 + .8 * Vorne;
	}
	/** Um so viel liegt der Aufbau an dieser Ecke tiefer. */
	double Sack(int I) const { return kTief * Platt(I); }
	/** Der starre Aufbau kann nicht allen vier Raedern folgen: So viel tiefer als er sitzt dieses Rad. */
	double Rest(int I) const { return (I == 0 || I == 3 ? .25 : -.25) * (Sack(0) - Sack(1) - Sack(2) + Sack(3)); }
};

/** Fester Quader, der faellt, prallt, kippt und liegen bleibt: Laterne, Hydrant, Tonne, Bank, Splitter. */
struct FKoerper
{
	V3 Ort, Tempo, Drall; Q4 Lage; V3 Halb{20, 20, 40}; double Masse = 60, Ruhe = 0; bool bLiegt = false;
	V3 Leicht(V3 P) const { const V3 L = Dreh({-Lage.X, -Lage.Y, -Lage.Z, Lage.W}, P); const double M = Masse / 3; return Dreh(Lage, {L.X / (M * (Halb.Y * Halb.Y + Halb.Z * Halb.Z)), L.Y / (M * (Halb.X * Halb.X + Halb.Z * Halb.Z)), L.Z / (M * (Halb.X * Halb.X + Halb.Y * Halb.Y))}); }
	/** Schlag J (kg cm/s) an der Stelle Wo. */
	void Schlag(V3 Wo, V3 J) { Druck(Wo, J); bLiegt = false; Ruhe = 0; }
	void Druck(V3 Wo, V3 J) { Tempo = Tempo + J * (1 / Masse); Drall = Drall + Leicht(Kreuz(Wo - Ort, J)); }
	void Schritt(double DT, double Boden = 0)
	{
		if (bLiegt) return;
		const int Teile = 1 + static_cast<int>(DT / .006); const double S = DT / Teile; bool bUnten = false; int Ecken = 0;
		for (int I = 0; I < Teile; ++I)
		{
			Tempo.Z -= 981 * S; Ecken = 0; for (int E = 0; E < 8; ++E) Ecken += Ort.Z + Dreh(Lage, {E & 1 ? Halb.X : -Halb.X, E & 2 ? Halb.Y : -Halb.Y, E & 4 ? Halb.Z : -Halb.Z}).Z < Boden + 1.2;
			for (int Runde = 0; Runde < 4; ++Runde) for (int E = 0; E < 8; ++E)
			{
				const V3 R = Dreh(Lage, {E & 1 ? Halb.X : -Halb.X, E & 2 ? Halb.Y : -Halb.Y, E & 4 ? Halb.Z : -Halb.Z}); const double Tief = Boden - (Ort.Z + R.Z); if (Tief < 0) continue;
				bUnten = true; const V3 P = Ort + R, VP = Tempo + Kreuz(Drall, R); const double Ab = VP.Z, Prall = Ab < -130 ? .32 : 0, Soll = -Prall * Ab + std::min(60., std::max(0., Tief - .4) * 8); if (Ab >= Soll) continue;
				const double KN = 1 / Masse + Punkt(Kreuz(Leicht(Kreuz(R, {0, 0, 1})), R), {0, 0, 1}), J = (Soll - Ab) / KN; Druck(P, {0, 0, J});
				const V3 VQ = Tempo + Kreuz(Drall, R); const double Quer = std::sqrt(VQ.X * VQ.X + VQ.Y * VQ.Y); if (Quer < 1e-6) continue;
				const V3 T{VQ.X / Quer, VQ.Y / Quer, 0}; const double KT = 1 / Masse + Punkt(Kreuz(Leicht(Kreuz(R, T)), R), T); Druck(P, T * -std::min(Quer / KT, .55 * J));
			}
			Ort = Ort + Tempo * S; const double W = std::sqrt(Punkt(Drall, Drall)); if (W > 1e-9) { const double H = std::min(W, 30.) * S / 2, G = std::sin(H) / W; Lage = Mal({Drall.X * G, Drall.Y * G, Drall.Z * G, std::cos(H)}, Lage); const double L = std::sqrt(Lage.X * Lage.X + Lage.Y * Lage.Y + Lage.Z * Lage.Z + Lage.W * Lage.W); Lage = {Lage.X / L, Lage.Y / L, Lage.Z / L, Lage.W / L}; }
		}
		const double Halt = std::max(0., 1 - (bUnten ? 1.6 : .08) * DT); Drall = Drall * Halt; if (bUnten) Tempo = Tempo * std::max(0., 1 - .5 * DT);
		Ruhe = bUnten && Punkt(Tempo, Tempo) < 260 && Punkt(Drall, Drall) < .16 ? Ruhe + DT : 0;
		if (Ruhe > .5 && Ecken < 3) { Drall = Drall + Dreh(Lage, {.5, .4, 0}); Ruhe = 0; } // balanciert auf einer Kante: kippt um
		bLiegt = Ruhe > .5;
	}
};

/** Was man vom Motor hoert: fuenf Gaenge, Drehzahl 0 (Leerlauf) bis 1 (rot) und beim Schalten kurz weniger Gas. */
struct FMotor
{
	int Gang = 1; double Dreh = 0, Schalt = 0, Last = 0; bool bKnallt = false; // Last: Gas mit etwas Traegheit. bKnallt: genau in diesem Schritt knallt der Auspuff
	static constexpr double Ende[6] = {0, .17, .33, .53, .77, 1.04}; // bis zu diesem Anteil des Hoechsttempos reicht der Gang
	/** Tempo: Anteil vom Hoechsttempo, Gas: 0 bis 1. */
	void Weiter(double DT, double Tempo, double Gas)
	{
		Tempo = std::clamp(std::abs(Tempo), 0., 1.05); Gas = std::clamp(std::abs(Gas), 0., 1.); Schalt = std::max(0., Schalt - DT); const int Vorher = Gang; const double LastAlt = Last;
		if (Schalt <= 0)
		{
			if (Gang < 5 && Tempo > Ende[Gang] * (Gas > .5 ? .94 : .66)) ++Gang; // wer cruist, schaltet frueh
			else if (Gang > 1 && Tempo < Ende[Gang - 1] * (Gas > .5 ? .74 : .50)) --Gang;
		}
		if (Gang != Vorher) Schalt = .22;
		Last += ((Schalt > .06 ? .15 : Gas) - Last) * (1 - std::exp(-DT * (Schalt > .06 ? 30. : Gas > Last ? 11. : 8.)));
		bKnallt = Dreh > .55 && ((Gang > Vorher && Gas > .7) || (LastAlt >= .5 && Last < .5 && Gas < .2)); // hochgeschaltet unter Vollgas oder bei hoher Drehzahl vom Gas gegangen
		const double Soll = std::max(Tempo / Ende[Gang], Gas * .26) * (Schalt > 0 && Gang > Vorher ? .9 : 1.); Dreh += (std::min(1., Soll) - Dreh) * (1 - std::exp(-DT * (Schalt > 0 ? 14. : 7.)));
	}
	/** Tonhoehe der Motorschleife und Lautstaerke 0 bis 1. */
	double Hoehe() const { return .58 + 1.05 * Dreh; }
	double Laut(double Gas) const { return (.30 + .34 * std::clamp(std::abs(Gas), 0., 1.) + .22 * Dreh) * (Schalt > .06 ? .62 : 1.); }

	// Der eigene Wagen: fuenf echte V8-Schleifen, jede bei ihrer Drehzahl aufgenommen (Tools/motor_bauen.py), nach Drehzahl und Gas gemischt
	enum ESpur { Leer, Tief, Mitte, Hoch, Schub, Spuren };
	static constexpr double SpurUpm[Spuren] = {930, 1455, 2775, 3750, 1545};
	double Upm() const { return 760 + 4240 * Dreh; }
	struct FSpur { double Laut = 0, Hoehe = 1; };
	FSpur Spur(int Welche) const
	{
		const double U = Upm(), W = 1.5707963267948966; const auto Auf = [U](double A, double B) { return std::clamp(std::log(U / A) / std::log(B / A), 0., 1.); };
		const double A = Auf(950, 1250), B = Auf(1700, 2150), C = Auf(3000, 3600); double M = 0;
		if (Welche == Leer) M = std::cos(W * A); else if (Welche == Tief) M = std::sin(W * A) * std::cos(W * B); else if (Welche == Mitte) M = std::sin(W * B) * std::cos(W * C); else if (Welche == Hoch) M = std::sin(W * C);
		const double Zieht = Welche == Leer ? .75 + .25 * Last : .34 + .66 * Last, Kraft = .62 + .38 * Dreh; // ohne Gas bleibt nur ein Grollen
		if (Welche == Schub) M = std::sin(W * A) * (1 - Last) * .75; else M *= Zieht;
		return {M * Kraft, U / SpurUpm[Welche]};
	}
};
}
