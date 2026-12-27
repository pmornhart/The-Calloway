// Lage der Stadt. Port Halden ist ein echtes Netz aus krummen Straßen (CallowayNetz.h). Felder sind nur noch Nummern: Jedes Feld mit Ort, Laden, Wohnung oder Club
// hat eine Adresse und damit ein eigenes, gerades Stück Plan weit außerhalb der Karte (ab kFern), das starr an seine Straße gelegt wird. Alle anderen Planpunkte sind
// schon echte Meter in der Stadt. Dazu Küste, See und Piers. Ohne Unreal, geprüft in Tests/stadtbild_test.cpp und Tests/netz_test.cpp.
#pragma once
#include "CallowayCore.h"

namespace calloway
{
/** Stelle in der Stadt: Ort in Metern, Drehung in Grad, Massstab (immer 1). */
struct FLage { FPoint Ort; float Dreh = 0.f, Mass = 1.f; };
/** Punkt auf dem Plan einer Adresse oder in der Stadt nach echten Metern. Im Plan einer Adresse liegt die Strasse bei -Y, die Vorderkante des Grundstuecks bei kVorn. */
FLage Lage(FPoint Plan);
inline FLage Biegung(FPoint Plan) { return Lage(Plan); }
constexpr float kVorn = -30.f;
/** Liegt der Planpunkt im Stueck einer Adresse? */
inline bool Fern(FPoint Plan) { return Plan.X > kFern * .5f; }
/** Echte Meter auf den Plan: auf dem Grundstueck einer Adresse (und bis sechs Meter davor) deren Stueck, sonst unveraendert. */
FPoint Plan(FPoint Welt);
/** Auch jedes gewoehnliche Haus (netz::Haeuser) hat sein eigenes gerades Stueck Plan: Mitte der Grundflaeche, Vorderseite bei -Y. */
constexpr float kHausfern = 12000.f, kHausplatz = 80.f; constexpr int kHausreihe = 50;
FPoint Hausmitte(int Nummer);
/** Hat dieses Feld eine Adresse? */
bool Steht(int CellX, int CellY);
/** Echte Meter bis zur Stadt, darin 0. */
float Stadtweit(FPoint Welt);
/** Weg aus Route in echten Metern. Route liefert ihn schon fein genug. */
std::vector<FPoint> GebogenerWeg(const std::vector<FPoint>& Weg);

/** Ufer der Insel, Punkt fuer Punkt im Uhrzeigersinn: Aussen am Wasser, Innen sechs Meter dahinter. bKai: Mauer an der Stadt, sonst Strand oder Fels. */
struct FUfer { FPoint Innen, Aussen; bool bKai = false; };
const std::vector<FUfer>& Ufer();
/** Uferlinie: die Aussenpunkte, geschlossen. Das Wasser faengt dahinter an. */
const std::vector<FPoint>& Kueste();
/** Der Haldensee in den Bergen. */
const std::vector<FPoint>& See();
bool AnLand(FPoint Welt);
/** Meter bis zum Wasser, auf See negativ. */
float Uferweit(FPoint Welt);
/** Pier: Fuss und Kopf, Breite in Metern. */
struct FPier { FPoint Fuss, Kopf; float Breite; };
const std::vector<FPier>& Piers();

/** Baum, in Metern. */
struct FBaum { float X, Y, Gross; };
/** Baeume auf dem Friedhof, ab Mitte des Feldes. */
std::vector<FBaum> Baeume(int CellX, int CellY);
/** Der Nordfriedhof ist eine Wiese statt eines Hauses: vorn zur Strasse offen, hinten die Kapelle, rechts der Blumenladen. */
bool Friedhof(int CellX, int CellY);
/** Grabstein in Metern ab Blockmitte. Art: 0 rund, 1 Kreuz, 2 Stele. Dreh ist die leichte Schieflage in Grad. Nummer 0 ist das neue Grab, davor steht die Bank. */
struct FGrab { float X, Y, Dreh, Gross; int Art; };
const std::vector<FGrab>& Graeber();
/** Zu Fuss von A nach B am Friedhof vorbei, in Metern ab Blockmitte: Liegt der Zaun dazwischen, geht es durch das Tor. Sonst kommt B zurueck. */
FPoint FriedhofWeg(FPoint A, FPoint B);
/** Lucians eigener Stein, rechts neben dem seines Lehrers. Steht erst nach der Vorgeschichte da. */
FGrab EigenesGrab();
/** Feste Sitzbank: Mitte in Metern auf dem geraden Plan und Blickrichtung in Grad. */
struct FSitzbank { FPoint Ort; float Blick; };
/** Die Bank, die an jedem Ort immer schon dasteht: auf dem Gehweg neben der Tuer, am Friedhof innen direkt vor dem neuen Grab. */
FSitzbank Bank(int Ort);
/** Wo ein Schritt wirklich stattfindet. Meist vor der Tuer, zum Hinsetzen an der Bank und auf dem Friedhof am Grab statt vorn an der Strasse. */
FPoint Treffpunkt(int Ort, EStep Schritt);
/** Vor der Haustuer in der Mitte der Front, gut einen Schritt vor der Wand. Doorstep liegt viel weiter vorn am Gehweg. */
FPoint Haustuer(int Ort);
/** Grundflaeche des Hauses einer Adresse in Zentimetern ab Mitte des Feldes, aus der Tabelle in Tools/stadt_bauen.py. Hoch ist die uebliche Wandhoehe an dieser Stelle. */
struct FOrtshaus { float Y, W, D, H; };
FOrtshaus Feldhaus(int CellX, int CellY, float Hoch);
/** Haustuer eines Feldes: Mitte der Vorderwand. */
FPoint Vordertuer(int CellX, int CellY);
FOrtshaus Ortshaus(const char* Ort, float Hoch);
}
