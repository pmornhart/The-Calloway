// Alle Figuren: Lucian, seine Bodyguards, die Gegner und Gespraechspartner.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Core/CallowayCore.h"
#include "CallowayFighter.generated.h"

class UCameraComponent;
class USpringArmComponent;
class UPointLightComponent;
class UStaticMeshComponent;

UENUM()
enum class ECallowayRole : uint8 { Boss, Guard, Enemy, Civilian };

UCLASS()
class ACallowayFighter : public ACharacter
{
	GENERATED_BODY()
public:
	ACallowayFighter();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void Destroyed() override;

	void Setup(ECallowayRole InRole, const calloway::FFighterStats& InStats, const FLinearColor& Suit, bool bHat, bool bWoman, const FString& InName);
	void SetStats(const calloway::FFighterStats& InStats);
	/** Schuss mit Trefferentscheidung; Aim ist der Zielpunkt. */
	bool Shoot(const FVector& Aim, ACallowayFighter* Victim);
	/** Waffe in der Hand, Form wie im Spielkern: Pistole, Revolver, Flinte, Karabiner, Trommel, Fluesterpistole. */
	void SetGun(int32 Form);
	/** Kleidung des Bosses. Shape: 0 Fedora, 1 Melone, 2 Zylinder, 3 Strohhut. Schuhe ohne Farbe bleiben unsichtbar. */
	void SetOutfit(const FLinearColor& Suit, const FLinearColor& Hat, int32 Shape, bool bShoes, const FLinearColor& Shoes);
	void Hurt(float Damage);
	void Revive();
	/** Sitzt im Wagen: unsichtbar, unverwundbar und am Wagen befestigt. nullptr = steigt aus. */
	void Ride(AActor* Car);
	bool IsRiding() const { return bRiding; }

	ECallowayRole Kind = ECallowayRole::Civilian;
	calloway::FFighterStats Stats{100.f, 10.f, 1.f};
	float Health = 100.f;
	bool bDown = false;
	FString DisplayName;
	/** Folgeposition der Bodyguards, vom Spielmodus gesetzt. */
	FVector FollowTarget = FVector::ZeroVector;
	/** Passanten: gehen zu FollowTarget, bei Schuessen rennen sie. */
	bool bWalks = false, bPanic = false;
	/** Gegner in Reichweite, vom Spielmodus gesetzt. */
	TWeakObjectPtr<ACallowayFighter> Target;

	UPROPERTY() TObjectPtr<USpringArmComponent> Arm;
	UPROPERTY() TObjectPtr<UCameraComponent> Camera;

private:
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Head;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Hair;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Brim;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Crown;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Gun;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> ShoeL;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> ShoeR;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Tracer;
	UPROPERTY() TObjectPtr<UPointLightComponent> Flash;
	float NextShot = 0.f, FlashOff = 0.f, LastHurt = -99.f, ReviveAt = 0.f, StrafeFlip = 0.f, StrafeSide = 1.f, CombatUntil = 0.f;
	int32 GunForm = 0, HatShape = 0, LastStep = 0;
	float Stride = 0.f;
	FVector AimPoint = FVector::ZeroVector;
	bool bMetaHuman = false, bDressed = false, bWearsHat = false, bRiding = false;
	UPROPERTY() TObjectPtr<AActor> MetaHuman;
	UStaticMeshComponent* Part(const TCHAR* PartName);
	/** Haengt /Game/Personen/<Name>/BP_<Name> an das Bewegungsskelett. false = gibt es (noch) nicht. */
	bool WearMetaHuman(const FString& InName);
	void Tint(UStaticMeshComponent* To, const TCHAR* Shape, const FLinearColor& Color, const TCHAR* Material);
	void Dress();
	void Think(float DeltaSeconds);
};
