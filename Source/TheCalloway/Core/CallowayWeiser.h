// Navi fuer die ganze Insel: Stadtstrassen, Autobahn mit Rampen, Zubringer und Landstrassen als ein Netz. Der Spielkern rechnet Fahrzeiten weiter mit netz::Weg, hier geht es nur um die Anzeige.
// Meter in der echten Stadt, ohne Unreal, geprueft in Tests/weiser_test.cpp.
#pragma once
#include <string>
#include <vector>
#include "CallowayCore.h"

namespace calloway::weiser
{
/** P: Punkte bis zum Ziel. Ausfahrt: Name der naechsten Ausfahrt, wenn der Weg auf der Autobahn liegt, Bis: Meter bis dorthin (0: gerade auf der Rampe). Autobahn: so viele Meter davon liegen auf ihr. */
struct FWeg { std::vector<FPoint> P; float Meter = 0.f, Bis = 0.f, Autobahn = 0.f; std::string Ausfahrt; };
/** Schnellster Weg. Hoch: Hoehe, auf der man steht, damit er oben auf der Autobahn nicht die Strasse darunter nimmt. bWagen: zu Fuss geht es nie auf die Autobahn. */
FWeg Weg(FPoint Von, float Hoch, FPoint Nach, float NachHoch, bool bWagen);
/** Pfeile auf der Strasse, V ist die Richtung (Laenge 1). Ecken sind zum Bogen gerundet, die Pfeile drehen sich mit hinein und liegen dort dichter. Vom Ziel aus abgezaehlt, damit sie beim Fahren liegen bleiben. */
struct FPfeil { FPoint P, V; };
std::vector<FPfeil> Pfeile(const std::vector<FPoint>& Weg, size_t Viele);
}
