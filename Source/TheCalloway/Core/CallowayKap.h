// Kap Halden: huegelige Halbinsel vor dem Suedufer mit Vorort, Wald, Serpentinen, Aussichtspunkt und Leuchtfeuer. Erreichbar ueber die Kapbruecke am Ring.
// Meter in der echten Stadt, ohne Unreal, geprueft in Tests/ring_test.cpp.
#pragma once
#include "CallowayLage.h"
#include "CallowayStadtbild.h"
#include <algorithm>

namespace calloway::kap
{
constexpr float kZelle = 8.f;       // Kantenlaenge der Gelaendevierecke
constexpr float kStrand = -3.5f;    // Wasserlinie, wie wasser::kSpiegel
const std::vector<FPoint>& Kueste();
bool AnLand(FPoint Welt);
/** Abstand zur Wasserlinie, an Land positiv. */
float Uferweit(FPoint Welt);
/** Gelaende, wie es von allein waere, und wie es mit den Strassen darin gebaut wird. Boden stimmt genau mit den Dreiecken des Netzes ueberein. */
float Natur(FPoint Welt);
bool Boden(FPoint Welt, float& Hoch);
/** Ecken des Gelaendes: Hoehe je Ecke, Reihe fuer Reihe von Nordwesten. Jedes Viereck ist von links oben nach rechts unten geteilt. */
struct FGitter { int NX, NY; float X0, Y0; std::vector<float> H, Ufer; float Bei(int X, int Y) const { return H[static_cast<size_t>(std::clamp(X, 0, NX - 1) + std::clamp(Y, 0, NY - 1) * NX)]; } bool Da(int X, int Y) const; };
const FGitter& Gitter();
struct FHaus { FPoint Ort; float Hoch, Dreh, W, D, H; int Art; };
const std::vector<FHaus>& Haeuser();
/** Alles Gebaute: Haeuser mit Daechern, Leuchtfeuer, Aussicht, Mauern. In cm, Welt. */
std::vector<FTeil> Bauten();
const std::vector<FBaum>& Baeume();
constexpr FPoint kAussicht{792.f, 1492.f}, kFeuer{1262.f, 1318.f};
struct FKapbank { FPoint Ort; float Blick; };
const std::vector<FKapbank>& Baenke();
}
