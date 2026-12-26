// Lage der Stadt: Der Spielkern rechnet weiter auf einem geraden Plan (Felder, Strassen, Wege, Fahrzeiten). Gebaut und gezeichnet wird
// die Stadt gebogen. Die Biegung ist winkeltreu, deshalb kreuzen sich alle Strassen im rechten Winkel und Haeuser passen auf ihre Bloecke.
// Dazu Kueste, Piers, Parks und die Form der Haeuserbloecke. Ohne Unreal, geprueft in Tests/stadtbild_test.cpp.
#pragma once
#include "CallowayCore.h"

namespace calloway
{
// Biegung(z) = z + Summe C[k] * z^(k+2) / (k+2), z = x + iy in Kilometern. calloway_shader.py liest diese Zahlen aus dieser Datei.
constexpr int kBogen = 5;
constexpr float kBogenRe[kBogen] = {-0.0812f, -0.0136f, -0.0157f, -0.0058f, -0.0066f};
constexpr float kBogenIm[kBogen] = {-0.1753f, 0.0609f, 0.0284f, 0.0018f, -0.0079f};

/** Stelle in der gebogenen Stadt: Ort in Metern, Drehung in Grad, oertlicher Massstab. */
struct FLage { FPoint Ort; float Dreh = 0.f, Mass = 1.f; };
/** Stufenlos gebogen, fuer Strassen und Kueste. */
FLage Biegung(FPoint Plan);
/** Wie Biegung, aber alles auf einem Block bleibt starr und gerade, damit Waende, Fenster und Schilder genau zusammenpassen. */
FLage Lage(FPoint Plan);
/** Zurueck auf den geraden Plan. */
FPoint Plan(FPoint Welt);
/** Weg aus Route, Punkt fuer Punkt gebogen und fein genug, dass er in der Strasse bleibt. */
std::vector<FPoint> GebogenerWeg(const std::vector<FPoint>& Weg);

/** Uferstreifen zwischen Stadtrand und Wasser, Punkt fuer Punkt im Uhrzeigersinn: Innen am Rand der aeussersten Strasse, Aussen am Wasser.
    Wo Platz ist, liegt dazwischen eine Wiese von Wiese0 bis Wiese1 (bWiese). Alles gebogen, in Metern. */
struct FUfer { FPoint Innen, Aussen, Wiese0, Wiese1; bool bWiese = false; };
const std::vector<FUfer>& Ufer();
/** Uferlinie: die Aussenpunkte, geschlossen. Das Wasser faengt dahinter an. */
const std::vector<FPoint>& Kueste();
bool AnLand(FPoint Welt);
/** Pier: Fuss und Kopf auf dem geraden Plan, Breite in Metern. */
struct FPier { FPoint Fuss, Kopf; float Breite; };
const std::vector<FPier>& Piers();

/** Form eines gewoehnlichen Haeuserblocks. Vier Haeuser wie frueher, zusammengelegte Zeilen oder ein Park. */
enum class EBlock : unsigned char { Vier, Quer, Laengs, Sued, Nord, West, Ost, Park };
/** Bloecke mit Ort, Laden, Wohnung oder Club bleiben immer Vier. */
EBlock Block(int CellX, int CellY);
/** Haus Nummer I (0 bis 3) auf seinem Block: Mitte und Zuschlag zur Groesse in Zentimetern. bDa: steht es fuer sich oder steckt es im Nachbarn. */
struct FGrund { float X = 0, Y = 0, MehrW = 0, MehrD = 0; bool bDa = true; };
FGrund Grund(EBlock B, int I);
/** Baeume im Park, in Metern ab Blockmitte. */
struct FBaum { float X, Y, Gross; };
/** Baeume am Ufer, gebogene Lage in Metern. */
const std::vector<FBaum>& Uferbaeume();
/** Nachbar eines Parks auf Seite S (0 Osten, 1 Sueden, 2 Westen, 3 Norden) auch Park? Dann saeumen Rasen und Baeume die Strasse dazwischen. */
bool Gruenseite(int CellX, int CellY, int S);
constexpr float kSaum = 3.6f;
std::vector<FBaum> Baeume(int CellX, int CellY);
/** Der Nordfriedhof ist eine Wiese statt eines Hauses: vorn zur Strasse offen, hinten die Kapelle, rechts der Blumenladen. */
bool Friedhof(int CellX, int CellY);
/** Grabstein in Metern ab Blockmitte. Art: 0 rund, 1 Kreuz, 2 Stele. Dreh ist die leichte Schieflage in Grad. Nummer 0 ist das neue Grab, davor steht die Bank. */
struct FGrab { float X, Y, Dreh, Gross; int Art; };
const std::vector<FGrab>& Graeber();
/** Feste Sitzbank: Mitte in Metern auf dem geraden Plan und Blickrichtung in Grad. */
struct FSitzbank { FPoint Ort; float Blick; };
/** Die Bank, die an jedem Ort immer schon dasteht: auf dem Gehweg neben der Tuer, am Friedhof innen direkt vor dem neuen Grab. */
FSitzbank Bank(int Ort);
/** Wo ein Schritt wirklich stattfindet. Meist vor der Tuer, zum Hinsetzen an der Bank und auf dem Friedhof am Grab statt vorn an der Strasse. */
FPoint Treffpunkt(int Ort, EStep Schritt);
/** Vor der Haustuer in der Mitte der Front, gut einen Schritt vor der Wand. Doorstep liegt viel weiter vorn am Gehweg. */
FPoint Haustuer(int Ort);
/** Grundflaeche des besonderen Hauses in Zentimetern ab Blockmitte. Hoch ist die uebliche Wandhoehe an dieser Stelle. */
struct FOrtshaus { float Y, W, D, H; };
FOrtshaus Ortshaus(const char* Ort, float Hoch);
/** Liegt in der Mitte dieses Parks ein Teich? */
bool Teich(int CellX, int CellY);
constexpr float kTeichRadius = 7.5f;
}
