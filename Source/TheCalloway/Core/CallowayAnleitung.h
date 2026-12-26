// Erklaert jeden Schritt einer Mission: was genau zu tun ist und wann er geschafft ist. Ohne Unreal.
#pragma once
#include <string>

namespace calloway
{
struct FStep;
namespace anleitung
{
/** Platzhalter fuer Tasten: {tun}, {wagen}, {zielen}, {schuss}, {deckung}, {ducken}. Das Spiel setzt die belegten Tasten ein. Leer bei Filmen und im freien Spiel. */
std::string Text(const FStep& S, int Ort, int Feinde, bool bDrin, bool bFaehrt);
}
}
