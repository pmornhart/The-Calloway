// Zeichnet den Stadtplan als einfache Formen: im Handy die ganze Stadt, im Wagen das Navi. Kennt Unreal nicht, deshalb laesst er sich auch ohne ansehen.
#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "CallowayCore.h"

namespace calloway
{
/** Punkte in Bildpunkten ab links oben. Linie: X/Y nach X2/Y2. Feld: Mitte X/Y, Groesse X2/Y2, Drehung in Grad. Kreis: Mitte, Radius X2. Text: Mitte, Schriftgroesse Dick. Farbe 0xRRGGBBAA wie auf dem Schirm. */
struct FKartenform { enum class EArt { Linie, Feld, Kreis, Text } Art; float X, Y, X2, Y2, Dick, Dreh; uint32_t Farbe; std::string Text; };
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
};
std::vector<FKartenform> Karte(const FGame& Spiel, const FKartenblick& Blick);
/** Drehung fuer das Navi, damit Blickrichtung Grad nach oben zeigt. */
inline float NaviDreh(float Blick) { return -Blick - 90.f; }
/** Laenge eines Wegs in Metern, ab dem naechsten Punkt zum Standort. */
float WegMeter(const std::vector<FPoint>& Weg);
}
