// Regie: verbindet Spielkern, Stadt und Figuren. Steuert Missionen, Gespraeche, Telefon und Speichern.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "Core/CallowayCore.h"
#include "Core/CallowayKarte.h"
#include "Core/CallowaySzene.h"
#include "Core/CallowayWetter.h"
#include "CallowayMode.generated.h"

class ACallowayCar;
class ACallowayCity;
class ACallowayFighter;
class ACameraActor;
class AStaticMeshActor;
class SCallowayUi;
class UAudioComponent;
class UPointLightComponent;
class UCallowayInstance;
class USoundBase;

enum class ECallowayUi : uint8 { Menu, Play, Phone, Talk, Place };

UCLASS()
class ACallowayPlayer : public APlayerController
{
	GENERATED_BODY()
public:
	ACallowayPlayer() { bShouldPerformFullTickWhenPaused = true; } // sonst liesse sich die Pause nicht mehr beenden
	virtual void PlayerTick(float DeltaTime) override;
private:
	void MouseMove(float& X, float& Y) const;
	float Zoom = 0.f;
	void Walk(ACallowayFighter& Boss, float DeltaTime);
	void Drive(ACallowayCar& Car, float DeltaTime);
	float LookIdle = 0.f;
	/** Beim Oeffnen des Telefons schwenkt die Kamera nach schraeg vorn, danach zurueck. */
	bool bPhoneLook = false;
	FRotator LookBefore = FRotator::ZeroRotator;
	void PhoneLook(ACallowayFighter& Boss, bool bOpen, float DeltaTime);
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
	void PauseGame();
	/** Nach dem Verstellen der Lautstaerke, auch waehrend das Spiel steht. */
	void SoundCheck();
	/** Holt den Stand zurueck, den ein neues Spiel zur Seite gelegt hat. */
	void RestoreSave();
	void Interact();
	void NextLine();
	void Choose(int32 Index);
	/** Schnellreise, nur zu eigenen Geschaeften. */
	void Ride(int32 Location);
	void CallCar();
	void EnterOrLeaveCar();
	bool Driving() const { return bDriving; }
	bool CanEnterCar() const;
	/** Steht ein fremder Wagen griffbereit, den man sich nehmen kann? */
	bool CanStealCar() const;
	/** Zuschlagen: dreht den Boss zum naechsten Ziel und holt aus. */
	void Strike();
	ACallowayCar* GetCar() const { return Car; }
	/** Eine Zeile Hilfe zum aktuellen Schritt. */
	FString Hint() const;
	/** Beim Fotolauf zaehlen Maus und Tasten nicht. */
	bool TakesPhotos() const { return bPhotos; }
	bool InCombat() const { return Enemies.Num() > 0; }
	bool Ringing() const;
	bool CanTalk() const;
	bool OnPhoneCall() const { return bCall && Ui == ECallowayUi::Talk; }
	/** Wer gerade anruft oder am Telefon ist. */
	FString Caller() const;
	/** Laden oder Versteck, vor dem der Boss steht, sonst -1. */
	int32 NearShop() const { return SpotShop; }
	int32 NearHideout() const { return SpotHideout; }
	/** Offenes Menue: der Laden oder das Versteck, sonst -1. */
	int32 OpenShop() const { return Ui == ECallowayUi::Place ? PlaceShop : -1; }
	int32 OpenHideout() const { return Ui == ECallowayUi::Place ? PlaceHideout : -1; }
	int32 OpenEstate() const { return Ui == ECallowayUi::Place ? PlaceEstate : -1; }
	/** Sender wechseln, leer = Radio aus. */
	void Tune(const std::string& Station);
	void BuyHere(int32 Good);
	void SleepHere();
	void BribePolice();
	void SetWaypoint(const FVector& At, const FString& Name);
	void ClearWaypoint() { bWaypoint = false; NextNavi = 0.f; }
	bool HasWaypoint() const { return bWaypoint; }
	void PlayerShot();
	void Reload();
	void NextGun();
	bool ShowsChoices() const { return Ui == ECallowayUi::Talk && bChoosing; }
	FString Speaker() const;
	FString Subtitle() const;
	FString Toast() const { return ToastText; }
	float Fade() const { return FadeAlpha; }
	/** 0 bis 1: schwarze Balken wie im Kino, nur in Szenen. Dann verschwindet auch die Anzeige. */
	float Bars() const { return FilmBars; }
	float TargetMeters() const;
	int32 BossCell() const;
	void Blip(const TCHAR* Name) const;
	void Save() const;
	/** Uhrzeit und Wetter im Spiel. */
	FString Clock() const;
	FString Sky() const;
	/** Fuellt Standort, Ziel und Weg fuer Navi und Handykarte. */
	void MapView(calloway::FKartenblick& Out) const;
	/** Restlicher Weg zum Ziel in Metern, unter 0 ohne Ziel. */
	float RouteMeters() const { return Road.empty() ? -1.f : calloway::WegMeter(Road); }

private:
	UPROPERTY() TObjectPtr<ACallowayFighter> Boss;
	UPROPERTY() TArray<TObjectPtr<ACallowayFighter>> Guards;
	UPROPERTY() TArray<TObjectPtr<ACallowayFighter>> Enemies;
	UPROPERTY() TObjectPtr<ACallowayFighter> Partner;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Crates;
	UPROPERTY() TObjectPtr<AStaticMeshActor> Beam;
	UPROPERTY() TObjectPtr<ACameraActor> Film;
	/** Filmlicht fuer Menue und Szenen: warm von vorn, kalt von hinten. Im freien Spiel aus. */
	UPROPERTY() TObjectPtr<UPointLightComponent> KeyLight;
	UPROPERTY() TObjectPtr<UPointLightComponent> RimLight;
	void FilmLight(bool bOn);
	/** Unschaerfe vor und hinter dem Gesicht. Blende 0: alles scharf. */
	void Focus(const FVector& Eye, const FVector& On, float Blende);
	/** Regieworte des laufenden Satzes, die noch kommen. */
	std::vector<calloway::szene::FWort> Cues;
	float FilmBars = 0.f;
	int32 Cut = 0;
	/** Wer den laufenden Satz spricht, sofern er hier steht. */
	ACallowayFighter* SpeakerHere() const;
	void StartCues(const calloway::FLine& Line);
	void PlayCues(bool bAll);
	void StageScene(bool bOn);
	/** Zimmer der laufenden Szene, sonst nullptr. Es steht hoch ueber der Stadt, damit niemand hineinlaeuft. */
	const calloway::szene::FRaum* Room = nullptr;
	bool bInRoom = false;
	FVector RoomAt = FVector::ZeroVector;
	FTransform BossBack, PartnerBack;
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> RoomProps;
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> RoomLights;
	bool EnterRoom(const calloway::szene::FRaum& In);
	void LeaveRoom();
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
	/** Klangkulisse: Schleifen je Gegend, die ineinander uebergehen. */
	UPROPERTY() TArray<TObjectPtr<UAudioComponent>> Beds;
	TArray<float> BedLevel;
	float NextPassing = 5.f, NextThunder = 40.f, NextFar = 15.f;
	void UpdateAmbience(float DeltaSeconds);
	/** Stunden seit Mitternacht des ersten Tages, daraus folgen Himmel und Wetter (Core/CallowayWetter.cpp). */
	double Hours = calloway::kErsteStunde;
	/** Nur beim Fotolauf: festes Wetter statt des gewuerfelten, sonst -1. */
	int32 FixedSky = -1;
	calloway::FWelt Heaven{};
	float FlashAt = -9.f, BoomAt = -1.f, BoomFar = 1.f;
	std::vector<calloway::FPoint> Road;
	void UpdateWorld(float DeltaSeconds, bool bNow = false);
	/** Fotolauf: Uhrzeit und Wetter sofort umstellen. */
	void Force(double Hour, calloway::EWetter Kind);
	TSharedPtr<SCallowayUi> Widget;

