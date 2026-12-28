// Die Beerdigung in der Vorgeschichte: offenes Grab, Sarg in den Gurten, Kranz und die Trauergaeste. Alles steht schon da, bevor man das Tor erreicht, und genau dort, wo auch der Film es zeigt.
#include "CallowayMode.h"
#include "CallowayCity.h"
#include "CallowayFighter.h"
#include "CallowayInstance.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Core/CallowayFilm.h"

ACallowayFighter* ACallowayMode::Mourner(const FString& Name) const
{
	for (const FMourner& M : Mourners) if (ACallowayFighter* X = M.Who.Get()) if (X->DisplayName == Name && !X->bDown) return X;
	return nullptr;
}
void ACallowayMode::UpdateFuneral(float DeltaSeconds)
{
	namespace Fi = calloway::film; const calloway::FGame& G = Game(); const Fi::FFilm* F = Fi::Film("beerdigung"); if (!Boss || !City || !F || F->Ort < 0) return;
	// Wo die Mission gerade ist: davor haengt der Sarg noch in den Gurten, danach liegt er unten
	int32 FilmAt = -1, OwnAt = -1; if (G.Active == -1 && !G.StoryDone() && !bPhotos) { const std::vector<calloway::FStep>& All = G.Mission().Steps; for (int32 I = 0; I < static_cast<int32>(All.size()); ++I) if (All[static_cast<size_t>(I)].Kind == calloway::EStep::Film && All[static_cast<size_t>(I)].Who == F->Id) FilmAt = I; else if (All[static_cast<size_t>(I)].Kind == calloway::EStep::Film && All[static_cast<size_t>(I)].Who == "zweites_grab") OwnAt = I; }
	const bool bWanted = FilmAt >= 0 && G.StepIndex <= FilmAt + 2 && Ui != ECallowayUi::Menu, bThere = Mourners.Num() > 0 || GraveThings.Num() > 0;
	const calloway::FLocation& L = calloway::Locations()[static_cast<size_t>(F->Ort)]; const FVector Mid = ACallowayCity::ToPlan(ACallowayCity::CellCenter(L.CellX, L.CellY)); const float Twist = ACallowayCity::Twist(Mid);
	const auto Spot = [&Mid](const Fi::FPunkt& P, float High) { const FVector W = ACallowayCity::ToWorld(FVector(Mid.X + P.X * 100.f, Mid.Y + P.Y * 100.f, 0)); return FVector(W.X, W.Y, High); };
	const double Away = FVector::Dist2D(View()->GetActorLocation(), Spot({-8.4f, -14.9f, 0.f}, 0.f));
	// Der Grabstein kommt erst spaeter: solange das Grab offen ist oder noch bevorsteht, und solange man es sehen koennte, steht dort keiner
	// Lucians eigener Stein steht gleich nach seiner eigenen Beerdigung da, neben dem von Elias
	if (FilmAt >= 0 || bThere) City->ShowGraves(FilmAt >= 0 && G.StepIndex > FilmAt + 2 && !bThere, OwnAt >= 0 && G.StepIndex > OwnAt);
	if (!bWanted)
	{
		if (!bThere || (Away < 14000. && Ui != ECallowayUi::Menu && !Reel)) return;
		for (const FMourner& M : Mourners) if (ACallowayFighter* X = M.Who.Get()) if (X != Partner && X != Rider) X->Destroy();
		for (const TWeakObjectPtr<AActor>& A : GraveThings) if (AActor* X = A.Get()) X->Destroy();
		Mourners.Reset(); GraveThings.Reset(); CoffinThing = nullptr; return;
	}
	// Nach der Trauerfeier ist das Bild kurz schwarz. Danach ist das Grab zu, und nur wer noch etwas zu sagen hat, ist geblieben.
	const bool bShut = G.StepIndex > FilmAt; const std::vector<calloway::FStep>& Steps = G.Mission().Steps;
	const auto Stays = [&](const FString& Name) { if (!bShut) return true; for (int32 I = G.StepIndex; I <= FilmAt + 2 && I < static_cast<int32>(Steps.size()); ++I) if (Steps[static_cast<size_t>(I)].Kind == calloway::EStep::Talk && UStr(Steps[static_cast<size_t>(I)].Who) == Name) return true; return false; };
	const bool bTurns = bThere && bShut != bGraveShut;
	if (bTurns)
	{
		for (int32 I = Mourners.Num() - 1; I >= 0; --I) { ACallowayFighter* X = Mourners[I].Who.Get(); if (X && (X == Partner || X == Rider || Stays(X->DisplayName))) continue; if (X) X->Destroy(); Mourners.RemoveAt(I); }
		for (const TWeakObjectPtr<AActor>& A : GraveThings) if (AActor* X = A.Get()) X->Destroy();
		GraveThings.Reset(); CoffinThing = nullptr;
	}
	if (!bThere || bTurns)
	{
		if (!bTurns && (Away > 26000. || !City->IsBuilt())) return;
		bGraveShut = bShut;
		const auto Thing = [&](const TCHAR* Name, const Fi::FPunkt& P, float High, float Yaw) -> AActor*
		{
			UStaticMesh* What = UCallowayInstance::Model(Name); AStaticMeshActor* A = What ? GetWorld()->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), Spot(P, High), FRotator(0, Yaw + Twist, 0)) : nullptr; if (!A) return nullptr;
			UStaticMeshComponent* C = A->GetStaticMeshComponent(); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(What); C->SetCollisionProfileName(TEXT("NoCollision")); GraveThings.Add(A); return A;
		};
		constexpr float Lawn = 24.f; Thing(bShut ? TEXT("SM_GrabZu") : TEXT("SM_GrabBereit"), {-8.4f, -14.9f, 0.f}, Lawn, 90.f); Thing(TEXT("SM_Kranz"), {-9.6f, -11.6f, 0.f}, Lawn, -90.f); if (!bShut) CoffinThing = Thing(TEXT("SM_SargGurt"), {-8.4f, -14.9f, 0.f}, Lawn + 13.f, 90.f);
		// Niemand laeuft durch die Grube oder den Erdhaufen
		for (const FVector4& B : {FVector4(-8.4, -14.9, 1.5, 2.9), FVector4(-6.55, -14.75, 1.3, 2.1)}) if (bShut && B.X > -7.) continue; else if (AActor* A = Thing(TEXT("SM_Kranz"), {static_cast<float>(B.X), static_cast<float>(B.Y), 0.f}, Lawn + 40.f, 0.f))
		{
			UStaticMeshComponent* C = Cast<AStaticMeshActor>(A)->GetStaticMeshComponent(); C->SetStaticMesh(UCallowayInstance::Shape(TEXT("Cube"))); C->SetVisibility(false); C->SetWorldScale3D(FVector(B.Z, B.W, .8)); C->SetCollisionProfileName(TEXT("BlockAll")); C->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		}
		for (int32 I = 0; I < static_cast<int32>(F->Rollen.size()); ++I)
		{	// Lucian und Isaak kommen erst mit dem Wagen
			const Fi::FRolle& R = F->Rollen[static_cast<size_t>(I)]; if (R.Name == "Lucian" || R.Name == "Isaak Brandt" || bTurns || !Stays(UStr(R.Name))) continue;
			const FString Name = UStr(R.Name); FMourner M; M.At = Spot(R.Ort, Lawn + 92.f); M.Yaw = R.Grad + Twist; ACallowayFighter* X = SpawnLike(R.Look.empty() ? Name : UStr(R.Look), M.At); if (!X) continue;
			X->DisplayName = Name; X->bWalks = false; X->Headwear(R.Hut); X->bBrolly = R.Haltung == 3; X->Mourn(R.Trauer); X->SetActorLocationAndRotation(M.At, FRotator(0, M.Yaw, 0)); X->GetCharacterMovement()->SetMovementMode(MOVE_Walking); M.Who = X; Mourners.Add(M);
		}
	}
	// Nach einem Gespraech dreht sich jeder wieder zum Grab
	for (const FMourner& M : Mourners) if (ACallowayFighter* X = M.Who.Get()) if (X != Partner && Ui == ECallowayUi::Play && !X->bDown) { X->bWalks = false; X->SetActorRotation(FMath::RInterpConstantTo(X->GetActorRotation(), FRotator(0, M.Yaw, 0), DeltaSeconds, 90.f)); }
}
