// Der Hafenring: Stadtautobahn auf Stelzen rund um die Stadt, sechs Anschlussstellen mit Rampen, die Kapbruecke und die Strassen auf Kap Halden.
// Alles in Metern in der echten (gebogenen) Stadt, ohne Unreal, geprueft in Tests/ring_test.cpp. Eine Bahn ist eine Folge von Schnitten quer zur Fahrt.
#pragma once
#include "CallowayLage.h"
#include "CallowayStadtbild.h"

namespace calloway::ring
{
constexpr float kHoch = 8.f, kSteil = .07f;                                     // Hoehe des Rings ueber der Strasse, groesste Steigung der Rampen
constexpr float kHalb = 9.6f, kWand = .4f, kDicke = 1.7f;                       // halbe Fahrbahn, Wand am Rand, Dicke der Hochstrasse
constexpr float kMitte = .32f, kLinks = 2.55f, kRechts = 6.05f;                 // halbe Mittelleitwand, linke und rechte Spur
constexpr float kRampe = 3.f, kRampeQ = 19.f, kRampeLang = 226.f;               // halbe Breite einer Rampe, ihr Abstand von der Ringmitte unten, Laenge am Ring entlang
constexpr float kZubringer = 5.5f, kSpurZu = 2.6f;                              // halbe Breite der Zubringer, Spur dort
constexpr float kKapHalb = 4.2f, kSpurKap = 2.1f;                               // Strassen auf dem Kap
constexpr float kUnten = .03f;                                                  // so hoch liegt der Asphalt am Boden ueber dem Pflaster
constexpr int kStellen = 6;                                                     // Anschlussstellen

/** Quer durch eine Bahn: Mitte, Blick nach rechts, Hoehe, Breite nach links und rechts. Wand: 0 offen, 1 Betonwand, 2 Laermschutz, 3 Leitplanke. */
struct FSchnitt { FPoint M, R; float S, Z, L, Re; unsigned char WandL = 0, WandR = 0; };
enum class EBahn : unsigned char { Ring, Rampe, Zubringer, Kapbruecke, Kap };
struct FBahn { std::string Name; EBahn Art; bool bRund; int Stelle; std::vector<FSchnitt> P; float Lang() const { return P.back().S; } };
/** 0 ist der Ring (im Uhrzeigersinn, rechts liegt die Stadt), danach Rampen, Zubringer, Kapbruecke und die Strassen auf dem Kap. */
const std::vector<FBahn>& Bahnen();
FSchnitt Schnitt(const FBahn& B, float S);
FPoint Quer(const FSchnitt& X, float Q);
/** Fahrtrichtung in Grad und Steigung an dieser Stelle. */
float Dreh(const FSchnitt& X);
float Steigung(const FBahn& B, float S);

/** Worauf man hier steht: die hoechste Bahn, die nicht hoeher als Bis liegt. */
struct FAuf { int Bahn = -1; float S = 0, Q = 0, Hoch = 0; };
bool Finde(FPoint Welt, float Bis, FAuf& Aus);
/** Liegt hier eine Bahn oder ein Pfeiler, egal wie hoch? Baeume, Laternen und Baenke lassen den Platz frei. */
bool ImWeg(FPoint Welt, float Rand);
/** Naechste Stelle auf der Mitte einer Bahn, bis Weit Meter. */
bool Naechste(FPoint Welt, float Hoch, float Weit, FAuf& Aus);

/** Anschlussstelle: Kreuzung am Stadtrand (auf dem Plan), Stelle am Ring, Name auf den Schildern. */
struct FStelle { FPoint Plan; FPoint Fuss; float S; std::string Name; int Bezirk; };
const std::vector<FStelle>& Stellen();

/** Netze, Uv: quer und laengs in Metern. A[0] Art wie im Shader RINGBAHN: 0 Ring, 1 Rampe, 2 Zubringer und Landstrasse, 3 Beton, 4 Kante. A[1] halbe Breite. */
enum class ENetz { Fahrbahn, Beton, Glas, Planke };
struct FNetz { std::vector<FFlaeche> Flaechen; FPoint Mitte; };
/** In Stuecken von etwa 400 Metern, damit Fernes ausgeblendet werden kann. */
std::vector<FNetz> Netz(ENetz Welches);
/** Pfeiler, Schilderbruecken, Pfosten. In cm. */
std::vector<FTeil> Bauteile();
/** Unsichtbare Koerper zu Waenden und Leitplanken. */
std::vector<FTeil> Sperren();
struct FPfeiler { FPoint Ort; float Dick, Oben; };
const std::vector<FPfeiler>& Pfeiler();
/** Laterne: Fuss, Hoehe des Fusses, Richtung zur Fahrbahn in Grad. */
struct FLaterne { FPoint Ort; float Hoch, Blick; int Bahn; };
const std::vector<FLaterne>& Laternen();
/** Wegweiser ueber der Fahrbahn: Mitte des Schilds, Vorderseite in Grad, Text. Art 0 Name, 1 Ausfahrt. */
struct FTafel { FPoint Ort; float Hoch, Blick; std::string Text; int Art; float Breit; };
const std::vector<FTafel>& Tafeln();

/** Gerichtete Fahrspuren als Netz: fuer Verkehr, Streifen und Navi. Knoten haengen Spuren aneinander. */
struct FSpurpunkt { FPoint Ort; float Hoch, Weg; };
struct FSpur { int Von, Nach, Bahn; bool bVor; float Lang, S0, S1, Limit; std::vector<FSpurpunkt> P; };
const std::vector<FSpur>& Spuren();
struct FKnoten { FPoint Ort; float Hoch; int Stelle; std::vector<int> Ab; }; // Stelle: hier geht es auf die Strassen der Stadt, sonst -1
const std::vector<FKnoten>& Knoten();
}
