// Passanten: wie lange sie sich gefallen lassen, dass ihnen jemand nachlaeuft. Ohne Unreal, geprueft in Tests/verkehr_test.cpp.
#pragma once
#include "CallowayCore.h"
#include <algorithm>
#include <string>

namespace calloway::passant
{
/** So lange laeuft man jemandem nach, bis er etwas sagt, schimpft und schliesslich um Hilfe ruft und wegrennt. */
constexpr double kStufe[3] = {3.2, 7.5, 12.5};
struct FGeduld
{
	double Folgt = 0.; int Stufe = 0;
	/** 1 bis 3, wenn gerade eine neue Stufe erreicht ist, sonst 0. Wer ihn in Ruhe laesst, ist nach einer Weile vergessen. */
	int Schritt(double DT, bool bFolgt)
	{
		if (!bFolgt) { Folgt = std::max(0., Folgt - DT * .7); if (Folgt <= 0.) Stufe = 0; return 0; }
		Folgt += DT; if (Stufe < 3 && Folgt >= kStufe[Stufe]) return ++Stufe; return 0;
	}
};
/** Laeuft der Boss hinterher? Weit: Abstand in cm. Vorn: 1 = der Passant schaut genau zum Boss, -1 = er kehrt ihm den Ruecken. Gleich: 1 = beide gehen in dieselbe Richtung. */
inline bool Folgt(double Weit, double Vorn, double Gleich, double TempoBoss, double TempoPassant) { return Weit < 480. && Vorn < -.35 && Gleich > .35 && TempoBoss > 60. && TempoPassant > 40.; }
/** Passt der Ruf auch aus dem Fenster eines Wagens? Alles, was nur ein Fussgaenger sagen kann, faellt weg. */
inline bool AusDemWagen(const std::string& Ruf) { for (const char* Nur : {"Gehweg", "geh ", "Arm", "Kaffee", "Rempel", "Entschuldigung"}) if (Ruf.find(Nur) != std::string::npos) return false; return true; }
/** Setzt der Satz voraus, dass die Stadt weiss, wer Lucian ist? */
inline bool KenntIhn(const std::string& Satz) { for (const char* Wort : {"Calloway", "aus der Zeitung", "der B\303\266se"}) if (Satz.find(Wort) != std::string::npos) return true; return false; }
/** Dasselbe fuer eine ganze Strassengeschichte. Sie wartet dann, bis FGame::KnownInTown() gilt. */
inline bool KenntIhn(const FStreet& S)
{
	for (const FStep& X : S.Mission.Steps)
	{
		for (const FLine& L : X.Lines) if (L.Who != "Lucian" && KenntIhn(L.Text)) return true;
		for (const FChoice& C : X.Choices) for (const FLine& L : C.Reply) if (L.Who != "Lucian" && KenntIhn(L.Text)) return true;
	}
	return false;
}
/** Angerempelt? Auf: Tempo des Bosses in Richtung des Passanten. */
inline bool Rempler(double Weit, double Auf) { return Weit < 104. && Auf > 110.; }
}
