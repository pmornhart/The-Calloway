// Alle Autos: Lucians Wagen, der Verkehr und die Fluchtwagen. Gefahren, gerutscht und gekracht wird nach Core/CallowayFahrt.h.
#pragma once
#include "CoreMinimal.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Core/CallowayFahrt.h"
#include "Core/CallowayAmpel.h"
#include "Core/CallowayGlas.h"
#include "Core/CallowayFluss.h"
#include "Core/CallowayVerkehr.h"
#include "Core/CallowayPolizei.h"
#include "CallowayCar.generated.h"

class UAudioComponent;
class UBoxComponent;
class UCameraComponent;
class USpotLightComponent;
class USpringArmComponent;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;

UCLASS()
class ACallowayCar : public APawn
{
	GENERATED_BODY()
public:
	static constexpr float MaxSpeed = 2200.f; // 79 km/h; der Spielzeit-Test rechnet mit 13 m/s im Schnitt
	ACallowayCar();
	/** Neuer Wagen, noch ungelackt und tief unter der Stadt. Immer so anlegen: Von selbst verweigert Unreal einem Pawn den Platz, wenn dort schon etwas steht. nullptr nur beim Beenden. */
	static ACallowayCar* Make(UWorld* World);
	virtual void Tick(float DeltaSeconds) override;

