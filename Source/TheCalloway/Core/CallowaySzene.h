// Schauspiel fuer die Story-Szenen: Mund, Mimik, Blick, Hut abnehmen, Waffe unter dem Hut, Gesten. Ohne Unreal, geprueft von Tests/figur.cpp.
// Jede Haltung haengt nur von Werten zwischen 0 und 1 ab, die weich zu ihrem Ziel laufen. So darf der Spieler jederzeit weiterdruecken, ohne dass etwas springt.
#pragma once
#include "CallowayFigur.h"
#include <cstdlib>
#include <cstring>

namespace calloway::szene
{
using namespace calloway::griff;
using calloway::figur::FUmzug;
inline double Weich(double X) { X = std::clamp(X, 0., 1.); return X * X * (3 - 2 * X); }
inline double Lauf(double Ist, double Soll, double Schritt) { return Ist < Soll ? std::min(Soll, Ist + Schritt) : std::max(Soll, Ist - Schritt); }

// ---------------------------------------------------------------- Mund
struct FMund { double Offen = 0, Breit = .5; };
struct FLippen { const char* Kennung; const char* Werte; };
/** Mundbewegung einer Aufnahme oder nullptr. Die Liste ist nach Kennung sortiert. */
inline const char* Lippen(const std::string& Kennung)
{
	static const FLippen Alle[] = {
#include "LippenData.inl"
	};
	const FLippen* Ende = std::end(Alle); const FLippen* I = std::lower_bound(std::begin(Alle), Ende, Kennung, [](const FLippen& A, const std::string& K) { return K.compare(A.Kennung) > 0; });
	return I != Ende && Kennung == I->Kennung ? I->Werte : nullptr;
}
/** Mund zur Zeit in Sekunden, 25 Bilder je Sekunde. Der Mund ist dem Ton einen Hauch voraus, wie bei echten Menschen. */
inline FMund MundAus(const char* Werte, double Zeit)
{
	const double B = std::max(0., Zeit + .03) * 25; const size_t N = std::strlen(Werte) / 2, I = static_cast<size_t>(B); if (N == 0 || I + 1 >= N) return {};
	const auto Zahl = [Werte](size_t K) { return (Werte[K] - '0') / 9.; }; const double T = B - static_cast<double>(I);
	return {Zahl(2 * I) * (1 - T) + Zahl(2 * I + 2) * T, Zahl(2 * I + 1) * (1 - T) + Zahl(2 * I + 3) * T};
}
/** Noch keine Aufnahme: Der Mund liest den Text mit. */
inline FMund MundAusText(const std::string& Text, double Zeit, double Dauer)
{
	if (Zeit < 0 || Zeit >= Dauer || Text.empty()) return {};
	const auto Laut = [&Text](size_t I) -> FMund
	{
		if (I >= Text.size()) return {};
		switch (Text[I]) { case 'a': case 'A': return {.85, .5}; case 'e': case 'E': return {.5, .75}; case 'i': case 'I': case 'j': return {.35, 1.}; case 'o': case 'O': return {.6, .15}; case 'u': case 'U': case 'w': return {.35, 0.}; case 'm': case 'b': case 'p': case 'M': case 'B': case 'P': case ' ': case '.': case ',': case '!': case '?': return {0., .5}; default: return {.22, .55}; }
	};
	const double B = Zeit / Dauer * static_cast<double>(Text.size()); const size_t I = static_cast<size_t>(B); const double T = B - static_cast<double>(I); const FMund A = Laut(I), C = Laut(I + 1), D = Laut(I + 2);
	return {(A.Offen * (1 - T) + C.Offen + D.Offen * T) * .5, (A.Breit * (1 - T) + C.Breit + D.Breit * T) * .5};
}

// ---------------------------------------------------------------- Gesicht
/** Laune: Werte von -1 bis 1. */
struct FLaune { double Laecheln = 0, Braue = 0, Zorn = 0, Lid = 0; };
struct FGesicht { FMund Mund; FLaune Laune; double Lidschlag = 0, BlickX = 0, BlickY = 0; }; // BlickX: nach rechts, BlickY: nach oben, Bogenmass

/** Nummern der Gesichtsknochen einer Figur. Aeltere Figuren ohne Gesicht bleiben einfach unbewegt. */
class FMimik
{
public:
	void Baue(const FUmzug& U)
	{
		static const char* const N[Zahl] = {"jaw", "lip_up", "lip_low", "mouth_l", "mouth_r", "brow_l", "brow_r", "lid_l", "lid_r", "lidlow_l", "lidlow_r", "eye_l", "eye_r"};
		bDa = true; for (int I = 0; I < Zahl; ++I) { Nr[I] = U.Suche(N[I]); bDa = bDa && Nr[I] >= 0; }
	}
	bool Da() const { return bDa; }
	void Lege(FUmzug& U, const FGesicht& G) const
	{
		if (!bDa) return;
		const Q H = U.Seit(Kopf); const V R = Dreh(H, {-1, 0, 0}), Vorn = Dreh(H, {0, 1, 0}), Oben = Dreh(H, {0, 0, 1});
		const double Offen = std::clamp(G.Mund.Offen, 0., 1.), Breit = (std::clamp(G.Mund.Breit, 0., 1.) - .5) * 2 * std::min(1., Offen * 2.5), Rund = std::max(0., -Breit), Froh = G.Laune.Laecheln;
		U.DreheNr(Nr[0], Um(R, .135 * Offen)); // Unterlippe, Zunge und untere Zaehne haengen am Kiefer
		U.SchiebeNr(Nr[1], Oben * (.42 * Offen + .05 * std::max(0., Froh)) + Vorn * (.28 * Rund)); U.SchiebeNr(Nr[2], Vorn * (.26 * Rund) - Oben * (.20 * Offen));
		for (const double S : {1., -1.})
		{
			const size_t L = S > 0 ? 0 : 1; const V Aussen = R * -S; // links ist +X
			U.SchiebeNr(Nr[3 + L], Aussen * (.24 * Breit + .20 * Froh) + Oben * (.30 * Froh - .14 * Offen) - Vorn * (.10 * std::max(0., Breit) + .10 * std::max(0., Froh) - .12 * Rund));
			U.SchiebeNr(Nr[5 + L], Oben * (.32 * G.Laune.Braue - .24 * G.Laune.Zorn) - Aussen * (.20 * G.Laune.Zorn));
			const double Zu = std::clamp(G.Lidschlag * .60 + (1 - G.Lidschlag) * (.09 * G.Laune.Lid - .30 * G.BlickY), -.08, .60);
			U.DreheNr(Nr[7 + L], Um(R, Zu)); U.DreheNr(Nr[9 + L], Um(R, -.05 * std::max(0., Froh) - .05 * G.Laune.Zorn - .04 * G.Lidschlag));
			U.DreheNr(Nr[11 + L], Um(Oben, G.BlickX) * Um(R, -G.BlickY));
		}
	}
private:
	static constexpr int Zahl = 13; int Nr[Zahl]{}; bool bDa = false;
};
/** Lidschlag: alle paar Sekunden, jede Figur in ihrem eigenen Takt, ab und zu doppelt. */
inline double Blinzeln(double Zeit, double Samen)
{
	const double T = Zeit + Samen * 7.3, Feld = 3.7, N = std::floor(T / Feld), Z = std::sin(N * 12.9898 + Samen * 78.233) * 43758.5453, Wann = .4 + (Z - std::floor(Z)) * 2.6, D = T - N * Feld - Wann;
	const auto Schlag = [](double X) { return X < 0 || X > .20 ? 0. : X < .07 ? Weich(X / .07) : 1 - Weich((X - .07) / .13); }; return std::max(Schlag(D), std::fmod(std::abs(N), 5.) < 1 ? Schlag(D - .27) : 0.);
}
/** Kleine Spruenge der Augen. Ohne sie starrt jede Figur. */
inline V Augenspiel(double Zeit, double Samen)
{
	const double T = Zeit * .9 + Samen * 3.1, N = std::floor(T); const auto Z = [&](double K) { const double X = std::sin(K * 12.9898 + Samen * 4.7) * 43758.5453; return X - std::floor(X) - .5; };
	const double A = Weich((T - N) / .06); const auto Wert = [&](double Plus, double Weite) { return Weite * (Z(N - 1 + Plus) * (1 - A) + Z(N + Plus) * A); }; return {Wert(0, .075), Wert(50, .040), 0};
}

// ---------------------------------------------------------------- Gesten
enum EGeste { Keine, OffeneHand, BeideHaende, Zeigen, Kinn, Manschette, HaendeHoch, Hutgruss, Gefaltet, Achseln, GesteAnzahl };
inline const char* const GestenNamen[GesteAnzahl] = {"arme_runter", "hand", "beide", "zeig", "kinn", "manschette", "haende_hoch", "hutgruss", "gefaltet", "achseln"};

/** Alles, was eine Figur gerade spielt. Ziel* gibt die Regie vor, der Rest laeuft weich hinterher. */
struct FSpiel
{
	bool bHut = false, bWaffe = false, bZeigt = false; EGeste Geste = Keine; FLaune ZielLaune; double ZielNeig = 0, ZielVor = 0, Betont = 0;
	double Hut = 0, Waffe = 0, Zeigt = 0, Neig = 0, Vor = 0; double Mengen[GesteAnzahl]{}; FLaune Laune;
	void Weiter(double Sekunden, double Laut)
	{
		// Die Waffe kommt erst, wenn der Hut davor ist, und der Hut geht erst zurueck, wenn sie weg ist
		Hut = Lauf(Hut, bHut || bWaffe || Waffe > 0 ? 1 : 0, Sekunden / 1.9); Waffe = Lauf(Waffe, bWaffe && Hut > .85 ? 1 : 0, Sekunden / 2.2); Zeigt = Lauf(Zeigt, bZeigt && Waffe > .95 ? 1 : 0, Sekunden / 1.1);
		for (int I = 1; I < GesteAnzahl; ++I) Mengen[I] = Lauf(Mengen[I], I == Geste ? 1 : 0, Sekunden / (I == HaendeHoch ? .35 : .55));
		Neig = Lauf(Neig, ZielNeig, Sekunden / .8); Vor = Lauf(Vor, ZielVor, Sekunden / 1.1); Betont += (std::clamp(Laut, 0., 1.) - Betont) * std::min(1., Sekunden * 7);
		const auto Zu = [Sekunden](double& Ist, double Soll) { Ist = Lauf(Ist, Soll, Sekunden * 2.6); }; Zu(Laune.Laecheln, ZielLaune.Laecheln); Zu(Laune.Braue, ZielLaune.Braue); Zu(Laune.Zorn, ZielLaune.Zorn); Zu(Laune.Lid, ZielLaune.Lid);
	}
	void Ende() { bHut = bWaffe = bZeigt = false; Geste = Keine; ZielLaune = {}; ZielNeig = ZielVor = 0; }
	bool Ruhig() const { if (Hut > 0 || Waffe > 0 || Neig != 0 || Vor != 0) return false; for (const double M : Mengen) if (M > 0) return false; return true; }
	/** Ein Wort der Regie. false: unbekannt. */
	bool Tue(const std::string& Was)
	{
		if (Was == "hut_ab") { bHut = true; bWaffe = bZeigt = false; } else if (Was == "hut_waffe") { bHut = bWaffe = true; bZeigt = false; } else if (Was == "hut_zeigt") bHut = bWaffe = bZeigt = true;
		else if (Was == "waffe_weg") bWaffe = bZeigt = false; else if (Was == "hut_auf") bHut = bWaffe = bZeigt = false;
		else if (Was == "ruhig") { ZielLaune = {0, 0, 0, .3}; ZielNeig = 0; ZielVor = 0; } else if (Was == "laecheln") ZielLaune = {.7, .15, 0, .35}; else if (Was == "schmunzeln") ZielLaune = {.4, .3, 0, .5};
		else if (Was == "ernst") ZielLaune = {-.25, -.2, .45, .5}; else if (Was == "zorn") ZielLaune = {-.5, -.3, 1, .3}; else if (Was == "angst") ZielLaune = {-.45, 1, 0, -.9}; else if (Was == "traurig") ZielLaune = {-.6, .45, 0, .9}; else if (Was == "staunen") ZielLaune = {0, 1, 0, -.7};
		else if (Was == "schraeg") ZielNeig = .13; else if (Was == "gerade") ZielNeig = 0; else if (Was == "vor") ZielVor = 1; else if (Was == "zurueck") ZielVor = -.8; else if (Was == "mitte") ZielVor = 0;
		else { for (int I = 0; I < GesteAnzahl; ++I) if (Was == GestenNamen[I]) { Geste = static_cast<EGeste>(I); return true; } return false; }
		return true;
	}
};
/** Regie zu einem Satz: Worte wie "L:hut_ab@1.2 P:angst". Kamera 0: das Spiel waehlt. */
struct FRegie { const char* Kennung; const char* Worte; int Kamera; };
enum EKamera { Selbst, Totale, Paar1, Schulter1, Nah, Gross, Tief, Haende };
inline const FRegie* Regie(const std::string& Kennung)
{
	static const FRegie Alle[] = {
#include "SzenenData.inl"
	};
	const FRegie* Ende = std::end(Alle); const FRegie* I = std::lower_bound(std::begin(Alle), Ende, Kennung, [](const FRegie& A, const std::string& K) { return K.compare(A.Kennung) > 0; });
	return I != Ende && Kennung == I->Kennung ? I : nullptr;
}
struct FWort { bool bLucian = false; std::string Was; double Wann = 0; };
inline std::vector<FWort> Worte(const std::string& Text)
{
	std::vector<FWort> E; size_t A = 0;
	while (A < Text.size())
	{
		size_t B = Text.find(' ', A); if (B == std::string::npos) B = Text.size(); const std::string W = Text.substr(A, B - A); A = B + 1; if (W.size() < 3 || W[1] != ':') continue;
		const size_t At = W.find('@'); E.push_back({W[0] == 'L', W.substr(2, At == std::string::npos ? At : At - 2), At == std::string::npos ? 0. : std::atof(W.c_str() + At + 1)});
	}
	return E;
}
/** Satz ohne eigene Regie: ruhige Gesten passend zu Laenge und Satzzeichen, immer gleich fuer denselben Satz. */
inline std::vector<std::string> VonSelbst(const std::string& Text)
{
	unsigned Z = 7; for (const char C : Text) Z = Z * 31u + static_cast<unsigned char>(C);
	const bool bFrage = Text.find('?') != std::string::npos, bRuf = Text.find('!') != std::string::npos; std::vector<std::string> E;
	static const char* const Lang1[] = {"hand", "beide", "manschette", "hand", "gefaltet"}; E.push_back(Text.size() > 58 ? Lang1[Z % 5] : bRuf ? "beide" : "arme_runter");
	E.push_back(bRuf ? "zorn" : bFrage ? "staunen" : Z % 4 == 0 ? "schmunzeln" : Z % 4 == 1 ? "ernst" : "ruhig"); E.push_back(Z % 3 == 0 ? "schraeg" : "gerade"); return E;
}
/** Wie der Hut auf dem Kopf sitzt: Abstand vom Kopfknochen in der Grundhaltung. */
struct FHutsitz { V Ort{0, 1.1, 7.6}; };
struct FHutlage { V Ort; Q Lage; }; // Mitte der Krempe; Lage gegen "vorn = +Y, oben = +Z"
struct FAuftritt { FHutlage Hut; Waffe Pistole; bool bWaffeDa = false; };

/** Spielt die Haltung auf das stehende Skelett. Die linke Hand nimmt den Hut, die rechte zieht darunter die Waffe. */
template <class TSkelett> FAuftritt Spiele(TSkelett& S, const FSpiel& A, const FHutsitz& Sitz, double Zeit, double Samen)
{
	const V Vorn{0, 1, 0}, Oben{0, 0, 1}, R{-1, 0, 0}; const Arm Re{true}, Li{false};
	const double H = Weich(A.Hut), W = A.Waffe, Greif = Weich(A.Hut / .34), Trag = Weich((A.Hut - .32) / .68), Atem = std::sin(Zeit * 1.45 + Samen * 5);
	// Atmen, leichtes Pendeln, beim Sprechen geht der Kopf mit
	const double Nick = .055 * A.Betont + .012 * std::sin(Zeit * .83 + Samen * 9), Wend = .035 * std::sin(Zeit * .47 + Samen * 4) + .03 * A.Betont * std::sin(Zeit * 2.1 + Samen);
	S.Drehe(Bauch, Um(R, .075 * A.Vor + .008 * Atem)); S.Drehe(Brust, Um(R, .06 * A.Vor - .012 * Atem) * Um(Oben, .025 * std::sin(Zeit * .39 + Samen)));
	const Q KopfHin = Um(Oben, Wend) * Um(Vorn, -A.Neig) * Um(R, Nick - .10 * A.Vor + .16 * Greif * (1 - Trag) + .035 * A.Laune.Zorn); S.Drehe(Hals, Anteil(KopfHin, .4)); S.Drehe(Kopf, Anteil(KopfHin, .6));
	const double Zuck = Weich(A.Mengen[Achseln]); if (Zuck > 0) { S.Drehe(Schluessel, Um(Vorn, .20 * Zuck)); S.Drehe(SchluesselL, Um(Vorn, -.20 * Zuck)); }
	const auto Kopfraum = [&S](V P) { return S.Ort(Kopf) + Dreh(S.Seit(Kopf), P); }; const V Rumpf = (S.Ort(Oberarm) + S.Ort(OberarmL)) * .5; const double Gross = Lang(S.Ort(Unterarm) - S.Ort(Oberarm)) / 28.;
	const auto Am = [&](double Rechts1, double Vor1, double Hoch1) { return Rumpf + (R * Rechts1 + Vorn * Vor1 + Oben * Hoch1) * Gross; };
	const double Takt = std::sin(Zeit * 2.6 + Samen * 3), Frei = 1 - std::max(Greif, 0.), FreiR = 1 - Weich(W / .15);
	// Freie Gesten. Mengen sind weich, mehrere duerfen sich ueberlappen.
	const auto G = [&A](EGeste X) { return Weich(A.Mengen[X]); };
	for (const Arm& B : {Re, Li})
	{
		const double F = B.bRechts ? FreiR : Frei, S1 = B.bRechts ? 1. : -1.; const V Aus = B.Aussen();
		if (const double M = (B.bRechts ? std::max(G(OffeneHand), G(BeideHaende)) : G(BeideHaende)) * F; M > 0)
		{	// Die offene Hand begleitet die Worte: hebt sich mit der Betonung
			const double Heb = 4. * A.Betont + 1.2 * Takt; ArmZu(S, B, Am(S1 * (19. + 2. * A.Betont), 27., -27. + Heb), Aus * .55 - Oben - Vorn * .2, Vorn * .86 + Aus * .30 + Oben * (.18 + .25 * A.Betont), Aus * .80 + Oben * .58, M); Finger(S, B, .20 - .10 * A.Betont, .10, M);
		}
		if (const double M = G(HaendeHoch) * F; M > 0) { const double Zit = .5 * std::sin(Zeit * 23 + S1); ArmZu(S, B, Am(S1 * 30., 19., 11. + Zit), Aus * .9 - Oben, Oben * .95 + Vorn * .18 + Aus * .16, Aus * -1. + Vorn * .15, M); Finger(S, B, .10, .06, M); }
		if (const double M = Zuck * F; M > 0) { ArmZu(S, B, Am(S1 * 27., 23., -23.), Aus * .4 - Oben, Aus * .72 + Vorn * .62 + Oben * .15, Vorn * -.4 + Aus * .5 + Oben * .25, M); Finger(S, B, .14, .08, M); }
	}
	if (const double M = G(Zeigen) * FreiR; M > 0) { ArmZu(S, Re, Am(12., 41. + 2. * A.Betont, -13. + 3. * A.Betont), R * .6 - Oben, Vorn + Oben * .10 - R * .10, Oben * .9 - R * .3, M); Finger(S, Re, .85, .02, M); }
	if (const double M = G(Kinn) * std::min(FreiR, 1.); M > 0) { ArmZu(S, Re, Kopfraum({-5.5, 14.5, -9.}), R * .35 - Oben + Vorn * .3, Oben * .72 - R * .60 - Vorn * .25, Oben * .5 + R * .5 + Vorn * -.5, M); Finger(S, Re, .60, .28, M); }
	if (const double M = G(Hutgruss) * FreiR * Frei; M > 0) { ArmZu(S, Re, Kopfraum({-13.5, 19.5, 7.5}), R * .9 - Oben * .7, R * -.75 - Vorn * .42 + Oben * .30, Oben * -.6 - Vorn * .7 - R * .1, M); Finger(S, Re, .36, .20, M); }
	if (const double M = G(Manschette) * FreiR * Frei; M > 0)
	{
		ArmZu(S, Li, Am(-6., 29., -23.), R * -.8 - Oben, R * .90 + Vorn * .35 + Oben * .10, Oben * .9 + Vorn * .3, M); Finger(S, Li, .42, .34, M);
		const V L = S.Ort(HandL); ArmZu(S, Re, L + R * 12. + Vorn * 9.5 + Oben * (2. + .6 * Takt), R * .8 - Oben, R * -.88 - Vorn * .30 - Oben * .1, Oben * .8 - Vorn * .5, M); Finger(S, Re, .55, .45, M);
	}
	if (const double M = G(Gefaltet) * FreiR * Frei; M > 0)
	{
		ArmZu(S, Li, Am(-7., 18., -43.), R * -.9 - Vorn * .4, R * .70 - Oben * .68 + Vorn * .12, Oben * .62 + R * .7 + Vorn * .1, M); Finger(S, Li, .42, .40, M);
		const V L = S.Ort(HandL); ArmZu(S, Re, L + R * 13.5 + Vorn * 3.2 + Oben * 1.5, R * .9 - Vorn * .4, R * -.72 - Oben * .66 + Vorn * .10, Oben * .62 - R * .7 + Vorn * .1, M); Finger(S, Re, .50, .46, M);
	}

	// Hut: von seinem Platz auf dem Kopf im Bogen vor den Bauch, die Krone zeigt nach vorn
	FAuftritt E; const Q Kopf1 = S.Seit(Kopf), Setz = Um(Vorn, -.05) * Um(R, -.13); const FHutlage Oben1{Kopfraum(Sitz.Ort), Kopf1 * Setz};
	// Beim Ziehen macht der Hut nach vorn Platz, danach kommt er ueber die Waffe zurueck. Beim Zeigen geht er erst nach vorn weg, dann zur Seite.
	const double Platz = Weich((W - .12) / .24) * (1 - Weich((W - .84) / .16)), Weg = Weich(A.Zeigt / .55), Seite = Weich((A.Zeigt - .35) / .65);
	const V Halte = Misch(Am(3.5, 43.5, -32.5) + (Vorn * 7.5 - Oben * 3.) * std::max(Platz, Weg * 1.5), Am(-17., 30., -45.), Seite), Krone = Eins(Vorn * .93 + Oben * .34 + R * (-.28 * Seite)), Naht = Quer(R * -.91 - Oben * .41, Krone);
	const Q Unten = Paar(Oben, Vorn, Krone, Naht); // Krone nach vorn, die linke Hand haelt ihn an der Krempe
	E.Hut = Oben1;
	if (Trag > 0)
	{
		const V P0 = Oben1.Ort, P1 = P0 + Oben * 13. + Vorn * 7. - R * 5., P2 = Am(-16., 43., -8.), P3 = Halte; const double T = Trag, U = 1 - T;
		E.Hut.Ort = P0 * (U * U * U) + P1 * (3 * U * U * T) + P2 * (3 * U * T * T) + P3 * (T * T * T); E.Hut.Lage = Anteil(Unten * Zurueck(Oben1.Lage), Weich((T - .12) / .80)) * Oben1.Lage;
	}
	if (H > 0)
	{	// Die Hand fasst die Krempe links vorn, der Daumen darunter. Danach bewegt sie sich genau mit dem Hut.
		const double Winkel = 1.02; const V Dort = Dreh(E.Hut.Lage, Vorn * std::cos(Winkel) - R * std::sin(Winkel)), Hoch = Dreh(E.Hut.Lage, Oben), F = Eins(Dort * -.90 + Hoch * (.52 - .10 * Trag)), N = Quer(Hoch * -1., F), T = Kreuz(F, N);
		const double Ballen = Lang(S.Ort(MittelL1) - S.Ort(HandL)); const V Rand = E.Hut.Ort + Dort * (13.2 + .8 * Trag) + Hoch * .6, Pol = Misch(R * -.70 - Oben * .95 + Vorn * .30, R * -.75 - Oben * .8 - Vorn * .5, Trag);
		const V Griff = Rand - F * (Ballen + 2.6) - N * (.6 + 1.1 * Trag); ArmZu(S, Li, Griff, Pol, F, T, Greif); Finger(S, Li, .22 + .16 * Greif, .30, Greif);
		// Kommt das Handgelenk nicht ganz so weit, geht der Hut mit der Hand. Er schwebt nie daneben.
		const double Fest = Weich(Trag / .12); const V F1 = Eins(S.Ort(MittelL1) - S.Ort(HandL)); const Q Mit = Anteil(Paar(F, Quer(T, F), F1, Quer(S.Ort(ZeigeL1) - S.Ort(KleinL1), F1)), Fest);
		E.Hut.Ort = Griff + (S.Ort(HandL) - Griff) * Fest + Dreh(Mit, E.Hut.Ort - Griff); E.Hut.Lage = Mit * E.Hut.Lage;
	}
	// Waffe: Die Rechte greift unter das linke Revers ins Schulterholster, zieht nach rechts vorn heraus und legt sich zwischen Bauch und Hut
	if (W > 0)
	{
		const double Rein = Weich(W / .30), Raus = Weich((W - .36) / .38), Vor1 = Weich((W - .72) / .28), Wende = Weich((W - .40) / .32); // erst zurueck an die Huefte, dann von hinten in den Hut
		const V Tasche = Am(3.5, 19.5, -19.), Frei1 = Am(20., 21., -19.), Flanke = Am(22., 11., -35.), Huefte1 = Am(8., 19.8, -39.5), Hin = Misch(Misch(Misch(Tasche, Frei1, Raus), Misch(Frei1, Flanke, Raus), Raus), Huefte1, Vor1);
		const V Ziel = Eins(Vorn + Oben * (.05 + .02 * Atem) - R * .04), Quer0 = Eins(R * -.93 - Vorn * .22 + Oben * .06), F = Eins(Quer0 * ((1 - Wende) * (1 - Wende)) + Eins(Vorn * .75 - R * .55 - Oben * .20) * (2 * Wende * (1 - Wende)) + Ziel * (Wende * Wende));
		ArmZu(S, Re, Hin, Misch(R * .95 - Oben * .55 + Vorn * .25, R * .8 - Oben * .7 - Vorn * .5, Raus), F, Quer(Oben + R * .12, F), Rein); Finger(S, Re, .20 + .52 * Weich((W - .27) / .10), .16 + .14 * (1 - Raus), Rein);
		const V F1 = Eins(S.Ort(Mittel1) - S.Ort(Hand)), T1 = Quer(S.Ort(Zeige1) - S.Ort(Klein1), F1), N1 = Kreuz(F1, T1), Lauf1 = Eins(F1 + T1 * .12), Hoch = Quer(T1, Lauf1);
		E.Pistole = {S.Ort(Hand) + Lauf1 * (Lang(S.Ort(Mittel1) - S.Ort(Hand)) + .5) + N1 * 2.6 + Hoch * 4.5, Lauf1, Hoch}; E.bWaffeDa = W > .47;
	}
	return E;
}
}
