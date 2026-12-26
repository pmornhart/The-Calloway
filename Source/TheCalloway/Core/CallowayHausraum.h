// Szenen der Geschichte im echten Haus: sucht im begehbaren Haus eines Ortes den Platz fuer das Gespraech und legt das Zimmer darum herum. Ohne Unreal, geprueft in Tests/raum_test.cpp.
// Das Zimmer zaehlt wie in CallowayRaum.h ab der Mitte zwischen den beiden, die reden: der andere bei -X, Lucian bei +X. Das Haus steht gedreht und verschoben darin.
#pragma once
#include "CallowayOrte.h"
#include "CallowayRaum.h"

namespace calloway::hausraum
{
using raum::FPlatz; using raum::EHalt; using laden::FKasten; using laden::FOrt;
struct FPlan
{
	const orte::FHaus* Haus = nullptr; FOrt Mitte; int Dreh = 0; // Dreh: Vierteldrehungen des Hauses im Zimmer
	bool bTisch = false;    // hier stehen schon Tisch und Stuehle des Hauses
	bool bEigener = false;  // die Szene bringt Tisch und Stuehle selbst mit
	bool bTheke = false;    // der andere steht hinter seiner Theke
	float X0 = 0, X1 = 0, Y0 = 0, Y1 = 0, Hoch = 0; FOrt Tuer, Davor; float TuerBlick = 0; // Blick beim Hereinkommen
	FPlatz Andere, Lucian, Sitz; std::vector<FPlatz> Gaeste; std::vector<FKasten> Moebel;
	FOrt Rein(FOrt P) const;   // Haus -> Zimmer
	FOrt Raus(FOrt P) const;   // Zimmer -> Haus
	float Winkel(float Grad) const { return std::remainder(Grad + 90.f * static_cast<float>(Dreh), 360.f); }
	FKasten Rein(const FKasten& K) const;
	explicit operator bool() const { return Haus != nullptr; }
};
/** Art wie in szene::FRaum: 0 er sitzt schon, 1 er steht am Tisch, 2 kein Tisch. bWirt: die Person gehoert hinter die Theke. */
FPlan Plan(const orte::FHaus& H, int Art, bool bWirt = false);
}
