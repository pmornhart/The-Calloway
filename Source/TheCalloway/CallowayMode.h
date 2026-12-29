// Regie: verbindet Spielkern, Stadt und Figuren. Steuert Missionen, Gespraeche, Telefon und Speichern.
#pragma once
#include "CoreMinimal.h"
#include "Engine/World.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "AudioMixerBlueprintLibrary.h"
#include "Core/CallowayTuer.h"
#include "Core/CallowayVorgang.h"
#include "Core/CallowayCore.h"
#include "Core/CallowayPlausch.h"
#include "Core/CallowayFilm.h"
#include "Core/CallowayKarte.h"
#include "Core/CallowayLaden.h"
#include "Core/CallowaySpaeh.h"
#include "Core/CallowaySpruch.h"
#include "Core/CallowayBlick.h"
#include "Core/CallowayRaum.h"
#include "Core/CallowaySzene.h"
#include "Core/CallowayWetter.h"
#include "Core/CallowayFluss.h"
#include "Core/CallowayPolizei.h"
#include "CallowayMode.generated.h"

namespace calloway::orte { struct FHaus; }
class ACallowayCar;
class ACallowayCity;
class ACallowayFighter;
class ACameraActor;
class AStaticMeshActor;
class SCallowayUi;
class UAudioComponent;
class UPointLightComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UTextRenderComponent;
class UCallowayInstance;
class USoundBase;

enum class ECallowayUi : uint8 { Menu, Play, Phone, Talk, Place };
/** Zeichen ueber Zielen und Leuten, gemalt in SCallowayMarks. */
enum class ECallowayMark : uint8 { Goal, Person, Enemy, Thing, MyCar };
/** Text steht klein darueber, zum Beispiel ein Name. */
struct FCallowayMark { FVector At; ECallowayMark Kind; FString Text = FString(); };
/** Filmszenen (CallowayFilm.cpp): wo etwas gerade steht. Turn: wohin es sich dreht, Pace: wie schnell, in Grad je Sekunde. Back: so weit rueckt die Figur vom Punkt ab. */
struct FCallowayPose { calloway::film::FPunkt Ort; float Grad = 0.f, Kipp = 0.f, Turn = 0.f, Pace = 260.f, Back = 0.f; bool bWalks = false; FVector Last = FVector::ZeroVector; };
struct FCallowayWay { int32 Who = -1; FCallowayPose From, To; float Begin = 0.f, Long = 1.f; bool bSnap = false, bRuns = false; int32 Art = 0; float Wait = 0.f; };
struct FCallowaySay { calloway::FLine Line; float At = 0.f, Long = 0.f; };
/** Zimmer: wohin die naechste Blende fuehrt und was die Taste E gerade taete. */
enum class ECallowayHouse : uint8 { Raus, Hoch, Runter, Besuch, Schlaf, Buero };
enum class ECallowayRoomAct : uint8 { Nichts, Reden, Anruf, Aufstehen, Setzen, Bett, Treppe, Runter, Raus, Mara, Buero, Gruss };

UCLASS()
class ACallowayPlayer : public APlayerController
{
	GENERATED_BODY()
public:
	ACallowayPlayer() { bShouldPerformFullTickWhenPaused = true; } // sonst liesse sich die Pause nicht mehr beenden
	virtual void PlayerTick(float DeltaTime) override;
	/** Zielt gerade ueber Kimme und Korn, dann ist auch im Wagen das Fadenkreuz da. */
	bool Aims() const { return Zoom > .4f; }
private:
	void MouseMove(float& X, float& Y) const;
	float Zoom = 0.f, Haste = 0.f;
	bool bPadRun = false;
	void Wander(class ACallowayMode& Mode, ACallowayFighter& Boss, float DeltaTime);
	void Walk(ACallowayFighter& Boss, float DeltaTime);
	/** Im Zimmer herumlaufen (CallowayRaum.cpp): ruhiger, ohne Waffe. */
	void Roam(class ACallowayMode& Mode, ACallowayFighter& Boss, float DeltaTime);
	void Drive(ACallowayCar& Car, float DeltaTime);
	float LookIdle = 0.f; float CarRoom = 1.f;
	/** Zielen und schiessen, zu Fuss wie im Wagen. Cone in Grad: Zielhilfe. */
	bool Fire(ACallowayMode& Mode, ACallowayFighter& Boss, float Cone);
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
	/** Alle Wagen, die gerade irgendwo stehen oder fahren. */
	void EachCar(TFunctionRef<void(const ACallowayCar&)> Do) const;
	ACallowayMode();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void RestartPlayer(AController* NewPlayer) override {}

	calloway::FGame& Game() const;
	UCallowayInstance& Instance() const;
	ACallowayFighter* GetBoss() const { return Boss; }
	ACallowayCity* GetCity() const { return City; }
	/** Weg eines Schusses: loechert Scheiben und Blech aller Wagen, durch die er geht. Shooter schiesst gegebenenfalls von innen. */
	void Bullet(const FVector& From, const FVector& To, ACallowayFighter* Shooter);
	/** Die Scheibe zwischen den Insassen und dem Ziel einschlagen. */
	void SmashOut(const FVector& Target);
	/** Ein geparkter Wagen, der gerammt wurde und jetzt frei herumsteht. */
	void KeepParked(ACallowayCar* In) { Parked.Add(In); }
	/** Raeumt weg, was hier parkt oder faehrt, damit nie zwei Wagen ineinander stehen. Der eigene bleibt. */
	void ClearSlot(const FVector& At);
	const TArray<TObjectPtr<ACallowayFighter>>& GetGuards() const { return Guards; }
	const TArray<TObjectPtr<ACallowayFighter>>& GetEnemies() const { return Enemies; }

