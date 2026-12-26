// Mitfahrer und Leibwächter gehen selbst zu ihrer Tür, steigen ein und wieder aus. Lucian wartet so lange mit dem Losfahren.
#include "CallowayMode.h"
#include "CallowayCar.h"
#include "CallowayCity.h"
#include "CallowayFighter.h"
#include "CallowayInstance.h"
#include "Engine/World.h"

bool ACallowayMode::Rushed() const
{
	const calloway::EStep K = Game().Step().Kind; return InCombat() || Game().Heat > 0.f || bTest || ArrestStep > 0 || K == calloway::EStep::Chase || K == calloway::EStep::Race;
}
void ACallowayMode::WaitForTeam(float Seconds) { WaitUntil = GetWorld()->GetTimeSeconds() + Seconds; }
void ACallowayMode::PutBeside(ACallowayFighter& Who)
{
	const ACallowayCar* C = Cast<ACallowayCar>(Who.GetAttachParentActor()); if (!C) C = Car; if (!C) { Who.Ride(nullptr); return; }
	bool bFirstLeft = false; for (int32 I = 0; I < Guards.Num(); ++I) if (Guards[I] == &Who) bFirstLeft = I % 2 == 0; // sie verteilen sich auf beide Seiten
	Who.Ride(nullptr);
	for (int32 I = 0; I < 2; ++I)
	{
		const bool bLeft = bFirstLeft == (I == 0); const FCarPlace P = C->RearPlace(bLeft); const FVector Way = C->GetActorRightVector() * (bLeft ? -1. : 1.), At = C->GetActorLocation() + C->GetActorForwardVector() * (P.Handle.X + 10.) + Way * 175.;
		if (Who.TeleportTo(ACallowayCity::Beside(GetWorld(), C->GetActorLocation(), At), FRotator(0, Way.Rotation().Yaw, 0))) break;
	}
	UCallowayInstance::SoundAt(this, TEXT("Wagentuer"), Who.GetActorLocation(), .7f, 3000.f, 1.f);
}
void ACallowayMode::LetOut(ACallowayFighter& Who)
{
	const float Now = GetWorld()->GetTimeSeconds();
	if (Who.RideStage() == ECallowayRide::Sits && FrontSeat.Get() == &Who && FrontCar.IsValid() && FrontCar->DoorFree(false)) { Who.LeaveCar(Rushed() ? 1.2f : 2.1f); return; }
	if (Now >= NextOut) { NextOut = Now + .5f; PutBeside(Who); }
}
void ACallowayMode::UpdateRiders()
{
	bWaits = false; if (!Car || !Boss || bPhotos) return;
	const float Now = GetWorld()->GetTimeSeconds(), Pace = Rushed() ? 1.2f : 2.1f, Fast = FMath::Abs(Car->Speed);
	// Die Beifahrertuer folgt der Hand dessen, der sie benutzt
	{
		const float Open = FrontSeat.IsValid() ? FrontSeat->DoorOpen() : 0.f;
		if (FrontCar.IsValid() && (Open > 0.f || Door2Was > 0.f)) FrontCar->SwingDoor(Open, false);
		if (FrontCar.IsValid() && (Open > .04f) != (Door2Was > .04f)) UCallowayInstance::SoundAt(this, TEXT("Wagentuer"), FrontCar->GetActorLocation(), Open > .04f ? .5f : .9f, 3000.f, Open > .04f ? 1.25f : 1.f);
		Door2Was = Open;
	}
	if (Goes && !Goes->IsRiding() && !Goes->IsBoarding()) { ACallowayFighter* W = Goes; Goes = nullptr; W->WalkPace = 150.f; AddWalker(W); }
	if (Partner && !bPartnerIsGuard && Partner->bWalks && !Partner->IsRiding() && !Partner->IsBoarding())
	{	// Er ist am Ziel ausgestiegen und geht zum Treffpunkt. Kommt er nicht durch, steht er dort, sobald niemand hinsieht.
		if (FVector::Dist2D(Partner->GetActorLocation(), Partner->FollowTarget) < 70.0) Partner->bWalks = false;
		else if (Now > PartnerUntil && !InSight(Partner->GetActorLocation()) && !InSight(Partner->FollowTarget)) { Partner->bWalks = false; Partner->TeleportTo(ACallowayCity::Stand(GetWorld(), Partner->FollowTarget), Partner->GetActorRotation()); }
	}
	const bool bAboard = (bDriving || bBoards) && !Car->bAfloat && !Boss->bDown && !bStay; const FVector At = Car->GetActorLocation();
	const auto Wait = [this](const ACallowayFighter& Who, bool bOut) { if (!bWaits || bWaitOut) { WaitName = Who.DisplayName; bWaitOut = bOut; } bWaits = true; };
	TArray<ACallowayFighter*> Team; Team.Add(Goes); Team.Add(Partner); Team.Add(Rider); for (ACallowayFighter* G : Guards) if (G != Partner) Team.Add(G);
	for (ACallowayFighter* W : Team)
	{
		if (!W || W->bDown) continue; const ECallowayRide Stage = W->RideStage(); const bool bInside = W->IsRiding() && (Stage == ECallowayRide::None || Stage == ECallowayRide::Sits);
		if (!bAboard || W == Goes || W == Partner)
		{
			if (Stage == ECallowayRide::Walk) W->LeaveCar();
			else if (bInside && Fast < 60.f && !Car->bAfloat && (!bDriving || !Rushed())) LetOut(*W);
			else if (Stage == ECallowayRide::Out && !Rushed()) Wait(*W, true);
			continue;
		}
		if (bInside) { if (Stage == ECallowayRide::None && FrontSeat.Get() == W) SeatNext(*W); continue; } // rechts war kein Platz fuer die Tuer: Er ist hinten hineingeschluepft und rutscht nach vorn
		if (Stage == ECallowayRide::In || Stage == ECallowayRide::Out) { if (!Rushed()) Wait(*W, false); continue; }
		const double Far = FVector::Dist2D(W->GetActorLocation(), At); const bool bHolds = !Rushed() && Now < WaitUntil && Far < 2600.0; if (bHolds) Wait(*W, false);
		if (Stage == ECallowayRide::Walk) { if (bDriving && Fast > 120.f && !bHolds) W->LeaveCar(); else continue; }
		if (!Car->Cabin() || !W->HasFigure()) { if (Far < 900.0) SeatNext(*W); continue; } // Modelle fehlen: wie frueher
		if (bDriving && Fast > 60.f)
		{	// Er faehrt schon. Im Kampf springen sie auf, sonst holt der Wagen sie erst ein, wenn es niemand sieht.
			if (!bHolds && ((Rushed() && Fast > 120.f && Far < 900.0) || Far > 3000.0 || !InSight(W->GetActorLocation()))) SeatNext(*W);
			continue;
		}
		if (Far > 900.0) continue; // kommt noch angelaufen
		ACallowayFighter* Front = FrontSeat.IsValid() && FrontSeat.Get() != W && (FrontSeat->RideStage() != ECallowayRide::None || FrontSeat->IsRiding()) ? FrontSeat.Get() : nullptr;
		if (W == Rider && Front) { if (Front->RideStage() == ECallowayRide::Sits && Guards.Contains(Front)) { Front->LeaveCar(Pace); WaitForTeam(12.f); } continue; } // der Leibwaechter macht vorn Platz und geht nach hinten
		if (!Front && (W == Rider || !Rider))
		{
			FrontSeat = W; FrontCar = Car; const bool bDoor = Car->DoorFree(false); W->EnterCar(Car->Cabin(), bDoor ? Car->Place(false) : Car->RearPlace(true), Pace, !bDoor);
		}
		else W->EnterCar(Car->Cabin(), Car->RearPlace(FVector::DotProduct(W->GetActorLocation() - At, Car->GetActorRightVector()) < 0.0), Pace, true);
	}
}
