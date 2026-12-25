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

	/** Baut den Wagen auf, nur einmal je Wagen rufen. Form wie im Spielkern: 0 Limousine, 1 Coupe, 2 Roadster, 3 Lieferwagen, 4 Staatskarosse. */
	void Paint(const FLinearColor& Color, bool bPlayerCar, int32 Form = 0, bool bInPolice = false);
	/** Hoechsttempo in cm/s, Anzug und Lenkung in Prozent des Startwagens. */
	void Tune(float InTop, int32 AccelPercent, int32 TurnPercent) { Top = InTop; Accel = 10.5f * AccelPercent; Steering = .92f * TurnPercent; }
	/** Eingaben -1 bis 1. Wirkt bis zum naechsten Aufruf. */
	void Drive(float InThrottle, float InSteer, bool bInBrake) { Throttle = InThrottle; Steer = InSteer; bBrake = bInBrake; }
	/** Faehrt selbst durch das Strassenraster, Cruise in cm/s. */
	void StartRoaming(int32 NodeX, int32 NodeY, int32 Direction, float InCruise);
	/** Streife: faehrt an jeder Kreuzung auf dieses Ziel zu. nullptr = normale Runde. */
	void Hunt(const AActor* InPrey);
	bool IsPolice() const { return bPolice; }
	/** Zuletzt hart gerammter Wagen, der Spielmodus liest und leert das. */
	TWeakObjectPtr<ACallowayCar> Rammed;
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
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> BlueLights;
	TWeakObjectPtr<const AActor> Prey;
	bool bPolice = false, bEngineOn = false;
	float NextSkid = 0.f;
	float Top = MaxSpeed, Accel = 1050.f, Steering = 92.f;
	float Throttle = 0.f, Steer = 0.f, Lean = 0.f;
	bool bBrake = false, bRoams = false;
	int32 NX = 0, NY = 0, Dir = 0;
	TArray<FVector> Way;

	/** Motor oder Sirene an- und ausblenden, nur beim Wechsel. */
	void SwitchEngine(bool bOn, float FadeSeconds);
	void Roll(float DeltaSeconds);
	void Roam(float DeltaSeconds);
	UStaticMeshComponent* Part(const TCHAR* Shape, const TCHAR* Material, const FVector& At, const FVector& Size, const FRotator& Rotation, const FLinearColor& Color);
};
