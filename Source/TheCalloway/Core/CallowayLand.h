// Das Land zwischen den Bezirken: Berge, Straende, Wald, dazu Vororte, Villen, Hoefe und Stadthaeuser an den Strassen, zwei Aussichtspunkte und das Leuchtfeuer auf Kap Halden.
// Meter in der echten Stadt, ohne Unreal, geprueft in Tests/ring_test.cpp.
#pragma once
#include "CallowayLage.h"
#include "CallowayStadtbild.h"
#include <algorithm>

namespace calloway::land
{
constexpr float kZelle = 8.f;       // Kantenlaenge der Gelaendevierecke
constexpr float kStrand = -3.5f;    // Wasserlinie, wie wasser::kSpiegel
/** Gelaende, wie es von allein waere, und wie es mit den Strassen darin gebaut wird. Boden stimmt genau mit den Dreiecken des Netzes ueberein. */
float Natur(FPoint Welt);
bool Boden(FPoint Welt, float& Hoch);
/** Ecken des Gelaendes: Hoehe je Ecke, Reihe fuer Reihe von Nordwesten. Jedes Viereck ist von links oben nach rechts unten geteilt. */
struct FGitter { int NX, NY; float X0, Y0; std::vector<float> H, Ufer; float Bei(int X, int Y) const { return H[static_cast<size_t>(std::clamp(X, 0, NX - 1) + std::clamp(Y, 0, NY - 1) * NX)]; } bool Da(int X, int Y) const; };
const FGitter& Gitter();
/** Wird dieses Viereck gebaut? Unter der Stadt, an den Kaimauern und in den Kanaelen liegt die Platte (netz::Platte), dort nicht. */
bool Zeigt(int X, int Y);
struct FHaus { FPoint Ort; float Hoch, Dreh, W, D, H; int Art, Typ; };
const std::vector<FHaus>& Haeuser();
/** Alles Gebaute: Haeuser mit Daechern, Leuchtfeuer, Aussicht, Mauern. In cm, Welt. */
std::vector<FTeil> Bauten();
const std::vector<FBaum>& Baeume();
constexpr FPoint kAussicht{1142.f, 2012.f}, kFeuer{1612.f, 1838.f}, kGipfel{296.f, -1074.f};
struct FAussichtsbank { FPoint Ort; float Blick; };
const std::vector<FAussichtsbank>& Baenke();
}