	std::vector<calloway::FLine> Lines;
	int32 LineIndex = 0, Chosen = -1, FadeRide = -1;
	FString LastKey;
	TArray<FIntVector> WalkerGoals; // Block x, Block y, Ecke
	float LineTime = 0.f, LineLength = 0.f, NextSpawn = 0.f, ToastUntil = 0.f, FadeAlpha = 0.f, DownSince = -1.f, NextNavi = 0.f, NextPages = 0.f, NextLife = 0.f, PanicUntil = 0.f;
	bool bCall = false, bChoosing = false, bFadeOut = false, bDriving = false, bPartnerIsGuard = false;
	FString ToastText;
	TArray<FVector> Trail;
	// --- Offene Stadt ---
	UPROPERTY() TObjectPtr<ACallowayFighter> Keeper;
	/** FadeRide unter 0: -1 aufstehen, -2 nach der Festnahme, -3 geschlafen. */
	static constexpr int32 FadeRevive = -1, FadeArrest = -2, FadeSleep = -3;
	int32 SpotShop = -1, SpotHideout = -1, PlaceShop = -1, PlaceHideout = -1, KeeperShop = -1, Shouts = 0, SpotEstate = -1, PlaceEstate = -1;
	FString CarKey, OutfitKey, WaypointName, RadioKey;
	FVector Waypoint = FVector::ZeroVector;
	float NextShout = 0.f, NextRam = 0.f, NextSpot = 0.f;
	bool bWaypoint = false, bLoose = false, bThenPlace = false, bThanked = false, bReloads = false, bPoliceNear = false;
	/** Freies Gespraech ausserhalb der Missionen, etwa beim Haendler oder nach der Festnahme. */
	void Speak(const std::vector<calloway::FLine>& In, bool bOnPhone);
	/** Einzelner Satz im Vorbeigehen: Stimme und Einblendung, ohne das Spiel anzuhalten. */
	void Mutter(const calloway::FLine& Line);
	void OpenPlace(int32 Shop, int32 Hideout, int32 Estate = -1);
	void SyncRadio();
	void SyncCar();
	void SyncOutfit();
	void UpdateSpots();
	void UpdatePolice(float DeltaSeconds);
	int32 NearestLocation() const;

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
	/** Verkehrswagen in Griffweite, der steht oder langsam rollt. Streifen und Fluchtwagen zaehlen nicht. */
	ACallowayCar* CarToSteal() const;
	void StealCar(ACallowayCar& Prey);
	/** Eigener Wagen, solange Lucian in einem fremden sitzt, sonst leer. */
	UPROPERTY() TObjectPtr<ACallowayCar> OwnCar;
	/** Den fremden Wagen stehen lassen und wieder den eigenen nehmen. */
	void DropStolen();
	/** Stehengelassene Wagen, verschwinden erst ausser Sicht. */
	UPROPERTY() TArray<TObjectPtr<ACallowayCar>> Parked;
	void SeatDriver();
	void UpdateFists();
	ACallowayFighter* InReach(float Reach, float Cone) const;
	void UpdatePhone();
	void Stroll(int32 Index);
	float RingSince = -99.f;
	bool bRang = false;
	void BeginTalk(bool bOnPhone);
	void BeginLine();
	void EndTalk();
	/** Kamera der Szenen. Laeuft jedes Bild, damit sie sich ruhig mitbewegt. */
	void Frame();
	void FrameCall();
	/** Hauptmenue: Lucian halbnah im rechten Bildteil, dahinter die Strasse. */
	void FrameMenu();
	/** Setzt die Filmkamera und zieht sie heran, wenn eine Wand dazwischen steht (bFree: ohne diese Pruefung). */
	void Shot(const FVector& Eye, const FVector& Target, float Fov, const AActor* About, bool bFree = false);
	void Loop(TObjectPtr<UAudioComponent>& Slot, const TCHAR* Name, float Volume);
	/** Fotolauf (Fotos.bat, Startwort -CallowayFotos): stellt Szenen nach, fotografiert sie und beendet das Spiel. Speichert nie. */
	bool bPhotos = false, bPhotoReady = false;
	int32 PhotoStep = 0, PhotoFrames = 0;
	float PhotoClock = 0.f, PhotoWait = 0.f, PhotoSeconds = 0.f;
	FString PhotoReport;
	void TakePhotos(float DeltaSeconds);
	void PreparePhoto();
	void AimPhoto();
};
