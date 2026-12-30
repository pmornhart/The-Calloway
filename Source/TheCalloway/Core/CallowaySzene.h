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
inline double Huegel(double X, double A, double G, double E) { return Weich((X - A) / (G - A)) * (1 - Weich((X - G) / (E - G))); }

// ---------------------------------------------------------------- Mund
struct FMund { double Offen = 0, Breit = .5; };
struct FLippen { const char* Kennung; const char* Werte; float Laut; };
/** Eintrag einer Aufnahme oder nullptr. Die Liste ist nach Kennung sortiert. */
inline const FLippen* Aufnahme(const std::string& Kennung)
{
	static const FLippen Alle[] = {
#include "LippenData.inl"
	};
	const FLippen* Ende = std::end(Alle); const FLippen* I = std::lower_bound(std::begin(Alle), Ende, Kennung, [](const FLippen& A, const std::string& K) { return K.compare(A.Kennung) > 0; });
	return I != Ende && Kennung == I->Kennung ? I : nullptr;
}
/** Mundbewegung einer Aufnahme oder nullptr. */
inline const char* Lippen(const std::string& Kennung) { const FLippen* A = Aufnahme(Kennung); return A ? A->Werte : nullptr; }
/** So laut soll die Aufnahme laufen, damit alle etwa gleich laut sprechen. 1 = wie aufgenommen. */
inline float Tonfaktor(const std::string& Kennung) { const FLippen* A = Aufnahme(Kennung); return A ? A->Laut : 1.f; }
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
		const double Offen = std::clamp(G.Mund.Offen, 0., 1.), Breit = (std::clamp(G.Mund.Breit, 0., 1.) - .5) * 2 * std::min(1., Offen * 2.5), Rund = std::max(0., -Breit), Froh = G.Laune.Laecheln < 0 ? G.Laune.Laecheln * (.6 - .4 * Offen) : G.Laune.Laecheln; // beim Reden zieht Trauer die Mundwinkel kaum herunter, sonst knurrt er
		U.DreheNr(Nr[0], Um(R, .135 * Offen)); // Unterlippe, Zunge und untere Zaehne haengen am Kiefer
		U.SchiebeNr(Nr[1], Oben * (.42 * Offen + .05 * std::max(0., Froh)) + Vorn * (.28 * Rund)); U.SchiebeNr(Nr[2], Vorn * (.26 * Rund) - Oben * (.20 * Offen));
		for (const double S : {1., -1.})
		{
			const size_t L = S > 0 ? 0 : 1; const V Aussen = R * -S; // links ist +X
			U.SchiebeNr(Nr[3 + L], Aussen * (.17 * Breit + .42 * Froh - .13 * Offen) + Oben * (.72 * Froh - .14 * Offen) - Vorn * (.10 * std::max(0., Breit) + .10 * std::max(0., Froh) - .12 * Rund));
			U.SchiebeNr(Nr[5 + L], Oben * (.32 * G.Laune.Braue - .24 * G.Laune.Zorn) - Aussen * (.20 * G.Laune.Zorn)); U.DreheNr(Nr[5 + L], Um(Vorn, S * -(.10 + .10 * std::max(0., Froh) + .14 * G.Laune.Zorn - .16 * std::max(0., G.Laune.Lid - .6))));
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
enum EGeste { Keine, OffeneHand, BeideHaende, Zeigen, Kinn, Manschette, HaendeHoch, Hutgruss, Gefaltet, Achseln, Herz, GesteAnzahl };
inline const char* const GestenNamen[GesteAnzahl] = {"arme_runter", "hand", "beide", "zeig", "kinn", "manschette", "haende_hoch", "hutgruss", "gefaltet", "achseln", "herz"};

/** Der Tisch vor einer sitzenden Figur in Zentimetern: Abstand seiner Mitte, Radius, Hoehe der Platte. Vorgabe ist der Tisch der Szenenzimmer, in den Haeusern stehen andere. */
struct FTafel { double Mitte = 60, Radius = 42, Hoch = 74; };
/** Die Hutschachtel (SM_Hutschachtel und SM_Hutschachtel_Deckel in Tools/beute_bauen.py) in Zentimetern: Radius des Deckels, Unterkante und Oberkante, Krempe des Huts darin. Griff: nach so vielen Sekunden liegen die Haende an, Hub und Dauer: so hebt sich der Deckel. */
namespace schachtel { constexpr double Radius = 18., Unten = 5., Oben = 19., Krempe = 7.5, Griff = 1., Hub = 18., Dauer = 1.4; }
/** Der kleine runde Tisch der Haeuser (SM_M_Tisch_Rund), wenn die Figur 22 cm vor der Stuhlmitte steht. Nur hier reicht der Arm bis zur Tischmitte, also gibt es hut_gibt und hut_nimmt nur an ihm. */
constexpr FTafel kRundtisch{44, 37.5, 76};
/**
 * Alles, was eine Figur gerade spielt. Ziel* gibt die Regie vor, der Rest laeuft weich hinterher.
 * Hut und Waffe gehoeren an den Tisch: hinsetzen, Hut auf den Tisch, Waffe daneben, Hut darueber. Im Stehen gibt es nur den Hut in der Hand, nie die Waffe.
 */
struct FSpiel
{
	bool bHut = false, bWaffe = false, bZeigt = false, bSitz = false, bSchoss = false; // bSchoss: kein Tisch da, der Hut kommt auf den Schoss und die Hand bleibt daran
	double GesteSeit = 0; // so lange schon. Offene Haende begleiten ein paar Worte und sinken dann wieder, sonst sieht es nach Beten aus.
	 EGeste Geste = Keine; FLaune ZielLaune; double ZielNeig = 0, ZielVor = 0, Betont = 0;
	double Hut = 0, Sitz = 0, Neig = 0, Vor = 0; double Mengen[GesteAnzahl]{}; FLaune Laune;
	// Am Tisch. Ab: Hut vom Kopf auf den Tisch. Deck: von daneben ueber die Waffe. Zug: Waffe aus dem Holster auf den Tisch. Griff und GriffL: Hand am Gegenstand.
	double Ab = 0, Deck = 0, Zug = 0, Griff = 0, GriffL = 0;
	// Auf dem Schoss fasst auch die Rechte an die Krempe, ausser sie haelt gerade das Telefon
	bool bRechteVoll = false; double GriffR = 0;
	// Den Hut verschenken: Fern schiebt ihn in die Tischmitte. Der andere nimmt ihn (Heb), haelt ihn mit beiden Haenden vor sich, dreht ihn an der Krempe herum (Wend) und setzt ihn auf.
	FTafel Tafel; bool bGibt = false, bNimmt = false; double Fern = 0, Heb = 0, Wend = 0;
	// Aus der Schachtel (kSchachtel): Deckel zaehlt die Sekunden, seit beide Haende zum Deckel gehen, Hoeher ist der Boden, auf dem der Hut darin liegt.
	bool bDeckel = false; double Deckel = 0, Lueft = 0, Hoeher = 0;
	// Einen Wagen schieben. Schub: wie weit er sich schon hineinlegt. Stand kommt vom Spiel: 1 steht, 0 geht.
	bool bSchiebt = false; double Schub = 0, Stand = 1;
	// Nebeneinander in einer Sitzreihe. Neben: auf welcher Seite der andere sitzt, 1 links, -1 rechts, 0 niemand. Hin: wie weit er sich ihm zuwendet. Droh: Waffe aus dem Holster, dicht am Koerper auf den Nachbarn gerichtet.
	double ZielBuck = 0, Buck = 0; // verbeugt sich
	double Neben = 0, ZielHin = 0, Hin = 0; bool bDroht = false; double Droh = 0;
	// Muede werden, einnicken, aufwachen. Schlaf 0 wach, .45 kaempft mit dem Schlaf, 1 schlaeft.
	double ZielSchlaf = 0, Schlaf = 0, Traum = 0;
	// Wohin der Kopf schaut, im Bogenmass: Seit nach rechts positiv, Hoch nach oben. Die Augen und der Hals gehen voraus, der Koerper folgt ein wenig. Senk: gesenkter Kopf.
	double ZielSeit = 0, ZielHoch = 0, Seit = 0, SeitV = 0, Hoch = 0, HochV = 0, ZielSenk = 0, Senk = 0;
	double NickSeit = 9, NeinSeit = 9, UmSeit = 9, DenkSeit = 9; // so lange laeuft das Nicken, das Kopfschuetteln, das Umsehen schon
	// Redet er gerade? Bleibt ueber kurze Pausen hinweg an, damit Koerper und Haende nicht bei jeder Silbe zucken.
	double Rede = 0, Leer[2]{}; // Leer: links, rechts, wie weit die Hand gerade nichts anderes zu tun hat
	/** Wie sehr eine Hand im Sitzen von selbst mitredet, 0 liegt auf dem Schenkel. Satz fuer Satz wechselt sie sich mit der anderen ab. */
	double Mitreden(bool bRechts, double Zeit, double Samen) const
	{
		const double Welle = bRechts ? std::sin(Zeit * 1.05 + Samen * 6) : std::sin(Zeit * .74 + Samen * 6 + 2.2); return Weich(Leer[bRechts ? 1 : 0]) * Weich(Rede) * Weich(.62 + 1.1 * Welle);
	}
	void Weiter(double Sekunden, double Laut)
	{
		Hut = Lauf(Hut, bHut && !bSitz && Sitz <= 0 ? 1 : 0, Sekunden / 3.2);
		const bool bLeer = Ab <= 0 && Zug <= 0 && GriffL <= 0 && Droh <= 0; Sitz = Lauf(Sitz, (bSitz && Hut <= 0) || !bLeer ? 1 : 0, Sekunden / 1.5);
		// Eins nach dem anderen, wie bei einem Menschen: hingreifen, bewegen, loslassen
		const bool bDa = bSitz && Sitz >= 1; const double AbSoll = (bDa && bHut) || Zug > 0 || Deck > 0 ? 1 : 0, ZugSoll = bDa && bWaffe && Ab >= 1 ? 1 : 0, DeckSoll = ZugSoll > 0 && Zug >= 1 && Griff <= 0 && !bZeigt ? 1 : 0;
		const bool bHutLos = (Ab != AbSoll && Deck <= 0) || Deck != DeckSoll || (bGibt && Fern < 1), bZugLos = Zug != ZugSoll && Deck <= 0;
		GriffL = Lauf(GriffL, bHutLos || (bSchoss && Ab > 0) || (Ab > 0 && Ab < 1) || (Deck > 0 && Deck < 1) ? 1 : 0, Sekunden / (Ab <= 0 ? 1.35 : .95));
		GriffR = Lauf(GriffR, bSchoss && bDa && bHut && Ab >= .97 && !bRechteVoll && (!bNimmt || Heb >= .7) ? 1 : 0, Sekunden / (bRechteVoll ? .5 : 1.));
		if (GriffL >= 1 && (GriffR <= 0 || AbSoll > 0)) { if (Deck != DeckSoll) Deck = Lauf(Deck, DeckSoll, Sekunden / 1.); else if (Deck <= 0) Ab = Lauf(Ab, AbSoll, Sekunden / 2.3); }
		if (bGibt && GriffL >= 1 && Ab >= 1) Fern = Lauf(Fern, 1, Sekunden / 1.7);
		if (bNimmt) { if (GriffL >= 1) Heb = Lauf(Heb, 1, Sekunden / 1.7); if (GriffR >= 1) Wend = Lauf(Wend, 1, Sekunden / 3.4); if (Ab <= 0) { bNimmt = bSchoss = false; Fern = Heb = Wend = 0; } }
		if (Zug <= 0) Griff = 1; else Griff = Lauf(Griff, Zug < 1 || bZugLos ? 1 : 0, Sekunden / .45);
		if (Griff >= 1 && Deck <= 0) Zug = Lauf(Zug, ZugSoll, Sekunden / 2.5);
		if (Geste == OffeneHand || Geste == BeideHaende || Geste == Zeigen || Geste == Herz) { GesteSeit += Sekunden; if (GesteSeit > (Geste == BeideHaende ? 1.9 : Geste == Herz ? 3.4 : 2.6)) Geste = Keine; }
		for (int I = 1; I < GesteAnzahl; ++I) Mengen[I] = Lauf(Mengen[I], I == Geste ? 1 : 0, Sekunden / (I == HaendeHoch ? .35 : .55));
		Lueft = Lauf(Lueft, bDeckel ? 1 : 0, Sekunden / (bDeckel ? schachtel::Griff - .1 : .8)); Deckel = bDeckel ? Deckel + Sekunden : Lueft > 0 ? Deckel : 0;
		Buck = Lauf(Buck, ZielBuck, Sekunden / 1.3); Droh = Lauf(Droh, bDroht && Neben > 0 && Sitz >= 1 ? 1 : 0, Sekunden / 2.4); Hin = Lauf(Hin, Neben != 0 ? ZielHin : 0, Sekunden / 1.1);
		Schub = Lauf(Schub, bSchiebt && Sitz <= 0 ? 1 : 0, Sekunden / (bSchiebt ? 1.1 : .9)); Schlaf = Lauf(Schlaf, ZielSchlaf, Sekunden / (ZielSchlaf > Schlaf ? 4.2 : 1.5)); Traum += Sekunden;
		Neig = Lauf(Neig, ZielNeig, Sekunden / .8); Vor = Lauf(Vor, ZielVor, Sekunden / 1.1); Betont += (std::clamp(Laut, 0., 1.) - Betont) * std::min(1., Sekunden * 7); Rede = Lauf(Rede, Betont > .12 ? 1 : 0, Sekunden / (Betont > .12 ? .8 : 1.8));
		for (int I = 0; I < 2; ++I)
		{
			bool bFrei1 = Sitz >= 1 && Schlaf <= 0 && Geste == Keine && Lueft <= 0 && !(bSchoss && (bHut || Ab > 0)); if (I == 0) bFrei1 = bFrei1 && GriffL <= 0 && !bHutLos; else bFrei1 = bFrei1 && Droh <= 0 && !bDroht && Zug == ZugSoll && Griff * Zug <= 0 && GriffR <= 0 && !bRechteVoll;
			Leer[I] = Lauf(Leer[I], bFrei1 ? 1 : 0, Sekunden / .7);
		}
		Senk = Lauf(Senk, ZielSenk, Sekunden / 1.2); NickSeit += Sekunden; NeinSeit += Sekunden; UmSeit += Sekunden; DenkSeit += Sekunden;
		const double Um1 = UmSeit < 3.6 ? .70 * (Huegel(UmSeit, 0., .9, 2.) - Huegel(UmSeit, 1.5, 2.5, 3.6)) : 0., Denk = DenkSeit < 2.2 ? Huegel(DenkSeit, 0., .8, 2.2) : 0.; // sucht nach Worten: kurz zur Seite und nach unten
		const auto Folge = [Sekunden](double& Ist, double& V1, double Soll) { const double Dt = std::min(Sekunden, .1) / 4; for (int I = 0; I < 4; ++I) { V1 += ((Soll - Ist) * 22. - V1 * 9.4) * Dt; Ist += V1 * Dt; } if (std::abs(Ist) < 1e-4 && std::abs(V1) < 1e-4 && Soll == 0) Ist = V1 = 0; }; // wie ein Kopf mit Gewicht: faehrt an, bremst, schwingt nicht nach
		Folge(Seit, SeitV, std::clamp(ZielSeit + Um1 + .34 * Denk, -1.25, 1.25)); Folge(Hoch, HochV, std::clamp(ZielHoch - .15 * Denk, -.45, .40));
		const auto Zu = [Sekunden](double& Ist, double Soll) { Ist = Lauf(Ist, Soll, Sekunden * 2.6); }; Zu(Laune.Laecheln, ZielLaune.Laecheln); Zu(Laune.Braue, ZielLaune.Braue); Zu(Laune.Zorn, ZielLaune.Zorn); Zu(Laune.Lid, ZielLaune.Lid);
	}
	/** Sitzt sofort, ohne den Weg dorthin. Fuer Szenen, die am Tisch beginnen. */
	void Platz() { bSitz = true; Sitz = 1; }
	void Ende() { bHut = bWaffe = bZeigt = bSitz = bSchiebt = bDroht = false; ZielHin = ZielBuck = ZielSeit = ZielHoch = ZielSenk = 0; NickSeit = NeinSeit = UmSeit = DenkSeit = 9; Geste = Keine; ZielLaune = {}; ZielNeig = ZielVor = ZielSchlaf = 0; }
	bool Ruhig() const { if (Hut > 0 || Sitz > 0 || Schub > 0 || Schlaf > 0 || Neig != 0 || Vor != 0 || Droh > 0 || Lueft > 0 || Hin != 0 || Buck > 0 || Seit != 0 || Hoch != 0 || Senk > 0 || NickSeit < 1.5 || NeinSeit < 1.6 || UmSeit < 3.6 || DenkSeit < 2.2) return false; for (const double M : Mengen) if (M > 0) return false; return true; }
	/** Wie frei die Hand gerade ist: 0 am Hut, an der Waffe, auf dem Schenkel oder in der anderen Hand, 1 leer und beweglich. */
	double Handfrei(bool bRechts) const
	{
		double Geste1 = bRechts ? std::max({Mengen[OffeneHand], Mengen[BeideHaende], Mengen[Zeigen]}) : Mengen[BeideHaende]; Geste1 = std::max({Geste1, Mengen[HaendeHoch], Mengen[Achseln]});
		const double Fasst = std::max({Lueft, bRechts ? std::max(Zug > 0 || Droh > 0 ? 1. : 0., GriffR) : std::max(GriffL, Hut > 0 ? 1. : 0.), Mengen[Gefaltet], Mengen[Manschette], bRechts ? std::max({Mengen[Kinn], Mengen[Hutgruss], Mengen[Herz]}) : 0.});
		return std::clamp((1 - std::min(1., Schub * 1.5)) * (1 - std::min(1., Sitz * 1.5) * (1 - Geste1)) * (1 - std::min(1., Fasst * 1.5)), 0., 1.);
	}
	/** Ist der Hut vom Kopf? Dann sieht man das Haar. */
	bool Barhaupt() const { return Hut > .45 || Ab > .075; }
	/** Wie weit die Lider zu sind, 0 bis 1. Beim Einnicken fallen sie in Wellen zu und gehen noch einmal auf. */
	double Lider() const { const double Kampf = std::pow(.5 + .5 * std::sin(Traum * 1.9), 2.) * .55; return std::clamp(Weich(Schlaf / .85) * (.78 + (Schlaf > .8 ? .22 * (Schlaf - .8) / .2 : 0.)) + Kampf * Weich(Schlaf / .4) * (1 - Weich((Schlaf - .5) / .3)), 0., 1.); }
	/** Ein Wort der Regie. false: unbekannt. */
	bool Tue(const std::string& Was)
	{
		if (Was == "setzen") bSitz = true; else if (Was == "hut_gibt") { bHut = bGibt = true; bWaffe = bZeigt = false; if (Ab <= 0) bSchoss = false; } else if (Was == "hut_weg") { bHut = bGibt = bNimmt = bSchoss = false; Ab = Deck = Fern = Heb = Wend = GriffL = GriffR = 0; }
		else if (Was == "deckel_ab") { bDeckel = true; Deckel = 0; Geste = Keine; } else if (Was == "deckel_weg") bDeckel = false; else if (Was == "hut_schachtel") { if (!Tue("hut_nimmt")) return false; Hoeher = schachtel::Krempe - 2.9; bDeckel = false; Deckel = Lueft = 0; }
		else if (Was == "hut_nimmt") { Hoeher = 0; Platz(); bHut = bSchoss = bNimmt = true; bWaffe = bZeigt = bGibt = false; Ab = Fern = 1; Heb = Wend = Deck = GriffL = GriffR = 0; }
		else if (Was == "schieben") bSchiebt = true; else if (Was == "loslassen") bSchiebt = false; else if (Was == "muede") ZielSchlaf = .45; else if (Was == "schlaeft") ZielSchlaf = 1; else if (Was == "schlief") ZielSchlaf = Schlaf = 1; else if (Was == "wacht") ZielSchlaf = 0; else if (Was == "aufstehen") bSitz = bHut = bWaffe = bZeigt = bDroht = false; else if (Was == "waffe_droht") bDroht = true; else if (Was == "schaut_zu") ZielHin = 1; else if (Was == "schaut_kurz") ZielHin = .55; else if (Was == "schaut_vor") ZielHin = 0; else if (Was == "verbeugt") ZielBuck = 1; else if (Was == "aufrecht") ZielBuck = 0;
		else if (Was == "hut_ab") { bHut = true; bWaffe = bZeigt = false; if (Ab <= 0) bSchoss = false; } else if (Was == "hut_schoss") { bHut = bSchoss = true; bWaffe = bZeigt = false; } else if (Was == "hut_waffe") { bHut = true; bWaffe = bSitz; bZeigt = false; if (Ab <= 0) bSchoss = false; } else if (Was == "hut_zeigt") { bHut = true; bWaffe = bZeigt = bSitz; }
		else if (Was == "waffe_weg") bWaffe = bZeigt = bDroht = false; else if (Was == "hut_auf") bHut = bWaffe = bZeigt = false;
		else if (Was == "ruhig") { ZielLaune = {0, 0, 0, .3}; ZielNeig = 0; ZielVor = 0; } else if (Was == "laecheln") ZielLaune = {.7, .15, 0, .35}; else if (Was == "schmunzeln") ZielLaune = {.80, .05, .05, .30};
		else if (Was == "gefasst") ZielLaune = {-.12, .30, .05, .62}; else if (Was == "ernst") ZielLaune = {-.25, -.2, .45, .5}; else if (Was == "zorn") ZielLaune = {-.5, -.3, 1, .3}; else if (Was == "angst") ZielLaune = {-.45, 1, 0, -.9}; else if (Was == "traurig") ZielLaune = {-.6, .45, 0, .9}; else if (Was == "staunen") ZielLaune = {0, 1, 0, -.7};
		else if (Was == "nickt") NickSeit = 0; else if (Was == "schuettelt") NeinSeit = 0; else if (Was == "umsehen") UmSeit = 0; else if (Was == "denkt") DenkSeit = 0; else if (Was == "senkt") ZielSenk = 1; else if (Was == "hebt") ZielSenk = 0;
		else if (Was == "schraeg") ZielNeig = .13; else if (Was == "gerade") ZielNeig = 0; else if (Was == "vor") ZielVor = 1; else if (Was == "zurueck") ZielVor = -.8; else if (Was == "mitte") ZielVor = 0;
		else { for (int I = 0; I < GesteAnzahl; ++I) if (Was == GestenNamen[I]) { Geste = static_cast<EGeste>(I); GesteSeit = 0; return true; } return false; }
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
/** Zimmer eines Gespraechs (Story/szenen.txt, Zeilen mit "raum"). Art: 0 beide sitzen von Anfang an, 1 der Tisch steht da und sie setzen sich erst, 2 kein Tisch, 3 nebeneinander in einer Sitzreihe (fehlt das Haus, wird daraus ein Tisch). */
struct FRaum { const char* Mission; const char* Wer; const char* Name; int Art; };
inline const FRaum* Raum(const std::string& Mission, const std::string& Wer)
{
	static const FRaum Alle[] = {
#include "RaeumeData.inl"
	};
	for (const FRaum& R : Alle) if (Mission == R.Mission && Wer == R.Wer) return &R;
	return nullptr;
}
/** bNeben: eine kleine Regung nebenbei. Wer den Satz wegdrueckt, holt sie nicht nach. */
struct FWort { bool bLucian = false; std::string Was; double Wann = 0; bool bNeben = false; };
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
	static const char* const Lang1[] = {"hand", "arme_runter", "manschette", "hand", "gefaltet"}; E.push_back(Text.size() > 58 ? Lang1[Z % 5] : bRuf ? "beide" : Text.size() > 14 && Z % 5 != 0 ? (Z % 2 ? "hand" : "arme_runter") : "arme_runter");
	E.push_back(bRuf ? "zorn" : bFrage ? "staunen" : Z % 4 == 0 ? "schmunzeln" : Z % 4 == 1 ? "ernst" : "ruhig"); E.push_back(Z % 3 == 0 ? "schraeg" : "gerade"); return E;
}
/** Faengt der Satz mit diesem Wort an? "Ja." und "Ja, gut" schon, "Jahre" nicht. */
inline bool Beginnt(const std::string& Text, const char* Wort)
{
	const std::string W = Wort; if (Text.compare(0, W.size(), W) != 0) return false;
	return Text.size() == W.size() || std::string(" .,!?").find(Text[W.size()]) != std::string::npos;
}
/** So lange bleibt es nach einem Satz still, bevor der andere antwortet. Schwere Saetze duerfen nachklingen, ein kurzes Wort kaum. */
inline double Nachhall(const std::string& Text, const std::vector<FWort>& Regie1, bool bLetzter)
{
	double S = Text.size() < 18 ? .12 : Text.find('?') != std::string::npos ? .35 : .28; const size_t N = Text.size();
	if (N >= 3 && Text.compare(N - 3, 3, "\xE2\x80\xA6") == 0) S = std::max(S, .75);
	for (const FWort& W : Regie1) if (W.Was == "traurig" || W.Was == "angst" || W.Was == "senkt") S = std::max(S, .8); else if (W.Was == "staunen" || W.Was == "zorn") S = std::max(S, .5);
	return bLetzter ? std::max(S, 1.) : S;
}
/** Gegenschnitt: Bei langen oder schweren Saetzen sieht man kurz den, der zuhoert. Von = Bis: kein Schnitt. */
struct FGegenschuss { double Von = 0, Bis = 0; bool Laeuft(double Zeit) const { return Zeit >= Von && Zeit < Bis; } };
inline FGegenschuss Gegenschuss(double Laenge, double Still)
{
	if (Laenge >= 5.6) { const double Von = .55 * Laenge; return {Von, Von + std::clamp(.27 * Laenge, 1.5, 2.4)}; }
	if (Still >= .7 && Laenge >= 4.2) return {Laenge - 1.7, Laenge + 1.};
	return {};
}
/** Macht aus einem Satz ein Gespraech: Wer redet, sucht nach Worten und setzt spaeter noch einmal an. Wer zuhoert, nickt, legt den Kopf schief oder schmunzelt mit. Was die Regie sagt, geht immer vor. Gleicher Satz, gleiches Spiel. */
inline void Beleben(std::vector<FWort>& E, const std::string& Text, bool bLucian, double Laenge, const FGegenschuss& Schnitt)
{
	unsigned Z = 11; for (const char C : Text) Z = Z * 33u + static_cast<unsigned char>(C); Z ^= Z >> 13;
	bool bHoert = false, bDing = false, bSpaeter = false, bKopf = false; std::string Miene;
	for (const FWort& W : E)
	{
		if (W.bLucian != bLucian) { bHoert = bHoert || W.Was != "arme_runter"; continue; }
		bSpaeter = bSpaeter || W.Wann > .5; bKopf = bKopf || W.Was == "nickt" || W.Was == "schuettelt"; for (const char* D : {"hut", "waffe", "gibt_", "traegt_", "liest", "setzen", "aufstehen", "haende_hoch", "verbeugt"}) bDing = bDing || W.Was.rfind(D, 0) == 0;
		if (W.Was == "schmunzeln" || W.Was == "laecheln" || W.Was == "zorn" || W.Was == "traurig") Miene = W.Was;
	}
	const auto Dazu = [&E](bool bWer, const char* Was, double Wann) { E.push_back({bWer, Was, Wann, true}); };
	const bool bFrage = Text.find('?') != std::string::npos; bool bJa = false; for (const char* J : {"Ja", "Gut", "Genau", "Stimmt", "Abgemacht", "Einverstanden", "Natürlich", "Danke"}) bJa = bJa || Beginnt(Text, J);
	if (!bDing && !bKopf) { if (Beginnt(Text, "Nein") || Beginnt(Text, "Nie") || Beginnt(Text, "Niemals")) Dazu(bLucian, "schuettelt", .1); else if (bJa) Dazu(bLucian, "nickt", .1); else if (Laenge > 3. && !bSpaeter && Z % 3 == 0) Dazu(bLucian, "denkt", .25); }
	if (!bDing && !bSpaeter && Laenge > 4.4)
	{	// zweiter Ansatz dort, wo im Text ein neuer Satz beginnt
		size_t P = Text.find(". ", Text.size() * 3 / 10); if (P == std::string::npos || P > Text.size() * 7 / 10) P = Text.size() / 2;
		static const char* const Noch[] = {"hand", "beide", "hand", "achseln", "hand"}; const double Wann = .92 * Laenge * static_cast<double>(P) / static_cast<double>(std::max<size_t>(1, Text.size())); Dazu(bLucian, Noch[Z / 7 % 5], Wann); if (Z / 7 % 5 == 3) Dazu(bLucian, "arme_runter", Wann + 1.3);
	}
	if (bHoert || Laenge < 1.9) return;
	const double Wann = Schnitt.Bis > Schnitt.Von ? Schnitt.Von + .45 : .62 * Laenge; Dazu(!bLucian, bFrage ? "schraeg" : "gerade", bFrage ? .5 * Laenge : 0.);
	if (Miene == "traurig") Dazu(!bLucian, "ernst", .4 * Laenge); else if (Miene == "zorn") Dazu(!bLucian, "ernst", .3); else if (!Miene.empty() && Z / 5 % 3 != 0) Dazu(!bLucian, "schmunzeln", Wann);
	if (bFrage) return;
	const unsigned Wahl = Z / 3 % 8; if (Wahl < 4) Dazu(!bLucian, "nickt", Wann); else if (Wahl == 4 && Laenge > 3.) Dazu(!bLucian, "denkt", Wann);
}
/** Wie der Hut auf dem Kopf sitzt: Abstand vom Kopfknochen in der Grundhaltung. */
struct FHutsitz { V Ort{0, 1.1, 7.6}; };
struct FHutlage { V Ort; Q Lage; }; // Mitte der Krempe; Lage gegen "vorn = +Y, oben = +Z"
/** Hier fassen die Finger den Hut: an der Krempe vorn, leicht links von der Stirn (Winkel ab vorn). Nie oben an der Krone. */
constexpr double GriffWinkel = .70, KopfKipp = .75, KopfSchraeg = .42, KopfRoll = .30;
/** Auf dem Schoss: Drehung und Neigung des Huts, Neigung der Haende und der Griffpunkt der Rechten. So liegen beide Haende gleich weit links und rechts. */
constexpr double SchossHin = 2.45, SchossDreh = GriffWinkel - SchossHin, SchossRechts = SchossDreh - SchossHin, SchossKipp = .24, SchossHand = -.22;
/** Wo die Hand sein muss, um die Krempe zu fassen: Handgelenk, Richtung der Finger, Richtung zum Zeigefinger. Kipp: wie steil die Finger von unten kommen (am Kopf) oder flach (am Tisch). Schraeg: wie weit die Hand am Rand entlang zeigt, so bleibt das Gelenk gerade. Roll: dreht den Unterarm um die Finger. */
struct FKrempgriff { V Gelenk, F, T; };
inline FKrempgriff Krempgriff(const FHutlage& H, double Ballen, double Kipp, double Schraeg = .18, double Roll = 0, double Winkel = GriffWinkel, bool bRechts = false)
{
	const V Hoch = Dreh(H.Lage, {0, 0, 1}), Rand = H.Ort + Dreh(H.Lage, hut::Punkt1(Winkel, 1.)), Rein = Quer(Dreh(H.Lage, hut::Punkt1(Winkel, 0.) - hut::Punkt1(Winkel, 1.)), Hoch), Seit = Kreuz(Hoch, Rein) * (bRechts ? -1. : 1.);
	const V F = Eins(Rein * std::cos(Kipp) + Hoch * std::sin(Kipp) + Seit * -Schraeg), N = Dreh(Um(F, bRechts ? -Roll : Roll), Quer(Hoch * -1., F)); // Handflaeche nach unten zum Filz
	return {Rand - Rein * 4.5 + Hoch * 1.5 - F * Ballen, F, Kreuz(F, N) * (bRechts ? -1. : 1.)}; // die Knoechel bleiben ausserhalb des Randes und knapp darueber
}
/** Kippt eine Hand im Gelenk, ohne den Arm zu bewegen: Beug in Bogenmass, plus zur Handflaeche hin, minus nach hinten. T bleibt gleich, denn darum dreht das Gelenk. */
inline V Geknickt(V F, V T, double Beug) { return Eins(F * std::cos(Beug) + Kreuz(T, F) * std::sin(Beug)); }
/** Huegel von A ueber den Gipfel G bis E, ueberall weich. */
/** Schaedel und Nase als Punkte im Raum des Kopfknochens. Misst, wie tief der Filz im Kopf steckt: 0, wenn der Kopf ganz in der Krone sitzt oder der Hut frei ist. */
inline double Hutimkopf(const FHutlage& H, V KopfOrt, Q KopfLage)
{
	constexpr int NU = 20, NV = 10; const Q Heim = Zurueck(H.Lage); double Tief = 0; V Vor[NU + 1];
	for (int J = 0; J <= NV; ++J)
	{
		const double B = -.55 + (1.5707963 + .55) * J / NV; V Links;
		for (int I = 0; I <= NU; ++I)
		{
			const double A = 6.2831853 * I / NU; V P{7.5 * std::cos(B) * std::sin(A), 1. + 9.9 * std::cos(B) * std::cos(A), 5. + 11.2 * std::sin(B)};
			P = Dreh(Heim, KopfOrt + Dreh(KopfLage, P) - H.Ort);
			// Eine Kante der Kopfhaut geht durch die Krempe: Dort muss sie in der Oeffnung der Krone liegen
			const auto Kante = [&Tief](V C, V D) { if ((C.Z > 0) == (D.Z > 0)) return; const V M = Misch(C, D, C.Z / (C.Z - D.Z)); const double R1 = std::hypot(M.X / (hut::KroneB * hut::Breit), M.Y / (hut::KroneL * hut::Laengs)), R2 = std::hypot(M.X / ((hut::KroneB + hut::KrempeB) * hut::Breit), M.Y / ((hut::KroneL + hut::Krempe) * hut::Laengs)); if (R1 > 1.04 && R2 < 1.) Tief = std::max(Tief, std::min((R1 - 1.) * 9., (1. - R2) * 14.)); };
			if (I) Kante(Links, P);
			if (J) Kante(Vor[I], P);
			Vor[I] = Links = P;
		}
	}
	return Tief;
}
struct FAuftritt { FHutlage Hut; Waffe Pistole; bool bWaffeDa = false; double Stuhl = -31; }; // Stuhl: wie weit der Stuhl hinter der Figur steht
/** Masse der Tischszene in cm, gesehen von einer Figur aus. Die beiden stehen 2 * Mitte auseinander, der runde Tisch genau dazwischen (SM_Tisch und SM_Stuhl in Tools/requisiten_bauen.py). */
namespace tisch { constexpr double Mitte = 60, Radius = 42, Hoch = 74, Sitzflaeche = 46; }

/** Setzt die Figur auf den Stuhl. Die Fuesse bleiben am Boden, der Rumpf geht beim Hinsetzen nach vorn, wie bei jedem Menschen. Gibt den Platz des Stuhls zurueck. */
template <class TSkelett> double Setze(TSkelett& S, double Sitz)
{
	const double M = Weich(Sitz), Bogen = std::sin(3.14159265358979 * std::clamp(Sitz, 0., 1.)); const V L0 = S.Ort(FussL), R0 = S.Ort(Fuss); const double Huefte = (S.Ort(Schenkel).Z + S.Ort(SchenkelL).Z) * .5;
	// Die Huefte sitzt hinten auf dem Stuhl, die Schienbeine stehen fast senkrecht: So liegen die Oberschenkel waagerecht. Sind Huefte und Fuesse zu nah beieinander, klappen die Knie bis zur Brust hoch.
	const double Hoch1 = S.Grund()[static_cast<size_t>(S.Knochen(FussL))].Ort.Z, Weite = std::clamp(Lang(S.Ort(Wade) - S.Ort(Schenkel)) * .97, 34., 46.); // Knoechel am Boden, egal was die Beine der Animation gerade tun
	S.Schiebe(V{0, -25. * M - 5. * Bogen, (tisch::Sitzflaeche + 9. - Huefte) * M}); const Q B = Um({-1, 0, 0}, .10 * Bogen - .10 * M); S.Drehe(Becken, B); S.Drehe(Bauch, Um({-1, 0, 0}, .30 * Bogen)); S.Drehe(Brust, Um({-1, 0, 0}, .05 * M)); S.Drehe(Kopf, Um({-1, 0, 0}, -.22 * Bogen + .04 * M));
	BeinZu(S, false, L0 + (V{11.5, Weite - 21., Hoch1} - L0) * M, B, .16, 0., M); BeinZu(S, true, R0 + (V{-12.5, Weite - 29., Hoch1} - R0) * M, B, .22, 0., M); return -31. + 9. * M;
}
/** Haelt eine Hand ueber der Tischplatte: Was darin oder darunter laege, kommt nach oben. */
inline V UeberTisch(V P, double Sitz, double Frei = 4.5, const FTafel& Tafel = {})
{
	const double D = std::hypot(P.X, P.Y - Tafel.Mitte), Rand = Weich((Tafel.Radius + 12. - D) / 10.), Soll = Tafel.Hoch + Frei; if (P.Z < Soll) P.Z += (Soll - P.Z) * Rand * Weich(Sitz); return P;
}

/** Hut und Waffe am Tisch. Beides liegt still, solange keine Hand daran ist. */
template <class TSkelett> void AmTisch(TSkelett& S, const FSpiel& A, const FHutlage& Auf, double Zeit, FAuftritt& E)
{
	const V Vorn{0, 1, 0}, Oben{0, 0, 1}, R{-1, 0, 0}; const Arm Re{true}, Li{false}; const double Gross = Lang(S.Ort(Unterarm) - S.Ort(Oberarm)) / 28.;
	const V Rumpf = (S.Ort(Oberarm) + S.Ort(OberarmL)) * .5; const auto Am = [&](double Rechts1, double Vor1, double Hoch1) { return Rumpf + (R * Rechts1 + Vorn * Vor1 + Oben * Hoch1) * Gross; };
	const auto Bogen = [](V P0, V P1, V P2, V P3, double T) { const double U = 1 - T; return P0 * (U * U * U) + P1 * (3 * U * U * T) + P2 * (3 * U * T * T) + P3 * (T * T * T); };
	// Die Waffe liegt flach auf der linken Seite, der Lauf zeigt schraeg nach vorn. Der Hut ruht darauf.
	const V Liegt{-6.5, 33.5, A.Tafel.Hoch + 1.7}, LVorn = Eins(Vorn * .93 + R * -.36), LOben = Eins(Oben * .02 + Kreuz(Oben, LVorn));
	const V Neben{17.5, 41., A.Tafel.Hoch + 2.9}, Drauf = Liegt + LVorn * 7.2 + LOben * -2.4 + Oben * 3.4;
	// Verschenkt: Hier liegt der Hut fuer beide am selben Fleck. Wer nimmt, sieht ihn von der anderen Seite.
	const V Mitte1{2., A.Tafel.Mitte + 1., A.Tafel.Hoch + 2.9 + (A.bNimmt ? A.Hoeher : 0.)}; const double DrehNimmt = Zwischen(3.14159265358979 - 2.1, SchossDreh, Weich(A.Wend)), Griff0 = A.bNimmt ? GriffWinkel + DrehNimmt - SchossDreh : GriffWinkel, GriffRe = A.bNimmt ? SchossRechts + DrehNimmt - SchossDreh : SchossRechts, Hebt = Weich(A.Heb);
	E.Hut = Auf;
	// Haende halten nie ganz still: Das Gelenk hebt und senkt sich, die Finger bleiben am Filz, der Hut dreht sich ein wenig mit
	const double Ruht = A.bSchoss ? Weich((A.Ab - .9) / .1) : 0., Leben = std::sin(Zeit * .83) * .7 + std::sin(Zeit * 1.37 + .8) * .3, Leben2 = (std::sin(Zeit * .47) * .75 + std::sin(Zeit * 1.13 + 2.) * .25) * Ruht;
	if (A.Ab > 0)
	{	// Vom Kopf nach vorn unten auf den Tisch, danach mit einem kleinen Bogen ueber die Waffe
		const V Schoss = (Misch(S.Ort(SchenkelL), S.Ort(WadeL), .80) + Misch(S.Ort(Schenkel), S.Ort(Wade), .80)) * .5 + Oben * (14.6 + .8 * Leben * Ruht); // mitten auf beiden Oberschenkeln, die Haende halten hinten an
		const double T = Weich((A.Ab - .15) / .85), Lupf = Weich(A.Ab / .30) * (1 - Weich((A.Ab - .40) / .45)), D = Weich(A.Deck); const V Schau = Rumpf + (Vorn * 42. - Oben * (7. - .5 * Leben)) * Gross, Nimmt = Misch({-Mitte1.X, 2 * A.Tafel.Mitte - Mitte1.Y, Mitte1.Z}, Schau, Hebt) + Oben * (5. * std::sin(3.14159265358979 * Hebt));
		const V Ziel = Misch(A.bNimmt ? Nimmt : A.bSchoss ? Schoss : Misch(Neben, Mitte1, Weich(A.Fern)), Drauf, D) + Oben * (13. * std::sin(3.14159265358979 * D));
		E.Hut.Ort = Bogen(Auf.Ort, Auf.Ort + Oben * 15. + Vorn * 22., Ziel + Oben * (A.bNimmt ? 16. : 38.) + Vorn * (A.bNimmt ? 4. : A.bSchoss ? 24. : 11.), Ziel, T) + (Oben * 17. + Vorn * 1.5) * Lupf; E.Hut.Lage = Anteil((A.bNimmt ? Um(R, -.42 * Hebt) * Um(Oben, DrehNimmt) : A.bSchoss ? Um(R, SchossKipp) * Um(Oben, SchossDreh + .13 * Leben2) * Um(R, .05 * Leben * Ruht) : Um(Oben, -2.1 + .3 * D)) * Zurueck(Auf.Lage), Weich((T - .16) / .76)) * Auf.Lage; // die Krempe vorn zeigt danach nach links, zur Hand
	}
	if (A.GriffL > 0)
	{	// Die Linke fasst die Krempe: erst hin, dann schliessen sich die Finger. Beim Loslassen umgekehrt. Kommt das Handgelenk nicht mit, geht der Hut mit der Hand.
		const double L1 = Weich(A.GriffL / .66), Schluss = std::clamp((A.GriffL - .58) / .42, 0., 1.), Unten1 = Weich((A.Ab - .15) / .7), Ballen = Lang(S.Ort(MittelL1) - S.Ort(HandL)); const FKrempgriff K = Krempgriff(E.Hut, Ballen, Zwischen(KopfKipp, A.bSchoss ? .07 + .09 * Leben : .10, Unten1), Zwischen(KopfSchraeg, .18 + (A.bSchoss ? .16 * Leben2 : 0.), Unten1), Zwischen(KopfRoll, A.bSchoss ? .20 * Leben2 : 0., Unten1), Zwischen(GriffWinkel, Griff0, Unten1));
		const V Aus = Eins(E.Hut.Ort - K.Gelenk) * -1., Griff1 = K.Gelenk + (Aus * 8.5 + Oben * Zwischen(-13., 9., Unten1)) * (1 - L1), F = K.F, T = Quer(K.T, K.F);
		// Das Gelenk arbeitet mit: haengt beim Hinlangen, klappt vor der Krempe auf, laesst die Finger beim Heben und Senken nachlaufen
		const double Beug = Zwischen(1.05, .55, Unten1) * Huegel(A.GriffL, 0., .30, .52) - Zwischen(.50, .08, Unten1) * Huegel(A.GriffL, .30, .56, .86) + .62 * Huegel(A.Ab, .24, .40, .60) - .66 * Huegel(A.Ab, .42, .66, .92) + (A.bSchoss ? .30 : .09) * Huegel(A.Ab, .74, .90, 1.); // beim Heben fuehrt das Gelenk und die Hand haengt nach, beim Senken klappt sie nach oben
		S.Drehe(SchluesselL, Um(Vorn, -.16 * Huegel(A.GriffL, 0., .5, 1.5) * (1 - Unten1)));
		ArmZu(S, Li, Griff1, Misch(Misch(R * -.2 - Oben - Vorn * .2, R * -.6 - Oben * .9 + Vorn * .35, L1), A.bSchoss ? R * -.42 - Oben * .75 - Vorn * .55 : R * -.95 - Oben * .55 - Vorn * .2, Unten1), Geknickt(F, T, Beug), T, L1);
		if (A.GriffL >= 1 || (A.Ab > 0 && A.Ab < 1))
		{
			const V F1 = Eins(S.Ort(MittelL1) - S.Ort(HandL)); const Q Mit = Paar(F, T, F1, Quer(S.Ort(ZeigeL1) - S.Ort(KleinL1), F1)); const double Fest = Weich(A.Ab / .10) * (1 - Weich((A.Ab - .90) / .10) * (1 - Weich(A.Deck / .1) * (1 - Weich((A.Deck - .9) / .1)))); const Q M1 = Anteil(Mit, Fest);
			E.Hut.Ort = E.Hut.Ort + (S.Ort(HandL) + Dreh(M1, E.Hut.Ort - Griff1) - E.Hut.Ort) * Fest; E.Hut.Lage = M1 * E.Hut.Lage;
		}
		Finger(S, Li, .24, .16, L1); KrempeFassen(S, Li, E.Hut.Ort, E.Hut.Lage, Schluss, Weich((A.GriffL - .28) / .30), std::sin(Zeit * 2.1));
	}
	if (A.GriffR > 0)
	{	// Die Rechte kommt dazu: gegenueber an die Krempe, spiegelbildlich zur Linken
		const double R1 = Weich(A.GriffR / .7), Schluss = std::clamp((A.GriffR - .5) / .5, 0., 1.), Ballen = Lang(S.Ort(Mittel1) - S.Ort(Hand)); const FKrempgriff K = Krempgriff(E.Hut, Ballen, SchossHand + .13 * std::sin(Zeit * .83 + 2.1), .18 - .16 * Leben2, .20 * std::sin(Zeit * .61 + 1.3), GriffRe, true); const V Aus = Eins(E.Hut.Ort - K.Gelenk) * -1., T = Quer(K.T, K.F);
		ArmZu(S, Re, K.Gelenk + (Aus * 6. + Oben * 7.) * (1 - R1), R * .42 - Oben * .75 - Vorn * .55, Geknickt(K.F, T * -1., .35 * Huegel(A.GriffR, 0., .35, .8)), T, R1); Finger(S, Re, .30, .22, R1); KrempeFassen(S, Re, E.Hut.Ort, E.Hut.Lage, Schluss, Weich((A.GriffR - .3) / .4), std::sin(Zeit * 1.7 + 1.));
	}
	if (A.Zug > 0)
	{	// Unter das linke Revers ins Schulterholster, nach rechts vorn heraus, flach auf den Tisch
		const double W = A.Zug, Rein = Weich(W / .2), Raus = Weich((W - .26) / .30), Leg = Weich((W - .50) / .50), Los = 1 - Weich(A.Griff), Atem = .01 * std::sin(Zeit * 1.4);
		const V FL = LVorn, NL = Eins(Oben * -1.), TL = Kreuz(NL, FL); // Handflaeche nach unten
		const double Ballen = Lang(S.Ort(Mittel1) - S.Ort(Hand)) + .5; const V AmTisch1 = Liegt - (FL * Ballen + NL * 2.6 + TL * 4.5);
		const V Tasche = Am(3.5, 19.5, -19.), Vorm = Am(17., 27., -17.); V Hin = Misch(Misch(Tasche, Vorm, Raus), AmTisch1 + Oben * (9. * std::sin(3.14159265358979 * Leg)), Leg);
		const V Quer0 = Eins(R * -.93 - Vorn * .22 + Oben * .06), F0 = Eins(Quer0 * ((1 - Raus) * (1 - Raus)) + Eins(Vorn * .75 - R * .55) * (2 * Raus * (1 - Raus)) + Eins(Vorn - R * .10 + Oben * Atem) * (Raus * Raus)); V F = Eins(Misch(F0, FL, Leg)), T = Quer(Misch(Oben + R * .12, TL, Leg), F);
		// Losgelassen ruht die Hand rechts neben der Waffe auf dem Tisch
		const V Ruhe{-23.5, 27., A.Tafel.Hoch + 4.2}; Hin = Misch(Hin, Ruhe, Los) + Oben * (6. * std::sin(3.14159265358979 * Los)); F = Eins(Misch(F, Eins(Vorn * .88 + R * -.42 - Oben * .10), Los)); T = Quer(Misch(T, R * -.86 - Vorn * .4 + Oben * .22, Los), F);
		ArmZu(S, Re, UeberTisch(Hin, 1., 2.6, A.Tafel), Misch(R * .95 - Oben * .55 + Vorn * .25, R * .85 - Oben * .6 - Vorn * .4, Raus), F, T, Rein);
		Finger(S, Re, .20 + .52 * Weich((W - .20) / .08) * (1 - Los) + .06 * Los, .16 + .14 * (1 - Raus), Rein);
		if (W > .36)
		{
			const V F1 = Eins(S.Ort(Mittel1) - S.Ort(Hand)), T1 = Quer(S.Ort(Zeige1) - S.Ort(Klein1), F1), N1 = Kreuz(F1, T1), Lauf1 = Eins(F1 + T1 * (.12 * (1 - Leg))), Hoch = Quer(T1, Lauf1); const double Fest = Weich((W - .92) / .08);
			const Waffe G{S.Ort(Hand) + Lauf1 * Ballen + N1 * 2.6 + Hoch * 4.5, Lauf1, Hoch}; E.Pistole.Vorn = Eins(Misch(G.Vorn, LVorn, Fest)); E.Pistole.Oben = Quer(Misch(G.Oben, LOben, Fest), E.Pistole.Vorn); E.Pistole.Ort = Misch(G.Ort, Liegt, Fest); E.bWaffeDa = true;
		}
	}
}

/** So weit sinkt ein Schlafender im Sessel nach hinten (Bogenmass), bis der Ruecken an der Lehne liegt. Passt zum Ohrensessel (Tools/requisiten_bauen.py). */
constexpr double kLehnt = .37;
/** Spielt die Haltung auf das stehende Skelett. Im Stehen nimmt die linke Hand den Hut vor den Bauch. Am Tisch legt sie ihn ab, die rechte legt die Waffe daneben, und der Hut kommt darueber. */
template <class TSkelett> FAuftritt Spiele(TSkelett& S, const FSpiel& A, const FHutsitz& Sitz, double Zeit, double Samen)
{
	const V Vorn{0, 1, 0}, Oben{0, 0, 1}, R{-1, 0, 0}; const Arm Re{true}, Li{false};
	FAuftritt E; if (A.Sitz > 0) E.Stuhl = Setze(S, A.Sitz); const double H = Weich(A.Hut), Tisch1 = Weich(A.Sitz), Greif = Weich(A.Hut / .22), Trag = Weich((A.Hut - .32) / .68), Atem = std::sin(Zeit * 1.45 + Samen * 5);
	// Atmen, leichtes Pendeln, beim Sprechen geht der Kopf mit
	const double Redet = Weich(A.Rede) * Tisch1 * (1 - Weich(A.Schlaf / .3)), Satz1 = std::sin(Zeit * .62 + Samen * 5); // im Sitzen lehnt er sich beim Reden vor, wiegt sich mit dem Satz und nickt deutlicher
	const double Nick = (.055 + .035 * Redet) * A.Betont + .012 * std::sin(Zeit * .83 + Samen * 9), Wend = .035 * std::sin(Zeit * .47 + Samen * 4) + .03 * A.Betont * std::sin(Zeit * 2.1 + Samen) + .05 * Redet * std::sin(Zeit * .9 + Samen * 2);
	if (A.Schub > 0) Anschieben(S, Weich(A.Schub / .7), (A.Schub - .25) / .75, A.Stand, Zeit);
	if (A.Schlaf > 0)
	{	// Einnicken: Er sinkt gegen die Lehne, der Atem wird tief und langsam. Beim Kampf mit dem Schlaf sackt der Kopf kurz nach vorn weg, dann faellt er zurueck an die Lehne und zur Seite.
		const double M = Weich(A.Schlaf), Nickt = .13 * std::pow(.5 + .5 * std::sin(A.Traum * 1.15), 6.) * Weich(A.Schlaf / .4) * (1 - Weich((A.Schlaf - .55) / .3)), Tief1 = std::sin(A.Traum * 1.15) * M;
		const double Lehnt = Weich(A.Schlaf / .75) * Tisch1, Weg = Weich((A.Schlaf - .5) / .5) * Tisch1, Vor1 = (1 - Weg) * Weich(A.Schlaf / .45); // Lehnt: der Ruecken, Weg: auch der Kopf
		S.Drehe(Bauch, Um(R, -kLehnt * .62 * Lehnt + .05 * M * (1 - Tisch1))); S.Drehe(Brust, Um(R, -kLehnt * .38 * Lehnt + .07 * M * (1 - Tisch1) - .024 * Tief1)); S.Drehe(Schluessel, Um(Vorn, -.05 * M + .02 * Tief1)); S.Drehe(SchluesselL, Um(Vorn, .05 * M - .02 * Tief1));
		S.Drehe(Hals, Um(Vorn, -.11 * M) * Um(R, .24 * Vor1 - .04 * Weg + .5 * Nickt + .012 * Tief1)); S.Drehe(Kopf, Um(Vorn, -.15 * M) * Um(R, .22 * Vor1 - .03 * Weg + Nickt));
	}
	// Zum Hut oder zur Waffe beugt man sich vor
	const double Beug = .20 * std::max(Weich(A.GriffL) * Weich(A.Ab / .6), A.Zug > 0 ? Weich(A.Griff) * Weich((A.Zug - .35) / .4) : 0.); S.Drehe(Bauch, Um(Oben, .035 * Redet * Satz1) * Um(R, .075 * A.Vor + .008 * Atem + Beug + Redet * (.075 + .045 * Satz1 + .022 * A.Betont))); S.Drehe(Brust, Um(R, .06 * A.Vor - .012 * Atem) * Um(Oben, .025 * std::sin(Zeit * .39 + Samen)));
	const double Entgegen = std::max(Greif * (1 - Trag), Weich(A.GriffL / .5) * (1 - Weich(A.Ab / .35))); // der Kopf neigt sich der Hand am Hut entgegen
	const Q KopfHin = Um(Oben, Wend) * Um(Vorn, .08 * Entgegen - A.Neig) * Um(R, Nick - .10 * A.Vor + .17 * Entgegen + .035 * A.Laune.Zorn); S.Drehe(Hals, Anteil(KopfHin, .4)); S.Drehe(Kopf, Anteil(KopfHin, .6));
	// Blick zu jemandem: Schultern ein wenig, Hals und Kopf das meiste. Dazu nicken, verneinen, den Kopf senken.
	{
		const double Ja = A.NickSeit < 1.5 ? .15 * std::pow(std::sin(3.14159 * std::min(1., A.NickSeit / 1.5)), .8) * std::sin(A.NickSeit * 8.4) : 0., Nein = A.NeinSeit < 1.6 ? .20 * std::sin(3.14159 * std::min(1., A.NeinSeit / 1.6)) * std::sin(A.NeinSeit * 7.8) : 0.;
		if (A.Seit != 0) { S.Drehe(Bauch, Um(Oben, .06 * A.Seit)); S.Drehe(Brust, Um(Oben, .14 * A.Seit)); } const double Tief1 = .34 * Weich(A.Senk) - A.Hoch + Ja, Dreh1 = .80 * A.Seit + Nein;
		if (Tief1 != 0 || Dreh1 != 0) { const Q K = Um(Oben, Dreh1) * Um(R, Tief1); S.Drehe(Hals, Anteil(K, .45)); S.Drehe(Kopf, Anteil(K, .55)); }
	}
	if (A.Buck > 0) { const double B = Weich(A.Buck); S.Drehe(Bauch, Um({-1, 0, 0}, .46 * B)); S.Drehe(Brust, Um({-1, 0, 0}, .24 * B)); S.Drehe(Hals, Um({-1, 0, 0}, .16 * B)); }
	if (A.Hin > 0 && A.Neben != 0) { const double W = -A.Neben * Weich(A.Hin); S.Drehe(Bauch, Um(Oben, .10 * W)); S.Drehe(Brust, Um(Oben, .20 * W)); S.Drehe(Hals, Um(Oben, .34 * W)); S.Drehe(Kopf, Um(Oben, .46 * W)); } // zum Nachbarn: ein wenig aus den Schultern, das meiste aus dem Hals
	const double Zuck = Weich(A.Mengen[Achseln]); if (Zuck > 0) { S.Drehe(Schluessel, Um(Vorn, .24 * Zuck)); S.Drehe(SchluesselL, Um(Vorn, -.24 * Zuck)); S.Drehe(Kopf, Um(Vorn, .07 * Zuck)); }
	const auto Kopfraum = [&S](V P) { return S.Ort(Kopf) + Dreh(S.Seit(Kopf), P); }; const V Rumpf = (S.Ort(Oberarm) + S.Ort(OberarmL)) * .5; const double Gross = Lang(S.Ort(Unterarm) - S.Ort(Oberarm)) / 28.;
	const auto Am = [&](double Rechts1, double Vor1, double Hoch1) { return Rumpf + (R * Rechts1 + Vorn * Vor1 + Oben * Hoch1) * Gross; };
	const auto Arm1 = [&](const Arm& B, V Ziel, V Pol, V F, V T, double M) { ArmZu(S, B, A.Sitz > 0 ? UeberTisch(Ziel, A.Sitz, 4.5, A.Tafel) : Ziel, Pol, F, T, M); };
	const double LinksAm = std::max(Weich(A.GriffL), Weich(A.Ab / .1) * (1 - Weich((A.Ab - .9) / .1))), RechtsAm = Weich(std::max(A.Zug, A.Droh) / .2);
	const double Takt = std::sin(Zeit * 2.6 + Samen * 3), Frei = (1 - Greif) * (1 - LinksAm), FreiR = 1 - RechtsAm;
	if (Tisch1 > 0) for (const Arm& B : {Re, Li})
	{	// Ruhe im Sitzen: Haende auf den Oberschenkeln
		const EKnochen Bein = B.bRechts ? Schenkel : SchenkelL, Knie = B.bRechts ? Wade : WadeL; const V Auf = Misch(S.Ort(Bein), S.Ort(Knie), (B.bRechts ? .60 : .54) - .16 * Weich(A.Schlaf)) + Oben * 11.5; ArmZu(S, B, Auf + B.Aussen() * .5, B.Aussen() * .75 - Vorn * .7 - Oben * .5, Vorn * .90 - B.Aussen() * .36 - Oben * .20, B.Aussen() * -.9 - Vorn * .3 + Oben * .25, Tisch1); Finger(S, B, .26, .20, Tisch1);
		if (const double M = A.Mitreden(B.bRechts, Zeit, Samen); M > 0)
		{	// Eine Hand loest sich vom Schenkel und redet mit: halb offen, locker aus dem Gelenk, jede Betonung geht vom Ellbogen bis in die Finger
			const double S1 = B.bRechts ? 1. : -1., Kreist = std::sin(Zeit * 1.9 + S1 + Samen * 3); const V Aus = B.Aussen();
			ArmZu(S, B, UeberTisch(Am(S1 * (15. + 2.2 * Kreist), 27. + 3. * A.Betont, -30. + 6. * A.Betont + 1.4 * Kreist), A.Sitz, 4.5, A.Tafel), Aus * .6 - Oben - Vorn * .2, Vorn * .84 - Aus * (.14 - .16 * Kreist) + Oben * (.10 + .30 * A.Betont), Aus * .62 + Oben * (.74 + .12 * Kreist), M); Finger(S, B, .30 - .14 * A.Betont, .16, M);
		}
	}
	// Freie Gesten. Mengen sind weich, mehrere duerfen sich ueberlappen.
	const auto G = [&A](EGeste X) { return Weich(A.Mengen[X]); };
	for (const Arm& B : {Re, Li})
	{
		const double F = B.bRechts ? FreiR : Frei, S1 = B.bRechts ? 1. : -1.; const V Aus = B.Aussen();
		if (const double M = (B.bRechts ? std::max(G(OffeneHand), G(BeideHaende)) : G(BeideHaende)) * F; M > 0)
		{	// Die offene Hand begleitet die Worte: hebt sich mit der Betonung
			const double Heb = (4. + 2.5 * Redet) * A.Betont + (1.2 + .8 * Redet) * (B.bRechts ? Takt : std::sin(Zeit * 2.2 + Samen * 3 + .9)); 
			// Handflaeche nach innen, wie vor einem Haendedruck, nie nach oben. Bei "beide" redet die rechte, die linke bleibt tief am Guertel und geht nur ein wenig mit. Zwei erhobene offene Haende sehen nach Beten aus.
			const double Zwei = Weich(A.Mengen[BeideHaende]), Links = B.bRechts ? 0. : 1.;
			Arm1(B, Am(S1 * (18. + 2. * A.Betont + 2. * Zwei), 26. - 9. * Links, -28. + Heb * (1. - .7 * Links) - 9. * Links), Aus * .55 - Oben - Vorn * .2, Vorn * .88 + Aus * (.20 - .14 * Links) + Oben * (.10 + .24 * A.Betont - .22 * Links), Oben * .95 + Aus * (.16 - .20 * Links), M); Finger(S, B, .24 - .10 * A.Betont + .10 * Links, .14, M);
		}
		if (const double M = G(HaendeHoch) * F; M > 0) { const double Zit = .5 * std::sin(Zeit * 23 + S1); Arm1(B, Am(S1 * 30., 19., 11. + Zit), Aus * .9 - Oben, Oben * .95 + Vorn * .18 + Aus * .16, Aus * -1. + Vorn * .15, M); Finger(S, B, .10, .06, M); }
		if (const double M = B.bRechts ? Zuck * F : 0.; M > 0) { /* Das Zucken machen die Schultern, eine Hand kippt nur kurz nach aussen */ Arm1(B, Am(S1 * 22., 21., -33.), Aus * .4 - Oben, Aus * .34 + Vorn * .86 + Oben * .06, Oben * .92 + Aus * .30, M); Finger(S, B, .22, .14, M); }
	}
	if (const double M = Weich(A.Lueft); M > 0) for (const Arm& B : {Re, Li})
	{	// Beide Haende flach seitlich an den Deckel, dann hebt er sich mit ihnen gerade nach oben. Erst kommen sie von aussen heran.
		const double S1 = B.bRechts ? -1. : 1., Hebt = Weich((A.Deckel - schachtel::Griff) / schachtel::Dauer), An = Weich((A.Deckel - .45) / (schachtel::Griff - .5)); const V Aus = B.Aussen(), F = Eins(Vorn * .97 - Oben * .10 + Aus * .03);
		const V Ziel{S1 * (schachtel::Radius + 3.8 + 6. * (1 - An)), A.Tafel.Mitte - 14., A.Tafel.Hoch + 13.5 + schachtel::Hub * Hebt}; ArmZu(S, B, Ziel, Aus * .8 - Oben * .8 - Vorn * .3, F, Oben, M); Finger(S, B, .08, .06, M);
	}
	if (const double M = G(Zeigen) * FreiR; M > 0) { Arm1(Re, Am(12., 41. + 2. * A.Betont, -13. + 3. * A.Betont), R * .6 - Oben, Vorn + Oben * .10 - R * .10, Oben * .9 - R * .3, M); Finger(S, Re, .85, .02, M); }
	if (const double M = G(Kinn) * std::min(FreiR, 1.); M > 0) { /* Kinn auf Daumen und Zeigefinger: die Hand bleibt unter der Unterlippe */ Arm1(Re, Kopfraum({-6.4, 14.7, -17.}), R * .35 - Oben + Vorn * .3, Oben * .66 - R * .62 - Vorn * .30, Oben * .55 + R * .35 + Vorn * -.55, M); Finger(S, Re, .72, .30, M); }
	if (const double M = G(Herz) * FreiR; M > 0) { /* Die Hand liegt flach auf der Brust, links von der Mitte. Bei Damen hoeher, unter dem Schluesselbein */ Arm1(Re, Am(3.5, 19.5, -15.5 + .4 * Atem + 1.1 * Miss(S).Busen), R * .75 - Oben * .85 + Vorn * .15, R * -.90 + Oben * .34 - Vorn * .06, Oben * .85 + R * .45 + Vorn * .10, M); Finger(S, Re, .14, .10, M);
		const Leib Fest = Miss(S); for (int I = 0; I < 5; ++I) { /* Auf dem Weg dorthin kippt die Hand nach aussen, bis kein Finger in der Jacke steckt */ double Tief = .5; V Dort = S.Ort(Mittel2); for (const EKnochen K : {Zeige2, Mittel2, Ring2, Klein2}) if (const double D = Fest.Tiefe(S.Ort(K)); D < Tief) { Tief = D; Dort = S.Ort(K); } if (Tief >= .5) break; const V Arm0 = Dort - S.Ort(Hand); const double Weit = std::max(4., Lang(Arm0)); S.Drehe(Hand, Um(Eins(Kreuz(Arm0, Vorn)), std::min(.25, (.7 - Tief) / Weit))); }
	}
	if (const double M = G(Hutgruss) * FreiR * Frei; M > 0) { Arm1(Re, Kopfraum({-13.5, 19.5, 7.5}), R * .9 - Oben * .7, R * -.75 - Vorn * .42 + Oben * .30, Oben * -.6 - Vorn * .7 - R * .1, M); Finger(S, Re, .36, .20, M); }
	if (const double M = G(Manschette) * FreiR * Frei; M > 0)
	{	// Die linke Hand haengt locker nach unten, die rechte zupft oben am Aermel. So liegen die Finger nie hinter dem anderen Handgelenk.
		Arm1(Li, Am(2., 27., -31.), R * -.8 - Oben, R * .55 - Oben * .75 + Vorn * .30, R * .75 + Oben * .55, M); Finger(S, Li, .50, .62, M);
		const V L = S.Ort(HandL); Arm1(Re, L + R * 11. + Vorn * 5. + Oben * (8. + .6 * Takt), R * .8 - Oben, R * -.80 - Oben * .52 - Vorn * .22, Oben * .55 - R * .5 - Vorn * .6, M); Finger(S, Re, .62, .52, M);
	}
	if (const double M = G(Gefaltet) * FreiR * Frei; M > 0)
	{
		Arm1(Li, Am(-7., 18., -43.), R * -.9 - Vorn * .4, R * .70 - Oben * .68 + Vorn * .12, Oben * .62 + R * .7 + Vorn * .1, M); Finger(S, Li, .42, .40, M);
		const V L = S.Ort(HandL); Arm1(Re, L + R * 13.5 + Vorn * 3.2 + Oben * 1.5, R * .9 - Vorn * .4, R * -.72 - Oben * .66 + Vorn * .10, Oben * .62 - R * .7 + Vorn * .1, M); Finger(S, Re, .50, .46, M);
	}

	// Hut: von seinem Platz auf dem Kopf im Bogen vor den Bauch
	const Q Kopf1 = S.Seit(Kopf), Setz = Um(Vorn, -.05) * Um(R, -.13); const FHutlage Oben1{Kopfraum(Sitz.Ort), Kopf1 * Setz};
	E.Hut = Oben1;
	if (H > 0)
	{	/* Eine Bewegung aus dem ganzen Arm, eins nach dem anderen: Schulter, Ellbogen, Hand, Finger.
		   Die Hand kommt locker von vorn unten und haengt dabei, klappt vor der Krempe nach hinten, fasst zu, rollt mit dem Hut nach vorn und sinkt im Bogen vor den Bauch. Danach federt das Gelenk aus. */
		const double X = A.Hut, Schluss = std::clamp((X - .20) / .15, 0., 1.), Ballen = Lang(S.Ort(MittelL1) - S.Ort(HandL)), Heran = Weich((X - .05) / .21), Hebt = Weich(Trag / .36), Trag2 = std::clamp((Trag - .20) / .80, 0., 1.), Dreh1 = Weich((Trag - .34) / .60); // erst gerade nach oben vom Kopf, dann nach vorn
		S.Drehe(SchluesselL, Um(Vorn, -.17 * Huegel(X, 0., .16, .80)) * Um(Oben, .10 * Huegel(X, 0., .20, .85)));
		const FKrempgriff K = Krempgriff(Oben1, Ballen, KopfKipp, KopfSchraeg, KopfRoll); const V T0 = Quer(K.T, K.F);
		// Wohin die Hand geht: ueber den Kopf hinaus, zur Seite und vor den Bauch
		const V P0 = K.Gelenk, P1 = P0 + Oben * 13. + Vorn * 9. - R * 3., P2 = Am(-33., 39., -6.), P3 = Am(-21., 27., -33. + .25 * Atem); const double T = Weich(Trag2), U = 1 - T;
		const V Ort = P0 * (U * U * U) + P1 * (3 * U * U * T) + P2 * (3 * U * T * T) + P3 * (T * T * T) + (Oben * 17. + Vorn * 1.5) * (Hebt * (1 - Weich((Trag - .45) / .5))) + (Eins(V{K.Gelenk.X - Oben1.Ort.X, K.Gelenk.Y - Oben1.Ort.Y, 0}) * 9. - Oben * 13.) * (1 - Heran);
		const V F1 = Eins(R * .84 + Vorn * .50 - Oben * .22), T1 = Quer(Oben * .92 + Vorn * .38, F1); const Q Weg = Anteil(Paar(K.F, T0, F1, T1), Dreh1); V Fh = Dreh(Weg, K.F); const V Th = Dreh(Weg, T0);
		Fh = Geknickt(Fh, Th, .70 * Huegel(X, 0., .13, .26) - .55 * Huegel(X, .13, .235, .335) + .46 * Huegel(Trag, .24, .40, .64) - .56 * Huegel(Trag, .40, .67, .92) + .26 * Huegel(Trag, .72, .90, 1.) + Weich((Trag - .85) / .15) * (.13 * std::sin(Zeit * .83) + .07 * std::sin(Zeit * 1.37 + .8)));
		// Der Ellbogen bleibt erst unten am Koerper, die Hand geht vor der Brust hoch, erst zum Schluss hebt er sich nach vorn aussen
		ArmZu(S, Li, Ort, Misch(Misch(R * -.2 - Oben - Vorn * .2, R * -.6 - Oben * .9 + Vorn * .35, Heran), R * -.85 - Oben * .7 - Vorn * .4, Trag), Fh, Th, Greif);
		// Der Hut haengt fest an der Hand, so wie sie ihn auf dem Kopf gefasst hat. Er schwebt nie daneben.
		const double Fest = Weich(Trag / .12); const V F2 = Eins(S.Ort(MittelL1) - S.Ort(HandL)); const Q Mit = Anteil(Paar(K.F, T0, F2, Quer(S.Ort(ZeigeL1) - S.Ort(KleinL1), F2)), Fest);
		E.Hut.Ort = K.Gelenk + (S.Ort(HandL) - K.Gelenk) * Fest + Dreh(Mit, Oben1.Ort - K.Gelenk); E.Hut.Lage = Mit * Oben1.Lage;
		Finger(S, Li, .30, .22, Greif); KrempeFassen(S, Li, E.Hut.Ort, E.Hut.Lage, Schluss, Weich((X - .10) / .12), std::sin(Zeit * 2.1)); // unterwegs ist die Hand locker, erst vor dem Hut oeffnet sie sich
	}
	if (A.Sitz > 0) AmTisch(S, A, Oben1, Zeit, E);
	if (A.Droh > 0)
	{	// Unter das linke Revers, heraus und tief vor den Bauch. Der Lauf zeigt nach links auf den Nachbarn, die Hand bleibt nah am Koerper, damit es sonst keiner im Saal sieht
		const double W = A.Droh, Rein = Weich(W / .24), Raus = Weich((W - .30) / .70), Ballen = Lang(S.Ort(Mittel1) - S.Ort(Hand)) + .5, Ruhe = .012 * std::sin(Zeit * 1.45 + Samen * 5);
		const V Tasche = Am(3.5, 19.5, -19.), Vorm = Am(17., 27.5, -22.), Tief1 = Am(17.5, 24.5, -29.5 + .3 * std::sin(Zeit * 1.45)); const double U1 = 1 - Raus; const V Ziel = Tasche * (U1 * U1) + Vorm * (2 * Raus * U1) + Tief1 * (Raus * Raus);
		const V F0 = Eins(R * -.93 - Vorn * .22 + Oben * .06), F1 = Eins(R * -.90 + Vorn * (.30 + Ruhe) + Oben * (.10 + Ruhe)), F = Eins(Misch(F0, F1, Raus) + Vorn * (.8 * Raus * U1)), T = Quer(Oben + R * .10 * U1, F);
		ArmZu(S, Re, Ziel, Misch(R * .95 - Oben * .55 + Vorn * .25, R * .85 - Oben * .75 - Vorn * .35, Raus), F, T, Rein); Finger(S, Re, .20 + .52 * Weich((W - .22) / .08), .16 + .10 * U1, Rein);
		if (W > .42) { const V Fw = Eins(S.Ort(Mittel1) - S.Ort(Hand)), Tw = Quer(S.Ort(Zeige1) - S.Ort(Klein1), Fw), Nw = Kreuz(Fw, Tw), Lauf1 = Eins(Fw + Tw * .12), Hoch = Quer(Tw, Lauf1); E.Pistole.Vorn = Lauf1; E.Pistole.Oben = Hoch; E.Pistole.Ort = S.Ort(Hand) + Lauf1 * (Ballen - .8) + Nw * 2.9 + Hoch * 1.9; /* die Hand sitzt hoch am Griff */ E.bWaffeDa = true; }
	}
	return E;
}
}
