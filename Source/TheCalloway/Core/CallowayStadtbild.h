// Wie die Haeuser aussehen: Fassaden, Stufen, Daecher, Kronen und die Silhouette am anderen Ufer. Kennt Unreal nicht.
#pragma once
#include <string>
#include <vector>

namespace calloway
{
/** Bauteile. Wand, Stein, Rund, Rotlicht, Lampe und Fern sind Grundformen, der Rest sind Modelle SM_Dach_* aus Tools/requisiten_bauen.py. */
enum class ETeil { Wand, Stein, Rund, Rotlicht, Lampe, Fern, FernStein, Sattel, Walm, Mansarde, Krone, Spitze, Kuppel,
	Rohr, Stahl, Beton, Bake, Holz, Dampf, // Bruecke und Werke (Rundstahl, rostroter Stahl, Sichtbeton, rotweisse Bake, Bauzaun, Rauchfahne)
	Hochofen, Winderhitzer, Schlot, Kuehlturm, Kesselhaus, Foerderband, Schiff, Portalkran, Bahnhalle, Uhrturm, Portikus, Buehnenhaus, Lichtfront, Sternwarte, Schrott, Zelt, Tribuene, Anzahl }; // Wahrzeichen: Modelle SM_Ort_* aus Tools/werke_bauen.py
/** Name und wahre Groesse eines Wahrzeichens in Metern, wie MASSE in Tools/werke_bauen.py. */
struct FOrtmodell { const char* Name; float W, D, H; };
constexpr int kOrtmodelle = static_cast<int>(ETeil::Anzahl) - static_cast<int>(ETeil::Hochofen);
const FOrtmodell& Ortmodell(ETeil Form);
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
/** Das andere Ufer: Kai mit Laternen, Hochhaeuser im Westen und Norden, Riesenrad, Funkturm, flache Zeile im Sueden, Frachter im Osten. Die Bruecke steht in CallowayBruecke.h.
    Art der Form Fern: Stil (0 Altbau, 1 Buero, 2 Glas, 3 Wohnblock, 4 Art deco, 5 Lager, 6 Kai, 7 Uferstrasse) plus 16 mal Farbton. */
std::vector<FTeil> Ferne();
constexpr int kFernfarben = 12;
/** Wandfarbe eines Hauses drueben. */
const float* Fernfarbe(int Art);
/** Leuchtreklame auf den Daechern drueben, gross genug, um sie von der Stadt aus zu lesen. Mitte des Schilds, Drehung der Vorderseite, Hoehe der Buchstaben in cm. */
struct FFernschild { const char* Text; float X, Y, Z, Dreh, Hoch; int Farbe; };
const std::vector<FFernschild>& Fernschilder();
/** Huegelketten hinter der Stadt drueben: Kammlinien in Metern, von vorn nach hinten. */
struct FKamm { float X, Y, Hoch; };
const std::vector<std::vector<FKamm>>& Huegel();
/** Viereck eines Netzes in cm, von vorn gesehen im Kreis herum. Uv je Ecke, A und B je Flaeche: was sie bedeuten, steht beim Shader (FERN, FAHRBAHN in calloway_shader.py). */
struct FFlaeche { float P[4][3]; float N[3]; float Uv[4][2]; float A[2], B[2]; float Farbe[3]; };
/** Alle Haeuser, der Kai und die Huegel drueben als ein Netz: ein einziger Zeichenaufruf. */
std::vector<FFlaeche> Fernnetz();
/** Lagerhaeuser, Kraene und Frachter an den Piers, auf dem geraden Plan wie die Haeuser. */
std::vector<FTeil> Hafenbauten();
}
