// Die Westbruecke: Rampe von der Weststrasse ueber das Ufer, Haengebruecke, drueben ein Brueckenkopf mit Wendeplatz und gesperrter Weiterfahrt.
// Alles rechnet in Metern in der echten (gebogenen) Stadt. S laeuft auf der Achse vom Weststrand weg, Quer zeigt nach rechts. Ohne Unreal, geprueft in Tests/ufer_test.cpp.
#pragma once
#include "CallowayLage.h"
#include "CallowayStadtbild.h"

namespace calloway::bruecke
{
constexpr float kFahrbahn = 7.5f, kHalb = 11.f, kBord = .16f, kGelaender = 1.05f; // halbe Fahrbahn, halbe Breite samt Gehweg, Bordstein, Gelaender
constexpr float kAnfang = 13.f, kTurm1 = 330.f, kTurm2 = 730.f, kSteil = .07f;     // Rampe ab hier, die beiden Pylone, groesste Steigung
constexpr float kKopf = 1017.f, kEnde = 1097.f, kKopfHalb = 38.f, kKopfHoch = 2.2f, kInsel = 7.f; // Wendeplatz: Anfang, Ende, halbe Breite, Hoehe, Verkehrsinsel
constexpr float kInselS = (kKopf + kEnde) * .5f, kTurmHoch = 76.f, kSeilQuer = 11.9f;
constexpr float kFahrspur = 5.3f, kLaternen = 40.f;

struct FAchse { FPoint Ort, Vor, Rechts; float Dreh; };
/** Beginn der Achse mitten auf der aeussersten Weststrasse, in Verlaengerung der Querstrasse dort. Dreh: Richtung von Vor in Grad. */
const FAchse& Achse();
FPoint Punkt(float S, float Quer);
void Auf(FPoint Welt, float& S, float& Quer);
/** Hoehe der Fahrbahn ueber der Strasse und ihre Steigung (.07 = 7 Prozent). */
float Hoehe(float S);
float Steigung(float S);
/** Steht man hier auf der Bruecke? Hoch: Boden in Metern, auf dem Gehweg einen Bordstein hoeher. */
bool Boden(FPoint Welt, float& Hoch);
/** Streifen quer durch das Ufer, den Baeume, Laternen und Baenke frei lassen. */
bool ImWeg(FPoint Welt, float Rand);
/** Seilhoehe an dieser Stelle, 0 wo kein Seil haengt. */
float Seil(float S);
/** Steht hier fest etwas im Weg? Pylone, Pfeiler und Seile, gross genug, um dagegen zu fahren. */
std::vector<FTeil> Bauteile();
/** Netze der Bruecke: Fahrbahn mit Gehwegen und Wendeplatz (Uv quer und laengs in Metern, A[0] Art wie im Shader FAHRBAHN), Stahltraeger, Beton der Rampe. */
enum class ENetz { Fahrbahn, Stahl, Beton };
std::vector<FFlaeche> Netz(ENetz Welches);
/** Pfosten und Holme des Gelaenders. */
std::vector<FTeil> Gelaender();
/** Unsichtbare Koerper zum Gelaender, damit niemand hindurchfaehrt. Springen kann man darueber. */
std::vector<FTeil> Sperren();
/** Laternen: Fuss und Seite (1 rechts, -1 links). */
struct FLaterne { float S; int Seite; };
std::vector<FLaterne> Laternen();

/** Rundkurs der Wagen, die hinueberfahren, drueben wenden und zurueckkommen. Weg in Metern, laeuft endlos. */
struct FFahrt { FPoint Ort; float Hoch, Dreh, Steil, Tempo; };
float Runde();
FFahrt Fahrt(float Weg);
}
