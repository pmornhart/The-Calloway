// Autohaus: Die Wagen stehen draussen am Strassenrand. Ansehen, Farbe waehlen, Probe fahren, kaufen.
#include "CallowayMode.h"
#include "CallowayCar.h"
#include "CallowayCity.h"
#include "CallowayFighter.h"
#include "CallowayInstance.h"
#include "CallowayUi.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

void ACallowayMode::SyncShow(int32 Shop)
{
	const bool bCars = Shop >= 0 && calloway::Shops()[static_cast<size_t>(Shop)].Kind == calloway::EShop::Auto; if (!bCars) Shop = -1;
	if (Shop == ShowShop) return;
	for (ACallowayCar* C : Show) if (C) C->Destroy();
	Show.Reset(); ShowGoods.Reset(); ShowShop = Shop; ShowPick = -1; if (Shop < 0) return;
	// Hintereinander am Bordstein vor der Tuer, die Tuer selbst bleibt frei
	const FTransform T = ACallowayCity::Parking(ACallowayCity::ShopPoint(Shop)); const FVector Along = T.GetRotation().RotateVector(FVector(1, 0, 0)); int32 N = 0;
	for (const int Good : calloway::Shops()[static_cast<size_t>(Shop)].Goods)
	{
		const calloway::FGood& X = calloway::Goods()[static_cast<size_t>(Good)]; if (X.Kind != calloway::EGood::Wagen || Game().Owns(X.Id) || N >= 4) continue;
		const FVector Spot = T.GetLocation() + Along * ((N % 2 ? -1.0 : 1.0) * (430.0 + 720.0 * (N / 2))); ++N;
		for (int32 Try = 0; Try < 4; ++Try) { FTransform Gone; int32 Form = 0; FLinearColor Color; int32 Plate = 0; if (!City->TakeParked(Spot, Gone, Form, Color, Plate)) break; } // wer hier parkt, macht Platz
		const calloway::FCarType& Type = calloway::Cars()[static_cast<size_t>(calloway::FindCar(X.Ref))]; ACallowayCar* C = ACallowayCar::Make(GetWorld()); if (!C) return;
		C->Paint(CallowayRgb(Type.Color), false, Type.Form); C->Seat(TEXT("")); C->SetActorTransform(FTransform(T.GetRotation(), Spot + FVector(0, 0, 75))); Show.Add(C); ShowGoods.Add(Good);
	}
}
int32 ACallowayMode::CarAtHand() const
{
	if (Ui != ECallowayUi::Play || bDriving || !Boss || InCombat()) return -1;
	int32 Best = -1; double Far = 300.0; for (int32 I = 0; I < Show.Num(); ++I) if (Show[I]) { const double D = FVector::Dist2D(Show[I]->GetActorLocation(), Boss->GetActorLocation()); if (D < Far) { Far = D; Best = I; } }
	return SpotShop >= 0 && Far > 210.0 ? -1 : Best; // direkt vor der Ladentuer geht die Tuer vor
}
bool ACallowayMode::ShowCar(int32 Good)
{
	const int32 I = ShowGoods.Find(Good); if (I < 0 || !Show[I]) return false;
	SetUi(ECallowayUi::Place); ShowPick = I; ShowTurn = 0.f; ShowColor = calloway::Cars()[static_cast<size_t>(calloway::FindCar(calloway::Goods()[static_cast<size_t>(Good)].Ref))].Color; Show[I]->Repair(); ShowPaint(ShowColor);
	if (Widget.IsValid()) Widget->Refresh();
	return true;
}
void ACallowayMode::ShowPaint(int32 Color) { ShowColor = Color; if (ShowPick >= 0 && ShowPick < Show.Num() && Show[ShowPick]) Show[ShowPick]->Recolor(CallowayRgb(Color)); }
/** Zurueck zur Liste des Haendlers. */
void ACallowayMode::LeaveCarView() { ShowPick = -1; SetUi(ECallowayUi::Place); if (Widget.IsValid()) Widget->Refresh(); }
/** Langsam um den Wagen herum, immer von der Strassenseite, damit keine Hauswand im Bild steht. */
void ACallowayMode::FrameShow(float DeltaSeconds)
{
	if (ShownCar() < 0 || !Show[ShowPick]) return;
	ShowTurn += DeltaSeconds; const ACallowayCar* C = Show[ShowPick]; const FVector At = C->GetActorLocation(), Open = -C->GetActorRightVector();
	const FVector Way = FRotator(0, Open.Rotation().Yaw - 48.f + 62.f * FMath::Sin(ShowTurn * .22f), 0).Vector(), Left = FVector::CrossProduct(Way, FVector::UpVector);
	const FVector Look = At + Left * 105.f; Shot(Look + Way * 640.f + FVector(0, 0, 62), Look + FVector(0, 0, 4), 50.f, C, true); // links im Bild steht die Tafel
}
void ACallowayMode::BuyShown()
{
	const int32 Good = ShownCar(); if (Good < 0 || !Game().BuyCar(ShowShop, Good, ShowColor)) return;
	// Der Wagen am Strassenrand ist ab jetzt der eigene, der alte steht in der Garage
	const FTransform T = Show[ShowPick]->GetActorTransform(); Show[ShowPick]->Destroy(); Show.RemoveAt(ShowPick); ShowGoods.RemoveAt(ShowPick);
	SyncCar(); if (Car) { Car->Halt(); Car->SetActorTransform(T); }
	const calloway::FShop& S = calloway::Shops()[static_cast<size_t>(ShowShop)]; if (!bThanked && !S.Thanks.empty()) { bThanked = true; Mutter(S.Thanks.front()); }
	Say(UStr(calloway::Goods()[static_cast<size_t>(Good)].Name) + TEXT(" gehört dir. Er steht vor der Tür."), 4.f); SetUi(ECallowayUi::Play);
}
void ACallowayMode::TestDrive()
{
	const int32 Good = ShownCar(); if (Good < 0 || bDriving) return;
	ACallowayCar* C = Show[ShowPick]; const calloway::FCarType& Type = calloway::Cars()[static_cast<size_t>(calloway::FindCar(calloway::Goods()[static_cast<size_t>(Good)].Ref))];
	SetUi(ECallowayUi::Play); Show.RemoveAt(ShowGoods.Find(Good)); ShowGoods.RemoveAt(ShowGoods.Find(Good)); if (OwnCar) DropStolen();
	TestSpot = C->GetActorTransform(); TestGood = Good; TestUntil = GetWorld()->GetTimeSeconds() + 100.f; bTest = true;
	C->TakeOver(); C->Tune(Type.TopKmh / .036f, Type.Accel, Type.Turn); OwnCar = Car; Car = C; GetIn();
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) { PC->SetControlRotation(FRotator(-8, Car->GetActorRotation().Yaw, 0)); PC->SetViewTargetWithBlend(View(), .35f); }
	Say(TEXT("Probefahrt: eine Runde um den Block. Steig aus, wenn du genug hast."), 4.f);
}
float ACallowayMode::TestLeft() const { return bTest ? FMath::Max(0.f, TestUntil - static_cast<float>(GetWorld()->GetTimeSeconds())) : 0.f; }
void ACallowayMode::UpdateTest()
{
	if (!bTest || bFadeOut) return;
	if (bDriving && TestLeft() > 0.f && FVector::Dist2D(Car->GetActorLocation(), TestSpot.GetLocation()) < 120000.0) return;
	FadeRide = FadeTest; bFadeOut = true;
}
/** Zurueck beim Haendler, im Dunkeln der Blende. */
void ACallowayMode::EndTest()
{
	if (!bTest) return;
	const bool bBent = Car && Car->Damage() > .12f; if (bDriving) EnterOrLeaveCar();
	DropStolen(); const FVector At = TestSpot.GetLocation(), Side = TestSpot.GetRotation().RotateVector(FVector(0, 1, 0)); const FRotator Yaw = (-Side).Rotation();
	if (!Boss->TeleportTo(ACallowayCity::Stand(GetWorld(), At + Side * 260.f), Yaw)) SetOnStreet(At);
	PlaceTeam(Boss->GetActorLocation(), Yaw.Yaw); Trail.Reset(); LastGood.Reset(); if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) { PC->SetControlRotation(FRotator(-8, Yaw.Yaw, 0)); PC->SetViewTarget(View()); }
	ShowShop = -2; SpotShop = -1; UpdateSpots(); PlaceShop = ShowShop; PlaceHideout = PlaceEstate = -1; // die Ausstellung steht wieder vollzaehlig da
	Say(bBent ? TEXT("Die Beule geht aufs Haus. Diesmal.") : TEXT("Und? Passt er zu dir?"), 3.f);
	if (ShowShop >= 0 && !InCombat() && Game().ShopOpen(ShowShop)) ShowCar(TestGood);
}
