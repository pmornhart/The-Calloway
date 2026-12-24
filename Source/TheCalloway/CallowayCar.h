// Alle Autos: Lucians Wagen, der Verkehr und die Fluchtwagen. Die Stadt ist eben, deshalb genuegt eine einfache, verlaessliche Fahrphysik.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "CallowayCar.generated.h"

class UAudioComponent;
class UBoxComponent;
class UCameraComponent;
class USpotLightComponent;
class USpringArmComponent;
class UStaticMeshComponent;

UCLASS()
class ACallowayCar : public APawn
{
	GENERATED_BODY()
public:
	static constexpr float MaxSpeed = 2200.f; // 79 km/h; der Spielzeit-Test rechnet mit 13 m/s im Schnitt
	ACallowayCar();
	virtual void Tick(float DeltaSeconds) override;

	void Paint(const FLinearColor& Color, bool bPlayerCar);
	/** Eingaben -1 bis 1. Wirkt bis zum naechsten Aufruf. */
	void Drive(float InThrottle, float InSteer, bool bInBrake) { Throttle = InThrottle; Steer = InSteer; bBrake = bInBrake; }
	/** Faehrt selbst durch das Strassenraster, Cruise in cm/s. */
	void StartRoaming(int32 NodeX, int32 NodeY, int32 Direction, float InCruise);
	void StopRoaming() { bRoams = false; Drive(0, 0, true); }

	float Speed = 0.f, Cruise = 0.f;
	/** Vom Spielmodus gesetzt: Vor dem Wagen steht etwas. */
	bool bBlocked = false;
	float StuckTime = 0.f, PatienceUntil = 0.f;
	UPROPERTY() TObjectPtr<USpringArmComponent> Arm;
	UPROPERTY() TObjectPtr<UCameraComponent> Camera;

private:
	UPROPERTY() TObjectPtr<UBoxComponent> Hull;
	UPROPERTY() TObjectPtr<USpotLightComponent> Beams;
	UPROPERTY() TObjectPtr<UAudioComponent> Engine;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Parts;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> BrakeLights;
	float Throttle = 0.f, Steer = 0.f, Lean = 0.f;
	bool bBrake = false, bRoams = false;
	int32 NX = 0, NY = 0, Dir = 0;
	TArray<FVector> Way;

	void Roll(float DeltaSeconds);
	void Roam(float DeltaSeconds);
	UStaticMeshComponent* Part(const TCHAR* Shape, const TCHAR* Material, const FVector& At, const FVector& Size, const FRotator& Rotation, const FLinearColor& Color);
};
