// Lage der Stadt: Der Spielkern rechnet weiter auf einem geraden Plan (Felder, Strassen, Wege). Gebaut und gezeichnet wird eine Insel, auf der jeder
// Bezirk sein eigenes Stueck ist, mit eigener Stelle, Richtung, Biegung und eigenem Umriss. Die Biegung ist winkeltreu, deshalb kreuzen sich die Strassen
// im rechten Winkel und Haeuser passen auf ihre Bloecke. Dazu Kueste, Piers, Parks und die Form der Bloecke. Ohne Unreal, geprueft in Tests/stadtbild_test.cpp.
#pragma once
#include "CallowayCore.h"

namespace calloway
{
// Bezirke in der Reihenfolge des Plans (Spalte + Zeile * 4): Mitte auf der Insel in Metern, Drehung in Grad, Groesse, dann C1, C2, C3 (Real- und Imaginaerteil).
// Im Bezirk gilt Biegung(z) = Groesse * Drehung * (z + C1 z^2/2 + C2 z^3/3 + C3 z^4/4), z = x + iy ab Bezirksmitte in halben Bezirkskanten (320 m).
// calloway_shader.py liest diese Zahlen aus dieser Datei.
constexpr int kStuecke = kViertelX * kViertelY; constexpr float kHalbviertel = kViertel * kCellMeters * .5f;
constexpr float kLageplan[kStuecke][10] = {
	{-1450.f, -960.f, 31.f, 1.05f, .02f, .10f, -.03f, .05f, .02f, -.01f}, // Villenhuegel
	{-300.f, -960.f, -17.f, 1.02f, .06f, -.09f, .03f, .03f, .00f, .02f}, // Galerieviertel
	{-70.f, -130.f, 11.f, 1.03f, -.05f, -.10f, .03f, -.02f, .01f, .01f}, // Opernviertel
	{1330.f, -430.f, 7.f, 1.04f, .03f, .11f, -.02f, .04f, .01f, .00f}, // Speicherstadt
	{-1660.f, 800.f, 21.f, 1.04f, .04f, -.11f, -.04f, .02f, .00f, .02f}, // Theaterviertel
	{-150.f, 700.f, 37.f, 1.02f, -.07f, .08f, .04f, .05f, -.02f, .01f}, // Altstadt
	{620.f, 170.f, -9.f, 1.06f, .02f, -.08f, .01f, -.04f, .01f, .01f}, // Turmviertel
	{1430.f, 1010.f, -13.f, 1.05f, -.03f, .10f, .02f, -.04f, .01f, -.01f}, // Hafen
	{1790.f, -1420.f, 39.f, 1.08f, .05f, .09f, -.03f, -.03f, .01f, .01f}, // Kesselwerk
	{-860.f, 1180.f, -15.f, 1.03f, .05f, .09f, .03f, -.03f, .00f, .01f}, // Bahnhofsviertel
	{590.f, 890.f, 9.f, 1.03f, .03f, .11f, -.03f, .02f, .01f, .01f}, // Casinoviertel
	{-800.f, 250.f, -33.f, 1.02f, .06f, .09f, .02f, -.05f, .00f, -.02f}, // Kanalviertel
};

/** Stelle in der gebogenen Stadt: Ort in Metern, Drehung in Grad, oertlicher Massstab. */
struct FLage { FPoint Ort; float Dreh = 0.f, Mass = 1.f; };
/** Stufenlos gebogen, fuer Strassen und Kueste. */
FLage Biegung(FPoint Plan);
/** Wie Biegung, aber alles auf einem Block bleibt starr und gerade, damit Waende, Fenster und Schilder genau zusammenpassen. */
FLage Lage(FPoint Plan);
/** Zurueck auf den geraden Plan, immer in den naechsten Bezirk. Weiter als 300 Meter vor dem Bezirk wird festgehalten. Weit: echte Meter bis zum Rand des Bezirks, innen 0. */
FPoint Plan(FPoint Welt, float* Weit = nullptr);
/** Stueck des Plans, zu dem dieser Punkt gehoert (Spalte + Zeile * 4). */
int Stueck(FPoint Plan);
/** Steht auf diesem Feld etwas? Ecken ohne Ort, Laden oder Wohnung sind Landschaft, deshalb hat jeder Bezirk seinen eigenen Umriss. */
bool Steht(int CellX, int CellY);
/** Gibt es die Strasse von Kreuzung KX/KY (0 bis kKnotenX, kKnotenY) nach Osten (Achse 0) oder Sueden (Achse 1)? */
bool Strasse(int KX, int KY, int Achse);
/** Wie viele Strassen gehen von dieser Kreuzung ab. */
int Arme(int KX, int KY);
FPoint Knoten(int KX, int KY);
/** Aeusserste Kreuzung eines Bezirks auf Linie K (0 bis 8). Seite 0 Norden, 1 Osten, 2 Sueden, 3 Westen. Raus: Richtung weg vom Bezirk. */
struct FRandknoten { int KX, KY; FPoint Plan, Ort, Raus; };
FRandknoten Randknoten(int Teil, int Seite, int K);
/** Echte Meter bis zur naechsten bebauten Kante. Innen negativ, weit weg grob. */
float Stadtweit(FPoint Welt);
/** Weg aus Route, Punkt fuer Punkt gebogen und fein genug, dass er in der Strasse bleibt. */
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
