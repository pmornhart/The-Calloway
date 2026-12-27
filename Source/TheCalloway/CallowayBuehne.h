// Das Theaterstueck auf der Buehne (Ablauf in Core/CallowayStueck.h): drei Schauspieler, ein Scheinwerfer, Musik. Haengt an einem eingerichteten Haus und verschwindet mit ihm.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CallowayBuehne.generated.h"

class ACallowayFighter;
class UAudioComponent;
class USpotLightComponent;

UCLASS()
class ACallowayBuehne : public AActor
{
	GENERATED_BODY()
public:
	ACallowayBuehne();
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Why) override;
	/** Laesst das Stueck in diesem Haus laufen. Frame: Mitte der Haustuer, X laengs der Wand, Y hinein. Host: Mit ihm endet alles. From: ab dieser Sekunde. */
	static ACallowayBuehne* Open(AActor& Host, const FTransform& Frame, float From);
	/** Es wird geschossen: Sie bleiben stehen und nehmen die Haende hoch. */
	bool bFear = false;

private:
	void Play(float From, float To);
	void Rest(bool bOn);
	UPROPERTY() TArray<TObjectPtr<ACallowayFighter>> Cast;
	UPROPERTY() TObjectPtr<USpotLightComponent> Spot;
	UPROPERTY() TObjectPtr<UAudioComponent> Tune;
	TWeakObjectPtr<AActor> Ground; FTransform Home; TArray<FVector> Last; float Now = 0.f, Beam = 0.f; bool bRests = false, bScared = false;
};