	/** Baut den Wagen auf, nur einmal je Wagen rufen. Form wie im Spielkern: 0 Limousine, 1 Coupe, 2 Roadster, 3 Kompaktwagen, 4 Staatskarosse, 5 Geldtransporter. */
	void Paint(const FLinearColor& Color, bool bPlayerCar, int32 Form = 0, bool bInPolice = false);
	/** Anderer Lack auf demselben Wagen. */
	void Recolor(const FLinearColor& Color);
	/** Hoechsttempo in cm/s, Anzug und Lenkung in Prozent des Startwagens. */
	void Tune(float InTop, int32 AccelPercent, int32 TurnPercent) { Top = InTop; Accel = 10.5f * AccelPercent; Steering = .92f * TurnPercent; }
	/** Eingaben -1 bis 1. Wirkt bis zum naechsten Aufruf. */
	void Drive(float InThrottle, float InSteer, bool bInBrake) { Throttle = Lock.bAus ? 0.f : InThrottle; Steer = Lock.bAus ? 0.f : InSteer; bBrake = bInBrake || Lock.bAus; }
	/** Faehrt selbst durch das Strassennetz, Cruise in cm/s. Where und Along: Strasse und Meter seit ihrem Anfang, siehe Core/CallowayFluss.h. */
	void StartRoaming(const calloway::fluss::FFahrt& Where, float Along, float InCruise);
	/** Streife: faehrt an jeder Kreuzung auf dieses Ziel zu. nullptr = normale Runde. */
	void Hunt(const AActor* InPrey);
	/** Streife: faehrt zu diesem Ort. bLoud: mit Sirene und ueber Rot, sonst sucht sie langsam mit Blaulicht. */
	void SendTo(const FVector& At, bool bLoud);
	bool OnDuty() const { return Prey.IsValid() || bToPlace; }
	/** Tuerschloss und Zuendung, siehe Core/CallowayPolizei.h. Eigene Wagen und solche mit Fahrer brauchen beides nicht. */
	calloway::polizei::FKnacken Lock; bool bReported = false; float AlarmUntil = -1.f; int32 PlateNo = -1;
	/** Der Motor laeuft: Licht an. */
	void Started();
	/** Aussehen: Form wie in calloway::FCarType, -1 bei einer Taxe. */
	int32 Look = 0;
	/** Wer am Steuer sitzt, Name einer Figur aus Rohdaten/Modelle. Leer: niemand. */
	void Seat(const FString& Figure);
	const FString& Seated() const { return DriverName; }
	/** Der Spieler uebernimmt einen fremden Wagen: Kamera, Motor und Scheinwerfer an, kein Umherfahren mehr. */
	void TakeOver();
	/** Hupe gedrueckt. Jeden Moment neu rufen, sie verstummt von selbst. */
	void PressHorn();
	bool Honks() const { return bHonking; }
	/** Kennzeichen: Feld auf T_Kennzeichen (Tools/kennzeichen_malen.py). Erst Lucians eigene, dann Polizei, Taxen und alle anderen. */
	static constexpr int32 PlateOwn = 0, PlatePolice = 16, PlateTaxi = 32, PlateOther = 48, PlateCount = 256;
	void Plate(int32 Number);
	/** Zu diesem Schluessel gehoert immer dasselbe Kennzeichen. */
	static int32 PlateFor(int32 Key) { return PlateOther + static_cast<int32>(static_cast<uint32>(Key) * 2654435761u >> 8) % (PlateCount - PlateOther); }
	/** Wann zuletzt der Spieler darin sass, vom Spielmodus gesetzt. */
	float DrivenAt = -10.f;
	/** Wer am Steuer sitzt, hat Aerger: wann er losschimpft (0: gar nicht) und ab wann er wieder etwas sagen mag. */
	float AngryAt = 0.f, NextWord = 0.f;
	/** Kurz auf die Hupe. */
	void Beep(float Seconds) { HornUntil = GetWorld()->GetTimeSeconds() + Seconds; }
	bool IsMine() const { return bMine; }
	bool IsPolice() const { return bPolice; }
	/** Wen der Wagen gerade erwischt hat, dazu Richtung und Tempo. Der Spielmodus liest und leert das. */
	struct FStruck { TWeakObjectPtr<AActor> Who; FVector Way; float Pace; };
	TArray<FStruck> Struck;
	/** Festgefahren? Setzt den Wagen dicht daneben frei. false: nirgends Platz. */
	bool Free();
	/** Ein Schuss auf dem Weg durch den Wagen: Scheiben bekommen Loecher und fallen heraus, Blech bekommt Einschuesse, Reifen platzen (bTyres), wer am Steuer sitzt, wird getroffen (bDriver). true: getroffen. */
	FVector2D HalfSize() const { return FVector2D(Body.HalbL, Body.HalbB); }
	bool Pierce(const FVector& From, const FVector& To, bool bTyres = true, bool bDriver = false);
	/** Platte Reifen, 0 bis 4. Geheilt wird mit Repair. */
	int32 Flats() const { int32 N = 0; for (const bool b : Rubber.Loch) N += b ? 1 : 0; return N; }
	/** Reifen platzen lassen, Reihenfolge wie Wheels. */
	void Burst(int32 Wheel);
	/** Haelt bei naechster Gelegenheit mit Warnblinker rechts am Rand und bleibt dort. */
	void PullOver() { bPullsOver = true; }
	/** Steht mit Warnblinker am Rand und faehrt nicht mehr weiter: Der Verkehr faehrt darum herum. */
	bool Stranded() const { return bStranded; }
	// --- Fahrer (CallowayInsassen.cpp): Bewusstlos oder tot lenkt und bremst niemand mehr, der Wagen rollt aus
	/** Seconds bis er zu sich kommt, 0 oder weniger: gar nicht mehr. Bei Lucian selbst beendet das der Spielmodus. */
	void KnockOut(float Seconds);
	/** Wieder bei sich. Im Verkehr findet er weich in seine Spur zurueck. */
	void WakeUp();
	bool IsOut() const { return OutState > 0; }
	bool IsDead() const { return OutState == 2; }
	/** So lange ist er noch weg, 0: Er koennte aufwachen. */
	float OutFor() const;
	/** Steht er noch brauchbar in seiner Spur, sodass er weiterfahren koennte? */
	bool CanGoOn() const;
	/** Fahrer ausgestiegen: Der Wagen bleibt mit Warnblinker stehen. */
	void Abandon();
	/** Den festen Fahrer ausblenden, solange eine bewegliche Figur dort sitzt. */
	void HideDriver();
	/** Wer noch in der Streife sitzt. Zwei sind es, mehr steigen auch nicht aus. */
	bool bCopDrives = true, bCopRides = true;
	/** Fluchtwagen: Schuesse machen ihn nur bewusstlos, Unfaelle gar nicht. Er wird in der Geschichte noch gebraucht. */
	bool bSpared = false;
	/** Frisch getroffen, Richtung der Kugel. Der Spielmodus liest und leert das. */
	bool bShot = false; FVector ShotWay = FVector::ZeroVector;
	/** Wie nass die Strasse ist, 0 bis 1, vom Spielmodus gesetzt. */
	float Wet = 0.f;
	/** Kraefte fuer die Kamera, weich nachgefuehrt: laengs und quer in cm/s2, dazu der Winkel, um den er gerade quer rutscht, in Grad. */
	float PullAhead() const { return CamAhead; }
	float PullSide() const { return CamSide; }
	float SlideAngle() const { return CamSlide; }
	/** Haertester Aufprall seit dem letzten Blick des Spielmodus, nur beim eigenen Wagen. */
	float HardHit = 0.f;
	/** Scheibe an dieser Seite einschlagen, um hinauszuschiessen. Art wie in calloway::glas::FScheibe. */
	void BreakPane(int32 Art, const FVector& Outward);
	/** Aufbau des Modells, daran haengen die sichtbaren Insassen. nullptr: nur einfache Formen, dann bleibt jeder unsichtbar. */
	class USceneComponent* Cabin() const;
	/** Platz am Steuer oder daneben, im Raum von Cabin. */
	struct FCarPlace Place(bool bDriver) const;
	/** Platz auf der Rueckbank: Dort sitzt niemand sichtbar, nur der Weg zur hinteren Tuer zaehlt. */
	struct FCarPlace RearPlace(bool bLeft) const;
	/** Vordertuer, 0 zu bis 1 ganz offen. bDriver: die linke, sonst die des Beifahrers. */
	void SwingDoor(float Open, bool bDriver = true);
	/** Ist neben der Vordertuer Platz zum Ein- und Aussteigen? */
	bool DoorFree(bool bDriver = true) const;
	void Shade(const FVector& Face);
	/** Alles wieder heil. */
	void Repair();
	/** 0 heil, 1 Schrott. Nur Aussehen, der Wagen faehrt immer. */
	float Damage() const { return FMath::Min(1.f, Wear / 9000.f); }
	/** Sofort stehen bleiben, auch nach dem Umsetzen. */
	void Halt();
	/** Zuletzt hart gerammter Wagen, der Spielmodus liest und leert das. */
	TWeakObjectPtr<ACallowayCar> Rammed;
	/** Weg bis zur Haltelinie in cm, wenn die Ampel dort Halt sagt, sonst -1. Streifen im Einsatz und Fluechtende fahren durch. */
	double RedAhead() const;
	/** Wo er faehrt, wohin er danach will und was er dafuer tun muss (calloway::verkehr::EWende). */
	const calloway::fluss::FFahrt& On() const { return Road; }
	int32 Turning() const { return Turn; }
	/** Weg in cm bis zur Kreuzung. Im Bogen darueber zaehlt schon die naechste. */
	double ToCorner() const { return ToGo; }
	bool InBend() const { return Bend > 0; }
	/** Strasse nach der naechsten Kreuzung, wo er dort herauskommt und wohin es da geht. Crossing: Es ist eine echte Kreuzung und nicht nur ein Knick. */
	const calloway::fluss::FFahrt& Then() const { return Next; }
	FVector ExitAt = FVector::ZeroVector, ExitWay = FVector(1, 0, 0); bool bCrossing = false;
	/** Vom Spielmodus gesetzt: Hinter der Kreuzung ist kein Platz, er wartet davor und haelt sie frei. */
	bool bKeepsClear = false;
	/** Heil, mit Fahrer und nie behelligt: So einer darf anderswo noch einmal auftauchen, statt dass Unreal einen neuen baut. */
	bool AsNew() const;
	/** Unsichtbar unter die Stadt, bis StartRoaming und Wake ihn wieder holen. */
	void Rest();
	void Wake();
	/** Wo liegt At auf seinem Weg? Ahead: cm die Spur entlang, Side: cm rechts von der Spurmitte. false: nicht vor ihm, bis Reach cm. */
	bool OnWay(const FVector& At, double Reach, double& Ahead, double& Side) const;
	/** Streift er auf seinem Weg den anderen Wagen wirklich? Gerechnet mit dessen Ecken. Ergebnis: Weg bis dorthin ab der eigenen Wagenmitte, riesig: nein. Later: so viele Sekunden weitergedacht. */
	double Meets(const ACallowayCar& Other, double Reach, float Later = 0.f) const;
	/** Zurueckstossen, wenn sich zwei gegenueberstehen, danach kurz stehen bleiben und den anderen vorbeilassen. */
	void BackUp(float Way0) { BackLeft = Way0; StuckTime = 0.f; }
	void StopBacking() { BackLeft = 0.f; }
	bool BacksUp() const { return BackLeft > 0.f; }
	/** Platz zwischen der eigenen hinteren Stossstange und dem anderen, riesig: Er steht nicht im Weg. */
	double Behind(const ACallowayCar& Other) const;
	/** Umriss von oben */
	calloway::verkehr::FKasten Box() const;
	bool bShut = false; // der naechste Schritt ginge in einen anderen Wagen hinein
	bool Roams() const { return bRoams; }
	bool IsDazed() const;
	/** Faehrt um ein stehendes Hindernis herum: Versatz zur eigenen Spur in cm, negativ ist links. */
	float Aside = 0.f;
	float LaneOffset() const { return SideNow; }
	/** Liegt im Hafenbecken: Der Spielmodus bewegt ihn, siehe CallowayWasser.cpp. */
	bool bAfloat = false;
	/** Jemand faehrt den Wagen auf diesem Weg vor (Core/CallowayBringen.h). Comes: Er ist noch unterwegs. */
	void Fetch(const std::vector<calloway::FPoint>& Points);
	bool Comes() const { return bFetched; }
	void StopFetch();
	void StopRoaming() { bRoams = false; Drive(0, 0, true); }

