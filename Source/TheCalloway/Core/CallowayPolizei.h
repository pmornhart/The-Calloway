// Polizei: was Streifen sehen, wohin sie fahren, wann sie suchen und wann sie aufgeben. Dazu Zeugen und das Kurzschliessen. Ohne Unreal, siehe Tests/polizei_test.cpp.
#pragma once
#include <algorithm>
#include <cmath>

namespace calloway::polizei
{
struct V2 { double X = 0, Y = 0; };
inline double Abstand(V2 A, V2 B) { return std::hypot(A.X - B.X, A.Y - B.Y); }

// ---------------------------------------------------------------- Sehen (Meter, Grad)
/** So weit sieht ein Polizist, wenn er nur ungefaehr weiss, wen er sucht, und wenn er ihm schon nachjagt. Ganz nah bemerkt er ihn auch von hinten. */
constexpr double kWeit = 55., kJagdweit = 85., kNah = 9., kHalbfeld = 70., kJagdfeld = 100.;
/** bFremderWagen: Er sitzt in einem Wagen, den die Polizei nicht kennt. Dann faellt er nur auf, wenn er direkt vorbeifaehrt. */
struct FAuge { double Meter = 999, Winkel = 180; bool bFrei = false; };
inline bool Sieht(const FAuge& A, bool bJagt, bool bGeduckt, bool bFremderWagen)
{
	if (!A.bFrei) return false;
	const double Mal = bFremderWagen ? .22 : bGeduckt && !bJagt ? .45 : 1.;
	if (A.Meter < kNah * (bFremderWagen ? .7 : 1.)) return true;
	return A.Meter < (bJagt ? kJagdweit : kWeit) * Mal && std::abs(A.Winkel) < (bJagt ? kJagdfeld : kHalbfeld);
}

// ---------------------------------------------------------------- Zeugen
/** Von so weit weg bekommt jemand etwas mit, leise (Schloss knacken) und laut (Schuss, Alarmanlage). Zu nah ist man Opfer, nicht Zeuge. */
constexpr double kZeugeLeise = 26., kZeugeLaut = 60., kZeugeNah = 2.5, kZeugeFeld = 85.;
inline bool Bemerkt(const FAuge& A, bool bLaut)
{
	if (bLaut) return A.Meter > 6.5 && A.Meter < kZeugeLaut; // gehoert hat es jeder, wer danebensteht, rennt nur noch
	return A.bFrei && A.Meter > kZeugeNah && A.Meter < kZeugeLeise && (A.Meter < 7. || std::abs(A.Winkel) < kZeugeFeld);
}

// ---------------------------------------------------------------- Lage
enum class EPhase { Ruhe, Anfahrt, Suche, Jagd };
/** Nach so vielen Sekunden ohne Sicht wissen sie nicht mehr, wo er ist. So lange dauert die Anfahrt hoechstens, und so weit suchen sie rundherum (m). */
constexpr double kVerloren = 2.5, kAnfahrt = 45., kSuchkreis = 28., kSuchweit = 95., kAngekommen = 24.;
struct FLage
{
	EPhase Phase = EPhase::Ruhe; V2 Ort; double Seit = 0, Blind = 0;
	/** Funkspruch: Dort ist etwas passiert. Wer ihn gerade jagt, laesst sich davon nicht ablenken. */
	void Meldung(V2 Wo) { if (Phase == EPhase::Jagd) return; Phase = EPhase::Anfahrt; Ort = Wo; Seit = 0; }
	/** bGesucht: Es liegt etwas gegen ihn vor. bSieht: Einer sieht ihn gerade. Er: wo er wirklich ist. bDa: Eine Streife ist am gemeldeten Ort. */
	void Weiter(double S, bool bGesucht, bool bSieht, V2 Er, bool bDa)
	{
		if (!bGesucht) { *this = FLage{}; return; }
		if (bSieht) { if (Phase != EPhase::Jagd) Seit = 0; Phase = EPhase::Jagd; Ort = Er; Blind = 0; Seit += S; return; }
		if (Phase == EPhase::Ruhe) { Phase = EPhase::Anfahrt; Ort = Er; Seit = 0; return; } // die Geschichte hat ihn angezeigt
		Seit += S;
		if (Phase == EPhase::Jagd) { Blind += S; if (Blind < kVerloren) { Ort = Er; return; } /* eben noch gesehen, wohin er lief */ Phase = EPhase::Suche; Seit = Blind = 0; }
		else if (Phase == EPhase::Anfahrt && (bDa || Seit > kAnfahrt)) { Phase = EPhase::Suche; Seit = 0; }
	}
	/** Solange sie noch unterwegs sind, laeuft die Fahndung nicht ab. Danach kuehlt sie ab wie immer. */
	bool Unterwegs() const { return Phase == EPhase::Anfahrt; }
	bool Haelt() const { return Unterwegs() || (Phase == EPhase::Suche && Seit < 10.); }
	double Kreis() const { return std::min(kSuchweit, kSuchkreis + Seit * 3.2); }
	/** Wohin die I-te Streife gerade faehrt. Bei der Suche hat jede ihre eigene Ecke, alle acht Sekunden eine neue. */
	V2 Ziel(int I, V2 Er) const
	{
		if (Phase == EPhase::Jagd) return Er;
		if (Phase != EPhase::Suche) return Ort;
		const double W = I * 2.1 + std::floor(Seit / 8.) * 1.9 + Ort.X * .13; return {Ort.X + std::cos(W) * Kreis(), Ort.Y + std::sin(W) * Kreis()};
	}
	/** Dasselbe fuer Polizisten zu Fuss, sie bleiben naeher am Tatort. */
	V2 Fussziel(int I) const { const double W = I * 2.4 + std::floor(Seit / 6. + I * .5) * 1.4, R = 6. + 5. * (I % 3) + std::min(10., Seit * .5); return {Ort.X + std::cos(W) * R, Ort.Y + std::sin(W) * R}; }
};

// ---------------------------------------------------------------- Autos knacken (Sekunden)
constexpr double kSchloss = 3.6, kKabel = 5.2;
/** Schloss auf, dann Zuendung. Wer unterbricht, faengt den Teil von vorn an, ein offenes Schloss bleibt offen. */
struct FKnacken
{
	bool bZu = false, bAus = false; double An = 0;
	bool Braucht() const { return bZu || bAus; }
	/** true in dem Moment, in dem das Schloss aufspringt oder der Motor anspringt. */
	bool Weiter(double S) { if (!Braucht()) return false; An += S; if (An < (bZu ? kSchloss : kKabel)) return false; An = 0; (bZu ? bZu : bAus) = false; return true; }
	void Abbruch() { An = 0; }
	double Teil() const { return Braucht() ? std::clamp(An / (bZu ? kSchloss : kKabel), 0., 1.) : 1.; }
};
/** Jeder vierte abgeschlossene Wagen hat eine Alarmanlage. Sie haengt am Kennzeichen, derselbe Wagen verhaelt sich immer gleich. */
inline bool Alarm(int Kennzeichen) { return (static_cast<unsigned>(Kennzeichen) * 2654435761u >> 16) % 4u == 0u; }
}
