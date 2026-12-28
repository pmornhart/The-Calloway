// Szenen der Geschichte im echten Haus: sucht im begehbaren Haus eines Ortes den Platz fuer das Gespraech und legt das Zimmer darum herum. Ohne Unreal, geprueft in Tests/raum_test.cpp.
// Das Zimmer zaehlt wie in CallowayRaum.h ab der Mitte zwischen den beiden, die reden: der andere bei -X, Lucian bei +X. Das Haus steht gedreht und verschoben darin.
#pragma once
#include "CallowayOrte.h"
#include "CallowayRaum.h"

namespace calloway::hausraum
{
using raum::FPlatz; using raum::EHalt; using laden::FKasten; using laden::FOrt;
struct FPlan
{
	const orte::FHaus* Haus = nullptr; FOrt Mitte; int Dreh = 0; // Dreh: Vierteldrehungen des Hauses im Zimmer
	bool bTisch = false;    // mit Tisch: Die Szene stellt ihren eigenen hin, auch dort, wo das Haus schon einen hat (Weg)
	bool bTheke = false;    // der andere steht hinter seiner Theke
	bool bReihe = false;    // nebeneinander in einer Sitzreihe, vor ihnen die Buehne
	float X0 = 0, X1 = 0, Y0 = 0, Y1 = 0, Hoch = 0; FOrt Tuer, Davor; float TuerBlick = 0; // Blick beim Hereinkommen
	FPlatz Andere, Lucian, Sitz; std::vector<FPlatz> Gaeste; std::vector<FKasten> Moebel;
	FOrt Rein(FOrt P) const;   // Haus -> Zimmer
	FOrt Raus(FOrt P) const;   // Zimmer -> Haus
	float Winkel(float Grad) const { return std::remainder(Grad + 90.f * static_cast<float>(Dreh), 360.f); }
	FKasten Rein(const FKasten& K) const;
	/** Moebel des Hauses, das dem Tisch der Szene Platz macht. Z: Hoehe, in der es steht. */
	bool Weicht(FOrt ImHaus, float Z) const { return bTisch && Z < 170.f && raum::Weite(ImHaus, Mitte) < 128.f; }
	explicit operator bool() const { return Haus != nullptr; }
};
/** Art wie in szene::FRaum: 0 er sitzt schon, 1 er steht am Tisch, 2 kein Tisch, 3 nebeneinander in einer Sitzreihe. bWirt: die Person gehoert hinter die Theke. */
FPlan Plan(const orte::FHaus& H, int Art, bool bWirt = false);

// ---------------------------------------------------------------- Dieselben Fragen wie in CallowayRaum.h
// Name "haus:<Kennung>" oder "wirt:<Kennung>" meint ein echtes Haus, alles andere die gebauten Zimmer. Was hier nicht steht, kommt aus raum.
using namespace raum;
/** Plan zu diesem Namen, nullptr: gebautes Zimmer. Einmal gerechnet, dann gemerkt. */
const FPlan* Zu(const std::string& Name, int Art);
inline bool ImHaus(const std::string& Name) { return Name.size() > 5 && Name[4] == ':'; }
FPlatz Gastgeber(const std::string& Name, int Art);
FPlatz Lucian(const std::string& Name, int Art);
FPlatz Sitzplatz(const std::string& Name, int Art);
std::vector<FPlatz> Gaeste(const std::string& Name, int Art);
std::vector<FKasten> Hindernisse(const std::string& Name, int Art, bool bStufen = false);
std::vector<FKasten> Huelle(const std::string& Name);
std::vector<FKasten> Hohes(const std::string& Name);
/** Wo steht, wer hereinkommt, und wohin er schaut. */
FPlatz Eingang(const std::string& Name);
bool AnTuer(const std::string& Name, FOrt P, float Weit = 100.f);
bool InTuer(const std::string& Name, FOrt P);
/** Tuer hinauf ins Schlafzimmer oder ins Buero, und wo steht, wer dort herauskommt. Nur im Blauen Reiher. */
bool AnTreppe(const std::string& Name, FOrt P);
bool AnBuero(const std::string& Name, FOrt P);
FPlatz VorTreppe(const std::string& Name, bool bBuero = false);
/** Leute, die zum Haus gehoeren: Personal und Gaeste auf freien Plaetzen. */
std::vector<FPlatz> Hausleute(const std::string& Name, int Art, int Hoechstens);
/** Richtung zur Tuer hinaus. */
FOrt Hinaus(const std::string& Name);
FOrt Tuer(const std::string& Name);
std::vector<FOrt> Weg(const std::string& Name, const std::vector<FKasten>& K, FOrt Von, FOrt Nach);
/** Platz fuer den Dritten im Gespraech zwischen A und B: neben beiden, moeglichst auf der gewuenschten Seite (Seite 1: links von A nach B gesehen, -1: rechts). false: kein Platz. K ohne ihn selbst. */
bool Daneben(const std::string& Name, const std::vector<FKasten>& K, FOrt A, FOrt B, float Seite, FOrt Von, FOrt& Hin);
FOrt Davor(const std::string& Name, const std::vector<FKasten>& K, const FPlatz& P, FOrt Von);
bool Sichtbar(const std::vector<FKasten>& Hoch, const std::string& Name, FPunkt P, float Rand = kLinse);
FPunkt Halte(const std::vector<FKasten>& Hoch, const std::string& Name, FPunkt P);
FArm Arm(const std::vector<FKasten>& Hohes, const std::string& Name, FPunkt Ich, float Blick, float Neig, float Wunsch, float Seite, float Hoeher);
/** Name des Zimmers fuer diesen Ort: das echte Haus, wenn es begehbar ist und Platz fuer die Szene hat, sonst leer. Wer: die Hauptperson. */
std::string Fuer(const std::string& Ort, const std::string& Wer, int Art);
}
