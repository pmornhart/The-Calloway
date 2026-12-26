// Ansagen fuers Navi: wie weit noch, wann abbiegen. Kennt Unreal nicht, geprueft in Tests/fahrt_test.cpp.
// Die Zahlen springen absichtlich nicht mit jedem Schritt: Gerundet wird grob, und erst ein deutlicher Unterschied aendert die Anzeige.
#pragma once
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>
#include "CallowayCore.h"

namespace calloway::navi
{
/** Meter fuer die Anzeige. Vorher ist die Zahl, die gerade dasteht (unter 0: keine). 0 heisst „gleich da“. */
inline int Ruhig(float Meter, int Vorher)
{
	if (Meter < 35.f) return 0;
	const int Schritt = Meter >= 950.f ? 100 : Meter >= 300.f ? 50 : Meter >= 100.f ? 20 : 10;
	if (Vorher > 0 && std::fabs(Meter - static_cast<float>(Vorher)) < static_cast<float>(Schritt) * .85f) return Vorher;
	return std::max(10, static_cast<int>(std::lround(Meter / static_cast<float>(Schritt))) * Schritt);
}
/** 450 m, 1,2 km. 0: leer. */
inline std::string Text(int Meter)
{
	if (Meter <= 0) return {};
	if (Meter < 950) return std::to_string(Meter) + " m";
	return std::to_string(Meter / 1000) + "," + std::to_string(Meter % 1000 / 100) + " km";
}
/** Naechste Kurve. Art: 0 geradeaus bis zum Ziel, -1 links, 1 rechts. Nach ist die Entfernung bis dorthin in Metern. */
struct FAnsage { int Art = 0; float Nach = 0.f; };
/** Weg wie auf der Karte: x nach Osten, y nach Sueden. Eine Kreuzung zaehlt, eine sanft gebogene Strasse nicht. */
inline FAnsage Ansage(const std::vector<FPoint>& Weg)
{
	constexpr float kSchritt = 3.f; constexpr size_t kMax = 200, kArm = 4;
	std::vector<FPoint> P; float Rest = 0.f; if (Weg.size() < 2) return {};
	for (size_t I = 1; I < Weg.size() && P.size() < kMax; ++I)
	{
		const float DX = Weg[I].X - Weg[I - 1].X, DY = Weg[I].Y - Weg[I - 1].Y, L = std::hypot(DX, DY); if (L < .01f) continue;
		for (; Rest < L && P.size() < kMax; Rest += kSchritt) P.push_back({Weg[I - 1].X + DX * Rest / L, Weg[I - 1].Y + DY * Rest / L});
		Rest -= L;
	}
	float Best = 0.f; size_t Wo = 0;
	for (size_t I = kArm; I + kArm < P.size(); ++I)
	{
		const float AX = P[I].X - P[I - kArm].X, AY = P[I].Y - P[I - kArm].Y, BX = P[I + kArm].X - P[I].X, BY = P[I + kArm].Y - P[I].Y, W = std::atan2(AX * BY - AY * BX, AX * BX + AY * BY);
		if (std::fabs(W) > .75f && std::fabs(W) > std::fabs(Best)) { Best = W; Wo = I; }
		else if (Best != 0.f && I > Wo + kArm) break;
	}
	if (Best == 0.f) return {};
	return {Best > 0.f ? 1 : -1, static_cast<float>(Wo) * kSchritt};
}
}
