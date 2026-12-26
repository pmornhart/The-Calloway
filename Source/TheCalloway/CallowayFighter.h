// Alle Figuren: Lucian, seine Bodyguards, die Gegner und Gespraechspartner.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Core/CallowayCore.h"
#include "Core/CallowaySzene.h"
#include "CallowayFighter.generated.h"

class UCameraComponent;
class USpringArmComponent;
class UPointLightComponent;
class UPoseableMeshComponent;
class UStaticMeshComponent;
class UMaterialInterface;

UENUM()
enum class ECallowayRole : uint8 { Boss, Guard, Enemy, Civilian };
/** Was die Figur mit ihrem Telefon macht. */
enum class ECallowayPhone : uint8 { Away, Look, Ear };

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
	/** Faustschlag, abwechselnd rechts und links. false: gerade nicht moeglich. */
	bool Punch(float Reach = 999.f);
	bool PunchedRight() const { return bPunchRight; }
	/** Zuckt bei einem Treffer sichtbar zusammen. */
	void Flinch(float Force, float Side);
	/** Einmal true, wenn die Faust gerade ankommt. */
	bool FistLands();
	/** Ein Passant geht zu Boden, steht nach ein paar Sekunden wieder auf und laeuft weg. Ihm passiert nichts Schlimmes. */
	void KnockDown(const FVector& Way);
	/** Bleibt kurz stehen, schaut zu diesem Punkt und winkt, wenn bWave. */
	void Greet(const FVector& To, float Seconds, bool bWave);
	/** Hebt die Waffe, ohne zu schiessen. */
	void AimAt(const FVector& Point);
	/** Szene an oder aus. In der Szene atmet, blinzelt und spielt die Figur, danach setzt sie den Hut von selbst wieder auf. */
	void Stage(bool bOn);
	/** Ein Wort der Regie, siehe Story/szenen.txt. Wer keinen Hut traegt, laesst Hut und Waffe aus. */
	void Act(const std::string& Word);
	/** Bewegt den Mund zur Aufnahme. Gibt es noch keine, liest der Mund den Text mit. */
	void Talk(const std::string& VoiceId, const std::string& Text, float Seconds);
	void Hush() { TalkUntil = 0.f; }
	/** Stellt einen Stuhl hinter die Figur. bSitNow: Sie sitzt schon darauf. */
	void TakeSeat(bool bSitNow);
	/** Harter Schnitt: steht wieder normal da, Hut auf, Stuhl weg. */
	void CutScene();
	/** 0 steht, 1 sitzt. */
	float Seated() const;
	/** Wo der Kopf in der Szene ist, auch im Sitzen. */
	FVector HeadPoint() const;
	/** Mitte des Hutes, fuer die Kamera. */
	FVector HatPoint() const;
	/** Kleidung in dieser Farbe. Stark 0 laesst den Stoff, wie er ist. */
	void Dye(const FLinearColor& Color, float Strength);
	void Revive(bool bSore = false);
	/** Sitzt im Wagen: unsichtbar, unverwundbar und am Wagen befestigt. nullptr = steigt aus. */
	void Ride(AActor* Car);
	bool IsRiding() const { return bRiding; }
	bool IsKnockedDown() const { return bLies; }
	bool HasFigure() const { return bFigure; }
	/** Das Telefon wandert von selbst in die Hand, vor das Gesicht oder ans Ohr. Mit Waffe, im Wagen und beim Rennen bleibt es weg. */
	ECallowayPhone Phone = ECallowayPhone::Away;
	/** 0 bis 1: wie weit das Telefon schon oben ist, fuer die Kamera. */
	float PhoneUp() const { return PhoneHold; }

	ECallowayRole Kind = ECallowayRole::Civilian;
	calloway::FFighterStats Stats{100.f, 10.f, 1.f};
	float Health = 100.f;
	bool bDown = false;
	FString DisplayName;
	/** Folgeposition der Bodyguards, vom Spielmodus gesetzt. */
	FVector FollowTarget = FVector::ZeroVector;
	/** Passanten: gehen zu FollowTarget, bei Schuessen rennen sie. */
	bool bWalks = false, bPanic = false, bGreeted = false;
	float WalkPace = 150.f;
	/** Bis dahin hat die Figur Angst, auch wenn sonst niemand rennt. */
	float FearUntil = 0.f;
	/** Telefoniert im Gehen. */
	bool bTalksWalking = false;
	bool IsWaiting() const;
	void EndWaveIn(float Seconds);
	/** Gegner in Reichweite, vom Spielmodus gesetzt. */
	TWeakObjectPtr<ACallowayFighter> Target;

	UPROPERTY() TObjectPtr<USpringArmComponent> Arm;
	UPROPERTY() TObjectPtr<UCameraComponent> Camera;

private:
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

	// --- Angezogene Figur (Rohdaten/Modelle). Das unsichtbare Unreal-Skelett laeuft, die Figur macht die Bewegung nach.
	UPROPERTY() TObjectPtr<UPoseableMeshComponent> Body;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Headgear;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Handset;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Chair;
	UPROPERTY() TObjectPtr<UPointLightComponent> ScreenGlow;
	calloway::figur::FUmzug Rig;
	calloway::szene::FSpiel Play;
	calloway::szene::FMimik Mimic;
	const char* TalkLips = nullptr; std::string TalkText; float TalkFrom = 0.f, TalkUntil = 0.f; double Seed = 0.;
	UPROPERTY() TArray<TObjectPtr<UMaterialInterface>> HairBefore;
	int32 GunBefore = -1;
	bool bStage = false, bHairHidden = false;
	void ShowHair(bool bShow);
	TArray<FVector> BoneScale;
	TArray<FTransform> GetUpFrom;
	int32 FigureIndex = -1, SourceBones = 0, BoneHead = -1, SkipPose = 0;
	FVector HeadAt = FVector::ZeroVector; // Augenhoehe im Raum der Figur, sanft nachgefuehrt fuer die Filmkamera
	bool bFigure = false, bPunchRight = true, bPunchOpen = false, bLies = false, bGunReady = false;
	float PhoneHold = 0.f, PhoneEar = 0.f, GunHold = 0.f, GuardHold = 0.f, StandHold = 0.f, WaveHold = 0.f, PunchAt = -9.f, PunchReach = 999.f, FlinchAt = -9.f, HurtHold = 0.f, HurtUntil = -9.f, FlinchForce = 0.f, FlinchSide = 1.f, HoldUntil = 0.f, WaveUntil = 0.f, UpAt = 0.f, UpSince = -9.f;
	FVector GreetPoint = FVector::ZeroVector;
	bool WearFigure(int32 Index);
	void WearHat(int32 Shape, const FLinearColor& Color);
	void Pose(float DeltaSeconds);
	void StandUp();
	static int32 PickFigure(ECallowayRole InPart, const FString& InName, bool bWoman);
};
