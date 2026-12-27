#include "CallowayBuehne.h"
#include "CallowayFighter.h"
#include "CallowayInstance.h"
#include "Core/CallowayStueck.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

namespace Bu = calloway::buehne;

ACallowayBuehne::ACallowayBuehne()
{
	PrimaryActorTick.bCanEverTick = true; SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Wurzel")));
	Spot = CreateDefaultSubobject<USpotLightComponent>(TEXT("Scheinwerfer")); Spot->SetupAttachment(GetRootComponent()); Spot->SetMobility(EComponentMobility::Movable); Spot->IntensityUnits = ELightUnits::Candelas; Spot->Intensity = 260.f;
	Spot->LightColor = FColor(255, 226, 182); Spot->AttenuationRadius = 1900.f; Spot->InnerConeAngle = 7.f; Spot->OuterConeAngle = 13.f; Spot->SourceRadius = 8.f; Spot->CastShadows = true; Spot->VolumetricScatteringIntensity = .4f;
}
ACallowayBuehne* ACallowayBuehne::Open(AActor& Host, const FTransform& Frame, float From)
{
	ACallowayBuehne* B = Host.GetWorld()->SpawnActor<ACallowayBuehne>(ACallowayBuehne::StaticClass(), Frame.GetLocation(), FRotator::ZeroRotator); if (!B) return nullptr;
	B->Ground = &Host; B->Home = Frame; B->Now = FMath::Fmod(FMath::Max(0.f, From), Bu::kDauer);
	if (USoundBase* S = UCallowayInstance::Sound(TEXT("Buehne")))
	{
		UAudioComponent* C = NewObject<UAudioComponent>(B); C->bAutoActivate = false; C->bAutoDestroy = false; C->SetSound(S); C->bOverrideAttenuation = true; C->AttenuationOverrides.bAttenuate = true; C->AttenuationOverrides.bSpatialize = true; C->AttenuationOverrides.FalloffDistance = 2600.f;
		C->RegisterComponent(); C->SetWorldLocation(Frame.TransformPosition(FVector(0, 2700, 260))); C->SetVolumeMultiplier(FMath::Max(.001f, .55f * UCallowayInstance::Options().WorldLevel())); C->Play(B->Now); B->Tune = C;
	}
	return B;
}
void ACallowayBuehne::EndPlay(const EEndPlayReason::Type Why)
{
	for (ACallowayFighter* X : Cast) if (IsValid(X)) X->Destroy();
	Cast.Reset(); if (Tune) Tune->Stop();
	Super::EndPlay(Why);
}
/** Weit weg schaut keiner zu: Dann stehen sie still und kosten nichts. */
void ACallowayBuehne::Rest(bool bOn)
{
	if (bRests == bOn) return;
	bRests = bOn; Spot->SetVisibility(!bOn); if (Tune) { if (bOn) Tune->Stop(); else Tune->Play(Now); }
	for (ACallowayFighter* X : Cast) if (IsValid(X)) { X->SetActorHiddenInGame(bOn); X->SetActorTickEnabled(!bOn); }
}
/** Alles, was zwischen diesen beiden Zeiten dran ist. */
void ACallowayBuehne::Play(float From, float To)
{
	const auto Due = [From, To](float T) { return T >= From && T < To; };
	for (const Bu::FTat& X : Bu::Taten) if (Due(X.T) && Cast.IsValidIndex(X.Wer) && IsValid(Cast[X.Wer])) Cast[X.Wer]->Act(X.Was);
	for (const Bu::FSatz& X : Bu::Saetze) if (Due(X.T) && Cast.IsValidIndex(X.Wer) && IsValid(Cast[X.Wer])) Cast[X.Wer]->Talk("", X.Text, X.Lang);
}
void ACallowayBuehne::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds); if (!Ground.IsValid()) { Destroy(); return; }
	const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0); const FVector Eye = Cam ? Cam->GetCameraLocation() : FVector::ZeroVector, Mid = Home.TransformPosition(FVector(0, 2750, 150));
	Rest(FVector::DistSquared(Eye, Mid) > 5200. * 5200.); if (bRests) { Now = FMath::Fmod(Now + DeltaSeconds, Bu::kDauer); return; }
	if (Cast.Num() < Bu::kRollen) // je Bild einer, damit nichts ruckelt
	{
		const int32 I = Cast.Num(); const Bu::FRolle& R = Bu::Rollen[I]; const Bu::FStand S = Bu::Stand(I, Now); FActorSpawnParameters P; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		const FVector At = Home.TransformPosition(FVector(S.X, S.Y, Bu::kHoch + 92.f)); ACallowayFighter* X = GetWorld()->SpawnActor<ACallowayFighter>(ACallowayFighter::StaticClass(), At, FRotator::ZeroRotator, P); Cast.Add(X); Last.Add(At); if (!X) return;
		const FLinearColor Cloth(R.R, R.G, R.B); X->Setup(ECallowayRole::Civilian, {100.f, 0.f, 1.f}, Cloth, false, R.bFrau, UTF8_TO_TCHAR(R.Figur)); X->Dye(Cloth, .92f); if (R.Hut >= 0) X->WearHat(R.Hut, Cloth);
		X->bWalks = false; X->SetActorEnableCollision(false); X->GetCharacterMovement()->SetMovementMode(MOVE_Flying); X->Stage(true); return;
	}
	if (bFear != bScared) { bScared = bFear; if (Tune) { if (bFear) Tune->Stop(); else Tune->Play(Now); } for (ACallowayFighter* X : Cast) if (IsValid(X)) { X->Hush(); X->Act("aufrecht"); X->Act(bFear ? "haende_hoch" : "arme_runter"); X->Act(bFear ? "angst" : "ruhig"); } }
	const float Was = Now; if (!bScared) { Now += DeltaSeconds; Play(Was, Now); if (Now >= Bu::kDauer) { Now -= Bu::kDauer; Play(0.f, Now); if (Tune) Tune->Play(Now); } }
	float Lit = 0.f; int32 Many = 0;
	for (int32 I = 0; I < Cast.Num(); ++I)
	{
		ACallowayFighter* X = Cast[I]; if (!IsValid(X)) continue;
		const Bu::FStand S = Bu::Stand(I, Now); const FVector At = Home.TransformPosition(FVector(S.X, S.Y, Bu::kHoch + 92.f)), Way = DeltaSeconds > 0.f && S.bGeht && !bScared ? (At - Last[I]) / DeltaSeconds : FVector::ZeroVector; const double Pace = Way.Size2D(); Last[I] = At;
		// Das Bewegungsskelett laeuft nur mit Tempo und Schwung, genau wie im Film (ReelPlace)
		UCharacterMovementComponent* Move = X->GetCharacterMovement(); if (Move->MovementMode != MOVE_Flying) Move->SetMovementMode(MOVE_Flying);
		X->SetActorLocationAndRotation(At, FRotator(0, Home.GetRotation().Rotator().Yaw + S.Blick, 0)); if (Pace > 8. && Pace < 400.) { Move->MaxFlySpeed = static_cast<float>(Pace); Move->Velocity = FVector(Way.X, Way.Y, 0); X->AddMovementInput(Way.GetSafeNormal2D()); } else Move->Velocity = FVector::ZeroVector;
		if (FMath::Abs(S.X) < Bu::kVorhang) { Lit += S.X; ++Many; }
	}
	// Der Scheinwerfer von der Galerie folgt denen, die gerade zu sehen sind
	Beam = FMath::FInterpTo(Beam, Many ? Lit / static_cast<float>(Many) : 0.f, DeltaSeconds, 1.6f); const FVector From = Home.TransformPosition(FVector(Beam * .3f, 1500, 640)), On = Home.TransformPosition(FVector(Beam, 2750, 190));
	Spot->SetWorldLocationAndRotation(From, (On - From).Rotation());
}
