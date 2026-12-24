// Regie: verbindet Spielkern, Stadt und Figuren. Steuert Missionen, Gespraeche, Telefon und Speichern.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "Core/CallowayCore.h"
#include "CallowayMode.generated.h"

class ACallowayCar;
class ACallowayCity;
class ACallowayFighter;
class ACameraActor;
class AStaticMeshActor;
class SCallowayUi;
class UAudioComponent;
class UCallowayInstance;
class USoundBase;

enum class ECallowayUi : uint8 { Menu, Play, Phone, Talk };

UCLASS()
class ACallowayPlayer : public APlayerController
{
	GENERATED_BODY()
public:
	virtual void PlayerTick(float DeltaTime) override;
private:
	float Zoom = 0.f;
	void Walk(ACallowayFighter& Boss, float DeltaTime);
	void Drive(ACallowayCar& Car, float DeltaTime);
	float LookIdle = 0.f;
};

UCLASS()
class ACallowayMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	ACallowayMode();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void RestartPlayer(AController* NewPlayer) override {}

	calloway::FGame& Game() const;
	UCallowayInstance& Instance() const;
	ACallowayFighter* GetBoss() const { return Boss; }
	const TArray<TObjectPtr<ACallowayFighter>>& GetGuards() const { return Guards; }
	const TArray<TObjectPtr<ACallowayFighter>>& GetEnemies() const { return Enemies; }

	// --- fuer die Oberflaeche ---
	ECallowayUi Ui = ECallowayUi::Menu;
	void StartGame(bool bNew);
	void Quit();
	void SetUi(ECallowayUi In);
	void TogglePhone();
	void Interact();
	void NextLine();
	void Choose(int32 Index);
	/** Schnellreise, nur zu eigenen Geschaeften. */
	void Ride(int32 Location);
	void CallCar();
	void EnterOrLeaveCar();
	bool Driving() const { return bDriving; }
	bool CanEnterCar() const;
	ACallowayCar* GetCar() const { return Car; }
	/** Eine Zeile Hilfe zum aktuellen Schritt. */
	FString Hint() const;
	bool InCombat() const { return Enemies.Num() > 0; }
	bool Ringing() const;
	bool CanTalk() const;
	bool OnPhoneCall() const { return bCall && Ui == ECallowayUi::Talk; }
	bool ShowsChoices() const { return Ui == ECallowayUi::Talk && bChoosing; }
	FString Speaker() const;
	FString Subtitle() const;
	FString Toast() const { return ToastText; }
	float Fade() const { return FadeAlpha; }
	float TargetMeters() const;
	int32 BossCell() const;
	void Blip(const TCHAR* Name) const;
	void Save() const;

private:
	UPROPERTY() TObjectPtr<ACallowayFighter> Boss;
	UPROPERTY() TArray<TObjectPtr<ACallowayFighter>> Guards;
	UPROPERTY() TArray<TObjectPtr<ACallowayFighter>> Enemies;
	UPROPERTY() TObjectPtr<ACallowayFighter> Partner;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Crates;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Beam;
	UPROPERTY() TObjectPtr<ACameraActor> Film;
	UPROPERTY() TObjectPtr<ACallowayCity> City;
	UPROPERTY() TObjectPtr<ACallowayCar> Car;
	UPROPERTY() TObjectPtr<ACallowayCar> Runner;
	UPROPERTY() TArray<TObjectPtr<ACallowayCar>> Traffic;
	UPROPERTY() TArray<TObjectPtr<ACallowayFighter>> Walkers;
	UPROPERTY() TArray<TObjectPtr<ACallowayFighter>> Suspects;
	UPROPERTY() TMap<int32, TObjectPtr<AStaticMeshActor>> PageProps;
	UPROPERTY() TObjectPtr<UAudioComponent> VoicePlayer;
	UPROPERTY() TObjectPtr<UAudioComponent> RingPlayer;
	UPROPERTY() TObjectPtr<UAudioComponent> RainPlayer;
	UPROPERTY() TObjectPtr<UAudioComponent> MusicPlayer;
	TSharedPtr<SCallowayUi> Widget;

	std::vector<calloway::FLine> Lines;
	int32 LineIndex = 0, Chosen = -1, FadeRide = -1;
	FString LastKey;
	TArray<FIntVector> WalkerGoals; // Block x, Block y, Ecke
	float LineTime = 0.f, LineLength = 0.f, NextSpawn = 0.f, ToastUntil = 0.f, FadeAlpha = 0.f, DownSince = -1.f, NextNavi = 0.f, NextPages = 0.f, NextLife = 0.f, PanicUntil = 0.f;
	bool bCall = false, bChoosing = false, bFadeOut = false, bDriving = false, bPartnerIsGuard = false;
	FString ToastText;
	TArray<FVector> Trail;

	ACallowayFighter* SpawnFighter(const FVector& At);
	AStaticMeshActor* SpawnProp(const TCHAR* Shape, const TCHAR* Material, const FVector& At, const FVector& Scale);
	void SyncStep();
	void SyncGuards();
	void UpdateFighters();
	void UpdateMission();
	void UpdateTraffic();
	void UpdateWalkers();
	void UpdatePages();
	void UpdateNavi();
	void SpawnRunner();
	bool StepActive() const;
	void Say(const FString& Text, float Seconds = 3.f);
	AActor* View() const;
	void PlaceTeam(const FVector& At, float Yaw);
	void UpdateFade(float DeltaSeconds);
	void SpawnEnemy(int32 Gang, const FVector& Around);
	void ClearStep();
	void BeginTalk(bool bOnPhone);
	void BeginLine();
	void EndTalk();
	void Frame();
	void Loop(TObjectPtr<UAudioComponent>& Slot, const TCHAR* Name, float Volume);
};
