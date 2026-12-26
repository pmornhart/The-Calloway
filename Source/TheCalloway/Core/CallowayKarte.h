// Stadtkarte fuers Telefon und das Navi im Wagen: unten ein gemaltes Bild der gebogenen Stadt (Tools/karte_bauen.py), darauf Weg, Orte und Standort.
// Kennt Unreal nicht, deshalb laesst sie sich auch ohne ansehen. Alle Meter gelten in der gebogenen Stadt (CallowayLage.h).
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "CallowayCore.h"

namespace calloway
{
// Ausschnitt beider Kartenbilder: Mitte und Kantenlaenge in Metern. Tools/karte_bauen.py liest die Zahlen hier.
constexpr float kBildX = -126.f;
constexpr float kBildY = 330.f;
constexpr float kBildMeter = 3600.f;
constexpr float kUebersicht = 3260.f; // so viele Meter hoch ist die Uebersicht im Telefon: Stadt, Ring und Kap Halden
/** Punkte in Bildpunkten ab links oben. Linie: X/Y nach X2/Y2. Feld: Mitte X/Y, Groesse X2/Y2, Drehung in Grad. Kreis: Mitte, Radius X2. Text: Mitte, Schriftgroesse Dick. Farbe 0xRRGGBBAA wie auf dem Schirm.
    Bild: quadratisches Bild Text aus Rohdaten/Bilder, Mitte X/Y, Kante X2, Drehung in Grad. */
struct FKartenform { enum class EArt { Linie, Feld, Kreis, Text, Bild } Art; float X, Y, X2, Y2, Dick, Dreh; uint32_t Farbe; std::string Text; };
struct FKartenblick
{
	float Breite = 300.f, Hoehe = 200.f;
	FPoint Mitte{0.f, 0.f};      // Meter
	float Mass = 1.f;            // Bildpunkte je Meter
	float Dreh = 0.f;            // Grad, um die das Bild gedreht wird. Navi: Fahrtrichtung oben
	FPoint Ich{0.f, 0.f}; float Blick = 0.f; // Standort und Blickrichtung in Grad
	bool bZiel = false; FPoint Ziel{0.f, 0.f}; std::vector<FPoint> Weg;
	bool bNamen = false;         // Bezirke beschriften
	int Bezirk = -1;             // hervorheben
	bool bKompass = false;       // Nordnadel oben rechts, fuer das Navi
	bool bBild = true;           // ohne die gemalten Bilder: einfache Flaechen
};
std::vector<FKartenform> Karte(const FGame& Spiel, const FKartenblick& Blick);
/** Haelt Massstab und Mitte so, dass der Ausschnitt das Kartenbild nie verlaesst. Fuer die Karte im Telefon. */
void Einpassen(FKartenblick& Blick);
/** Wo liegt ein Bildpunkt der Karte in der Stadt, in Metern. */
FPoint Aufgedeckt(const FKartenblick& Blick, float X, float Y);
/** Drehung fuer das Navi, damit Blickrichtung Grad nach oben zeigt. */
inline float NaviDreh(float Blick) { return -Blick - 90.f; }
/** Laenge eines Wegs in Metern, ab dem naechsten Punkt zum Standort. */
float WegMeter(const std::vector<FPoint>& Weg);
}
