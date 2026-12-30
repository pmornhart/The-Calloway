// Alle Figuren: Lucian, seine Bodyguards, die Gegner und Gespraechspartner.
#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Core/CallowayBlick.h"
#include "Core/CallowayTuer.h"
#include "Core/CallowayVorgang.h"
#include "Core/CallowayCore.h"
#include "Core/CallowaySzene.h"
#include "Core/CallowayPassant.h"
#include <string>
#include <vector>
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

/** Ein Platz im Wagen. Alle Orte in cm im Raum des Bauteils, an dem die Figur haengt: X vorn, Y rechts, Z oben. Ground ist die Hoehe der Strasse in diesem Raum, die anderen Hoehen zaehlen ab der Strasse. */
struct FCarPlace
{
	/** Hueftgelenk im Sitzen, Mitte des Lenkrads, Tuergriff aussen, Drehachse der Tuer. */
	FVector Hip = FVector(0, -36, 62), Wheel = FVector(45, -36, 94), Handle = FVector(-14, -94, 90), Hinge = FVector(66, -92, 90);
	/** Unter- und Oberkante des Seitenfensters, Wagenboden, halbe Laenge des Wagens, Tuerwinkel in Grad, Radius des Lenkrads, Strasse, Neigung der Lehne in Grad, Innenhimmel. */
	float Sill = 98.f, Roof = 150.f, Floor = 26.f, HalfLength = 245.f, DoorAngle = 60.f, Rim = 18.5f, Ground = 0.f, Lean = 9.f, Ceiling = 150.f;
	/** Innenseite der Tuer: Abstand von der Huefte zur Seite in 65, 75 ... 125 cm Hoehe, 0 = unbekannt. */
	double DoorWall[7] = {};
	/** Sitzt am Steuer. Sonst Mitfahrer. Links oder rechts ergibt sich aus Hip. */
	bool bSteers = true;
};
/** Was die Figur gerade mit dem Wagen macht. */
enum class ECallowayRide : uint8 { None, Walk, In, Sits, Out };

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
	/** Kommt zur Mannschaft: kein neuer Mensch, nur eine neue Aufgabe. */
	void Enlist(const calloway::FFighterStats& InStats);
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
	/** Ein Passant geht zu Boden, steht nach ein paar Sekunden wieder auf und laeuft weg. Ihm passiert nichts Schlimmes. Wucht: 1 ein Stoss, 2 bis 3 ein Wagen in voller Fahrt. */
	void KnockDown(const FVector& Way, float Wucht = 1.f);
	/** Bleibt kurz stehen, schaut zu diesem Punkt und winkt, wenn bWave. */
	void Greet(const FVector& To, float Seconds, bool bWave);
	/** Legt die Hand an eine Tuer und drueckt sie auf. Jedes Bild neu rufen, solange er drueckt. Into: wohin der Fluegel ausweicht. */
	void PushDoor(const FVector& Point, const FVector& Into);
	/** Bewegt einen Tuerfluegel und legt die Haende derer daran, die hindurchgehen. Frame: Rahmen des Hauses, X laengs der Wand, Y hinein. Side 1: Der Fluegel reicht von der Angel nach +X, sonst -1. bShut: von aussen zu. */
	static void SwingLeaf(calloway::tuer::FBlatt& Leaf, const FTransform& Frame, const FVector& Hinge, double Side, double Width, const TArray<ACallowayFighter*>& People, float DeltaSeconds, bool bShut);
	/** Traegt etwas in den Haenden. Nichts legt es weg. bReach: haelt es jemandem hin. bWrites: schreibt hinein. */
	void Carry(calloway::vorgang::EDing What, bool bReach = false, bool bWrites = false);
	calloway::vorgang::EDing Carried() const { return bLoadOn ? LoadIs : calloway::vorgang::EDing::Nichts; }
	void LetGo() { Carry(calloway::vorgang::EDing::Nichts); } // Kleines steckt er in den Mantel
	/** Kleine Dinge kommen aus dem Mantel und gehen dorthin zurueck. */
	static bool FitsCoat(calloway::vorgang::EDing What) { using ED = calloway::vorgang::EDing; return What == ED::Umschlag || What == ED::Akten || What == ED::Schluessel || What == ED::Buch; }
	/** Uebergabe von Hand zu Hand: beide greifen am selben Punkt zu. Way zeigt vom Gebenden zum Nehmenden, Delay: so lange holt er es noch aus dem Mantel. */
	void HandOver(const FVector& At, const FVector& Way, bool bGiver, bool bShade, float Grip, float Delay);
	/** Der Augenblick, in dem es dem anderen gehoert. */
	void Passed(calloway::vorgang::EDing What, float Grip); void Released(); void EndPass() { Pass.bOn = false; }
	void ReadBook() { Carry(calloway::vorgang::EDing::Buch, false, true); bLoadReads = true; }
	FTransform BrollyAt() const;
	/** Springt: geht kurz in die Knie, dann ab. */
	void Leap();
	/** Vor einer Tuer geht man langsamer. Gilt nur kurz nach DoorPaceAt. */
	float DoorPace = 999.f, DoorPaceAt = -9.f;
	/** Hebt die Waffe, ohne zu schiessen. */
	void AimAt(const FVector& Point);
	/** Szene an oder aus. In der Szene atmet, blinzelt und spielt die Figur, danach setzt sie den Hut von selbst wieder auf. */
	/** bSilent: Mit dem Schauspiel endet auch der Satz. false, wenn er weiterredet, etwa beim Losgehen mit dem Telefon am Ohr. */
	void Stage(bool bOn, bool bSilent = true);
	/** Ein Wort der Regie, siehe Story/szenen.txt. Wer keinen Hut traegt, laesst Hut und Waffe aus. */
	void Act(const std::string& Word);
	/** Sitzt an einem Tisch, der anders steht oder hoeher ist als der in den Zimmern der Geschichte. */
	void AtTable(const calloway::szene::FTafel& Table) { Play.Tafel = Table; }
	/** Dreht den Kopf zu diesem Punkt, soweit ein Hals das kann. Ohne Punkt schaut er wieder geradeaus. */
	void LookTo(const FVector* At);
	/** Harter Schnitt: Die naechste Haltung gilt sofort, ohne weichen Uebergang. */
	void Settle() { Calm.Neu(); CalmArm[0].Neu(); CalmArm[1].Neu(); }
	/** Bewegt den Mund zur Aufnahme. Gibt es noch keine, liest der Mund den Text mit. */
	void Talk(const std::string& VoiceId, const std::string& Text, float Seconds);
	void Hush() { TalkUntil = 0.f; }
	/** Hoert zu: schaut im Wagen zu dem hinueber, der spricht. */
	void Listen(float Seconds);
	/** Stellt einen Stuhl oder eine Parkbank hinter die Figur. bSitNow: Sie sitzt schon darauf. */
	void TakeSeat(bool bSitNow, bool bBench = false);
	/** Sitzt sofort, ohne eigenen Stuhl: Barhocker, Sessel, Bank. */
	void SitNow();
	/** Der eigene Stuhl verschwindet, im Zimmer steht dafuer wieder der echte da. */
	void HideSeat();
	/** Harter Schnitt: steht wieder normal da, Hut auf, Stuhl weg. */
	void CutScene();
	/** Sitzt schon, ohne eigenen Stuhl: auf einer Kiste, im Zug, auf einem Sessel des Zimmers. */
	void Perch() { Play.Platz(); }
	/** Hut auf oder ab, ohne Bewegung. Eine Maske bleibt. */
	void Headwear(bool bOn);
	/** Sitzt mit jemandem in derselben Reihe. Side 1: Der andere sitzt links von ihm, -1 rechts, 0 niemand. */
	void NextTo(double Side) { Play.Neben = Side; Play.Tafel.Radius = Side != 0. ? -100. : calloway::szene::FTafel().Radius; }
	/** Mitte der Waffe in seiner Hand, fuer die Kamera. */
	FVector GunPoint() const;
	/** 0 Fedora, 1 Melone, 2 Zylinder, 3 Stroh, 4 Eulenmaske, 5 Krone, 6 Narrenkappe. */
	void WearHat(int32 Shape, const FLinearColor& Color);
	/** Der Schirm steht sonst schwarz vor dem Gesicht, das gerade im Bild ist. Bis zum naechsten Schnitt bleibt er aus dem Bild. */
	void ClearBrolly(const FVector& Eye, const FVector& Face); float BrollyAway = -1.f;
	/** Traegt einen aufgespannten Regenschirm. */
	bool bBrolly = false, bMourns = false; float FoldHold = 1.f;
	/** Schwarz am Grab: dunkelt den Stoff, das Hemd bleibt hell. */
	void Mourn(bool bOn);
	/** 0 steht, 1 sitzt. */
	float Seated() const;
	/** Wo der Kopf in der Szene ist, auch im Sitzen. */
	FVector HeadPoint() const;
	/** Koerperteile in der Welt, an denen die Filmkamera vorbeisehen muss. bSelf: Die Figur ist selbst im Bild, dann zaehlt nur ihr Schirm samt Arm. */
	void Sticks(std::vector<calloway::blick::FStab>& Out, bool bSelf) const;
	/** Mitte des Hutes, fuer die Kamera. */
	FVector HatPoint() const;
	/** Kleidung in dieser Farbe. Stark 0 laesst den Stoff, wie er ist. */
	void Dye(const FLinearColor& Color, float Strength);
	void Revive(bool bSore = false);
	/** Sitzt unsichtbar im Wagen, unverwundbar und daran befestigt. nullptr steigt sofort aus, auch aus einem sichtbaren Platz. */
	void Ride(AActor* Car);
	bool IsRiding() const { return bRiding; }
	/** Schwimmt. Climb von 0 bis 1: klettert gerade die Leiter hinauf, sonst -1. */
	void SetSwim(bool bOn, float Climb = -1.f) { bSwim = bOn; SwimClimb = Climb; }

	// --- Wagen, die Figur bleibt sichtbar
	/** Geht zur Tuer, oeffnet sie, steigt ein und zieht sie zu. On: Bauteil des Wagens, an dem die Figur dann haengt. Seconds zaehlt ab der Tuer. bRear: hintere Tuer, dort verschwindet er, sobald er davorsteht. Wer nicht hinkommt, bleibt draussen (nur Lucian nicht). */
	void EnterCar(USceneComponent* On, const FCarPlace& Place, float Seconds = 2.2f, bool bRear = false);
	/** Steigt aus demselben Platz wieder aus und steht danach neben der Tuer. */
	void LeaveCar(float Seconds = 2.2f);
	/** Sitzt sofort, ohne Einsteigen. */
	void SitInCar(USceneComponent* On, const FCarPlace& Place);
	/** Wie weit die Tuer dieses Platzes gerade offen ist, 0 zu bis 1 ganz offen. */
	float DoorOpen() const;
	/** Polizist: seine Streife und sein Platz darin. */
	TWeakObjectPtr<class ACallowayCar> OwnCar; bool bDrivesOwn = false;
	ECallowayRide RideStage() const { return RideNow; }
	/** Ist gerade auf dem Weg hinein oder hinaus. */
	bool IsBoarding() const { return RideNow != ECallowayRide::None && RideNow != ECallowayRide::Sits; }
	/** Im Sitzen bewusstlos: sinkt nach vorn aufs Lenkrad oder richtet sich langsam wieder auf. Side -1 oder 1: wohin der Kopf rollt. Most: wie weit er hoechstens sinkt, mit Hut nur halb. */
	void Slump(bool bOut, float Side = 1.f, float Most = 1.f) { bSlumps = bOut; if (bOut) { SlumpSide = Side; SlumpMost = Most; } }
	/** Atmet er noch? Liegt er bewusstlos da? Dann ruft er auch nichts. */
	bool bBreathes = true, bLimp = false;
	/** Beim Einsteigen nicht weiter als bis hier, 1 = ganz hinein. Bei .12 hat er die Hand am Griff und die Tuer ist noch zu. */
	void HoldRide(float Most) { RideMost = Most; }
	/** Schliesst den Wagen kurz: beugt sich vor, beide Haende arbeiten unter dem Lenkrad. */
	bool bHotwires = false;
	/** 0 sitzt aufrecht, 1 liegt. */
	float Slumped() const { return SlumpNow; }
	/** Aus dem Wagen gezogen: nach KnockDown so viele Sekunden liegen bleiben. */
	void LieFor(float Seconds);
	/** Ein Treffer ist zu sehen, ohne dass Leben abgezogen wird. */
	void ShowHit(const FVector& Way) { Bleed(Way, false); }
	/** Jeden Frame: Lenkrad von -1 links bis 1 rechts. */
	void Steer(float Value) { SteerWish = FMath::Clamp(Value, -1.f, 1.f); }
	/** Jeden Frame: zielt im Sitzen aus dem Wagen auf diesen Punkt. Ohne Aufruf sinkt der Arm von selbst. */
	void AimFromCar(const FVector& Point, bool bAim);
	/** Die Muendung der Waffe in der Welt. */
	FVector Muzzle() const;
	/** Laedt sichtbar nach. Seconds ist die Zeit aus dem Spielkern, am Kampf aendert das nichts. */
	void PlayReload(float Seconds);
	/** Ist Blut zu sehen? */
	static bool ShowBlood();
	bool IsKnockedDown() const { return bLies; }
	bool HasFigure() const { return bFigure; }
	/** Das Telefon wandert von selbst in die Hand, vor das Gesicht oder ans Ohr. Mit Waffe und beim Rennen bleibt es weg. Am Steuer lenkt solange die linke Hand allein. */
	ECallowayPhone Phone = ECallowayPhone::Away;
	/** 0 bis 1: wie weit das Telefon schon oben ist, fuer die Kamera. */
	float PhoneUp() const { return PhoneHold; }

	ECallowayRole Kind = ECallowayRole::Civilian;
	calloway::FFighterStats Stats{100.f, 10.f, 1.f};
	float Health = 100.f;
	/** Anteil der Gesundheit, den ein Schuss kostet, fuer Leute, die sonst niemand treffen kann. 0: unverwundbar wie alle Personen der Geschichte. */
	float Frail = 0.f;
	/** Ein Polizist, der die Waffe gezogen hat. */
	bool bPistol = false;
	/** 0 aufrecht, .35 gebueckt schleichen, 1 hinter der Deckung hocken. */
	float DuckWish = 0.f;
	float Ducked() const { return DuckHold; }
	/** Haende auf den Ruecken, fuer die Festnahme. */
	bool bCuffed = false;
	bool bDown = false;
	FString DisplayName;
	/** Folgeposition der Bodyguards, vom Spielmodus gesetzt. */
	FVector FollowTarget = FVector::ZeroVector;
	/** Passanten: gehen zu FollowTarget, bei Schuessen rennen sie. */
	bool bWalks = false, bPanic = false, bGreeted = false;
	float WalkPace = 150.f;
	/** Bis dahin hat die Figur Angst, auch wenn sonst niemand rennt. */
	float FearUntil = 0.f;
	/** Will ueber die Strasse: 0 nein, 1 in X-Richtung, 2 in Y-Richtung, 3 ist gerade drauf. Rush: so viel schneller geht er dabei. */
	int32 Crosses = 0; float Rush = 1.f;
	/** Gehoert zu einem Paar oder einer Gruppe, bleibt darum zusammen am Haeuserblock. */
	bool bGroup = false;
	/** Welche der vier Stimmen (calloway::kVoices), wie hoch sie klingt, wann er wieder etwas sagen mag und wie lange er sich Nachlaufen gefallen laesst. */
	int32 VoiceKind = 0; float VoicePitch = 1.f, NextWord = 0.f; calloway::passant::FGeduld Patience; bool bWasPanic = false;
	/** Unverletzt und mit niemandem beschaeftigt: So ein Passant darf anderswo noch einmal auftauchen, statt dass Unreal einen neuen baut. */
	bool AsNew() const;
	/** Figuren aller Leute mit Namen im Umkreis. So wie sie soll dort kein Fremder aussehen. */
	static std::vector<std::string> FacesNear(const UWorld* World, const FVector& At);
	bool LooksLike(const std::vector<std::string>& Faces) const;
	bool IsWoman() const { return VoiceKind >= 2; }
	/** Unsichtbar unter die Stadt, bis Again ihn wieder hinstellt. */
	void Rest();
	void Again(const FVector& Ground);
	/** Telefoniert im Gehen. */
	bool bTalksWalking = false;
	bool IsWaiting() const;
	void EndWait() { HoldUntil = 0.f; }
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
	bool bMetaHuman = false, bDressed = false, bWearsHat = false, bHatStowed = false, bRiding = false;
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
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Brolly;
	UPROPERTY() TObjectPtr<UPointLightComponent> ScreenGlow;
	calloway::figur::FUmzug Rig;
	calloway::szene::FSpiel Play;
	float PushHold = 1.f;
	FVector DoorAt[2] = {FVector::ZeroVector, FVector::ZeroVector}, DoorWay[2] = {FVector::ZeroVector, FVector::ZeroVector}; float DoorUntil[2] = {-9.f, -9.f}, DoorHold[2] = {0.f, 0.f};
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Load;
	calloway::vorgang::EDing LoadIs = calloway::vorgang::EDing::Nichts; bool bLoadReach = false, bLoadWrites = false, bLoadReads = false, bLoadOn = false; float LoadHold = 0.f, ReachHold = 0.f, CoatTime = 0.f, LoadGrip = 0.f, BrollyOpen = 0.f;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> LoadHalf; // zweite Haelfte des Notizbuchs, damit es sich aufschlagen laesst
	struct FPass { bool bOn = false, bGiver = false, bShade = false; FVector At = FVector::ZeroVector, Way = FVector::ZeroVector; float Grip = 11.f, Since = 0.f; } Pass;
	float LeapAt = -1.f, LeapHold = 0.f, LeapDeep = 1.f, AirRun = 0.f; bool bLeadLeft = true;
	calloway::griff::FHandleben HandLife;
	calloway::figur::FRuhe Calm, CalmArm[2]; FVector CalmAt = FVector::ZeroVector; std::vector<bool> ArmBones[2]; // faengt Spruenge in der Haltung ab
	calloway::szene::FMimik Mimic;
	const char* TalkLips = nullptr; std::string TalkText; float TalkFrom = 0.f, TalkUntil = 0.f, ListenFrom = 0.f, ListenUntil = 0.f, TalkHold = 0.f, TurnHold = 0.f; double Seed = 0.;
	UPROPERTY() TArray<TObjectPtr<UMaterialInterface>> HairBefore;
	UPROPERTY() TArray<TObjectPtr<UMaterialInterface>> YoungLook;
	int32 GunBefore = -1;
	bool bStage = false, bHairHidden = false;
	void ShowHair(bool bShow);
