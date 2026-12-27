// Port Halden als ein einziges Straßennetz: Knoten, krumme Straßen, Blöcke dazwischen, Häuser entlang der Straßen und die Adressen der Orte.
// Erzeugt von Tools/stadt_bauen.py nach NetzData.inl, hier nur gelesen. Meter in der echten Stadt, ohne Unreal, geprüft in Tests/netz_test.cpp.
#pragma once
#include "CallowayCore.h"
#include "CallowayStadtbild.h"

namespace calloway::netz
{
enum class EKlasse : unsigned char { Gasse, Treppe, Neben, Werk, Strasse, Kai, Allee, Boulevard };
/** Halb: halbe Fahrbahn, Weg: Breite des Gehwegs, Rang: 0 Treppe bis 5 Boulevard. */
struct FStrasse { int A, B; EKlasse Klasse; float Halb, Weg; int Rang; const char* Name; std::vector<FPoint> P; std::vector<float> S; float Lang() const { return S.back(); } };
struct FKnoten { FPoint P; std::vector<int> Arme; };
const std::vector<FKnoten>& Knoten();
const std::vector<FStrasse>& Strassen();
/** Ort und Richtung (Einheitsvektor von A nach B) auf der Mitte. */
struct FStelle { FPoint P, V; };
FStelle Bei(const FStrasse& G, float S);
/** Naechste Strasse, bis Weit Meter. Q: seitlich, rechts positiv. */
struct FNah { int Strasse = -1; float S = 0.f, Q = 0.f, Weit = 1.e9f; };
FNah Nah(FPoint P, float Weit = 400.f, bool bAuto = false);
enum class EBlockart : unsigned char { Bau, Park, Platz, Rondell, Rand };
struct FBlock { int Bezirk; EBlockart Art; std::vector<std::vector<FPoint>> Ringe; };
const std::vector<FBlock>& Bloecke();
/** Mitte der Grundflaeche, Vorderseite (-Y im Haus) zur Strasse. bHinten: steht im Hof. */
struct FHaus { FPoint Ort; float Dreh, W, D, H; int Bezirk; bool bHinten; };
const std::vector<FHaus>& Haeuser();
/** Grundstueck eines Ortes, Ladens, Clubs oder einer Wohnung. Front: Mitte der geraden Vorderkante am Gehweg, dahinter der Vorplatz, dann das Haus. */
struct FAdresse { int CX, CY; FPoint Front; float Dreh, Breite, Tiefe, Vorplatz; bool bFrei; };
const std::vector<FAdresse>& Adressen();
const FAdresse* Adresse(int CellX, int CellY);
struct FBaumstelle { FPoint P; float Gross; };
const std::vector<FBaumstelle>& Baeume();
/** Was an den Kais des Hafens herumsteht. Art: 0 bis 2 Container (rot, blau, gruen), Lagen: wie viele uebereinander, 3 Kisten, 4 Poller, 5 Kutter (Mitte auf dem Wasser), 6 Bank. Dreh in Grad, laengs X. */
struct FHafengut { FPoint P; float Dreh; int Art, Lagen; float Lang, Breit; };
const std::vector<FHafengut>& Hafengut();
/** Was auf freien Flaechen in Hoefen, Gaerten, Parks und auf Plaetzen steht (Tools/stadt/fuellung.py). Mitte, Dreh in Grad, laengs X. */
enum class EFuellung { Spielplatz, Bolzplatz, Kleingarten, Teich, Parkplatz, Marktstand, Pavillon, Beet, Pool };
constexpr int kFuellungen = 9;
struct FFuellung { FPoint P; float Dreh; EFuellung Art; float Lang, Breit; };
const std::vector<FFuellung>& Fuellungen();
struct FParkweg { float Halb; std::vector<FPoint> P; };
const std::vector<FParkweg>& Parkwege();
/** Geschlossene Raender: Kanaele (Loecher sind eigene Ringe) und das Gleisfeld. */
const std::vector<std::vector<FPoint>>& Kanaele();
const std::vector<FPoint>& Gleise();
/** Schienen im Gleisfeld: gerade Stuecke von rund 4 Metern, die der Kurve des Feldes folgen. bSchiene false: Schotterstreifen fuer Masten und Signale. */
constexpr float kGleisStueck = 4.f, kGleisAbstand = 4.6f, kWagenLang = 18.f;
struct FGleisstueck { FPoint P; float Dreh, Lang; bool bEnde, bSchiene; };
const std::vector<FGleisstueck>& Gleisstuecke();
/** Was auf dem Gleisfeld steht. Mitte auf dem Gleis, laengs X. */
enum class EBahngut { Reisewagen, Flachwagen, Fahrmast, Lichtmast, Signal, Prellbock };
struct FBahngut { FPoint P; float Dreh; EBahngut Art; int Farbe; };
const std::vector<FBahngut>& Bahngut();
const std::vector<FPoint>& Kueste();
/** Boden als fertige Dreiecke (je drei Nummern). Platte: alles unter der Stadt auf Hoehe 0, am Wasser abgeschnitten. Belag: je Block zwei Stuecke, Gehweg und Rasen, eine Bordsteinhoehe darueber. */
struct FBoden { std::vector<FPoint> P; std::vector<int> Ecken; };
const FBoden& Platte();
const std::vector<FBoden>& Belag();
/** Liegt hier die Platte? Liegt hier ein Block mit Gehweg oder Rasen? */
bool AufPlatte(FPoint P);
bool AufBelag(FPoint P);
constexpr float kBordstein = .16f;
/** Parkende Wagen: Meter von der Strassenmitte. 0: hier parkt niemand. */
float Parkreihe(const FStrasse& G);
/** Liegt hier eine Fahrbahn, auf hoechstens Rand Meter genau? */
bool AufFahrbahn(FPoint P, float Rand);
/** Strassenlaternen: Fuss und Richtung zur Fahrbahn. Immer auf dem Gehweg, nie auf einer Kreuzung oder einer Querstrasse. */
struct FLaternenplatz { FPoint P, Hin; int Strasse; };
const std::vector<FLaternenplatz>& Laternenplaetze();
bool Kai(int KuestenPunkt);
bool ImKanal(FPoint P);
/** Meter bis zur Stadt (Strassen, Bloecke), darin 0. Ab 200 Metern grob. */
float Stadtweit(FPoint P);
/** Bezirk an dieser Stelle der Stadt, -1 weiter als etwa 80 Meter draussen. */
int Bezirk(FPoint P);
/** Kuerzester Weg auf den Strassen von Punkt zu Punkt, in echten Metern. Treppen nur, wenn es nicht anders geht. */
struct FWeg { std::vector<FPoint> P; float Meter = 0.f; };
FWeg Weg(FPoint Von, FPoint Nach);
/** Haus aus Bauteilen wie frueher, in cm und schon in der echten Stadt. */
std::vector<FTeil> Bauteile(const FHaus& H, int Nummer);
/** Haus eines Ortes nach Kennung. */
FHaus Ortshaus(const FAdresse& A);
/** Fester Boden unter Grundstuecken, die ueber den Rand der Platte ragen: liegt einen Zentimeter unter ihr, damit vor keiner Tuer eine Stufe ins Gras geht. */
const std::vector<FTeil>& Sockel();
bool Umschlossen(const std::vector<FPoint>& Ring, FPoint P);
/** Kann man hier stehen: auf der Platte oder dem Land, nicht im Kanal und in keinem Haus, Rand Meter Abstand. */
bool Frei(FPoint P, float Rand);
/** Naechste freie Stelle, hoechstens Weit Meter weiter. Sonst der Punkt selbst. */
FPoint Freistelle(FPoint P, float Rand = .8f, float Weit = 24.f);
}
