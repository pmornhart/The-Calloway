// Was mit den Leuten in den Wagen passiert, dazu die Werkstatt fuer den eigenen Wagen.
#include "CallowayMode.h"
#include "CallowayCar.h"
#include "CallowayCity.h"
#include "CallowayFighter.h"
#include "CallowayInstance.h"
#include "Engine/World.h"

void ACallowayMode::UpdateInsassen(float DeltaSeconds)
{
	if (!Car) return;
	// Eigener Wagen: Beim Haendler, in der Werkstatt und im Versteck wird alles gerichtet, auch die Reifen
	const bool bAtShop = Ui == ECallowayUi::Place && !bTest && FVector::Dist2D(Car->GetActorLocation(), Boss->GetActorLocation()) < 7000. && (PlaceHideout >= 0 || PlaceEstate >= 0 || (PlaceShop >= 0 && calloway::Shops()[static_cast<size_t>(PlaceShop)].Kind == calloway::EShop::Auto));
	if (bAtShop && !bMended) Car->Repair();
	bMended = bAtShop;
	const int32 Flat = Car->Flats(); if (bDriving && Flat > FlatsWas) Say(Flat == 1 ? TEXT("Reifen geplatzt. Er zieht zur Seite.\nWerkstatt, Versteck oder neu rufen macht ihn heil.") : TEXT("Noch ein Reifen hin."), 3.5f);
	FlatsWas = Flat;
}