public:
	void Shave(bool bSmooth);
private:
	TArray<FVector> BoneScale;
	TArray<FTransform> GetUpFrom;
	int32 FigureIndex = -1, SourceBones = 0, BoneHead = -1, SkipPose = 0, FarLevel = 0;
	FVector Limbs[9]; bool bLimbs = false; // Schulter, Ellbogen, Hand rechts und links, Becken, Hals, Kopf im Raum der Figur, fuer die freie Sicht der Kamera
	FVector HeadAt = FVector::ZeroVector; // Augenhoehe im Raum der Figur, sanft nachgefuehrt fuer die Filmkamera
	bool bFigure = false, bPunchRight = true, bPunchOpen = false, bLies = false, bGunReady = false;
	float PhoneHold = 0.f, PhoneEar = 0.f, GunHold = 0.f, GuardHold = 0.f, StandHold = 0.f, WaveHold = 0.f, PunchAt = -9.f, PunchReach = 999.f, FlinchAt = -9.f, HurtHold = 0.f, HurtUntil = -9.f, FlinchForce = 0.f, FlinchSide = 1.f, HoldUntil = 0.f, WaveUntil = 0.f, UpAt = 0.f, UpSince = -9.f;
	FVector GreetPoint = FVector::ZeroVector;
	/** Eigener Gang, wenn die Puppe starr ist: so lange schon, Stelle im Schritt, wie sehr er geht. */
	float StiffFor = 0.f, GaitAt = 0.f, GaitGo = 0.f, RunFor = 0.f; bool bOwnBefore = false; double GaitTurn = 0.;
	bool WearFigure(int32 Index);
	void Pose(float DeltaSeconds);
	void StandUp();
	/** Merkt sich die Haltung in der Welt. Loosen gibt sie weich frei, auch wenn die Figur dazwischen umgesetzt wurde. */
	FTransform Freeze();
	void Loosen(const FTransform& Pelvis, float Seconds);
	float BlendTime = 1.1f;
	// Wagen
	ECallowayRide RideNow = ECallowayRide::None; FCarPlace RidePlace; calloway::griff::FSitz RideSeat;
	TWeakObjectPtr<USceneComponent> RideOn; bool bSlipsIn = false;
	float RideAt = 0.f, RideTime = 2.2f, WalkEnd = 0.f, SteerWish = 0.f, SteerNow = 0.f, CarAim = 0.f, CarAimUntil = -9.f;
	float RideMost = 1.f, WireNow = 0.f;
	float SlumpNow = 0.f, SlumpSide = 1.f, SlumpMost = 1.f; bool bSlumps = false;
	int32 CarSide = 0; bool bRoundCar = false; FVector CarPoint = FVector::ZeroVector, CarWay = FVector::ZeroVector;
	void TakePlace(USceneComponent* On);
	void StepRide(float DeltaSeconds);
	void PoseInCar(float DeltaSeconds, float Hold, float Ear);
	void StepOut();
	void StowHat();
	// Nachladen
	UPROPERTY() TObjectPtr<UStaticMeshComponent> MagNew;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> MagOld;
	float DuckHold = 0.f, DuckDeep = 0.f, CuffHold = 0.f;
	float ReloadAt = -1.f, ReloadTime = 1.f; int32 MagShape = -1;
	void ShowMags(const calloway::griff::FLaden& L);
	// Sprung
	float AirSince = -1.f, AirHold = 0.f, FallPace = 0.f, LandAt = -9.f, LandForce = 0.f;
	// Schwimmen
	bool bSwim = false; float SwimHold = 0.f, SwimPace = 0.f, SwimTurn = 0.f, SwimClimb = -1.f, ClimbHold = 0.f;
	// Blut: ein paar Tropfen in der Luft, kleine Flecken am Boden, ein Fleck im Stoff
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Drops;
	TArray<FVector> DropAt, DropWay; float SprayAt = -9.f, StainHold = 0.f;
	void Bleed(const FVector& Way, bool bFalls);
	void StepBlood(float DeltaSeconds);
	static int32 PickFigure(ECallowayRole InPart, const FString& InName, bool bWoman, const std::vector<std::string>& Taken);
};