	// --- fuer die Oberflaeche ---
	ECallowayUi Ui = ECallowayUi::Menu;
	void StartGame(bool bNew);
	void Quit();
	void SetUi(ECallowayUi In);
	void TogglePhone();
	/** Escape: schliesst Telefon oder Laden, sonst haelt es das Spiel an und zeigt das Pausemenue. Auch mitten im Gespraech. */
	void PauseGame();
	/** Kurze Meldung oben im Bild. */
	void Say(const FString& Text, float Seconds = 3.f);
	void SetPause(bool bOn);
	bool Paused() const { return bPause; }
	/** Laufende Mission von vorn, am selben Ort wie beim ersten Mal. */
	void RestartMission();
	/** Speichert und geht zurueck ins Hauptmenue, ohne das Programm zu beenden. */
	void ToMenu();
	/** Tonausgaben, die Windows kennt. Kommen kurz nach AskDevices(). */
	const TArray<FAudioOutputDeviceInfo>& Devices() const { return Outputs; }
	void AskDevices();
	/** Leere Kennung: die Ausgabe, die in Windows eingestellt ist. */
	void UseDevice(const FString& Id);
	void ApplyBrightness() const;
	/** Pfeile und Eingabe oder Steuerkreuz und A in allen Menues, dazu das Warten auf eine neue Taste. */
	void MenuKeys(const APlayerController& PC);
	/** Nach dem Verstellen der Lautstaerke, auch waehrend das Spiel steht. */
	void SoundCheck();
	/** Holt den Stand zurueck, den ein neues Spiel zur Seite gelegt hat. */
	void RestoreSave();
	void Interact();
	void NextLine();
	void Choose(int32 Index);
	/** Schnellreise, nur zu eigenen Geschaeften. */
	void Ride(int32 Location);
	/** Der eigene Wagen steht sofort am Strassenrand: nur, wenn das Bild schwarz ist oder niemand hinschaut. */
	void CallCar();
	/** Der Spieler ruft ihn: Er wird vorgefahren (CallowayBringen.cpp). */
	void SendForCar();
	bool CarComes() const;
	// --- Im Hafenbecken (CallowayWasser.cpp)
	bool Swims() const { return bSwims; }
	/** Schwimmt in Wunschrichtung und greift nach der Leiter, auf die er zuhaelt. */
	void Swim(const FVector& Wish, bool bFast, float DeltaSeconds);
	/** Die Leiter hinauf, wenn eine in Reichweite ist. */
	void ClimbOut();
	static bool InSea(const FVector& At);
	/** bAtOnce: harter Schnitt ohne Bewegung, fuer Zeitspruenge und Szenen. Sonst sieht man ihn einsteigen und aussteigen. */
	void EnterOrLeaveCar(bool bAtOnce = true);
	bool Driving() const { return bDriving; }
	bool Aims() const;
	bool CanEnterCar() const;
	/** Steht ein fremder Wagen griffbereit, den man sich nehmen kann? */
	bool CanStealCar() const;
	// --- Deckung, Zeugen, Festnahme (CallowayDeckung.cpp)
	void ToggleDuck();
	void ToggleCover();
	void LeaveCover();
	bool InCover() const { return bCover; }
	bool Ducks() const { return bDuck || bCover; }
	bool Sneaks() const;
	/** Die Belauschten haben ihn bemerkt und greifen an. */
	void TurnOnHim();
	FVector CoverWalk(const FVector& Wish, bool bRun, bool bAim, float DeltaSeconds);
	FString PlanText() const;
	FString GoalTitle() const;
	ACallowayFighter* Beside() const;
	/** Kurz nach einem Schuss bleibt er oben. */
	void Peek(float Seconds) { PeekUntil = static_cast<float>(GetWorld()->GetTimeSeconds()) + Seconds; }
	/** Steht zwischen dem Schuetzen und dem hockenden Lucian etwas, das Kugeln aufhaelt? */
	bool Shielded(const FVector& Shooter, const ACallowayFighter& Who) const;
	/** Wer auf der Strasse genau in der Schusslinie steht. */
	ACallowayFighter* PersonInLine(const FVector& Eye, const FVector& Dir, double Far) const;
	void PersonShot(ACallowayFighter& Who);
	/** Wird gerade abgefuehrt. Dann kann er nur schauen. */
	bool Arrested() const { return ArrestStep > 0; }
	/** Zuschlagen: dreht den Boss zum naechsten Ziel und holt aus. */
	void Strike();
	ACallowayCar* GetCar() const { return Car; }
	/** Eine Zeile Hilfe zum aktuellen Schritt. */
	FString Hint() const;
	/** Beim Fotolauf zaehlen Maus und Tasten nicht. */
	bool TakesPhotos() const { return bPhotos; }
	bool InCombat() const { return Enemies.Num() > 0; }
	// --- Beobachten und Auftritte (CallowaySpaeh.cpp)
	/** Figur zu einem Sprechernamen aus den Zeilen des Schritts: Beobachtete, auch wenn sie inzwischen kaempfen, und um wen es geht. nullptr: steht nicht da. */
	ACallowayFighter* WatchedFor(const FString& Name) const;
	/** Nah genug, um die Beobachteten reden zu hoeren. */
	bool InEarshot() const;
	/** Schaut gerade jemandem zu und ist in Reichweite. */
	bool Watching() const;
	/** 0 bis 1: wie misstrauisch sie sind, dazu ein Satz. Entdeckt: Sie suchen ihn. */
	float Suspicion() const { return static_cast<float>(Distrust.Wert); }
	bool Noticed() const { return Distrust.bEntdeckt; }
	FString SuspicionText() const;
	/** 0 bis 1: was er schon herausgefunden hat. */
	float Learned() const { return WatchShown; }
	/** Was er beim Beobachten zuletzt erkannt hat. */
	FString WatchNote() const;
	/** Neuer Schritt: 1 steht gross oben links, danach blendet es aus. */
	float News() const { return FMath::Clamp(NewsLeft / .6f, 0.f, 1.f); }
	/** Was zu tun ist und wie weit es ist. */
	FString GoalLine() const;
	/** Erklaert den Schritt: was genau zu tun ist, mit den belegten Tasten. */
	FString HowTo() const;
	FString GoalWay() const;
	bool Ringing() const;
	/** Alles, was gerade markiert gehoert. */
	void Marks(TArray<FCallowayMark>& Out) const;
	/** Navi in Worten: „In 80 m rechts“, dazu die ruhig gerundete Entfernung zum Ziel. */
	FString TurnText() const;
	FString FarText() const;
	int32 Turn() const { return TurnWay; }
	/** Wer in Reichweite steht und sich ansprechen laesst. */
	ACallowayFighter* Chatter() const;
	/** Im Gespraech am Telefon darf man weiterfahren oder weitergehen. Dann bleibt die normale Kamera. */
	void FreeCall();
	bool CallIsFree() const { return bCallFree; }
	void Unstick();
	// --- Ruhige Schritte (CallowayInside.cpp)
	/** Sitzt auf der Bank oder im Zimmer oder ist gerade auf dem Weg zu seinem Platz. Dann dreht die Maus nur die Kamera. */
	bool Sits() const { return bBench || bSeated || RoomGo > 0; }
	/** Laeuft in einem Zimmer herum (CallowayRaum.cpp). */
	bool Indoors() const { return bStay; }
	void LookAround(float Yaw);
	/** Mark, die in der Kasse vor Lucian bereitliegen. */
	int32 TillHere() const;
	/** Titel auf schwarzem Bild nach einem Zeitsprung. */
	FString Card(bool bTitle) const { return Reel ? ReelText(bTitle) : GetWorld()->GetTimeSeconds() < CardUntil ? (bTitle ? CardTitle : CardText) : FString(); }
	bool CanTalk() const;
	// --- Filmszenen (CallowayFilm.cpp)
	bool InReel() const { return Reel != nullptr; }
	void SkipReel(bool bAll);
	FString ReelHint() const;
	/** Lucian soll selbst jemanden anrufen. Dialing: Es klingelt gerade beim anderen. */
	bool Dials() const;
	bool Dialing() const;
	bool AsideCall() const { return !AsideWho.IsEmpty() && Ui == ECallowayUi::Play; }
	bool AsideRings() const;
	bool OnPhoneCall() const { return bCall && Ui == ECallowayUi::Talk; }
	/** Wer gerade anruft oder am Telefon ist. */
	FString Caller() const;
	/** Laden oder Versteck, vor dem der Boss steht, sonst -1. */
	int32 NearShop() const { return SpotShop; }
	int32 NearHideout() const { return SpotHideout; }
	/** Offenes Menue: der Laden oder das Versteck, sonst -1. */
	// --- Autohaus (CallowayAutohaus.cpp)
	/** Welcher Ausstellungswagen gerade angesehen wird: Ware in calloway::Goods(), -1 ohne. */
	int32 ShownCar() const { return Ui == ECallowayUi::Place && ShowPick >= 0 && ShowPick < ShowGoods.Num() ? ShowGoods[ShowPick] : -1; }
	int32 ShownColor() const { return ShowColor; }
	/** Zu diesem Wagen gehen. false: Er steht nicht da. */
	bool ShowCar(int32 Good);
	void ShowPaint(int32 Color);
	void LeaveCarView();
	void BuyShown();
	void TestDrive();
	/** Restzeit der Probefahrt in Sekunden, 0 ohne. */
	float TestLeft() const;
	int32 OpenShop() const { return Ui == ECallowayUi::Place ? PlaceShop : -1; }
	int32 OpenHideout() const { return Ui == ECallowayUi::Place ? PlaceHideout : -1; }
	int32 OpenEstate() const { return Ui == ECallowayUi::Place ? PlaceEstate : -1; }
	/** Sender wechseln, leer = Radio aus. */
	void Tune(const std::string& Station);
	void BuyHere(int32 Good);
	void SleepHere();
	void BribePolice();
	/** Steht Lucian in einem Laden (CallowayLaden.cpp)? Dann rueckt die Kamera naeher und die Strasse klingt gedaempft. */
	bool InShop() const;
	/** Steht Lucian in einem der eigenen Haeuser (CallowayHaeuser.cpp)? */
	bool InHouse() const;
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
	float Fade() const;
	/** Lucian ist gerade bewusstlos am Steuer. */
	/** Einer steigt noch ein oder aus, der Wagen bleibt gebremst. */
	bool Waits() const { return bDriving && bWaits; }
	bool Blacked() const { return bBlacked; }
	/** 0 bis 1: schwarze Balken wie im Kino, nur in Szenen. Dann verschwindet auch die Anzeige. */
	float Bars() const { return FilmBars; }
	/** Steht im schwarzen Bild, wenn das Laden laenger dauert. */
	FString LoadText() const;
	/** Was die Polizei gerade tut, fuer die Anzeige oben. */
	FString LawText() const;
	float TargetMeters() const;
	FVector GoalPoint(int32 L) const;
	int32 BossDistrict() const;
	void Blip(const TCHAR* Name) const;
	/** false, wenn die Datei nicht geschrieben werden konnte. */
	bool Save() const;
	/** Uhrzeit und Wetter im Spiel. */
	FString Clock() const;
	FString Sky() const;
	/** Fuellt Standort, Ziel und Weg fuer Navi und Handykarte. */
	void MapView(calloway::FKartenblick& Out) const;
	/** Restlicher Weg zum Ziel in Metern, unter 0 ohne Ziel. */
	float RouteMeters() const { return Road.empty() ? -1.f : calloway::WegMeter(Road); }

private:
	bool bPause = false;
	UPROPERTY() TArray<FAudioOutputDeviceInfo> Outputs;
	UFUNCTION() void GotDevices(const TArray<FAudioOutputDeviceInfo>& In);
	UFUNCTION() void DeviceDone(const FSwapAudioOutputResult& Result);
	/** Wo eine Mission begonnen hat, je Mission. Fehlt der Ort (Spielstand mittendrin geladen), bleibt Lucian beim Neustart stehen. */
	TMap<FString, FVector> MissionFrom;
	FString MissionKey() const;
	/** Maus und Tasten passend zu dem, was gerade offen ist. */
	void SyncInput();
	/** Bricht ein Gespraech ab, ohne dass es zaehlt. */
	void DropTalk();
	bool bDuck = false, bCover = false, WitnessSaid = false;
	FVector CoverSpot = FVector::ZeroVector, CoverOut = FVector::ZeroVector;
	float CoverLeave = 0.f, CoverSide = 1.f, PeekUntil = 0.f, WitnessUntil = 0.f, AngryUntil = -9.f, ArrestAt = 0.f;
	int32 ArrestStep = 0;
	TWeakObjectPtr<ACallowayFighter> Witness, Sufferer;
	calloway::polizei::FLage Law; calloway::ECrime WitnessCrime = calloway::ECrime::Schlag, SuffererCrime = calloway::ECrime::Schlag; FVector WitnessAt = FVector::ZeroVector, SuffererAt = FVector::ZeroVector;
	TWeakObjectPtr<ACallowayCar> KnownCar, CrimeCar; bool bPoliceSees = false; float NextCopLook = 0.f, SuffererUntil = 0.f, NextPick = 0.f, NextNotice = 0.f;
	void CarsAround(const FVector& At, double Far, TArray<FTransform>& Out) const;
	bool FindCover(const FVector& From, FVector& Spot, FVector& Outward, double Reach) const;
	void UpdateCover();
	// --- Zwischen den Missionen (CallowayPause.cpp)
	void UpdatePlan();
	void StartBeside();
	void UpdateBeside();
	int32 PlanNow = -1, PlanShop = -1; uint32 PlansDone = 0; float PlanFrom = 0.f, PlanStay = 0.f; double PlanWay = 0.; bool bPlanWaits = false, bPlanLeave = false; float PlanOver = 0.f; FVector PlanAt = FVector::ZeroVector; FString PlanMark; void PlanDone(int32 Shop);
	bool bPlanThere = false, bTalksBeside = false;
	/** Legt hin, was in diesem Schritt eingesammelt wird: das passende Modell mit etwas warmem Licht. */
	void LayLoot(const FVector& At, int32 Kind, int32 Count);
	float BendUntil = 0.f;
	/** Lucian hat etwas angestellt. Sieht es ein Polizist, wissen sie es sofort. Sonst muss jemand anrufen, und ohne Zeugen kommt niemand. true: Es ist aufgefallen. */
	bool Crime(calloway::ECrime What, const FVector& At, bool bLoud, ACallowayFighter* Victim = nullptr);
	/** Schaut dieser Polizist oder Passant zu diesem Punkt, und ist nichts dazwischen? */
	calloway::polizei::FAuge EyeOn(const AActor& Who, const FVector& To, double Reach) const;
	bool CopNotices(const FVector& At, bool bLoud) const;
	bool CopSees() const;
	void Report(calloway::ECrime What, const FVector& At);
	bool CallWitness(const FVector& At, calloway::ECrime What, bool bLoud, const ACallowayFighter* Not);
	void StartCall(ACallowayFighter& Who, const FVector& At, calloway::ECrime What);
	FVector LawPlace() const { return FVector(Law.Ort.X * 100.0, Law.Ort.Y * 100.0, 0.0); }
	/** Schloss knacken und kurzschliessen. */
	void UpdateTheft();
	FString TheftHint() const;
	void UpdateWitness();
	void PoliceSay(const std::vector<calloway::FLine>& Pool);
	void Resist();
	void BeginArrest();
	void UpdateArrest(float DeltaSeconds);
	void ArmOfficers();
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
	UPROPERTY() TObjectPtr<UPointLightComponent> FillLight;
	/** Setzt Hauptlicht, Kantenlicht und Aufhellung um ein Gesicht. Das Hauptlicht wirft Schatten und weicht aus, wenn etwas dazwischen steht. */
	void LightFace(const ACallowayFighter& Who, const FVector& On, const FVector& Eye);
	/** In Szenen rechnet das Bild feiner als im freien Spiel. */
	void FilmLook(bool bOn);
	const AActor* LitWho = nullptr; FVector LitEye = FVector::ZeroVector; float LitSide = 1.f; bool bFilmLook = false;
	void Meter(const FVector* Face);
	/** Unschaerfe vor und hinter dem Gesicht. Blende 0: alles scharf. */
	void Focus(const FVector& Eye, const FVector& On, float Blende);
	/** Regieworte des laufenden Satzes, die noch kommen. */
	std::vector<calloway::szene::FWort> Cues; calloway::szene::FGegenschuss React;
	/** Uebergabe im Gespraech: Der eine haelt es hin, der andere greift zu, dann wechselt es die Hand. */
	struct FGift { TWeakObjectPtr<ACallowayFighter> From, To; calloway::vorgang::EDing What = calloway::vorgang::EDing::Nichts; float Since = -1.f, Grip = 11.f; int32 Stage = 0; } Gift; bool bStepBrolly = false, bOwnBrolly = false; void BringThings(); void UpdateBrolly();
	void Give(ACallowayFighter& From, ACallowayFighter& To, calloway::vorgang::EDing What);
	void StepGift(bool bAll);
	bool PrepareGifts();
	/** Wer am Ziel der Fahrt schon wartet, bevor man ihn anspricht. Der Wind nimmt ihm den Schirm. */
	/** Beerdigung am Anfang (CallowayTrauer.cpp): Grab, Sarg und Trauergaeste stehen schon da, wenn man ankommt, und bleiben, bis man weit weg ist. */
	struct FMourner { TWeakObjectPtr<ACallowayFighter> Who; FVector At = FVector::ZeroVector; float Yaw = 0.f; };
	TArray<FMourner> Mourners; TArray<TWeakObjectPtr<AActor>> GraveThings; TWeakObjectPtr<AActor> CoffinThing; bool bGraveShut = false;
	void UpdateFuneral(float DeltaSeconds); ACallowayFighter* Mourner(const FString& Name) const;
	void MeetAhead(); void LoseBrolly(ACallowayFighter& Who); void StepBrolly(float DeltaSeconds);
	bool HoldsLine(const calloway::FLine& L) const;
	/** Hinsetzen und Schlafengehen ohne Taste: Es reicht, hinzugehen. Danach muss er erst einmal weg gewesen sein. */
	void SitByItself(); bool bNearSeat = false;
	FVector BrollyWay = FVector::ZeroVector; float BrollyFor = 0.f;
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
	/** Location: in wessen Haus, -1 heisst dort, wo die Mission gerade ist. */
	bool EnterRoom(const calloway::szene::FRaum& In, int32 Location = -1);
	void LeaveRoom();
	UPROPERTY() TObjectPtr<ACallowayCity> City;
	UPROPERTY() TObjectPtr<ACallowayCar> Car;
	UPROPERTY() TObjectPtr<ACallowayCar> Runner;
	UPROPERTY() TArray<TObjectPtr<ACallowayCar>> Traffic;
	UPROPERTY() TArray<TObjectPtr<ACallowayFighter>> Walkers;
	/** Gerade nicht gebraucht, unsichtbar unter der Stadt. Neue Wagen und Leute kommen zuerst von hier, ein frisch gebauter kostet jedes Mal einen Ruckler. */
	UPROPERTY() TArray<TObjectPtr<ACallowayCar>> SpareCars;
	UPROPERTY() TArray<TObjectPtr<ACallowayFighter>> SpareWalkers;
	void LetGo(ACallowayCar* C);
	void LetGo(ACallowayFighter* W);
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
	/** Wie die Passanten laufen, gleiche Reihenfolge wie Walkers. Immer ueber AddWalker und DropWalker aendern. */
	struct FGehen { calloway::fluss::FGang Gang; std::vector<calloway::FPoint> Weg; size_t An = 0; bool bSteht = false; FVector Mitte = FVector::ZeroVector; bool bRunter = false, bFlieht = false; FVector Flucht = FVector::ZeroVector; FVector Rand = FVector::ZeroVector; }; // bSteht: gehoert zu einer Gruppe, die um Mitte beisammensteht
	std::vector<FGehen> WalkerWays;
	/** Ab hier laeuft er auf dem naechsten Gehsteig seiner Wege. */
	void AddWalker(ACallowayFighter* W);
	void DropWalker(int32 Index);
	float LineTime = 0.f, LineLength = 0.f, NextSpawn = 0.f, ToastUntil = 0.f, FadeAlpha = 0.f, BlackTime = 0.f, DownSince = -1.f, NextNavi = 0.f, NextPages = 0.f, NextLife = 0.f, PanicUntil = 0.f;
	bool bCall = false, bChoosing = false, bFadeOut = false, bDriving = false, bPartnerIsGuard = false;
	FString ToastText;
	TArray<FVector> Trail;
	// --- Offene Stadt ---
	UPROPERTY() TObjectPtr<ACallowayFighter> Keeper;
	/** Die uebrigen Ladenbesitzer rundum, ShopmenAt sagt, wem welcher Laden gehoert. Sie stehen laengst dort, wenn man um die Ecke kommt. */
	UPROPERTY() TArray<TObjectPtr<ACallowayFighter>> Shopmen;
	TArray<int32> ShopmenAt;
	ACallowayFighter* NewKeeper(int32 Shop);
	bool KeeperFree(int32 Shop) const;
	void RestKeeper();
	void BringKeeper(int32 Shop);
	void DropShopman(const FString& Name);
	/** FadeRide unter 0: -1 aufstehen, -2 nach der Festnahme, -3 geschlafen, -4 durch eine Tuer, -5 Zeitsprung. */
	static constexpr int32 FadeRevive = -1, FadeArrest = -2, FadeSleep = -3, FadeDoor = -4, FadeCut = -5, FadeTest = -6, FadeReel = -7, FadeBoat = -8, FadeHouse = -9;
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
	void NewTraffic();
	void NewWalkers();
	/** Hinter dem schwarzen Bild: Autos und Leute verteilen sich auf einen Schlag, danach taucht vor den Augen niemand mehr auf. */
	void FillTown();
	/** Ist alles geladen, was gleich zu sehen ist? bTown: samt Stadt, Autos und Leuten. */
	bool Prepared(bool bTown) const;
	/** So viele Sekunden wartet das Bild hoechstens. Beim ersten Mal laenger, da laedt alles. */
	float Patience() const { return bOpened ? 6.f : 40.f; }
	bool bFills = false, bOpened = false; int32 FillTries = 0;
	FVector StandAt(const ACallowayFighter& Who, const FVector& At, const FVector& Stood) const;
	/** Haelt die Stadt so voll, wie der Rechner es fluessig schafft: 1 = voll, darunter weniger Leute und Wagen. */
	float Crowd = 1.f, FrameTime = .0125f, NextWalker = 0.f, NextRuf = 0.f, NextHello = 0.f; int32 LastRuf = -1;
	/** Darf er am Ende seiner Strasse jetzt hinueber? */
	bool CanCross(const calloway::fluss::FGang& Gang) const;
	/** Ein Passant ruft etwas, mit Stimme und Mundbewegung. bSure: auch wenn gerade erst jemand gerufen hat. */
	bool Shout(ACallowayFighter& Who, calloway::ERuf Why, bool bSure = false);
	bool Hello(ACallowayFighter& Who, int32 Mood);
	void Say3D(ACallowayFighter& Who, const std::string& Text, const std::string& VoiceId);
	void UpdateWalkers();
	void UpdatePages();
	void UpdateNavi();
	void SpawnRunner();
	bool StepActive() const;
	AActor* View() const;
	void PlaceTeam(const FVector& At, float Yaw);
	void UpdateFade(float DeltaSeconds);
	void SpawnEnemy(int32 Gang, const FVector& Around);
	void ClearStep();
	// --- Beobachten und Auftritte (CallowaySpaeh.cpp)
	/** Aufgabe eines Beobachteten. Art: 0 und 1 reden miteinander, 2 geht Streife, 3 steht und schaut. Via: erst um diese Ecke. */
	struct FPosten { int32 Art = 0; FVector Spot = FVector::ZeroVector, Look = FVector::ZeroVector, Via = FVector::ZeroVector; bool bVia = false; float Next = 0.f, Pause = 0.f, Slow = 0.f; int32 Leg = 1;
		/** Platz in Core/CallowayVorgang.h, was er dort gerade tut, und wo er dabei angekommen ist. */
		int32 Who = 0, Loads = 0; const calloway::vorgang::FAkt* Akt = nullptr; bool bThere = false, bGone = false; };
	TArray<FPosten> Posts; // zu jedem in Suspects
	/** Wer gerade als Gegner auftritt: erst um die Ecke, dann ruft und zielt er, dann kaempft er. */
	struct FAuftritt { TWeakObjectPtr<ACallowayFighter> Who; FVector Via = FVector::ZeroVector; bool bVia = false; float Until = 0.f, Aim = 1.f; };
	TArray<FAuftritt> Entrants;
	/** Um wen es beim Beobachten geht, wenn er nicht zur Bande gehoert. Er bleibt bis zum Gespraech dieselbe Person. */
	UPROPERTY() TObjectPtr<ACallowayFighter> Subject;
	FPosten SubjectPost;
	/** Was hier beim Beobachten passiert, nullptr = sie stehen nur zusammen. */
	const calloway::vorgang::FVorgang* Event = nullptr;
	/** Ihr Wagen, der dabei wartet. */
	UPROPERTY() TObjectPtr<ACallowayCar> EventCar;
	/** Abgestellte Kisten und Papiere. */
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> EventProps;
	/** Wie weit das Beobachten ist, 0 bis 1. */
	float WatchShare() const;
	FVector EventPoint(const calloway::vorgang::FAkt& A, bool bSecond = false) const;
	ACallowayFighter* EventActor(int32 Who) const;
	/** Tut, was der Ablauf gerade vorsieht. false: Alltag wie immer. */
	bool PlayEvent(ACallowayFighter& X, FPosten& J, float DeltaSeconds);
	void PutDown(calloway::vorgang::EDing What, const FVector& At, float Yaw);
	/** Liegengebliebenes aus einem abgebrochenen Schritt, verschwindet erst ausser Sicht. */
	UPROPERTY() TArray<TObjectPtr<AStaticMeshActor>> Leftover;
	calloway::spaeh::FVerdacht Distrust;
	FString WatchKey; FVector SeenAt = FVector::ZeroVector;
	double Stimulus = 0.; int32 WatchGang = 2, NearPost = -1;
	float WatchShown = 0.f, NewsLeft = 0.f, NextLook = 0.f, AlarmAt = -99.f, TurnUntil = 0.f, LoudFrom = 0.f; bool bCalled = false, bFoes = false;
	static FLinearColor GangSuit(int32 Gang);
	/** Schritt, in dem hier gleich beobachtet wird: der laufende oder der direkt nach der Fahrt hierher. -1: keiner. */
	int32 WatchStep() const;
	/** Ab dieser Entfernung gilt er als angekommen. Zum Beobachten haelt man vorher an. */
	float ArriveAt() const;
	void PrepareWatch();
	void UpdateWatch(float DeltaSeconds);
	/** Die zwei, die zusammenstehen, unterhalten sich: Mund, Haende, Zuhoeren. In Hoerweite steht der Satz unten im Bild. */
	void WatchTalk();
	calloway::plausch::FPlausch Plausch; float NextHand = 0.f; bool bPlausch = false;
	void Notice(float DeltaSeconds);
	void Patrol(ACallowayFighter& X, FPosten& J, bool bAlarm, float DeltaSeconds);
	/** Ausgeschaltet, ohne dass es einer merkt. false: Er hat ihn kommen sehen, jetzt kaempfen alle. */
	bool TakeDown(ACallowayFighter& X);
	/** Jetzt wissen sie es: Der Satz zum Kampf wird gerufen. */
	void Unhush();
	bool bHushed = false;
	bool GoTo(ACallowayFighter& X, FPosten& J, const FVector& To, float Pace, float DeltaSeconds) const;
	bool NeedsSubject() const;
	bool TakeSubject(const FString& Name);
	void WalkOff(ACallowayFighter& X, bool bFlees);
	/** Raeumt auf, was zum alten Schritt gehoerte, ohne dass vor seinen Augen etwas verschwindet. */
	void LeaveScene();
	void NewStep();
	/** Die Beobachteten erkennen ihn und werden die ersten Gegner. */
	bool InSight(const FVector& At) const;
	void UnseenRoad(calloway::fluss::FFahrt& Where, float& Along) const;
	/** Ein Platz ausser Sicht, von dem jemand zu diesem Ort kommen kann. Via: die Ecke, um die er zuerst muss. */
	FVector HiddenEntry(const FVector& Around, FVector& Via, bool& bVia) const;
	bool Entering(const ACallowayFighter* E) const;
	/** true, solange sein Auftritt laeuft. */
	bool Enters(ACallowayFighter& E);
	void Callout(const ACallowayFighter& Who, const TCHAR* Text);
	FString SceneHint() const;
	// --- Ruhige Schritte (CallowayInside.cpp)
	UPROPERTY() TObjectPtr<ACallowayFighter> Rider;
	UPROPERTY() TObjectPtr<ACallowayFighter> Teller;
	std::vector<calloway::FLine> RideLines;
	FString CardTitle, CardText;
	int32 LastDoor = -1, RideAt = 0, CutDone = -1, TellerStory = -1;
	bool bCarTune = false; float CarTuneAt = -9.f, MusicNow = .2f;
	float RoomYaw = 0.f, RoomLook = 0.f, RideNext = -1.f, CardUntil = 0.f, NextStreet = 0.f, TellerFrom = 45.f;
	bool bStay = false, bBench = false, bOwnBench = false, bHatDown = false;
	const calloway::szene::FRaum& RoomFor() const;
	void WalkIn();
	void SettleIn();
	void WalkOut();
	void Invite(const FString& Name, const FVector& At, bool bAtOnce = true);
	ACallowayFighter* SpawnNamed(const FString& Name, const FVector& At);
	void FrameRoom(float DeltaSeconds);
	void FrameBench(float DeltaSeconds);
	bool CanRest() const;
	void SitDown();
	void GetUp();
	void LeaveBench();
	void ResetCalm();
	void StartRide();
	void DropRider(bool bAtOnce = false);
	/** Sucht unter allen, die dabei sind, wer so heisst, und laesst ihn sprechen. Die anderen hoeren zu. */
	void Voiced(const calloway::FLine& L, float Seconds);
	void UpdateRide();
	bool CutTo();
	void FinishCut();
	void TakeTill();
	void UpdateStreetStory();
	// --- Zimmer zum Herumlaufen (CallowayRaum.cpp)
	struct FRoomGuest { TWeakObjectPtr<ACallowayFighter> Who; calloway::raum::FPlatz At; float Next = 0.f; };
	/** Alle ausser Lucian und Partner. Leibwaechter stehen zugleich in Guards. */
	TArray<FRoomGuest> RoomGuests;
	/** Lucians Stuhl, solange er nicht darauf sitzt. */
	UPROPERTY() TObjectPtr<AStaticMeshActor> RoomChair;
	TWeakObjectPtr<ACallowayFighter> RoomWith;
	calloway::raum::FPlatz HostAt, RoomSeat;
	std::vector<calloway::raum::FOrt> RoomPath;
	std::vector<calloway::raum::FKasten> RoomTall;
	std::vector<calloway::raum::FKasten> RoomLow; // Tresen und alles andere Halbhohe
	std::string RoomCode; calloway::szene::FRaum RoomReal{"", "", "", 0};
	FString HeldKey;
	ECallowayHouse RoomTo = ECallowayHouse::Raus;
	ECallowayRoomAct RoomThen = ECallowayRoomAct::Nichts;
	/** RoomGo: 0 frei, 1 geht hin, 2 die letzten Schritte, 3 dreht sich, 4 steht auf, 5 tritt vom Platz weg. */
	int32 RoomGo = 0, RoomStep = 0, ShotKey = 0, EaseKey = 0;
	float RoomGoAt = 0.f, RoomLeft = -9.f, ShotAt = -9.f, EaseFrom = 0.f, EaseLong = 0.f, EaseFov = 78.f;
	/** bVisit: zu Hause ohne Auftrag. bUp: oben im Zimmer. bAbove: Es ist schon aufgebaut. */
	bool bVisit = false, bUp = false, bAbove = false, bSeated = false, bHurry = false;
	/** bOffice: im Buero hinter der Bar. bOfficeUp: Es ist schon aufgebaut. bOwnRoom: aus dem begehbaren Reiher durch eine der beiden Tueren gekommen, dorthin geht es auch zurueck. */
	bool bOffice = false, bOfficeUp = false, bOwnRoom = false;
	int32 HomeLast = -1;
	/** Er sitzt hier oben, weil die Geschichte es so will. Dann geht sie auch von hier aus weiter. */
	bool bRestHere = false;
	/** Nicht im Zimmer der Geschichte, sondern in einem seiner eigenen. */
	bool Away() const { return bUp || bOffice; }
	/** Spielt der laufende Schritt genau hier? Ist er nur kurz in seinen eigenen Zimmern, wartet die Geschichte unten. */
	bool RoomStory() const;
	bool OpenHome(bool bBed);
	/** Seite: kommt ueber die Hintertreppe. */
	void EnterFloor(bool bBed, bool bBySide);
	/** Punkt im begehbaren Reiher vor der Tuer zum Schlafzimmer oder Buero, Blick von ihr weg. */
	bool HomeDoor(bool bBed, FTransform& Out) const;
	// --- Zusammensitzen (CallowayRunde.cpp)
	float SitSince = -1.f, NextNod = 0.f; bool bSeatTalk = false;
	TArray<ACallowayFighter*> Company() const;
	std::vector<std::string> CompanyNames() const;
	bool LinesLeft() const;
	bool LinesWait() const;
	FString SitHint(bool bSitting) const;
	bool SitAct();
	void UpdateCompany();
	bool FrameTalker();
	FVector EaseEye = FVector::ZeroVector, EaseOn = FVector::ZeroVector;
	FVector RoomBase() const;
	calloway::raum::FOrt RoomSpot(const AActor& Who) const;
	FVector RoomPoint(const calloway::raum::FOrt& At, float Up) const;
	std::string RoomName() const;
	int32 RoomArt() const;
	bool InStory() const;
	bool IsGuest(const ACallowayFighter* Who) const;
	std::vector<calloway::raum::FKasten> RoomBlocks() const;
	AStaticMeshActor* RoomProp(UStaticMesh* What, const FVector& At, float Yaw);
	void RaiseRoom(const std::string& Name, int32 Art, const FVector& At);
	/** Kamera fuer zwei, die nebeneinander in einer Sitzreihe sitzen und zur Buehne schauen. */
	void FrameRow(int32 Take, bool bLucian, float T);
	void RaiseWalls(const std::string& Name, int32 Art, const FVector& At);
	/** Dasselbe Zimmer im echten Haus dieses Ortes, wenn dort Platz fuer die Szene ist. */
	const calloway::szene::FRaum& RealRoom(const calloway::szene::FRaum& In, int32 Location);
	void SeatGuest(ACallowayFighter& Who, const calloway::raum::FPlatz& At, bool bSits);
	void ReleaseGuest(ACallowayFighter& Who);
	ACallowayFighter* AddGuest(const FString& Name, const calloway::raum::FPlatz& At);
	bool OpenRoom(const calloway::szene::FRaum& In);
	void StandAt(const calloway::raum::FOrt& At, float Yaw);
	void FreeBoss();
	void CloseRoom();
	bool RoomWaits(const FString& Key);
	void RoomNext();
	void TakeHost(const FString& Name);
	void HostStays();
	void StageRoom(bool bOn);
	bool MaraFree() const;
	/** Maras Platz hinter dem Tresen im begehbaren Reiher. false: Das Haus steht nicht da. */
	bool MaraBar(FVector& At, bool bGuest = false) const;
	/** Der Schritt der Geschichte ist ein Gespraech mit Mara zu Hause: Es findet immer am Tresen statt, nie auf der Strasse. */
	bool MaraTalks() const;
	void SendMaraHome(ACallowayFighter& Who);
	void UpdateMara();
	bool CanVisit() const;
	void VisitHouse(bool bSay, ECallowayHouse Where = ECallowayHouse::Besuch);
	void GoHouse(ECallowayHouse Where);
	void HouseCut();
	bool RoomTalks() const;
	ECallowayRoomAct RoomPick() const;
	void RoomAct();
	FString RoomHint() const;
	void RoomMarks(TArray<FCallowayMark>& Out) const;
	void RoomWalkTo(const calloway::raum::FPlatz& To, ECallowayRoomAct Then);
	void RiseUp();
	void RoomArrive();
	void UpdateGo(float DeltaSeconds);
	void UpdateRoom(float DeltaSeconds);
	void TurnTo(ACallowayFighter& Who, float Yaw, float DeltaSeconds) const;
	void RoomCamera(float DeltaSeconds);
	FVector KeepInside(const FVector& Eye) const;
	FVector OverCounter(const FVector& Eye, const FVector& Target) const;
	void FrameSeat(float DeltaSeconds);
	bool FrameGuest();
	// --- Wer zu zweit redet und einen Dritten dabeihat (CallowayDritte.cpp)
	/** Er sitzt vielleicht noch mit dem Ruecken zu ihnen: Er dreht sich um, steht auf und kommt herueber. Stufe: 0 steht auf, 1 geht, 2 steht dabei. */
	struct FThird { TWeakObjectPtr<ACallowayFighter> Who; std::vector<FVector> Way; FVector Goal = FVector::ZeroVector, Last = FVector::ZeroVector; bool bRoom = false; int32 Stage = 0; float Since = 0.f, Pace = 0.f; };
	TArray<FThird> Thirds;
	std::vector<std::string> ThirdNames() const;
	/** Ist draussen jemand dabei, der mitredet? Dann bleibt das Gespraech auf der Strasse, statt ihn wegzuschneiden. */
	bool ThirdOutside() const;
	void CallThirds();
	void StepThirds(float DeltaSeconds);
	void DropThirds();
	bool IsThird(const ACallowayFighter* Who) const;
	// --- Freie Sicht der Filmkamera, Regeln in Core/CallowayBlick.h
	calloway::blick::FWahl SightNow, SightWant; FVector SightEye = FVector::ZeroVector, SightOn = FVector::ZeroVector; float SightNext = 0.f, SightSeen = -9.f;
	FVector ClearSight(const FVector& Eye, const FVector& Target, const ACallowayFighter& Who);
	/** Laesst die Filmkamera aus dem letzten Bild an ihren Platz fahren, statt zu springen. */
	void EaseShot(FVector& Eye, FVector& On, float& Fov);
	bool MeetTeller();
	bool EatsHere() const;
	// --- Filmszenen, Besuch und Saetze nebenbei (CallowayFilm.cpp)
	const calloway::film::FFilm* Reel = nullptr;
	UPROPERTY() TArray<TObjectPtr<ACallowayFighter>> ReelCast;
	UPROPERTY() TArray<TObjectPtr<AActor>> ReelThings;
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> ReelLamps;
	UPROPERTY() TArray<TObjectPtr<UAudioComponent>> ReelSounds;
	UPROPERTY() TObjectPtr<UAudioComponent> ReelBell;
	UPROPERTY() TObjectPtr<AActor> ReelWalls;
	UPROPERTY() TObjectPtr<AActor> ReelBeyond; // was hinter der Buehne liegt
	bool bReelView = false; // sah man vor dem Film durch die Scheiben auf die Strasse?
	/** Erst alle Figuren, dann die Dinge, dann die Lichter. */
	TArray<FCallowayPose> ReelPoses;
	TArray<FCallowayWay> ReelWays;
	/** Wohin jede Figur schaut: -1 geradeaus, sonst Nummer wie in ReelPoses. ReelHears: solange jemand spricht, schaut sie zu ihm. */
	TArray<int32> ReelLook, ReelHears; int32 ReelTalker = -1; float ReelTalkAt = 0.f, ReelTalkEnd = 0.f;
	std::vector<FCallowaySay> ReelTalk;
	FVector ReelAt = FVector::ZeroVector;
	int32 ReelPic = -1, ReelLine = -1, ReelSky = -1; uint64 ReelDone = 0; double ReelHours = 0.; float ReelSec = 0.f, ReelLift = 0.f, ReelLong = 0.f, ReelFrom = 0.f, DialUntil = 0.f;
	bool bCardLater = false, bAside = false;
	/** Wer unterwegs mitredet, ohne da zu sein, ruft an. Leer: kein Anruf. AsideRing: So lange klingelt es noch. */
	FString AsideWho; float AsideRing = 0.f;
	/** Steht der Wagen vor dem Ziel, steigt er von selbst aus: wie lange er schon steht und wofuer er es schon getan hat. */
	FString SteppedOut; float StoodFor = 0.f;
	bool CallsAside(); bool IsNear(const FString& Name) const;
	FVector ReelPoint(const calloway::film::FPunkt& P) const;
	float ReelYaw(const calloway::film::FPunkt& P, float Grad) const;
	int32 ReelIndex(const std::string& Short) const;
	void ReelPlace(int32 I, float DeltaSeconds);
	/** Stellt ein begehbares Haus samt Tueren, Moebeln und Lampen noch einmal auf, fuer Szenen in Ruhe. At: Mitte der Haustuer. Alles haengt am zurueckgegebenen Ding, die Lampen stehen auch in Lamps. nullptr: Modelle fehlen. */
	AActor* RaiseHome(const calloway::orte::FHaus& House, const FTransform& At, TArray<TObjectPtr<UPointLightComponent>>& Lamps);
	struct FReelSpot { FString Name; FVector At; float Yaw = 0.f; };
	void StayThere(const TArray<FReelSpot>& Spots);
	bool ReelWaits();
	void StartReel();
	void ReelHide(bool bHide);
	void EndReel(bool bDone);
	void ReelCard();
	void NextPicture();
	void TickReel(float DeltaSeconds);
	FString ReelText(bool bTitle) const;
	bool Rings() const;
	void Dial();
	void UpdateVisit();
	void StartAside();
	void ShowCard(const FString& Title, const FString& Text);
	/** Wie SpawnNamed, aber ohne jemanden von der Strasse zu nehmen. */
	ACallowayFighter* SpawnLike(const FString& Name, const FVector& At);
	/** Anzug, Hut und Schuhe, die Lucian gerade traegt. */
	void WearOutfit(ACallowayFighter& Who) const;
	/** Ganz am Anfang hat Lucian noch keinen Hut. Den bekommt er geschenkt. */
	bool NoHatYet() const;
	// --- Eigene Haeuser der Orte (CallowayHaeuser.cpp)
	bool bHouseSeat = false, bHouseIn = false; FVector HouseFrom = FVector::ZeroVector, HouseFoot = FVector::ZeroVector, HouseBack = FVector::ZeroVector;
	int32 HouseGo = 0, HouseStep = 0; float HouseGoAt = 0.f, HouseYaw = 0.f; TArray<FVector> HousePath; // 1 geht hin, 2 dreht sich um, 3 sitzt, 4 steht auf, 5 geht weg
	void HouseMove(float DeltaSeconds);
	int32 HouseThing(int32& Which) const;
	FString HouseHint() const;
	bool HouseAct();
	void HouseRise();
	void UpdateHouse(float DeltaSeconds);
	// --- Laeden von innen (CallowayLaden.cpp)
	/** Alles, was gerade in dem einen eingerichteten Laden steht, haengt an ShopHost. */
	UPROPERTY() TObjectPtr<AStaticMeshActor> ShopHost;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> ShopWares;
	UPROPERTY() TArray<TObjectPtr<UTextRenderComponent>> ShopTags;
	UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> ShopLights;
	UPROPERTY() TArray<TObjectPtr<ACallowayFighter>> ShopGuests;
	TArray<bool> GuestAtB;
	std::vector<calloway::laden::FPlatz> ShopSpots;
	std::vector<calloway::FLine> ShopLines;
	TMap<int32, float> ShopSeen;
	int32 ShopNow = -1, ShopStep = 0, ShopPick = -1, ShopLine = 0;
	float NextShop = 0.f, NextShut = 0.f, ShopTalkNext = 0.f;
	bool bShopIn = false, bShopShut = false; calloway::tuer::FBlatt ShopLeaf[2];
	calloway::laden::FOrt InFrame(const FVector& World) const;
	FVector FromFrame(const calloway::laden::FOrt& At, float Up) const;
	FVector KeeperPoint(int32 Shop) const;
	/** Naechstes Stueck Weg durch die Ladentuer, wenn eine Glasfront dazwischen liegt, sonst To. */
	FVector ShopWay(const FVector& From, const FVector& To) const;
	FVector GuardPost(int32 I) const;
	UStaticMeshComponent* ShopThing(UStaticMesh* What, const FTransform& Local);
	UStaticMeshComponent* Ware(int32 Good, const FTransform& Local);
	void OpenUpShop(int32 Shop);
	void CloseUpShop();
	bool FillShop();
	void StockUp(int32 I);
	void PriceTags();
	bool Mine(int32 Good) const;
	void InviteGuests();
	void UpdateGuests();
	void UpdateKeeper();
	void EnterShop();
	float ShopSay(const calloway::FLine& L);
	bool BuyGood(int32 Shop, int32 Good);
	FString WhyNot(int32 Shop, int32 Good) const;
	bool ShopServes() const;
	/** Steht er an der Theke? */
	bool AtTill() const;
	/** Taste E im Laden: die Ware kaufen, vor der er steht, oder an der Theke alles zeigen lassen. false: nichts davon. */
	bool ShopAct();
	FString ShopHint() const;
	void UpdateShop(float DeltaSeconds);
	// --- Fahrer und Reifen (CallowayInsassen.cpp)
	void UpdateInsassen(float DeltaSeconds);
	/** Bewusstlose und Tote am Steuer: die bewegliche Figur dazu, solange man nah genug ist. */
	struct FInsasse { TWeakObjectPtr<ACallowayCar> In; TWeakObjectPtr<ACallowayFighter> Who; int32 Stage = 0; /* 0 weg, 1 kommt zu sich, 2 steigt aus */ float DoorWas = 0.f; bool bGoesOn = false; };
	TArray<FInsasse> Insassen;
	void UpdateDrivers();
	/** Wer den gerufenen Wagen bringt, solange er noch aussteigt. */
	TWeakObjectPtr<ACallowayCar> FetchCar; TWeakObjectPtr<ACallowayFighter> Valet; float ValetDoor = 0.f, AskedAt = -99.f; bool bAskedFor = false;
	void UpdateFetch();
	void EndFetch();
	/** Hupen und schimpfen: wenn Lucian im Weg steht, sie rammt oder hinter ihnen hupt. */
	void UpdateTempers();
	bool CarShout(ACallowayCar& Who, calloway::ERuf Why, bool bSure);
	bool bHonkedWas = false, bNoFigures = false;
	/** Holt die Figur aus dem Wagen, falls dort eine zusammengesunken sitzt, sonst nullptr. */
	ACallowayFighter* PullOut(ACallowayCar& From);
	/** Ab jetzt ein Fussgaenger wie alle anderen. */
	void SendOff(ACallowayFighter& Who);
	/** Lucian ist nach einem sehr harten Unfall kurz weg. Kostet nichts. */
	float BlackAt = -99.f, NextBlack = 0.f; bool bBlacked = false;
	void UpdateBlackout();
	int32 FlatsWas = 0; bool bMended = false;
	// --- Lucian redet zwischendurch (CallowaySprueche.cpp)
	calloway::spruch::FMund Mund;
	float QuipAt = -9.f, StillFrom = 0.f, FallWas = 0.f, WheelTime = 0.f, RainTime = 0.f, NightTime = 0.f, IdleTime = 0.f, PoorTime = 0.f, RichTime = 0.f, NextSight = 0.f;
	int32 WantedWas = 0, SightAt = -1; bool bSwamWas = false, bFoughtWas = false, bDownWas = false, bSeenByLaw = false, bChased = false;
	bool MaySpeak() const;
	void Quip(const calloway::FSpruch& X);
	void UpdateQuips(float DeltaSeconds);
	void UpdateSights();
	// --- Strasse (CallowayStreet.cpp)
	UPROPERTY() TArray<TObjectPtr<ACallowayFighter>> Officers;
	TArray<FVector> LastGood;
	FString ChatWho, ChatText;
	float ChatUntil = 0.f, NextOfficer = 0.f, NextBlock = 0.f, NextGood = 0.f, InWall = 0.f;
	int32 FarShown = -1, TurnShown = -1, TurnWay = 0;
	/** Naechste Ausfahrt auf dem Weg und Meter bis dorthin, bExit: Sie kommt vor der naechsten Kurve. */
	FString ExitName; float ExitAt = 0.f; bool bExit = false;
	bool bCallFree = false;
	void UpdateNaviText();
	void Chat(ACallowayFighter& With);
	void UpdateStruck();
	bool UpdateOfficers(const TArray<ACallowayCar*>& Patrols, int32 Hunters);
	void Roadblock();
	/** Ausstellungswagen vor dem Autohaus, solange man in der Naehe ist. */
	UPROPERTY() TArray<TObjectPtr<ACallowayCar>> Show;
	TArray<int32> ShowGoods;
	int32 ShowShop = -1, ShowPick = -1, ShowColor = -1, TestGood = -1;
	float ShowTurn = 0.f, TestUntil = 0.f;
	bool bTest = false;
	FTransform TestSpot;
	void SyncShow(int32 Shop);
	int32 CarAtHand() const;
	void FrameShow(float DeltaSeconds);
	void UpdateTest();
	void EndTest();
	/** Einsteigen, ohne zu fragen. */
	void GetIn(bool bAtOnce = true);
	/** Raus aus dem Wagen, auch mitten im Einsteigen. */
	void OutOfCar();
	void StepBeside();
	void SeatNext(ACallowayFighter& Who);
	void UpdateBoarding();
	// Mitfahrer und Leibwaechter steigen selbst ein und aus, siehe CallowayMitfahrer.cpp
	void UpdateRiders();
	/** Der Wagen bleibt so lange stehen, bis alle sitzen, hoechstens diese Zeit. */
	void WaitForTeam(float Seconds);
	/** Kampf, Fahndung, Rennen: Da wartet niemand. */
	bool Rushed() const;
	/** Steigt aus: vorn mit Tuer und Bewegung, von der Rueckbank einer nach dem anderen. */
	void LetOut(ACallowayFighter& Who);
	/** Steht sofort neben der hinteren Tuer. */
	void PutBeside(ACallowayFighter& Who);
	/** Wer den Beifahrersitz samt Tuer gerade benutzt, und in welchem Wagen. */
	TWeakObjectPtr<ACallowayFighter> FrontSeat;
	TWeakObjectPtr<ACallowayCar> FrontCar;
	/** Wird nicht mehr gebraucht und steigt beim naechsten Halt aus. */
	UPROPERTY() TObjectPtr<ACallowayFighter> Goes;
	UPROPERTY() TObjectPtr<ACallowayFighter> MaraWalk; // auf dem Weg zurueck in den Reiher
	UPROPERTY() TObjectPtr<ACallowayFighter> Waiting;
	UPROPERTY() TObjectPtr<AStaticMeshActor> FlyingBrolly;
	float WaitUntil = -9.f, Door2Was = 0.f, NextOut = 0.f, PartnerUntil = 0.f;
	bool bWaits = false, bWaitOut = false;
	FString WaitName;
	bool bBoards = false;
	float DoorWas = 0.f;
	/** Leibwaechter schiessen auch aus dem fahrenden Wagen. */
	void ShootFromCar();
	/** So lange flieht der Verkehr vor Schuessen. */
	float FleeUntil = 0.f;
	void UpdateStuck(float DeltaSeconds);
	// --- Wasser (CallowayWasser.cpp)
	/** Wagen im Hafenbecken. Time unter 0: Er fliegt noch. */
	struct FSunk { TWeakObjectPtr<ACallowayCar> Car; FVector At, Speed; float Yaw = 0.f, Nose = 0.f, Time = -1.f; };
	TArray<FSunk> Sunk;
	bool bSwims = false; float SwimTime = 0.f, SwimRise = 0.f, NextStroke = 0.f, ClimbAt = -1.f; int32 Ladder = -1; FVector ClimbFrom = FVector::ZeroVector;
	void UpdateWater(float DeltaSeconds);
	void UpdateSunk(float DeltaSeconds);
	void EnterWater();
	void LeaveWater();
	void BoatHome();
	void SinkCar(ACallowayCar& C);
	void CarGone(ACallowayCar& C);
	void BailOut();
	FVector Shore() const;
	FString WaterHint() const;
	void SetOnStreet(const FVector& Near);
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
	bool bPhotos = false, bPhotoReady = false, bWarm = false;
	int32 PhotoStep = 0, PhotoFrames = 0, MeasureStep = -1;
	float PhotoClock = 0.f, PhotoWait = 0.f, PhotoSeconds = 0.f;
	FString PhotoReport;
	void TakePhotos(float DeltaSeconds);
	/** Startwort -CallowayWarm (Skripte/Direkt.ps1): wartet im Menue, bis alle Shader fertig sind, und beendet das Spiel. */
	void WarmUp(float DeltaSeconds);
	void PreparePhoto();
	/** Sucht vom Motiv aus die freie Sicht zur gewuenschten Kamera: Haeuser und parkende Wagen sind dann nie im Weg. */
	FVector PhotoSee(const FVector& About, const FVector& Eye);
	/** Misst nach den Bildern, was in der Innenstadt wie viel Zeit kostet. */
	bool MeasurePhotos(float DeltaSeconds);
	void AimPhoto();
};
