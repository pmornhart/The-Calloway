// Das Hafenbecken: wo Wasser ist, wo man wieder herauskommt, wie man schwimmt und wie ein Wagen untergeht. Meter und Sekunden, ohne Unreal, geprueft in Tests/ufer_test.cpp.
#pragma once
#include "CallowayLage.h"

namespace calloway::wasser
{
constexpr float kSpiegel = -3.5f;                   // Wasserspiegel unter der Strasse
constexpr float kSchwimm = 1.7f, kKraul = 3.1f;      // Tempo beim Schwimmen und beim schnellen Kraulen
constexpr float kGreifen = 2.6f;                     // so nah an einer Leiter kommt man heraus
constexpr float kZuWeit = 260.f, kZuLang = 170.f;    // danach holt einen das Hafenboot ans Ufer
/** Wasser unter dieser Stelle? Die Bruecke steht darueber, der Wendeplatz drueben ist Land. */
bool ImWasser(FPoint Welt);
/** Leiter an der Kaimauer: Wasser davor, Land oben dahinter, Blick zum Land in Grad. */
struct FLeiter { FPoint Wasser, Land; float Blick, Hoch; };
const std::vector<FLeiter>& Leitern();
/** Nummer der naechsten Leiter. */
int Naechste(FPoint Welt, float* Weit = nullptr);
/** Fester Boden: Rechtecke, die ganz auf dem Land liegen. Den Rand bis zum Wasser schliesst das Pflaster am Ufer. */
struct FStreif { float X0, Y0, X1, Y1; };
const std::vector<FStreif>& Landstreifen();
/** Bruestung an der Kaimauer in Stuecken von etwa sechs Metern. An den Leitern und an der Brueckenrampe ist sie offen. */
struct FStueck { FPoint Von, Bis; };
std::vector<FStueck> Bruestung();
/** Wagen im Wasser: erst schwimmt er schwankend, dann laeuft er voll und geht mit der Nase voran unter. Tiefe in Metern unter dem Spiegel, Nase und Schlag in Grad. */
struct FSinken { float Tiefe, Nase, Schlag; bool bWeg; };
constexpr float kTreibt = 4.f, kSinkt = 6.f;
FSinken Sinken(float Zeit);
/** Dauer des Kletterns und Lage dabei: 0 im Wasser, 1 oben. */
constexpr float kKlettern = 1.5f;
struct FKlettern { float Vor, Hoch; };
FKlettern Klettern(float Zeit);
}
