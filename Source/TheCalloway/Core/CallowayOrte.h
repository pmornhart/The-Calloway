// Eigene Haeuser: jeder Ort, jeder Laden und jeder Club hat sein eigenes Haus mit eigenem Inneren. Gebaut in Tools/orte_bauen.py (Beschreibungen in Tools/orte/*.py),
// die Tabelle steht in OrteData.inl. Alles in Zentimetern ab der Mitte der Haustuer an der Vorderwand: X laengs der Hauswand, Y ins Haus hinein, die Strasse liegt bei -Y.
// Ohne Unreal, geprueft in Tests/orte_test.cpp.
#pragma once
#include "CallowayCore.h"
#include "CallowayLaden.h"
#include <string>
#include <vector>

namespace calloway::orte
{
using laden::FKasten; using laden::FOrt;
/** Ein Stueck einer der grossen Tabellen. */
template <typename T> struct TStueck { const T* P = nullptr; int N = 0; const T* begin() const { return P; } const T* end() const { return P + N; } const T& operator[](int I) const { return P[I]; } };
/** Boden, auf dem man laufen kann. H 0: Durchgang zwischen zwei Raeumen. bDach: darueber ist eine Decke. */
struct FFlur { float X0, X1, Y0, Y1, H; bool bDach; };
/** Tuerfluegel: Angel, Breite, Drehung im geschlossenen Zustand. Spiegel 1: der zweite Fluegel. */
struct FTuer { float X, Y, Breit, Dreh; bool bSchiebt; int Spiegel; };
struct FMoebel { int Modell; float X, Y, Z, Dreh, Gross; bool bAussen; };
/** Farbe: Nummer in Tools/orte_ausgeben.py (warm, gold, weiss, kalt, rot, blau, gruen, pink, lila, tuerkis, orange). Kraft 1 reicht fuer 13 Quadratmeter. */
struct FLampe { float X, Y, Z; int Farbe; float Kraft, Weit; bool bAussen; };
enum class ETut { Steht, Redet, Raucht, Putzt, Tippt, Spielt, Tanzt, Schreibt, Schaut, Arbeitet, Singt, Bedient, Trinkt, Boxt, Jongliert };
struct FMensch { float X, Y, Z, Blick; int Tut; bool bPersonal; };
struct FSitz { float X, Y, H, Blick; bool bGast; };
enum class EArt { Sitzen, Trinken, Ansehen, Hoeren, Buero, Schlafzimmer }; // die letzten zwei sind Tueren in Lucians eigene Zimmer
/** Kleine Sache zum Tun: Text ist der Hinweis, Sagt der Untertitel danach. Bringt nie einen Vorteil. */
struct FTun { float X, Y, H, Blick; int Art; bool bSitzt; const char* Text; const char* Sagt; };
/** Tuer in Lucians Buero oder Schlafzimmer. Geht erst, wenn der Reiher ihm gehoert. */
inline bool EigeneTuer(const FTun& T) { return T.Art >= static_cast<int>(EArt::Buero); }
struct FWare { float X, Y, Z, Blick, Neig; };
struct FStelle { float X, Y, Blick; };
struct FHaus
{
	const char* Id; float Breit, Tief, Vor, Hoch; bool bBegehbar; const char* Grund; const char* Klang; bool bDunkel, bTheke; FStelle Kunde, Wirt; FKasten Theke;
	TStueck<FKasten> Huelle, Hind; TStueck<FFlur> Flur; TStueck<FTuer> Tueren; TStueck<FMoebel> Moebel; TStueck<FLampe> Lampen; TStueck<FMensch> Leute; TStueck<FSitz> Sitze; TStueck<FTun> Tun; TStueck<FWare> Waren; int Regal; // die ersten Regal Waren stehen in Regalen, der Rest auf der Theke
};
const std::vector<FHaus>& Haeuser();
const char* Modell(int Nummer);
/** Haus mit diesem Namen: Ort, Laden mit eigenem Haus oder Club. nullptr: gibt es nicht. */
const FHaus* Finde(const std::string& Id);
/** Haus auf diesem Feld der Karte. */
const FHaus* AufFeld(int CellX, int CellY);
/** Haus, in dem dieser Laden steckt. */
const FHaus* HausVon(const FShop& S);
/** Mitte der Haustuer auf dem Plan in Metern. */
FPoint Tuerpunkt(const FHaus& H, int CellX, int CellY);
/** Boden dieses Hauses ueber der Strasse, in Zentimetern. */
float Bodenhoehe(const FHaus& H);

/** Steht jemand im Haus? Luft: so weit muss er hinter der Vorderwand sein. */
bool Drin(const FHaus& H, FOrt P, float Luft = 0.f);
/** Liegt der Punkt unter einer Decke? */
bool UnterDach(const FHaus& H, FOrt P);
/** Haltung: Hier passt ein Mensch hin, ohne in einer Wand oder einem Moebel zu stecken. */
bool Frei(const FHaus& H, FOrt P, float Radius = laden::kMensch);
/** Beruehrt ein Kreis um P diesen Kasten, soweit er in Koerperhoehe steht? */
bool Stoesst(const FKasten& K, FOrt P, float Radius);
/** An der Theke, dort wo der Kunde steht. */
bool AnTheke(const FHaus& H, FOrt P);
/** Waren dieses Ladens in seinem eigenen Haus. */
std::vector<laden::FPlatz> Plaetze(const FHaus& H, const FShop& S);

/** Wege durch das Haus und den Platz davor, im Raster von 25 cm. */
class FWege;
/** Zu Fuss vor einen Sitz: Punkte im Haus, der letzte ist dort, wo spaeter die Fuesse stehen. Nie durch die Lehne. Leer: kein Weg. */
std::vector<FOrt> ZumSitz(const FHaus& H, const FTun& T, FOrt Von);
/** So weit vor der Mitte des Sitzes steht, wer sich setzt, und so weit davor ist die Mitte der sitzenden Figur. */
constexpr float kVorSitz = 39.f, kImSitz = 18.f;
class FWege
{
public:
	explicit FWege(const FHaus& In);
	/** Naechster Punkt auf dem Weg von Von nach Nach, hoechstens zwei Meter weit und in gerader Linie frei. Ohne Weg kommt Nach zurueck. */
	FOrt Schritt(FOrt Von, FOrt Nach);
	/** Kommt man zu Fuss hin? Nah: so viel darf fehlen, zum Beispiel vor einem Stuhl. */
	bool Kommt(FOrt Von, FOrt Nach, float Nah = 30.f);
	bool Offen(FOrt P) const { const int I = Zelle(P); return I >= 0 && Frei0[static_cast<size_t>(I)]; }
	static constexpr float kRaster = 25.f;
	int NX = 0, NY = 0; std::vector<char> Frei0; std::vector<int> Weit;
	FOrt Ort(int I) const { return {X0 + kRaster * static_cast<float>(I % NX), Y0 + kRaster * static_cast<float>(I / NX)}; }
	int Zelle(FOrt P) const;
private:
	float X0 = 0.f, Y0 = 0.f; int Ziel = -1;
	int Naechste(FOrt P, float Such) const;
	void Fuelle(int Von);
	bool Gerade(FOrt A, FOrt B) const;
};
}
