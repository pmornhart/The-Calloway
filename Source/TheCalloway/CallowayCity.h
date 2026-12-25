// Port Halden: baut die komplette Nachtstadt beim Start aus Code (immer dieselbe Stadt).
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/CallowayCore.h"
#include "CallowayCity.generated.h"

class UInstancedStaticMeshComponent;
class UExponentialHeightFogComponent;
class UDirectionalLightComponent;
class USkyLightComponent;
class UPointLightComponent;
class UPostProcessComponent;

UCLASS()
class ACallowayCity : public AActor
{
	GENERATED_BODY()
public:
	static constexpr int32 CellsX = calloway::kCellsX, CellsY = calloway::kCellsY;
	static constexpr float CellSize = calloway::kCellMeters * 100.f;
	static constexpr float Street = 2000.f;

	ACallowayCity();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	/** Treffpunkt eines Ortes: auf der Strasse vor dem Gebaeude. */
	static FVector LocationPoint(int32 Location);
	static FVector CellCenter(int32 X, int32 Y);
	static FVector PagePoint(int32 Page);
	static FVector ShopPoint(int32 Shop);
	static FVector HideoutPoint(int32 Hideout);
	static FVector EstatePoint(int32 Estate);
	/** Parkposition am rechten Rand der naechsten Strasse, dazu die Fahrtrichtung. */
	static FTransform Parking(const FVector& Near);
	/** Leuchtende Pfeile auf der Strasse bis zum Ziel. Leere Liste blendet sie aus. */
	void ShowRoute(const TArray<FVector>& Points);

private:
	UPROPERTY() TObjectPtr<UDirectionalLightComponent> Moon;
	UPROPERTY() TObjectPtr<USkyLightComponent> Sky;
	UPROPERTY() TObjectPtr<UExponentialHeightFogComponent> Fog;
	UPROPERTY() TObjectPtr<UPostProcessComponent> Look;
	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Rain;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Navi;
	// Tausende Laternen und Schilder leuchten, aber nur die naechsten bekommen ein echtes Licht.
	struct FSpot { FVector At; FLinearColor Color; float Candela, Radius; };
	static constexpr int32 PoolSize = 72, NaviSize = 26;
	TArray<FSpot> Spots;
	TArray<int32> Lit;
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> Pool;
	float NextLights = 0.f;
	void UpdateLights(const FVector& Eye);

	UInstancedStaticMeshComponent* Batch(const TCHAR* Shape, const TCHAR* Material, bool bCollision, bool bShadow);
	static void Box(UInstancedStaticMeshComponent* To, const FVector& Center, const FVector& Size);
	void Lamp(const FVector& At, const FLinearColor& Color, float Candela, float Radius);
	void Neon(const FString& Text, const FVector& At, const FRotator& Rotation, float Size, const FColor& Color);
	void Limousine(const FVector& At, UInstancedStaticMeshComponent* Paint, UInstancedStaticMeshComponent* Glass, UInstancedStaticMeshComponent* Glow);
};
