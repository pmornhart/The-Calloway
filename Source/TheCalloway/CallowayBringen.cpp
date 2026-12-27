// Der gerufene Wagen wird vorgefahren: Er kommt von ausserhalb des Bildes die Strasse entlang, haelt am Bordstein, und wer ihn gebracht hat, steigt aus und geht.
// Platz und Weg rechnet Core/CallowayBringen.h.
#include "CallowayMode.h"
#include "CallowayCar.h"
#include "CallowayCity.h"
#include "CallowayFighter.h"
#include "CallowayInstance.h"
#include "Camera/PlayerCameraManager.h"
#include "Core/CallowayBringen.h"
#include "Core/CallowayBruecke.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

namespace
{
constexpr float ComesFor = 6.f; // so lange gilt „trotzdem kommen“
bool InPicture(const UObject* World, const FVector& At)
{
	const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(World, 0);
	return Cam && FVector::DotProduct((At - Cam->GetCameraLocation()).GetSafeNormal(), Cam->GetCameraRotation().Vector()) > .45;
}
}

bool ACallowayMode::CarComes() const { return FetchCar.IsValid() && FetchCar.Get() == Car && (FetchCar->Comes() || Valet.IsValid()); }
void ACallowayMode::EndFetch()
{
	if (ACallowayFighter* W = Valet.Get()) { W->Destroy(); if (FetchCar.IsValid()) FetchCar->SwingDoor(0.f); }
	if (FetchCar.IsValid() && FetchCar->Comes()) { FetchCar->StopFetch(); FetchCar->Seat(TEXT("")); }
	Valet = nullptr; FetchCar = nullptr; ValetDoor = 0.f;
}
void ACallowayMode::SendForCar()
{
	if (!Car || !Boss) return;
	if (bSwims || bDriving || bPhotos || bStay || Boss->bDown || FadeAlpha > .9f) { CallCar(); return; }
	if (CarComes()) { Say(TEXT("Dein Wagen ist gleich da."), 1.8f); return; }
	const float Now = GetWorld()->GetTimeSeconds(); const FVector At = Boss->GetActorLocation(); const ACallowayCar* Mine = OwnCar ? OwnCar.Get() : Car.Get();
	// Steht er heil in Sichtweite, soll er nicht vor aller Augen verschwinden
	if (!Mine->bAfloat && FVector::Dist2D(Mine->GetActorLocation(), At) < 5000. && InPicture(this, Mine->GetActorLocation()) && Mine->Damage() < .3f && Mine->Flats() == 0 && Now - AskedAt > ComesFor && !bAskedFor)
	{
		AskedAt = Now; Say(TEXT("Dein Wagen steht gleich da drüben.\nNoch einmal rufen, wenn er trotzdem kommen soll."), 3.5f); return;
	}
	// Auch beim zweiten Mal wird er erst geholt, wenn Lucian ihn nicht mehr sieht
	if (!Mine->bAfloat && FVector::Dist2D(Mine->GetActorLocation(), At) < 15000. && InSight(Mine->GetActorLocation()))
	{
		if (!bAskedFor) Say(TEXT("Dein Wagen wird geholt, sobald du nicht mehr hinsiehst."), 3.5f);
		bAskedFor = true; return;
	}
	bAskedFor = false; AskedAt = -99.f; namespace Br = calloway::bringen; const calloway::FPoint Here{static_cast<float>(At.X * .01), static_cast<float>(At.Y * .01)};
	float Level = 0.f; const bool bCity = At.Z < 450. && !calloway::bruecke::Boden(Here, Level);
	const auto Free = [this](const calloway::FPoint& P)
	{
		const FVector Q(P.X * 100., P.Y * 100., 0.); FTransform Other; if (City && City->ParkedAt(Q, Other)) return false;
		for (const ACallowayCar* C : Parked) if (C && FVector::Dist2D(C->GetActorLocation(), Q) < 520.) return false;
		return true;
	};
	std::vector<calloway::FPoint> Way;
	for (int32 I = 0; bCity && I < 11 && Way.empty(); ++I)
	{
		// Erst der naechste Platz, dann abwechselnd davor und dahinter. Zum Einparken muessen auch die beiden Plaetze hinter ihm frei sein.
		const int32 Um = (I + 1) / 2 * (I % 2 ? 1 : -1); const Br::FPlatz Spot = Br::Platz(Here, Um); if (!Spot.Da() || !Free(Spot.Ort)) continue;
		const Br::FPlatz One = Br::Platz(Here, Um - 1), Two = Br::Platz(Here, Um - 2); if ((One.Da() && !Free(One.Ort)) || (Two.Da() && !Free(Two.Ort))) continue;
		for (const float Far : {95.f, 70.f, 130.f, 170.f})
		{
			std::vector<calloway::FPoint> Try = Br::Weg(Spot, Far); if (Try.size() < 3) break;
			const FVector From(Try[0].X * 100., Try[0].Y * 100., 75.); const double Gone = FVector::Dist2D(From, At); if (Gone < 4000. || (Gone < 15000. && InPicture(this, From))) continue;
			bool bClear = true; EachCar([&](const ACallowayCar& O) { if (&O != Mine && FVector::Dist2D(O.GetActorLocation(), From) < 900.) bClear = false; });
			if (bClear) { Way = MoveTemp(Try); break; }
		}
	}
	if (Way.empty()) { CallCar(); return; } // Autobahn, Bruecke, enge Gassen: Dort steht er wie bisher bereit
	DropStolen(); EndFetch(); if (!Car) return;
	Car->bAfloat = false; Car->Halt(); Car->Repair(); Car->Seat(TEXT("Mann1")); Car->Fetch(Way); FetchCar = Car;
	if (Ui != ECallowayUi::Menu) Blip(TEXT("Wagen"));
	Say(TEXT("Dein Wagen kommt."), 2.2f);
}
void ACallowayMode::UpdateFetch()
{
	if (bAskedFor) { if (bDriving || bStay || !Car || CarComes()) bAskedFor = false; else if (!InSight((OwnCar ? OwnCar.Get() : Car.Get())->GetActorLocation())) SendForCar(); }
	ACallowayCar* C = FetchCar.Get();
	if (!C) { if (ACallowayFighter* W = Valet.Get()) W->Destroy(); Valet = nullptr; FetchCar = nullptr; return; }
	if (ACallowayFighter* W = Valet.Get())
	{
		const float Open = W->DoorOpen(); C->SwingDoor(Open);
		if ((Open > .04f) != (ValetDoor > .04f)) UCallowayInstance::SoundAt(this, TEXT("Wagentuer"), C->GetActorLocation(), Open > .04f ? .5f : .9f, 3000.f, Open > .04f ? 1.25f : 1.f);
		ValetDoor = Open; if (W->RideStage() != ECallowayRide::None) return;
		C->SwingDoor(0.f); SendOff(*W); Valet = nullptr; FetchCar = nullptr; ValetDoor = 0.f; return;
	}
	bool bHere = !C->Comes();
	if (!bHere)
	{
		// Luecke bis zum Naechsten auf seinem Weg, Wagen wie Leute
		double Gap = 1e9; constexpr double Sight = 3500.; EachCar([&](const ACallowayCar& O) { if (&O == C) return; const double Nose = C->Meets(O, Sight); if (Nose < 1e8) Gap = FMath::Min(Gap, Nose - C->HalfSize().X); });
		const auto Watch = [&](const ACallowayFighter* X) { double Ahead = 0., Side = 0.; if (X && !X->IsRiding() && !X->bDown && C->OnWay(X->GetActorLocation(), Sight, Ahead, Side) && Ahead > 60. && FMath::Abs(Side) < 165.) Gap = FMath::Min(Gap, Ahead - 330.); };
		Watch(Boss); Watch(Partner); for (const TArray<TObjectPtr<ACallowayFighter>>* List : {&Guards, &Enemies, &Walkers, &Suspects, &Officers}) for (const ACallowayFighter* X : *List) Watch(X);
		C->Gap = static_cast<float>(Gap); if (C->StuckTime < 14.f) return;
		// Kein Durchkommen: In der Naehe steigt der Fahrer eben dort aus, sonst steht der Wagen bereit, sobald niemand hinschaut
		if (FVector::Dist2D(C->GetActorLocation(), Boss->GetActorLocation()) < 4000.) { C->StopFetch(); bHere = true; }
		else { if (C == Car && !bDriving && (C->StuckTime > 40.f || !InPicture(this, C->GetActorLocation()))) CallCar(); return; }
	}
	const FString Who = C->Seated(); ACallowayFighter* W = nullptr;
	if (!bNoFigures && C->Cabin() && C->DoorFree())
	{
		W = SpawnFighter(C->GetActorLocation() - C->GetActorRightVector() * 185.f);
		if (W) { W->Setup(ECallowayRole::Civilian, {100.f, 0.f, 1.f}, FLinearColor(.03f, .03f, .035f), false, false, Who); if (!W->HasFigure()) { W->Destroy(); W = nullptr; bNoFigures = true; } }
	}
	if (W) { W->SitInCar(C->Cabin(), C->Place(true)); W->LeaveCar(2.f); Valet = W; ValetDoor = 0.f; } else FetchCar = nullptr;
	C->Seat(TEXT(""));
}
