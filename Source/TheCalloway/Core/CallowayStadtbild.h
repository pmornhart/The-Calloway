// Wie die Haeuser aussehen: Fassaden, Stufen, Daecher, Kronen und die Silhouette am anderen Ufer. Kennt Unreal nicht.
#pragma once
#include <string>
#include <vector>

namespace calloway
{
/** Bauteile. Wand, Stein, Rund, Rotlicht, Lampe und Fern sind Grundformen, der Rest sind Modelle SM_Dach_* aus Tools/requisiten_bauen.py. */
enum class ETeil { Wand, Stein, Rund, Rotlicht, Lampe, Fern, FernStein, Sattel, Walm, Mansarde, Krone, Spitze, Kuppel, Anzahl };
/** Mitte unten (cm), Groesse, Drehung um die Hochachse. Neigung nur fuer Seile der Bruecke. Art: Wandart, sonst 0. */
struct FTeil { ETeil Form; float X, Y, Z, W, D, H; int Art = 0; float Dreh = 0.f, Neigung = 0.f; };
/** Fassaden: Fensterabstand (cm) und Anteil des Fensters wie im Material M_Fassade<Stoff>, dazu ein Farbton. */
struct FWandart { char Stoff; float Breite, Offen; float R, G, B; };
constexpr int kWandarten = 14;
const FWandart& Wandart(int Art);
/** Wandart eines gewoehnlichen Hauses. Zufall je Haus, der Bezirk gibt die Richtung vor. */
int WandartFuer(const std::string& Bezirk, unsigned Zufall);
struct FHausform { std::vector<FTeil> Teile; float Flachdach; bool bFlach; };
/** Baut ein Haus. Der Sockel fuellt immer die ganze Grundflaeche bis mindestens neun Stockwerke, damit Tueren und Fensterrahmen passen.
    Flachdach ist die Hoehe, auf der Wassertuerme und Schornsteine stehen duerfen. */
FHausform Haus(const std::string& Bezirk, float X, float Y, float W, float D, float H, int Art, bool bVilla, unsigned Zufall);
/** Besondere Orte: Leuchtturm, Kapelle, Oper, Kraftwerk und so weiter. */
FHausform Wahrzeichen(const std::string& Ort, float X, float Y, float W, float D, float H, int Art, unsigned Zufall);
/** Das andere Ufer: Hochhaeuser im Westen und Norden, Huegel im Sueden, Hafen im Osten und die Bruecke. */
std::vector<FTeil> Ferne();
/** Lagerhaeuser, Kraene und Frachter an den Piers, auf dem geraden Plan wie die Haeuser. */
std::vector<FTeil> Hafenbauten();
}