	float Speed = 0.f, Cruise = 0.f;
	/** Faktor auf das Reisetempo, groesser als 1 auf der Flucht. */
	float Hurry = 1.f;
	/** Vom Spielmodus gesetzt: Luecke bis zum Naechsten vor dem Wagen und dessen Tempo in Fahrtrichtung. */
	float Gap = 1e9f, GapPace = 0.f;
	/** Muss an der Kreuzung jemanden vorlassen. */
	bool bYields = false;
	/** Steht oder bremst, weil etwas im Weg ist. */
	bool bBlocked = false;
	float StuckTime = 0.f, BackLeft = 0.f, HoldUntil = 0.f;
	/** Steht an der roten Ampel oder in der Schlange davor: ruhig bleiben, nicht draengeln. */
	bool bAtLight = false, bQueued = false;
	UPROPERTY() TObjectPtr<USpringArmComponent> Arm;
	UPROPERTY() TObjectPtr<UCameraComponent> Camera;

private:
	UPROPERTY() TObjectPtr<UBoxComponent> Hull;
	UPROPERTY() TObjectPtr<USpotLightComponent> Beams;
	UPROPERTY() TObjectPtr<UAudioComponent> Engine;
	UPROPERTY() TObjectPtr<UAudioComponent> Tyres;
	UPROPERTY() TArray<TObjectPtr<UAudioComponent>> Voices; // Motor des eigenen Wagens, eine Schleife je Drehzahl
	UPROPERTY() TObjectPtr<UAudioComponent> Squeal;
	UPROPERTY() TObjectPtr<UAudioComponent> Wind;
	UPROPERTY() TObjectPtr<UAudioComponent> Horn;
	calloway::fahrt::FMotor Motor;
	bool bHonking = false, bNear = false; float HornUntil = -1.f, NextEar = 0.f, NextHonk = 0.f;
	/** Tonquelle am Wagen, von weitem leiser. nullptr: Den Ton gibt es nicht. */
	UAudioComponent* Voice(const TCHAR* Name, float Reach);
	void Hear(float DeltaSeconds);
	/** Ist der Spieler in der Naehe? Nur dann gibt es Toene und Funken. */
	void Listen();
	// --- Reifen, gerechnet in Core/CallowayFahrt.h
	calloway::fahrt::FReifen Rubber;
	float FlatAt = -99.f, SagUntil = 0.f; bool bStranded = false, bPullsOver = false;
	struct FFunke { FVector At = FVector::ZeroVector, Way = FVector::ZeroVector; float Life = 0.f; };
	TArray<FFunke> Sparks;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> SparkParts;
	UPROPERTY() TObjectPtr<UAudioComponent> Rim;
	/** Fahrer: 0 wach, 1 bewusstlos, 2 tot. */
	int32 OutState = 0; float OutUntil = 0.f, OutSince = 0.f, OutPull = 0.f, HornFrom = -1.f;
	void UpdateTyres(float DeltaSeconds);
	void MendTyres();
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Parts;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> BrakeLights;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> BlueLights;
	TWeakObjectPtr<const AActor> Prey; FVector DutyAt = FVector::ZeroVector; bool bToPlace = false, bRushes = false;
	bool bPolice = false, bEngineOn = false;
	float NextBang = 0.f, SkidNow = 0.f;
	float Top = MaxSpeed, Accel = 1050.f, Steering = 92.f;
	float Throttle = 0.f, Steer = 0.f, Lean = 0.f;
	bool bBrake = false, bRoams = false, bFetched = false;
	void Glide(float DT);
	calloway::fluss::FFahrt Road, Next; int32 Turn = 0, Bend = 0; double ToGo = 0.; bool bRamp = false; // Bend: so viele Punkte seines Wegs gehoeren noch zum Bogen
	TArray<FVector> Way, Beyond; // Beyond: der Weg hinter der naechsten Ecke
	FVector LaneRight = FVector(0, 1, 0); float SideNow = 0.f, YieldTime = 0.f, ClearTime = 0.f, Foot = 0.f;
	/** Blinker: -1 links, 1 rechts, 2 beide, 0 aus. */
	int32 Blink = 0; float BlinkUntil = 0.f, BlinkSeed = 0.f;
	void PickNext();
	void Lay(const std::vector<calloway::FPoint>& Points);
	void MeasureWay();
	/** Hoehe der Fahrbahn unter ihm: auf Autobahn und Rampen, sonst 0. */
	double RoadLevel(const FVector& At, double Above) const;

	/** Motor oder Sirene an- und ausblenden, nur beim Wechsel. */
	void SwitchEngine(bool bOn, float FadeSeconds);
	void Follow(TObjectPtr<UAudioComponent>& Loop, const TCHAR* Name, float Volume, float Pitch, float Reach);
	void Roll(float DeltaSeconds);
	// --- Fahrphysik
	calloway::fahrt::FWagen Body;
	calloway::fahrt::FFeder Spring;
	float LongPull = 0.f, SidePull = 0.f, CamAhead = 0.f, CamSide = 0.f, CamSlide = 0.f;
	float Wear = 0.f, DazedUntil = 0.f, NextCrash = 0.f, NextForget = 0.f, JamAhead = 0.f, JamBack = 0.f, Shake = 0.f, ShakeAt = 0.f;
	/** Beulen: Ort im Wagen und Tiefe in cm. */
	TArray<FVector4> Dents;
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Skin;
	/** Je Material in Skin: Ursprung seines Bauteils im Wagen (Tuer: das Scharnier). */
	TArray<FVector> SkinFrom;
	/** Scheiben des Modells. Pane ist das Material mit den Loechern, erst nach dem ersten Treffer da. */
	TArray<calloway::glas::FScheibe> Panes;
	TArray<calloway::glas::FZustand> PaneState;
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> PaneSkin;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Holes;
	/** Fahrertuer und Beifahrertuer. Door2 fehlt, solange noch ein aelteres Modell da ist, dann ist die rechte Tuer Teil des Wagens. */
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Door;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Door2;
	FVector Hinge = FVector::ZeroVector, Hinge2 = FVector::ZeroVector;
	/** Ursprung des Bauteils, in dem diese Scheibe steckt: eine der Tueren oder der Wagen selbst. */
	FVector PaneFrom(const calloway::glas::FScheibe& S) const;
	/** Masse des Modells, nullptr: keine bekannt. */
	const calloway::glas::FWagenmass* Measure = nullptr;
	int32 NextHole = 0;
	float NextGlass = 0.f;
	void Deform();
	void HitPane(int32 Index, const FVector& Local, double Weight, const FVector& Flight);
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Smoke;
	class ACallowayCity* Town() const;
	void Adopt();
	void Settle(float DeltaSeconds);
	void Shift(FVector Want);
	bool Bump(const struct FHitResult& Hit, const FVector& N);
	void Shoved(float Force, const FVector& At, const FVector& From);
	void Bash(float Force, const FVector& At, const FVector& Inward);
	void Roam(float DeltaSeconds);
	// --- Echtes Modell (Rohdaten/Modelle). Fehlt es, baut Paint den Wagen aus einfachen Formen.
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Shell;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Driver;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Wheels; // vorn links, vorn rechts, hinten links, hinten rechts
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> BrakeGlow;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> BlueGlow;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> BlinkGlow[2]; // links, rechts
	FString DriverName;
	bool bMine = false;
	float WheelTurn = 0.f, WheelAngle = 0.f, LastYaw = 0.f, LastSpeed = 0.f, Sway = 0.f, Nod = 0.f, NextBeams = 0.f, ShadeUntil = 0.f, ShadeFrom = 0.f;
	bool BuildModel(const FLinearColor& Color, int32 Form);
	UStaticMeshComponent* Attach(const TCHAR* Model, USceneComponent* To, const FVector& At);
	UMaterialInstanceDynamic* Own(UStaticMeshComponent* C, const TCHAR* Slot);
	void Animate(float DeltaSeconds, bool bStopping);
	UStaticMeshComponent* Part(const TCHAR* Shape, const TCHAR* Material, const FVector& At, const FVector& Size, const FRotator& Rotation, const FLinearColor& Color);
};
