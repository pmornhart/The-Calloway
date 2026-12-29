#include "CallowayCar.h"
#include "CallowayTakt.h"
#include "CallowayCity.h"
#include "Core/CallowayRing.h"
#include "Core/CallowayBringen.h"
#include "CallowayFighter.h"
#include "CallowayMode.h"
#include "CallowayInstance.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SpotLightComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundWave.h"
#include "Engine/HitResult.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"

ACallowayCar* ACallowayCar::Make(UWorld* World)
{
	const FCallowayTakt::FMessung Takt(FCallowayTakt::Figuren);
	FCallowayTakt::Neu(TEXT("Wagen"));
	FActorSpawnParameters P; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	return World ? World->SpawnActor<ACallowayCar>(ACallowayCar::StaticClass(), FVector(0, 0, -5000), FRotator::ZeroRotator, P) : nullptr;
}
ACallowayCar::ACallowayCar()
{
	SpawnCollisionHandlingMethod = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	PrimaryActorTick.bCanEverTick = true;
	AutoPossessAI = EAutoPossessAI::Disabled;
	Hull = CreateDefaultSubobject<UBoxComponent>(TEXT("Rumpf"));
	RootComponent = Hull; Hull->SetBoxExtent(FVector(270, 95, 40)); // Unterkante 35 cm ueber dem Boden: Bordsteine und Wiesen halten nicht auf
	Hull->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics); Hull->SetCollisionObjectType(ECC_Vehicle);
	Hull->SetCollisionResponseToAllChannels(ECR_Ignore); Hull->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block); Hull->SetCollisionResponseToChannel(ECC_Vehicle, ECR_Block); Hull->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	Hull->SetCanEverAffectNavigation(false);
	Arm = CreateDefaultSubobject<USpringArmComponent>(TEXT("Arm"));
	Arm->SetupAttachment(RootComponent); Arm->TargetArmLength = 720.f; Arm->SocketOffset = FVector(0, 0, 130); Arm->ProbeSize = 16.f; Arm->bUsePawnControlRotation = false;
	Arm->SetUsingAbsoluteRotation(true); Arm->bEnableCameraLag = true; Arm->CameraLagSpeed = 10.f; Arm->SetRelativeRotation(FRotator(-9, 0, 0));
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Kamera"));
	Camera->SetupAttachment(Arm); Camera->SetFieldOfView(80.f);
	Beams = CreateDefaultSubobject<USpotLightComponent>(TEXT("Scheinwerfer"));
	Beams->SetupAttachment(RootComponent); Beams->SetRelativeLocationAndRotation(FVector(290, 0, 0), FRotator(-6, 0, 0));
	Beams->IntensityUnits = ELightUnits::Candelas; Beams->Intensity = 1800.f; Beams->AttenuationRadius = 5200.f; Beams->InnerConeAngle = 3.f; Beams->OuterConeAngle = 38.f;
	Beams->LightColor = FColor(255, 232, 196); Beams->VolumetricScatteringIntensity = .4f; Beams->SetVisibility(false);
}

UStaticMeshComponent* ACallowayCar::Part(const TCHAR* Shape, const TCHAR* Material, const FVector& At, const FVector& Size, const FRotator& Rotation, const FLinearColor& Color)
{
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
	C->SetupAttachment(RootComponent); C->SetStaticMesh(UCallowayInstance::Shape(Shape)); C->SetCollisionProfileName(TEXT("NoCollision"));
	C->SetRelativeLocationAndRotation(At, Rotation); C->SetRelativeScale3D(Size / 100.f); C->SetCullDistance(22000.f);
	if (UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(UCallowayInstance::Material(Material), this)) { M->SetVectorParameterValue(TEXT("Color"), Color); C->SetMaterial(0, M); }
	C->RegisterComponent(); Parts.Add(C);
	return C;
}

namespace
{
	/** Wie schnell ein Wagen seine Richtung nachzieht. Nie 0: Damit springt RInterpTo sofort ans Ziel, statt stehen zu bleiben. */
	float TurnRate(float Speed) { return Speed < 5.f ? .001f : 2.f + Speed / 130.f; }
	/** Form wie im Spielkern, dazu Streife und Taxi. Gewicht in kg, alle anderen Masse stehen in Core/WagenData.inl. */
	struct FModel { const TCHAR* Name; double Mass; const TCHAR* Rim; };
	const FModel Models[] = {{TEXT("SM_Limousine"), 1950, TEXT("SM_Rad")}, {TEXT("SM_Coupe"), 1700, TEXT("SM_Rad_Coupe")}, {TEXT("SM_Roadster"), 1450, TEXT("SM_Rad_Roadster")}, {TEXT("SM_Lieferwagen"), 1300, TEXT("SM_Rad_Lieferwagen")},
		{TEXT("SM_Staatskarosse"), 1480, TEXT("SM_Rad_Staatskarosse")}, {TEXT("SM_Polizei"), 2250, TEXT("SM_Rad_Polizei")}, {TEXT("SM_Taxi"), 1700, TEXT("SM_Rad_Taxi")}, {TEXT("SM_Kastenwagen"), 3400, TEXT("SM_Rad_Kastenwagen")}};
	constexpr float WheelRadius = 37.5f, AxleGround = -75.f; // Rumpfmitte liegt 75 cm ueber der Strasse
}
UStaticMeshComponent* ACallowayCar::Attach(const TCHAR* Model, USceneComponent* To, const FVector& At)
{
	UStaticMesh* M = UCallowayInstance::Model(Model); if (!M) return nullptr;
	UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this);
	C->SetupAttachment(To); C->SetStaticMesh(M); C->SetCollisionProfileName(TEXT("NoCollision")); C->SetRelativeLocation(At); C->SetCullDistance(30000.f); C->RegisterComponent();
	return C;
}
UMaterialInstanceDynamic* ACallowayCar::Own(UStaticMeshComponent* C, const TCHAR* Slot)
{
	const int32 I = C->GetMaterialIndex(Slot); if (I < 0) return nullptr;
	UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(UCallowayInstance::Material(*(FString(TEXT("M_")) + Slot)), this); if (M) C->SetMaterial(I, M);
	return M;
}
bool ACallowayCar::BuildModel(const FLinearColor& Color, int32 Form)
{
	const FModel& M = Models[bPolice ? 5 : Form < 0 ? 6 : Form == 5 ? 7 : FMath::Clamp(Form, 0, 4)];
	Shell = Attach(M.Name, RootComponent, FVector(0, 0, AxleGround)); if (!Shell) return false;
	Shell->bAffectDynamicIndirectLighting = false; Shell->MarkRenderStateDirty(); // sonst strahlen die Ruecklichter durch das Blech und faerben den Innenraum rot
	if (UMaterialInstanceDynamic* Lack = Own(Shell, TEXT("Lack"))) Lack->SetVectorParameterValue(TEXT("Color"), Color);
	if (bPolice || Form == 5) if (UMaterialInstanceDynamic* Lack2 = Own(Shell, TEXT("Lack2"))) Lack2->SetVectorParameterValue(TEXT("Color"), FLinearColor(.55f, .55f, .53f));
	BrakeGlow = Own(Shell, TEXT("Ruecklicht")); BlueGlow = bPolice ? Own(Shell, TEXT("Blaulicht")) : nullptr; BlinkGlow[0] = Own(Shell, TEXT("BlinkerL")); BlinkGlow[1] = Own(Shell, TEXT("BlinkerR"));
	const calloway::glas::FWagenmass* Size = calloway::glas::Finde(TCHAR_TO_UTF8(M.Name));
	const TCHAR* Rims = UCallowayInstance::Model(M.Rim) ? M.Rim : TEXT("SM_Rad"); // jeder Wagen hat eigene Felgen, fehlen sie noch, die der Limousine
	for (const float X : {Size ? static_cast<float>(Size->Vorn) : 160.f, Size ? static_cast<float>(Size->Hinten) : -150.f}) for (const float Y : {-74.f, 74.f}) if (UStaticMeshComponent* W = Attach(Rims, Shell, FVector(X, Y, WheelRadius))) { W->SetRelativeRotation(FRotator(0, Y < 0.f ? 0 : 180, 0)); Wheels.Add(W); }
	const FVector Half = UCallowayInstance::Model(M.Name)->GetBoundingBox().GetExtent();
	if (Size)
	{
		Measure = Size; for (const calloway::glas::FScheibe& S : Size->Scheiben) Panes.Add(S);
		PaneState.SetNum(Panes.Num()); PaneSkin.SetNum(Panes.Num()); Hinge = FVector(Size->AngelX, Size->AngelY, Size->AngelZ); Hinge2 = FVector(Size->AngelX, -Size->AngelY, Size->AngelZ);
		Door = Attach(*(FString(M.Name) + TEXT("_Tuer")), Shell, Hinge);
		if (Shell->GetMaterialIndex(TEXT("ScheibeRechts")) < 0) Door2 = Attach(*(FString(M.Name) + TEXT("_Tuer2")), Shell, Hinge2); // aeltere Modelle haben die rechte Tuer noch fest am Wagen
		if (Form == 5 && !bPolice) for (UStaticMeshComponent* C : {Door.Get(), Door2.Get()}) if (C) if (UMaterialInstanceDynamic* Upper = Own(C, TEXT("Lack2"))) Upper->SetVectorParameterValue(TEXT("Color"), FLinearColor(.55f, .55f, .53f)); // Geldtransporter: oben weiss
		for (UStaticMeshComponent* C : {Door.Get(), Door2.Get()}) if (C) if (UMaterialInstanceDynamic* Lack = Own(C, bPolice ? TEXT("Lack2") : TEXT("Lack"))) Lack->SetVectorParameterValue(TEXT("Color"), bPolice ? FLinearColor(.55f, .55f, .53f) : Color);
	}
	Hull->SetBoxExtent(FVector(Half.X, 95, 40)); Body.HalbL = Half.X; Body.HalbB = 95.; Body.Masse = M.Mass; Beams->SetRelativeLocation(FVector(Half.X + 12.f, 0, 8));
	Driver = NewObject<UStaticMeshComponent>(this); Driver->SetupAttachment(Shell); Driver->SetCollisionProfileName(TEXT("NoCollision")); Driver->SetRelativeLocation(Size ? FVector(Size->SitzX, Size->SitzY, Size->SitzZ) : FVector(-5, -34, 47));
	// Das Modell lehnt schon 8 Grad zurueck. Unter einem flachen Dach liegt der Fahrer weiter hinten, wie ImSitz in Core/CallowayGriff.h
	if (Size) Driver->SetRelativeRotation(FRotator(FMath::Clamp(FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp((Size->Himmel - 2. - Size->SitzZ) / 93., .5, 1.))), Size->Lehne, 39.) - 8., 0, 0)); Driver->SetCullDistance(9000.f); Driver->RegisterComponent();
	return true;
}
// ---------------------------------------------------------------- Insassen und Tuer
USceneComponent* ACallowayCar::Cabin() const { return Shell; }
FCarPlace ACallowayCar::Place(bool bDriver) const
{
	FCarPlace P; P.bSteers = bDriver; const double Side = bDriver ? 1. : -1.;
	if (const calloway::glas::FWagenmass* M = Measure)
	{
		P.Hip = bDriver ? FVector(M->SitzX, M->SitzY, M->SitzZ) : FVector(M->BeiX, M->BeiY, M->BeiZ); P.Wheel = FVector(M->LenkX, M->LenkY * Side, M->LenkZ); P.HalfLength = M->Laenge * .5; P.Lean = M->Lehne; P.Floor = M->Boden; P.Ceiling = M->Himmel;
		P.Hinge = FVector(M->AngelX, M->AngelY * Side, FMath::Max(M->AngelZ, 80.)); P.Handle = FVector(M->SitzX - 14., (M->AngelY - 3.) * Side, 88.);
		for (const calloway::glas::FScheibe& S : M->Scheiben) if (S.bTuer) { P.Sill = S.MZ - S.HZ; P.Roof = S.MZ + S.HZ; P.Handle = FVector(S.MX - S.HX + 6., (M->AngelY - 3.) * Side, P.Sill - 15.); }
		if (M->GriffZ > 0.) P.Handle = FVector(M->GriffX, M->GriffY * Side, M->GriffZ);
		for (int32 I = 0; I < 7; ++I) P.DoorWall[I] = M->Wand[I] > 0. ? M->Wand[I] - FMath::Abs(P.Hip.Y) : 0.;
		P.DoorAngle = static_cast<float>(calloway::glas::Tuerwinkel(P.Hinge.X - P.Handle.X));
	}
	else { P.Hip.Y *= Side; P.Wheel.Y *= Side; P.Handle.Y *= Side; P.Hinge.Y *= Side; }
	return P;
}
/** Platz hinter dem Fahrer oder dahinter rechts. Dort sieht man niemanden sitzen, es zaehlt nur der Weg bis zur Tuer. */
FCarPlace ACallowayCar::RearPlace(bool bLeft) const
{
	FCarPlace P = Place(bLeft); P.bSteers = false; for (FVector* V : {&P.Hip, &P.Handle, &P.Hinge}) V->X -= 88.; return P;
}
void ACallowayCar::SwingDoor(float Open, bool bDriver)
{
	if (UStaticMeshComponent* D = bDriver ? Door.Get() : Door2.Get()) D->SetRelativeRotation(FRotator(0, Place(bDriver).DoorAngle * FMath::Clamp(Open, 0.f, 1.f) * (bDriver ? 1.f : -1.f), 0)); // rechts spiegelverkehrt
}
FVector ACallowayCar::PaneFrom(const calloway::glas::FScheibe& S) const { return S.bTuer ? Hinge : Door2 && calloway::glas::RechteTuer(S) ? Hinge2 : FVector::ZeroVector; }
bool ACallowayCar::DoorFree(bool bDriver) const
{
	const FVector C = GetActorLocation(), Out = GetActorRightVector() * (bDriver ? -205. : 205.); FHitResult Hit; FCollisionQueryParams Q; Q.AddIgnoredActor(this);
	for (const double X : {-25., 55.}) { const FVector A = C + GetActorForwardVector() * X; if (GetWorld()->LineTraceSingleByObjectType(Hit, A, A + Out, FCollisionObjectQueryParams(ECC_WorldStatic), Q) || GetWorld()->LineTraceSingleByObjectType(Hit, A, A + Out, FCollisionObjectQueryParams(ECC_Vehicle), Q)) return false; }
	return true;
}
/** Blendet ab, solange eine Szene laeuft und die Scheinwerfer jemandem voll ins Gesicht leuchten. */
void ACallowayCar::Shade(const FVector& Face)
{
	if (!Beams || (!Beams->IsVisible() && ShadeUntil <= 0.f)) return;
	const FVector To = Face - Beams->GetComponentLocation(); const double D = FMath::Max(.5, To.Size() / 100.);
	if (ShadeUntil <= 0.f) { if (D > 45. || FVector::DotProduct(To.GetSafeNormal(), Beams->GetForwardVector()) < .74) return; ShadeFrom = Beams->Intensity; }
	ShadeUntil = GetWorld()->GetTimeSeconds() + .4f; Beams->SetIntensity(FMath::Min(ShadeFrom, static_cast<float>(.25 * D * D)));
}
void ACallowayCar::Seat(const FString& Figure)
{
	DriverName = Figure; if (!Driver) return;
	UStaticMesh* M = Figure.IsEmpty() ? nullptr : UCallowayInstance::Model(FString(TEXT("SM_Fahrer_")) + Figure);
	if (M) Driver->SetStaticMesh(M); Driver->SetVisibility(M != nullptr);
}
void ACallowayCar::TakeOver()
{
	bMine = true; bRoams = bBlocked = bFetched = false; OutState = Blink = 0; HornFrom = -1.f; Prey = nullptr; bToPlace = false; Way.Reset(); Halt(); Beams->SetVisibility(!Lock.Braucht()); Arm->Activate(true); Camera->Activate(true);
}
/** Raeder rollen und lenken, der Aufbau neigt sich in Kurven, nickt beim Bremsen und federt. */
void ACallowayCar::Animate(float DT, bool bStopping)
{
	const float Yaw = GetActorRotation().Yaw, Step = FMath::Max(DT, .001f), Turned = FMath::FindDeltaAngleDegrees(LastYaw, Yaw) / Step; LastYaw = Yaw;
	const float Push = (Speed - LastSpeed) / Step; LastSpeed = Speed;
	WheelTurn = FMath::Fmod(WheelTurn + Speed * DT / WheelRadius, 2.f * UE_PI);
	WheelAngle = FMath::FInterpTo(WheelAngle, FMath::Clamp(bRoams || bFetched ? Turned * .5f : Lean * (30.f - 13.f * FMath::Min(1.f, FMath::Abs(Speed) / MaxSpeed)), -30.f, 30.f), DT, 7.f);
	for (int32 I = 0; I < Wheels.Num(); ++I)
		Wheels[I]->SetRelativeRotation(FQuat(FVector(0, 0, 1), FMath::DegreesToRadians(I < 2 ? WheelAngle : 0.f)) * FQuat(FVector(0, 1, 0), WheelTurn) * FQuat(FVector(0, 0, 1), I % 2 ? UE_PI : 0.f));
	const float Rails = (bRoams || bFetched) && !IsDazed() ? 1.f : 0.f; // wer wirklich federt, neigt sich schon in Settle
	Sway = FMath::FInterpTo(Sway, Rails * FMath::Clamp(-Turned * Speed * .00004f, -2.6f, 2.6f), DT, 5.f); Nod = FMath::FInterpTo(Nod, Rails * FMath::Clamp(Push * .0011f, -1.7f, 1.3f), DT, 5.f);
	const float Rough = FMath::Min(FMath::Abs(Speed) / 1400.f, 1.f), T = GetWorld()->GetTimeSeconds();
	Shell->SetRelativeLocationAndRotation(FVector(0, 0, AxleGround + Rough * .5f * FMath::Sin(T * 17.f)), FRotator(Nod + Rough * .12f * FMath::Sin(T * 9.f) + FMath::RadiansToDegrees(static_cast<float>(Spring.Nick)), 0, Sway + FMath::RadiansToDegrees(static_cast<float>(Spring.Roll))));
	if (BrakeGlow) BrakeGlow->SetScalarParameterValue(TEXT("Hell"), bStopping ? 5.f : 1.f);
	// Der eigene Wagen blinkt beim Einlenken mit, nach einem Unfall blinken beide Seiten
	if (bMine) { if (FMath::Abs(Steer) > .55f && FMath::Abs(Speed) > 60.f && FMath::Abs(Speed) < 1300.f) { Blink = Steer > 0.f ? 1 : -1; BlinkUntil = T + .9f; } else if (T > BlinkUntil) Blink = 0; }
	const bool bWarns = !bMine && Wear > 900.f && FMath::Abs(Speed) < 60.f && !DriverName.IsEmpty(), bLit = calloway::verkehr::BlinktAn(T + BlinkSeed);
	for (int32 I = 0; I < 2; ++I) if (BlinkGlow[I]) BlinkGlow[I]->SetScalarParameterValue(TEXT("Hell"), bLit && (bWarns || Blink == 2 || Blink == (I ? 1 : -1)) ? 5.f : .03f);
	if (ShadeUntil > 0.f && T > ShadeUntil) { ShadeUntil = 0.f; Beams->SetIntensity(ShadeFrom); }
	// Fremde Wagen in der Naehe werfen auch echtes Licht, ohne Schatten und ohne Strahlen im Nebel, damit es nichts kostet
	if (bMine || T < NextBeams) return;
	NextBeams = T + .25f + FMath::FRand() * .1f; const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0);
	const bool bClose = Cam && FVector::Dist2D(Cam->GetCameraLocation(), GetActorLocation()) < 4500.0;
	if (bClose == Beams->IsVisible()) return;
	ShadeUntil = 0.f; Beams->SetCastShadows(false); Beams->SetIntensity(450.f); Beams->SetAttenuationRadius(2200.f); Beams->SetVolumetricScatteringIntensity(.15f); Beams->SetVisibility(bClose);
}

void ACallowayCar::Paint(const FLinearColor& Color, bool bPlayerCar, int32 Form, bool bInPolice)
{
	const FLinearColor Dark(.004f, .005f, .007f), Chrome(.35f, .35f, .37f), White(.62f, .62f, .6f); const FRotator Flat = FRotator::ZeroRotator;
	// Langer Wagen im Stil der Dreissiger: Haube, Kabine, Kotfluegel, Trittbrett. Rumpfmitte liegt 75 cm ueber der Strasse.
	struct FShape { float Long, High, CabinX, Cabin; };
	static const FShape Shapes[] = {{1.f, 1.f, -65.f, 250.f}, {.96f, .9f, -100.f, 175.f}, {.92f, .8f, -110.f, 0.f}, {1.f, 1.2f, 40.f, 120.f}, {1.14f, 1.08f, -80.f, 320.f}};
	const FShape& S = Shapes[FMath::Clamp(Form, 0, 4)]; const float L = S.Long; bPolice = bInPolice; bMine = bPlayerCar; Look = Form; LastYaw = GetActorRotation().Yaw;
	if (!BuildModel(Color, Form))
	{
		Hull->SetBoxExtent(FVector(270.f * L, 95, 40)); Body.HalbL = 270. * L; Body.HalbB = 95.;
		Part(TEXT("Cube"), TEXT("M_Wagenlack"), FVector(-20 * L, 0, -12), FVector(500 * L, 150, 62), Flat, Color);
		Part(TEXT("Cylinder"), TEXT("M_Wagenlack"), FVector(150 * L, 0, 12), FVector(96, 96, 230 * L), FRotator(90, 0, 0), Color);
		if (S.Cabin > 0.f)
		{
			const float Z = 56.f * S.High;
			Part(TEXT("Cube"), TEXT("M_DunklesGlas"), FVector(S.CabinX, 0, 20 + Z * .5f), FVector(S.Cabin, 140, Z), Flat, Dark);
			Part(TEXT("Cube"), TEXT("M_DunklesGlas"), FVector(S.CabinX + S.Cabin * .5f + 2, 0, 12 + Z * .5f), FVector(10, 132, Z + 10), FRotator(18, 0, 0), Dark);
			Part(TEXT("Cube"), TEXT("M_Wagenlack"), FVector(S.CabinX - 5, 0, 24 + Z), FVector(S.Cabin + 12, 146, 12), Flat, bPolice ? White : Color);
		}
		else
		{
			// Offener Wagen: flache Scheibe, zwei Sitze
			Part(TEXT("Cube"), TEXT("M_DunklesGlas"), FVector(20, 0, 38), FVector(6, 128, 40), FRotator(24, 0, 0), Dark);
			for (const float Y : {-34.f, 34.f}) Part(TEXT("Cube"), TEXT("M_Stoff"), FVector(-85, Y, 36), FVector(24, 52, 46), FRotator(-10, 0, 0), FLinearColor(.12f, .03f, .015f));
		}
		if (Form == 3 || Form == 5) Part(TEXT("Cube"), TEXT("M_Wagenlack"), FVector(-150, 0, 72), FVector(250, 176, 160), Flat, Color * .8f);
		else Part(TEXT("Cylinder"), TEXT("M_Wagenlack"), FVector(-190 * L, 0, 22), FVector(110, 110, 144), FRotator(0, 0, 90), Color);
		for (const float Y : {-70.f, 70.f})
		{
			Part(TEXT("Cube"), TEXT("M_Metall"), FVector(-5, Y * 1.22f, -38), FVector(210 * L, 30, 6), Flat, Dark);
			if (S.Cabin > 0.f) Part(TEXT("Cube"), TEXT("M_Wagenlack"), FVector(S.CabinX, Y * .98f, 50), FVector(12, 8, 58), Flat, Color);
			if (bPolice) Part(TEXT("Cube"), TEXT("M_Wagenlack"), FVector(-60, Y * 1.09f, -8), FVector(190, 4, 44), Flat, White);
			for (const float X : {-180.f * L, 170.f * L})
			{
				Part(TEXT("Cylinder"), TEXT("M_DunklesGlas"), FVector(X, Y * 1.18f, -40), FVector(72, 72, 24), FRotator(0, 0, 90), Dark);
				Part(TEXT("Cylinder"), TEXT("M_Metall"), FVector(X, Y * 1.36f, -40), FVector(36, 36, 6), FRotator(0, 0, 90), Chrome);
				Part(TEXT("Sphere"), TEXT("M_Wagenlack"), FVector(X, Y * 1.16f, -22), FVector(118, 38, 74), Flat, Color);
			}
			Part(TEXT("Sphere"), TEXT("M_LampeWarm"), FVector(262 * L, Y * .86f, 0), FVector(18, 30, 30), Flat, FLinearColor::White);
			BrakeLights.Add(Part(TEXT("Sphere"), TEXT("M_NeonRot"), FVector(-268 * L, Y * .8f, -8), FVector(8, 20, 14), Flat, FLinearColor::Red));
			if (bPolice) BlueLights.Add(Part(TEXT("Cube"), TEXT("M_NeonBlau"), FVector(-60, Y * .5f, 94), FVector(22, 34, 16), Flat, FLinearColor(.1f, .3f, 1.f)));
		}
		Part(TEXT("Cube"), TEXT("M_Metall"), FVector(266 * L, 0, -4), FVector(12, 62, 70), Flat, Chrome);
		for (const float X : {-272.f * L, 282.f * L}) Part(TEXT("Cube"), TEXT("M_Metall"), FVector(X, 0, -34), FVector(10, 176, 12), Flat, Chrome);
	}
	Beams->SetVisibility(bPlayerCar);
	if (!bPlayerCar) { Arm->Deactivate(); Camera->Deactivate(); }
	if (bPolice) Engine = Voice(TEXT("Sirene"), 12000.f);
	Plate(bPolice ? PlatePolice + FMath::RandRange(0, 15) : Form < 0 ? PlateTaxi + FMath::RandRange(0, 15) : PlateFor(FMath::RandRange(0, 1 << 20)));
}

void ACallowayCar::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds); Listen(); UpdateTyres(DeltaSeconds);
	if (bAfloat) Halt(); else if (bFetched && GetWorld()->GetTimeSeconds() > DazedUntil) Glide(DeltaSeconds); else if (bRoams && !IsOut()) Roam(DeltaSeconds); else Roll(DeltaSeconds);
	const bool bStopping = bBrake || bBlocked || (bRoams && bAtLight) || Throttle * Speed < -1.f;
	if (Shell) Animate(DeltaSeconds, bStopping);
	if (bMine) { const float Age = GetWorld()->GetTimeSeconds() - ShakeAt, Rest = Shake * FMath::Exp(-Age * 5.f); if (Rest < .01f) Shake = 0.f; const float T = GetWorld()->GetTimeSeconds(), Hum = .7f * FMath::Clamp((FMath::Abs(Speed) - 1100.f) / 1100.f, 0.f, 1.f) + .9f * static_cast<float>(calloway::fahrt::Rutscher(Body.Rutscht())); // die Strasse ist bei Tempo leise zu spueren
		Camera->SetRelativeLocationAndRotation(FVector(0, FMath::Sin(Age * 61.f) * 9.f * Rest + Hum * FMath::Sin(T * 23.f), FMath::Sin(Age * 47.f) * 13.f * Rest + Hum * FMath::Sin(T * 31.f + 1.f)), FRotator(FMath::Sin(Age * 53.f) * 1.5f * Rest, 0, FMath::Sin(Age * 41.f) * 1.9f * Rest)); }
	for (UStaticMeshComponent* L : BrakeLights) L->SetRelativeScale3D(bStopping ? FVector(.1f, .28f, .2f) : FVector(.06f, .16f, .11f));
	if (bPolice)
	{
		// Blaulicht wechselt links und rechts, die Sirene laeuft nur bei der Jagd
		const bool bHunts = OnDuty(), bLeft = FMath::Fmod(GetWorld()->GetTimeSeconds(), .5) < .25;
		for (int32 I = 0; I < BlueLights.Num(); ++I) BlueLights[I]->SetRelativeScale3D(bHunts && (I == 0) == bLeft ? FVector(.3f, .46f, .26f) : FVector(.16f, .26f, .1f));
		if (BlueGlow) BlueGlow->SetScalarParameterValue(TEXT("Hell"), bHunts ? (bLeft ? 3.2f : .1f) : .35f);
		SwitchEngine(Prey.IsValid() || (bToPlace && bRushes), .8f);
		return;
	}
	Hear(DeltaSeconds);
}
UAudioComponent* ACallowayCar::Voice(const TCHAR* Name, float Reach)
{
	USoundBase* Loop = UCallowayInstance::Sound(Name); if (!Loop) return nullptr;
	if (USoundWave* Wave = Cast<USoundWave>(Loop)) Wave->bLooping = true; // hier laufen nur Schleifen
	UAudioComponent* C = NewObject<UAudioComponent>(this); C->SetupAttachment(RootComponent); C->SetSound(Loop); C->bAutoActivate = false;
	C->bOverrideAttenuation = true; C->AttenuationOverrides.bAttenuate = true; C->AttenuationOverrides.bSpatialize = true; C->AttenuationOverrides.FalloffDistance = Reach; C->RegisterComponent(); return C;
}
void ACallowayCar::Listen()
{
	const float Now = GetWorld()->GetTimeSeconds(); if (Now < NextEar) return;
	NextEar = Now + .3f + FMath::FRand() * .1f; const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0); bNear = Cam && FVector::Dist2D(Cam->GetCameraLocation(), GetActorLocation()) < (bNear ? 3200.0 : 2700.0);
}
/** Motor mit Gaengen, Reifen auf dem nassen Asphalt und Hupe. Fremde Wagen hoert man nur in der Naehe, damit nie zu viele Toene auf einmal laufen. */
void ACallowayCar::Hear(float DeltaSeconds)
{
	const float Now = GetWorld()->GetTimeSeconds(), Level = UCallowayInstance::Options().WorldLevel(), Pace = FMath::Abs(Speed); const bool bInside = bMine && Now - DrivenAt < .5f;
	const bool bOn = !Lock.bAus && (bInside || (bMine && Pace > 5.f) || (bNear && bRoams));
	if (bOn && !bEngineOn && bInside) UCallowayInstance::SoundAt(this, TEXT("Anlassen"), GetActorLocation(), .55f, 2500.f, FMath::FRandRange(.96f, 1.04f));
	const bool bRich = bMine && !bPolice && UCallowayInstance::Sound(TEXT("Motor_Leer")) != nullptr;
	if (bRich && Engine) { Engine->Stop(); Engine->DestroyComponent(); Engine = nullptr; bEngineOn = false; } // gerade uebernommen: ab jetzt der eigene, volle Motorklang
	if (bOn && bRich && Voices.Num() == 0) { static const TCHAR* const Names[] = {TEXT("Motor_Leer"), TEXT("Motor_Tief"), TEXT("Motor_Mitte"), TEXT("Motor_Hoch"), TEXT("Motor_Schub")}; for (const TCHAR* N : Names) Voices.Add(Voice(N, 4200.f)); }
	if (bOn && !bRich && !Engine) Engine = Voice(TEXT("Motor"), 3200.f);
	SwitchEngine(bOn, .6f);
	if (bOn && (Engine || Voices.Num() > 0))
	{
		const float Gas = IsOut() ? .05f : bRoams ? (Pace < Cruise * Hurry - 60.f && !bBlocked ? .55f : .12f) : FMath::Abs(Throttle); Motor.Weiter(DeltaSeconds, Pace / Top, Gas);
		static const float Tones[] = {.92f, 1.08f, 1.16f, .98f, .84f}; const float Tone = Tones[FMath::Clamp(Look, 0, 4)];
		if (Engine) { Engine->SetPitchMultiplier(static_cast<float>(Motor.Hoehe()) * Tone); Engine->SetVolumeMultiplier(FMath::Max(.001f, static_cast<float>(Motor.Laut(Gas)) * .6f * Level)); }
		for (int32 I = 0; I < Voices.Num(); ++I) if (Voices[I]) { const calloway::fahrt::FMotor::FSpur S = Motor.Spur(I); Voices[I]->SetPitchMultiplier(static_cast<float>(S.Hoehe) * (.5f + .5f * Tone)); Voices[I]->SetVolumeMultiplier(FMath::Max(.001f, static_cast<float>(S.Laut) * Level)); }
		if (bMine && Motor.bKnallt && Now > NextBang) { NextBang = Now + .5f; UCallowayInstance::SoundAt(this, TEXT("Motor_Knall"), GetActorLocation() - GetActorForwardVector() * 220., .38f, 5000.f, FMath::FRandRange(.88f, 1.12f)); }
	}
	// Reifen: erst ab etwas Tempo, je schneller desto lauter und heller
	const float Roar = bOn ? FMath::Clamp((Pace - 150.f) / 1500.f, 0.f, 1.f) : 0.f; if (Roar > .01f && !Tyres) { Tyres = Voice(TEXT("Rollen"), 3200.f); if (Tyres) Tyres->FadeIn(.2f); }
	if (Tyres) { if (Roar <= .01f) { Tyres->Stop(); Tyres->DestroyComponent(); Tyres = nullptr; } else { Tyres->SetPitchMultiplier(.75f + .5f * Roar); Tyres->SetVolumeMultiplier(FMath::Max(.001f, (bMine ? .38f : .5f) * Roar * Level)); } }
	if (bMine)
	{	// Rutschen: je weiter der Wagen quer steht oder je haerter er bremst, desto lauter schreien die Reifen. Dazu der Wind ab hohem Tempo.
		const float Side = FMath::Clamp((static_cast<float>(FMath::Abs(Body.Rutscht())) - 190.f) / 420.f, 0.f, 1.f), Stops = bBrake ? FMath::Clamp((Pace - 420.f) / 900.f, 0.f, 1.f) * .8f : 0.f, Skids = bAfloat ? 0.f : FMath::Max(Side, Stops);
		SkidNow = FMath::FInterpTo(SkidNow, Skids, DeltaSeconds, Skids > SkidNow ? 14.f : 7.f); Follow(Squeal, TEXT("Quietschen"), .55f * SkidNow * Level, .86f + .22f * SkidNow, 6000.f);
		const float Air = FMath::Clamp((Pace - 1000.f) / 1600.f, 0.f, 1.f); Follow(Wind, TEXT("Fahrtwind"), .42f * Air * Air * Level, .8f + .45f * Air, 3200.f);
	}
	// Wer im Verkehr festhaengt, verliert irgendwann die Geduld
	if (bNear && bRoams && bBlocked && !bAtLight && !bQueued && StuckTime > 3.f && Now > NextHonk) { NextHonk = Now + FMath::FRandRange(6.f, 13.f); HornUntil = Now + FMath::FRandRange(.18f, .7f); }
	if (HornFrom > 0.f && Now > HornFrom) { HornFrom = -1.f; HornUntil = Now + FMath::FRandRange(1.1f, 1.7f); } // der Kopf faellt auf die Hupe
	const bool bPress = Now < HornUntil; if (bPress == bHonking) return;
	bHonking = bPress; if (!Horn) Horn = Voice(TEXT("Hupe_Ton"), 7000.f); if (!Horn) return;
	static const float Horns[] = {.94f, 1.06f, 1.12f, 1.f, .84f}; Horn->SetPitchMultiplier(Horns[FMath::Clamp(Look, 0, 4)]);
	if (bPress) Horn->FadeIn(.015f, FMath::Max(.001f, .62f * Level)); else Horn->FadeOut(.07f, 0.f);
}
/** Eine Schleife, die nur laeuft, solange man sie hoert. */
void ACallowayCar::Follow(TObjectPtr<UAudioComponent>& Loop, const TCHAR* Name, float Volume, float Pitch, float Reach)
{
	if (Volume <= .012f) { if (Loop) { Loop->Stop(); Loop->DestroyComponent(); Loop = nullptr; } return; }
	if (!Loop) { Loop = Voice(Name, Reach); if (Loop) Loop->FadeIn(.05f); }
	if (Loop) { Loop->SetPitchMultiplier(Pitch); Loop->SetVolumeMultiplier(Volume); }
}
void ACallowayCar::PressHorn() { HornUntil = GetWorld()->GetTimeSeconds() + .12f; }
void ACallowayCar::Plate(int32 Number)
{
	PlateNo = Number;
	if (!Shell) return; const int32 I = Shell->GetMaterialIndex(TEXT("Kennzeichen")); if (I < 0) return;
	UMaterialInstanceDynamic* M = Cast<UMaterialInstanceDynamic>(Shell->GetMaterial(I)); if (!M) M = Own(Shell, TEXT("Kennzeichen")); if (M) M->SetScalarParameterValue(TEXT("Nummer"), static_cast<float>(FMath::Clamp(Number, 0, PlateCount - 1)));
}

void ACallowayCar::SwitchEngine(bool bOn, float FadeSeconds)
{
	if ((!Engine && Voices.Num() == 0) || bOn == bEngineOn) return;
	bEngineOn = bOn; if (Engine) { if (bOn) Engine->FadeIn(.15f); else Engine->FadeOut(FadeSeconds, 0.f); }
	for (UAudioComponent* L : Voices) if (L) { if (bOn) L->FadeIn(.25f); else L->FadeOut(FadeSeconds, 0.f); }
}

namespace
{
	namespace Fa = calloway::fahrt;
	Fa::V2 Flat(const FVector& V) { return {V.X, V.Y}; }
	FVector Wide(const Fa::V2& V, double Z = 0.) { return FVector(V.X, V.Y, Z); }
}
ACallowayCity* ACallowayCar::Town() const { const ACallowayMode* Mode = GetWorld()->GetAuthGameMode<ACallowayMode>(); return Mode ? Mode->GetCity() : nullptr; }
/** Der Rechenkoerper folgt dem Wagen: Er kann inzwischen umgesetzt worden sein. */
void ACallowayCar::Adopt()
{
	const FVector P = GetActorLocation(); Body.Ort = Flat(P); Body.Yaw = FMath::DegreesToRadians(GetActorRotation().Yaw);
	if (bRoams && !IsOut() && GetWorld()->GetTimeSeconds() > DazedUntil) { Body.Tempo = Body.Vorn() * Speed; Body.Drall = 0.; } // faehrt auf Schienen, bis ihn jemand rammt
}
void ACallowayCar::Recolor(const FLinearColor& Color)
{
	for (UStaticMeshComponent* C : {Shell.Get(), Door.Get(), Door2.Get()}) if (C) if (const int32 I = C->GetMaterialIndex(TEXT("Lack")); I >= 0) if (UMaterialInstanceDynamic* M = Cast<UMaterialInstanceDynamic>(C->GetMaterial(I))) M->SetVectorParameterValue(TEXT("Color"), Color);
}
// ---------------------------------------------------------------- Reifen, gerechnet in Core/CallowayFahrt.h
void ACallowayCar::Burst(int32 Wheel)
{
	if (!Wheels.IsValidIndex(Wheel) || !Rubber.Stich(Wheel)) return;
	const float Now = GetWorld()->GetTimeSeconds(); const FVector At = Wheels[Wheel]->GetComponentLocation(), Out = GetActorRightVector() * (Wheel % 2 ? 1. : -1.); FlatAt = Now; SagUntil = Now + 4.f;
	UCallowayInstance::SoundAt(this, TEXT("Reifen_Knall"), At, .95f, 9000.f, FMath::FRandRange(.93f, 1.07f)); if (ACallowayCity* City = Town()) City->Shards(At + Out * 20., Out * 260. + Wide(Body.Tempo) * .5, 5);
	if (!bRoams) Body.Drall += Fa::FReifen::Ruck(Wheel, Body.Fahrt()); // es reisst ihn herum
	if (bMine) { Shake = FMath::Max(Shake, .3f); ShakeAt = Now; }
}
void ACallowayCar::MendTyres()
{
	Rubber = Fa::FReifen(); bStranded = bPullsOver = false; SagUntil = GetWorld()->GetTimeSeconds() + 3.f; Sparks.Reset(); for (UStaticMeshComponent* S : SparkParts) S->SetVisibility(false);
	for (UStaticMeshComponent* W : Wheels) { const FVector P = W->GetRelativeLocation(); W->SetRelativeLocation(FVector(P.X, P.Y, WheelRadius)); }
	if (Rim) { Rim->Stop(); Rim->DestroyComponent(); Rim = nullptr; }
}
/** Luft geht raus, der Aufbau haengt an der Ecke, die Felge kratzt und schlaegt Funken. */
void ACallowayCar::UpdateTyres(float DT)
{
	if (Rubber.Heil()) return;
	DT = FMath::Min(DT, .05f); Rubber.Weiter(DT); const float Pace = FMath::Abs(Speed), Bare = FMath::Min(1.f, static_cast<float>(Rubber.Summe()));
	for (int32 I = 0; I < Wheels.Num(); ++I) { const FVector P = Wheels[I]->GetRelativeLocation(); Wheels[I]->SetRelativeLocation(FVector(P.X, P.Y, WheelRadius - Rubber.Rest(I))); }
	const float Loud = bNear && Bare > .6f ? FMath::Clamp((Pace - 60.f) / 900.f, 0.f, 1.f) : 0.f;
	if (Loud > .01f && !Rim) { Rim = Voice(TEXT("Felge"), 4200.f); if (Rim) Rim->FadeIn(.12f); }
	if (Rim) { if (Loud <= .01f) { Rim->Stop(); Rim->DestroyComponent(); Rim = nullptr; } else { Rim->SetPitchMultiplier(.7f + .45f * Loud); Rim->SetVolumeMultiplier(FMath::Max(.001f, (.25f + .5f * Loud) * UCallowayInstance::Options().WorldLevel())); } }
	// Funken: hoechstens acht kleine Striche hinter der Felge
	if (Loud > .3f && Sparks.Num() < 8 && FMath::FRand() < DT * 34.f * Loud)
	{
		const int32 First = FMath::RandRange(0, 3); for (int32 K = 0; K < 4; ++K) if (const int32 I = (First + K) & 3; Wheels.IsValidIndex(I) && Rubber.Platt(I) > .8)
		{
			FFunke S; S.At = Wheels[I]->GetComponentLocation(); S.At.Z = GetActorLocation().Z - 72. + FMath::Min(0., Spring.Hoch); S.Life = FMath::FRandRange(.18f, .5f);
			S.Way = Wide(Body.Tempo) * (bRoams ? 0. : .35) - GetActorForwardVector() * Speed * (bRoams ? -.35 : .15) + FVector(FMath::FRandRange(-150.f, 150.f), FMath::FRandRange(-150.f, 150.f), FMath::FRandRange(70.f, 300.f)); Sparks.Add(S); break;
		}
	}
	for (int32 I = Sparks.Num() - 1; I >= 0; --I) { FFunke& S = Sparks[I]; S.Life -= DT; S.Way.Z -= 981. * DT; S.At += S.Way * DT; if (S.Life <= 0.f || S.At.Z < 1.) Sparks.RemoveAt(I); }
	while (SparkParts.Num() < Sparks.Num())
	{
		UStaticMeshComponent* C = NewObject<UStaticMeshComponent>(this); C->SetupAttachment(RootComponent); C->SetStaticMesh(UCallowayInstance::Shape(TEXT("Cube"))); C->SetMaterial(0, UCallowayInstance::Material(TEXT("M_LampeWarm"))); C->SetCollisionProfileName(TEXT("NoCollision")); C->SetCastShadow(false); C->SetCullDistance(5000.f);
		C->SetUsingAbsoluteLocation(true); C->SetUsingAbsoluteRotation(true); C->SetUsingAbsoluteScale(true); C->RegisterComponent(); SparkParts.Add(C);
	}
	for (int32 I = 0; I < SparkParts.Num(); ++I) { const bool bLives = Sparks.IsValidIndex(I); SparkParts[I]->SetVisibility(bLives); if (!bLives) continue; const FFunke& S = Sparks[I]; SparkParts[I]->SetWorldLocationAndRotation(S.At, S.Way.Rotation()); SparkParts[I]->SetRelativeScale3D(FVector(FMath::Clamp(S.Way.Size() * .00022, .04, .2), .009, .009)); }
}
void ACallowayCar::Halt() { Speed = 0.f; Body.Tempo = {}; Body.Drall = 0.; JamAhead = JamBack = 0.f; }
void ACallowayCar::Roll(float DT)
{
	DT = FMath::Min(DT, .05f); if (Speed == 0.f && Fa::Lang(Body.Tempo) > 60.) Halt(); // von aussen angehalten
	const float Now = GetWorld()->GetTimeSeconds(); const bool bDriven = bMine && !IsOut() && (Throttle != 0.f || Steer != 0.f || bBrake || Driver == nullptr || !DriverName.IsEmpty());
	const bool bStill = Fa::Lang(Body.Tempo) < 1. && FMath::Abs(Body.Drall) < .002 && FMath::Abs(Throttle) < .01f;
	Lean = static_cast<float>(Fa::Lenkrad(Lean, Steer, Speed, DT)); const float Before = Speed;
	const auto Feel = [&](float Ahead, float Aside1, float Slide) { LongPull = FMath::FInterpTo(LongPull, FMath::Clamp(Ahead, -2600.f, 1300.f), DT, 14.f); SidePull = FMath::FInterpTo(SidePull, FMath::Clamp(Aside1, -2000.f, 2000.f), DT, 14.f); CamAhead = FMath::FInterpTo(CamAhead, LongPull, DT, 3.f); CamSide = FMath::FInterpTo(CamSide, SidePull, DT, 3.f); CamSlide = FMath::FInterpTo(CamSlide, Slide, DT, 5.f); };
	if (bStill) { Halt(); Feel(0.f, 0.f, 0.f); if (bMine || Now < SagUntil) Settle(DT); return; }
	Adopt(); const Fa::V2 Old = Body.Ort;
	if (Now > NextForget) { NextForget = Now + 2.f; Hull->ClearMoveIgnoreActors(); }
	if (bDriven)
	{
		Fa::FPedal P; P.Gas = Throttle; P.Lenk = Lean; P.bBremse = bBrake; P.Spitze = Top; P.Anzug = Accel; P.Wende = Steering; const Fa::FArt A = Fa::Art(Look); P.Nass = Wet; P.Heck = A.Heck; P.Traege = A.Traege; Rubber.Wirke(P, Body.Fahrt()); Fa::Fahre(Body, P, DT);
	}
	else if (IsOut() && Now > DazedUntil) Fa::RolltAus(Body, OutPull, DT);
	else Fa::Rolle(Body, DT);
	if (ACallowayCity* City = Town()) City->Kick(Body);
	SetActorRotation(FRotator(0, FMath::RadiansToDegrees(static_cast<float>(Body.Yaw)), 0)); Shift(Wide(Body.Ort - Old));
	const float Gone = static_cast<float>(Body.Fahrt()); if (DT > 1e-4f) Feel((Gone - Before) / DT, static_cast<float>(Body.Drall) * Gone, Gone > 200.f ? FMath::RadiansToDegrees(static_cast<float>(FMath::Atan2(Body.Rutscht(), static_cast<double>(Gone)))) : 0.f);
	Settle(DT); Speed = Gone; if (Speed == 0.f) Speed = .01f;
	// Steckt er in beide Richtungen fest, kommt er von selbst frei
	const bool bPinned = bMine && !bBrake && FMath::Abs(Throttle) > .5f && Fa::Lang(Fa::V2{GetActorLocation().X, GetActorLocation().Y} - Old) < 14. * DT; float& Jam = Throttle > 0.f ? JamAhead : JamBack;
	if (bPinned) Jam += DT; else if (Fa::Lang(Body.Tempo) > 150.) JamAhead = JamBack = 0.f;
	if (JamAhead > .5f && JamBack > .5f) Free();
}
/** Hoehe und Neigung nach dem Boden unter den vier Raedern. */
void ACallowayCar::Settle(float DT)
{
	double Ground[4]; int32 I = 0; const FVector P = GetActorLocation(), F = GetActorForwardVector(), R = GetActorRightVector();
	for (const float X : {155.f, -148.f}) for (const float Y : {-74.f, 74.f}) { Ground[I] = ACallowayCity::GroundAt(GetWorld(), P + F * X + R * Y, this) - Rubber.Sack(I); ++I; }
	const double Soft = Fa::Art(Look).Weich; Spring.Schritt(Ground, 303., 148., Fa::Nicken(LongPull, Soft), Fa::Neigen(SidePull, Soft), DT); SetActorLocation(FVector(P.X, P.Y, 75.0 + Spring.Hoch));
}
/** Bewegt den Wagen Stueck fuer Stueck. Was nachgibt, wird umgefahren, an Festem prallt er ab oder rutscht entlang. */
void ACallowayCar::Shift(FVector Want)
{
	for (int32 Round = 0; Round < 5; ++Round)
	{
		if (Want.SizeSquared2D() < 1e-4) Want = GetActorForwardVector() * .01; // auch im Stand pruefen, ob er nach dem Drehen irgendwo steckt
		FHitResult Hit; AddActorWorldOffset(Want, true, &Hit); if (!Hit.bBlockingHit) return;
		FVector N = FVector(Hit.Normal.X, Hit.Normal.Y, 0); if (N.SizeSquared() < .01) N = -Want; N = N.GetSafeNormal2D(); if (N.IsNearlyZero()) return;
		Want *= 1.f - Hit.Time; const bool bGone = Bump(Hit, N);
		if (bGone) continue;
		if (Hit.bStartPenetrating) AddActorWorldOffset(N * (FMath::Min(Hit.PenetrationDepth, 60.f) + .6f)); else AddActorWorldOffset(N * .3f);
		const double Into = FVector::DotProduct(Want, N); if (Into < 0.) Want -= N * Into;
	}
}
/** Zusammenstoss. true: Das Hindernis ist weg, weiter geht es. N zeigt vom Hindernis zum Wagen. */
bool ACallowayCar::Bump(const FHitResult& Hit, const FVector& N)
{
	const Fa::V2 N2 = Flat(N); const FVector Before = Wide(Body.Tempo); AActor* What = Hit.GetActor();
	if (ACallowayFighter* F = Cast<ACallowayFighter>(What))
	{
		Hull->IgnoreActorWhenMoving(F, true); const float Pace = static_cast<float>(-FVector::DotProduct(Before, N)); Struck.Add({F, Before.GetSafeNormal2D(), FMath::Max(Pace, 0.f)});
		if (Pace > 300.f) Fa::Stoss(Body, Flat(Hit.ImpactPoint), N2, 78.); return true;
	}
	ACallowayCar* Other = Cast<ACallowayCar>(What); FVector At = Hit.ImpactPoint;
	if (ACallowayCity* City = Cast<ACallowayCity>(What))
	{
		const float Mass = City->Smash(Hit.GetComponent(), Hit.Item, Hit.ImpactPoint, Before);
		if (Mass > 0.f) { Bash(static_cast<float>(Fa::Stoss(Body, Flat(Hit.ImpactPoint), N2, Mass, {}, .05, .15)), Hit.ImpactPoint, N); return true; }
		if (Mass < 0.f)
		{	// Ein geparkter Wagen wird erst jetzt zu einem echten
			FTransform T; int32 Form = 0; FLinearColor Color; int32 Number = 0; if (!City->TakeParked(Hit.ImpactPoint, T, Form, Color, Number)) return false;
			Other = Make(GetWorld()); if (!Other) return false; Other->Paint(Color, false, Form); Other->Plate(Number); Other->SetActorTransform(T); if (ACallowayMode* Mode = GetWorld()->GetAuthGameMode<ACallowayMode>()) Mode->KeepParked(Other);
		}
	}
	if (Other)
	{
		Other->Adopt(); const Fa::FKontakt K = Fa::Beruehrt(Body, Other->Body); const Fa::V2 Push = K.bDa ? K.N : N2; if (K.bDa) At = Wide(K.Wo, Hit.ImpactPoint.Z);
		const float Force = static_cast<float>(Fa::Stoss(Body, Other->Body, Flat(At), Push)); if (Force > 500.f) Rammed = Other;
		if (K.bDa && K.Tief > 0.) AddActorWorldOffset(Wide(K.N * (K.Tief * .5 + .5)));
		Other->Shoved(Force, At, -Wide(Push)); Bash(Force, At, Wide(Push)); return false;
	}
	// Fest: Hauswand, Baum, Mauer. Bei Pfosten zaehlt der Beruehrpunkt, bei Waenden die vordere Ecke oder die ganze Stossstange.
	const Fa::V2 Edge = Fa::Kante(Body, N2), Point = Flat(Hit.ImpactPoint); const bool bWall = Fa::Lang(Edge - Point) < 130.; const Fa::V2 Use = bWall && !Hit.bStartPenetrating ? Edge : Hit.bStartPenetrating ? Edge : Point;
	Bash(static_cast<float>(Fa::Stoss(Body, Use, N2)), Wide(Use, GetActorLocation().Z), N); return false;
}
/** Dieser Wagen wurde gerammt: Er rutscht und dreht sich, bis die Reifen wieder greifen. */
void ACallowayCar::Shoved(float Force, const FVector& At, const FVector& From)
{
	const float Now = GetWorld()->GetTimeSeconds(); if (Force > 60.f) { DazedUntil = FMath::Max(DazedUntil, Now + FMath::Clamp(Force / 400.f, .6f, 4.f)); }
	Speed = static_cast<float>(Body.Fahrt()); if (Speed == 0.f) Speed = .01f; SideNow = Aside = 0.f; Bash(Force, At, From);
	if (Force > 250.f && !bMine && !IsOut() && !DriverName.IsEmpty() && FMath::FRand() < .6f) UCallowayInstance::SoundAt(this, TEXT("Hupe"), GetActorLocation(), .5f, 5000.f, FMath::FRandRange(.94f, 1.06f));
}
/** Spuren eines Aufpralls. Force ist die Tempoaenderung in cm/s, Inward zeigt in den Wagen hinein. */
void ACallowayCar::Bash(float Force, const FVector& At, const FVector& Inward)
{
	if (Force < 130.f) return;
	const float Now = GetWorld()->GetTimeSeconds(), Hard = FMath::Clamp(Force / 1500.f, 0.f, 1.f); if (Now < NextCrash && Force < 500.f) return;
	NextCrash = Now + .22f; Wear += Force; Shake = FMath::Max(Shake, bMine ? Hard : 0.f); ShakeAt = Now;
	UCallowayInstance::SoundAt(this, Force > 650.f ? TEXT("Crash") : TEXT("Blech"), At, FMath::Clamp(.35f + Hard, .4f, 1.f), 14000.f, FMath::FRandRange(.92f, 1.08f));
	if (Force > 420.f) UCallowayInstance::SoundAt(this, TEXT("Crash_Wucht"), At, FMath::Clamp(Hard * 1.1f, .3f, 1.f), 12000.f, FMath::FRandRange(.88f, 1.10f)); // der dumpfe Schlag darunter
	if (bMine) HardHit = FMath::Max(HardHit, Force);
	else if (!bPolice && !bSpared && !IsOut() && !DriverName.IsEmpty()) if (const double Long = Fa::Ohnmacht(Force, FMath::FRand()); Long > 0.) KnockOut(static_cast<float>(Long));
	if (Force > 380.f) if (ACallowayCity* City = Town()) City->Shards(FVector(At.X, At.Y, GetActorLocation().Z - 5.), Wide(Body.Tempo) * .4, 3 + static_cast<int32>(Hard * 9.f));
	// Beulen: hoechstens acht. Eine neue dicht neben einer alten macht diese tiefer.
	if (!Shell) return;
	const FTransform Frame = GetActorTransform(); FVector P = Frame.InverseTransformPosition(FVector(At.X, At.Y, GetActorLocation().Z)); P.X = FMath::Clamp(P.X, -Body.HalbL, Body.HalbL); P.Y = FMath::Clamp(P.Y, -Body.HalbB, Body.HalbB); P.Z = 62.;
	const float Deep = FMath::Clamp((Force - 120.f) * .020f, 2.f, 24.f); int32 Best = -1; for (int32 I = 0; I < Dents.Num(); ++I) if (FVector::Dist(FVector(Dents[I].X, Dents[I].Y, Dents[I].Z), P) < 46.0) Best = I;
	if (Best >= 0) Dents[Best].W = FMath::Min(Dents[Best].W + Deep * .6, 30.); else { if (Dents.Num() >= 8) Dents.RemoveAt(0); Dents.Add(FVector4(P.X, P.Y, P.Z, Deep)); }
	Deform(); // eine Beule je Aufprall, dazu die Scheiben in der Naehe
	for (int32 I = 0; I < Panes.Num(); ++I) if (const double Load = calloway::glas::Aufprall(Panes[I], P.X, P.Y, Body.HalbL, Force); Load > 0.)
		HitPane(I, FVector(Panes[I].MX + Panes[I].HX * FMath::FRandRange(-.5f, .5f), Panes[I].MY + Panes[I].HY * FMath::FRandRange(-.5f, .5f), Panes[I].MZ - Panes[I].HZ * .3), Load, Wide(Body.Tempo) * .4);
	static const TCHAR* const Names[] = {TEXT("Beule1"), TEXT("Beule2"), TEXT("Beule3"), TEXT("Beule4"), TEXT("Beule5"), TEXT("Beule6"), TEXT("Beule7"), TEXT("Beule8")};
	for (int32 K = 0; K < Skin.Num(); ++K) for (int32 I = 0; I < Dents.Num(); ++I) Skin[K]->SetVectorParameterValue(Names[I], FLinearColor(static_cast<float>(Dents[I].X - SkinFrom[K].X), static_cast<float>(Dents[I].Y - SkinFrom[K].Y), static_cast<float>(Dents[I].W), 0.f)); // die Hoehe ist immer gleich, siehe BEULEN_KERN
	if (Damage() > .75f && !Smoke && UCallowayInstance::Material(TEXT("M_Dampf")))
	{
		Smoke = NewObject<UStaticMeshComponent>(this); Smoke->SetupAttachment(RootComponent); Smoke->SetStaticMesh(UCallowayInstance::Shape(TEXT("Cylinder"))); Smoke->SetMaterial(0, UCallowayInstance::Material(TEXT("M_Dampf"))); Smoke->SetCollisionProfileName(TEXT("NoCollision"));
		Smoke->SetRelativeLocation(FVector(Body.HalbL * .72, 0, 130)); Smoke->SetRelativeScale3D(FVector(.8f, .8f, 2.2f)); Smoke->SetCullDistance(9000.f); Smoke->RegisterComponent();
	}
}
void ACallowayCar::Repair()
{
	Wear = 0.f; Dents.Reset(); static const TCHAR* const Names[] = {TEXT("Beule1"), TEXT("Beule2"), TEXT("Beule3"), TEXT("Beule4"), TEXT("Beule5"), TEXT("Beule6"), TEXT("Beule7"), TEXT("Beule8")};
	for (UMaterialInstanceDynamic* M : Skin) for (const TCHAR* Name : Names) M->SetVectorParameterValue(Name, FLinearColor(0, 0, 0, 0));
	for (int32 I = 0; I < PaneState.Num(); ++I)
	{
		PaneState[I] = calloway::glas::FZustand(); if (!PaneSkin[I]) continue;
		PaneSkin[I]->SetScalarParameterValue(TEXT("Weg"), 0.f); for (int32 K = 1; K <= calloway::glas::FZustand::Hoechstens; ++K) PaneSkin[I]->SetVectorParameterValue(*FString::Printf(TEXT("Loch%d"), K), FLinearColor(0, 0, -9999.f, 1));
	}
	for (UStaticMeshComponent* H : Holes) H->SetVisibility(false);
	if (Smoke) { Smoke->DestroyComponent(); Smoke = nullptr; }
	MendTyres();
}

// ---------------------------------------------------------------- Glas und Einschuesse, gerechnet in Core/CallowayGlas.h
void ACallowayCar::Deform()
{	// Erst jetzt bekommt der Wagen die verformbare Fassung seiner Materialien (M_Beule_<Fach> aus calloway_einrichten.py)
	if (Skin.Num() > 0 || !Shell) return;
	PaneSkin.SetNum(Panes.Num());
	for (UStaticMeshComponent* C : {Shell.Get(), Door.Get(), Door2.Get()})
	{
		if (!C) continue; const FVector From = C == Door ? Hinge : C == Door2 ? Hinge2 : FVector::ZeroVector;
		const auto Swap = [&](const FString& Slot, const TCHAR* Material) -> UMaterialInstanceDynamic*
		{
			const int32 I = C->GetMaterialIndex(*Slot); if (I < 0) return nullptr;
			UMaterialInstanceDynamic* Was = Cast<UMaterialInstanceDynamic>(C->GetMaterial(I)); UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(UCallowayInstance::Material(Material), this); if (!M) return nullptr;
			if (Was) M->CopyParameterOverrides(Was); // Lackfarbe und Bremslicht bleiben, wie sie waren
			if (Was && Was == BrakeGlow) BrakeGlow = M;
			if (Was && Was == BlueGlow) BlueGlow = M;
			for (TObjectPtr<UMaterialInstanceDynamic>& G : BlinkGlow) if (Was && Was == G) G = M;
			C->SetMaterial(I, M); Skin.Add(M); SkinFrom.Add(From); return M;
		};
		for (const TCHAR* Slot : {TEXT("Lack"), TEXT("Lack2"), TEXT("Chrom"), TEXT("Glanz"), TEXT("Led"), TEXT("Kennzeichen"), TEXT("Dunkel"), TEXT("Ruecklicht"), TEXT("BlinkerL"), TEXT("BlinkerR"), TEXT("Lampe"), TEXT("Blaulicht"), TEXT("Taxischild")}) Swap(Slot, *(FString(TEXT("M_Beule_")) + Slot));
		for (int32 I = 0; I < Panes.Num(); ++I)
		{
			const calloway::glas::FScheibe& S = Panes[I]; if ((S.bTuer ? Door.Get() : Door2 && calloway::glas::RechteTuer(S) ? Door2.Get() : Shell.Get()) != C) continue;
			UMaterialInstanceDynamic* M = Swap(UTF8_TO_TCHAR(S.Fach), TEXT("M_Beule_Scheibe")); PaneSkin[I] = M; if (!M) continue;
			M->SetScalarParameterValue(TEXT("Seite"), S.Art >= 2 ? 1.f : 0.f);
			M->SetVectorParameterValue(TEXT("MitteS"), FLinearColor(static_cast<float>(S.MX - From.X), static_cast<float>(S.MY - From.Y), static_cast<float>(S.MZ - From.Z), 0.f)); M->SetVectorParameterValue(TEXT("HalbS"), FLinearColor(static_cast<float>(S.HX), static_cast<float>(S.HY), static_cast<float>(S.HZ), 0.f));
		}
	}
}
void ACallowayCar::HitPane(int32 Index, const FVector& Local, double Weight, const FVector& Flight)
{
	namespace G = calloway::glas; Deform(); if (!Panes.IsValidIndex(Index) || PaneState[Index].bWeg) return;
	const G::FScheibe& S = Panes[Index]; G::FZustand& Z = PaneState[Index]; const bool bGone = Z.Treffer(S.Art, {Local.X, Local.Y, Local.Z}, Weight); const FVector From = PaneFrom(S);
	if (UMaterialInstanceDynamic* M = PaneSkin.IsValidIndex(Index) ? PaneSkin[Index].Get() : nullptr)
	{
		for (int32 K = 0; K < static_cast<int32>(Z.Loecher.size()); ++K) { const G::FP& L = Z.Loecher[static_cast<size_t>(K)]; M->SetVectorParameterValue(*FString::Printf(TEXT("Loch%d"), K + 1), FLinearColor(static_cast<float>(L.X - From.X), static_cast<float>(L.Y - From.Y), static_cast<float>(L.Z - From.Z), 1.f)); }
		if (bGone) M->SetScalarParameterValue(TEXT("Weg"), 1.f);
	}
	const float Now = GetWorld()->GetTimeSeconds(); const FVector At = Shell->GetComponentTransform().TransformPosition(Local);
	if (ACallowayCity* City = Town()) City->Shards(At, Flight + Wide(Body.Tempo) * .6, bGone ? 14 : 3);
	if (Now > NextGlass) { NextGlass = Now + .06f; UCallowayInstance::SoundAt(this, TEXT("Scherben"), At, bGone ? .85f : .4f, bGone ? 9000.f : 5000.f, bGone ? FMath::FRandRange(.92f, 1.05f) : FMath::FRandRange(1.25f, 1.45f)); }
}
bool ACallowayCar::Pierce(const FVector& From, const FVector& To, bool bTyres, bool bDriver)
{
	namespace G = calloway::glas; if (!Shell || FVector::Dist(FMath::ClosestPointOnSegment(GetActorLocation(), From, To), GetActorLocation()) > Body.HalbL + 60.) return false;
	const FTransform T = Shell->GetComponentTransform(); const FVector A = T.InverseTransformPosition(From), B = T.InverseTransformPosition(To); const G::FP P{A.X, A.Y, A.Z}, Q{B.X, B.Y, B.Z}; bool bAny = false;
	for (int32 I = 0; I < Panes.Num(); ++I) if (const double S = G::Trifft(Panes[I], P, Q); S >= 0.) { bAny = true; HitPane(I, A + (B - A) * S, 1., (To - From).GetSafeNormal() * 260.); }
	if (const int32 W = Measure ? Fa::FReifen::Getroffen({A.X, A.Y, A.Z}, {B.X, B.Y, B.Z}, Measure->Vorn, Measure->Hinten, 74.) : -1; W >= 0) { if (bTyres) Burst(W); return true; } // der Gummi schluckt die Kugel
	if (bDriver && Measure && !bMine && !bPolice && !IsDead() && !DriverName.IsEmpty() && G::Fahrer(*Measure, P, Q) >= 0.) { bShot = true; ShotWay = (To - From).GetSafeNormal(); KnockOut(bSpared ? 20.f : 0.f); return true; }
	const double S = G::Blech(Body.HalbL, Body.HalbB, P, Q); if (S <= 0.) return bAny; // von innen heraus kein Loch im Blech
	const FVector Local = A + (B - A) * S, At = T.TransformPosition(Local);
	UStaticMeshComponent* H = nullptr;
	if (Holes.Num() < 14) { H = NewObject<UStaticMeshComponent>(this); H->SetupAttachment(Shell); H->SetStaticMesh(UCallowayInstance::Shape(TEXT("Sphere"))); H->SetMaterial(0, UCallowayInstance::Material(TEXT("M_Dunkel"))); H->SetCollisionProfileName(TEXT("NoCollision")); H->SetCastShadow(false); H->SetCullDistance(4000.f); H->RegisterComponent(); Holes.Add(H); }
	else { H = Holes[NextHole % Holes.Num()]; ++NextHole; }
	const bool bEnd = FMath::Abs(Local.X) / Body.HalbL > FMath::Abs(Local.Y) / Body.HalbB; H->SetRelativeLocation(Local); H->SetRelativeScale3D(bEnd ? FVector(.012, .02, .02) : FVector(.02, .012, .02)); H->SetVisibility(true);
	UCallowayInstance::SoundAt(this, TEXT("Blech"), At, .3f, 5000.f, FMath::FRandRange(1.5f, 1.9f)); if (ACallowayCity* City = Town()) City->Shards(At, (From - To).GetSafeNormal() * 200., 1);
	return true;
}
void ACallowayCar::BreakPane(int32 Art, const FVector& Outward)
{
	for (int32 I = 0; I < Panes.Num(); ++I) if (Panes[I].Art == Art && Panes[I].MX > -20.) { HitPane(I, FVector(Panes[I].MX, Panes[I].MY, Panes[I].MZ), Art < 2 ? 1. : 9., Outward * 300.); return; }
}
bool ACallowayCar::Free()
{
	JamAhead = JamBack = 0.f; const FVector P = GetActorLocation(); FCollisionQueryParams Q; Q.AddIgnoredActor(this);
	for (const double Far : {90., 180., 300., 450., 650.}) for (int32 I = 0; I < 12; ++I)
	{
		const FVector At = P + FRotator(0, GetActorRotation().Yaw + 180.f + (I % 2 ? 1.f : -1.f) * 15.f * (I + 1), 0).Vector() * Far; FHitResult Wall;
		if (GetWorld()->OverlapBlockingTestByChannel(At, GetActorQuat(), ECC_Vehicle, FCollisionShape::MakeBox(FVector(Body.HalbL + 6., Body.HalbB + 6., 38.)), Q)) continue;
		if (Far > 200. && GetWorld()->LineTraceSingleByObjectType(Wall, P + FVector(0, 0, 300), At + FVector(0, 0, 300), FCollisionObjectQueryParams(ECC_WorldStatic), Q)) continue; // nicht durch Haeuser
		SetActorLocation(At); Halt(); return true;
	}
	return false;
}

/** Was er an der naechsten Kreuzung vorhat: meist geradeaus und lieber auf grossen Strassen, nie in eine Sackgasse. Auf der Jagd der kuerzeste Weg zum Ziel. */
void ACallowayCar::PickNext()
{
	namespace F = calloway::fluss;
	if (OnDuty()) { const AActor* To = Prey.Get(); const FVector P = To ? To->GetActorLocation() : DutyAt; Next = F::Jagd(Road, {static_cast<float>(P.X * .01), static_cast<float>(P.Y * .01)}); }
	else
	{
		const std::vector<F::FFahrt> Ways = F::Weiter(Road); Next = Ways[0]; double Best = -1.;
		for (const F::FFahrt& W : Ways) { const int32 T = F::Wende(Road, W); const double Luck = FMath::FRand() * (F::Sackgasse(W) ? .01 : 1.) * (T == 0 ? 1.7 : 1.) * (1. + .12 * F::Auf(W).Rang); if (Luck > Best) { Best = Luck; Next = W; } }
	}
	Turn = F::Wende(Road, Next); bCrossing = Turn != 0 || F::Weiter(Road).size() > 1;
	calloway::FPoint Out, Dir; F::Ausfahrt(Road, Next, Out, Dir); ExitAt = FVector(Out.X * 100., Out.Y * 100., 0.); ExitWay = FVector(Dir.X, Dir.Y, 0.);
	// Der Weg hinter der Ecke, damit er schon vorher sieht, wer dort steht
	Beyond.Reset(); for (const calloway::FPoint& P : F::Bogen(Road, Next)) Beyond.Add(FVector(P.X * 100., P.Y * 100., 0.));
	double Far = 0.; for (const calloway::FPoint& P : F::Spurweg(Next)) { const FVector Q(P.X * 100., P.Y * 100., 0.); if (Beyond.Num() > 0) Far += FVector::Dist2D(Q, Beyond.Last()); Beyond.Add(Q); if (Far > 1500.) break; }
}
bool ACallowayCar::AsNew() const
{
	if (!bRoams || bPolice || bMine || bAfloat || bStranded || bPullsOver || bSpared || IsDazed() || DriverName.IsEmpty() || Wear > 0.f || Dents.Num() > 0 || NextHole > 0 || Flats() > 0 || AngryAt > 0.f || OnDuty()) return false;
	for (const calloway::glas::FZustand& Z : PaneState) if (Z.bWeg || !Z.Loecher.empty()) return false;
	return true;
}
void ACallowayCar::Rest()
{
	SwitchEngine(false, .05f); if (Horn && bHonking) Horn->FadeOut(.05f, 0.f); bHonking = bNear = bRoams = false; HornUntil = -1.f; Speed = 0.f; Halt();
	SetActorHiddenInGame(true); SetActorEnableCollision(false); SetActorTickEnabled(false); SetActorLocation(FVector(0, 0, -5000));
}
void ACallowayCar::Wake()
{
	bBlocked = bAtLight = bQueued = bYields = bKeepsClear = false; Gap = 1e9f; GapPace = ClearTime = BackLeft = HoldUntil = NextWord = AngryAt = 0.f; Hurry = 1.f; Blink = 0; Struck.Reset();
	SetActorTickEnabled(true); SetActorEnableCollision(true); SetActorHiddenInGame(false);
}
void ACallowayCar::Lay(const std::vector<calloway::FPoint>& Points) { for (const calloway::FPoint& P : Points) Way.Add(FVector(P.X * 100., P.Y * 100., 0.)); }
void ACallowayCar::MeasureWay()
{
	ToGo = 0.; FVector P = GetActorLocation() - LaneRight * SideNow; for (const FVector& Q : Way) { ToGo += FVector::Dist2D(P, Q); P = Q; }
}
double ACallowayCar::RoadLevel(const FVector& At, double Above) const
{
	calloway::ring::FAuf On1; return calloway::ring::Finde({static_cast<float>(At.X * .01), static_cast<float>(At.Y * .01)}, static_cast<float>(Above * .01), On1) ? On1.Hoch * 100. : 0.;
}
bool ACallowayCar::OnWay(const FVector& At, double Reach, double& Ahead, double& Side) const
{
	FVector P = GetActorLocation() - LaneRight * SideNow; double Gone = 0., Best = 1e12; if (FMath::Abs(At.Z - P.Z) > 350.) return false; // oben auf der Hochstrasse, waehrend er unten faehrt
	for (int32 I = 0; I < Way.Num() && Gone < Reach; ++I)
	{
		const FVector D = Way[I] - P; const double L = D.Size2D(); if (L < 1.) continue; const FVector F(D.X / L, D.Y / L, 0), To = At - P; const double S = To.X * F.X + To.Y * F.Y, Q = -To.X * F.Y + To.Y * F.X, On1 = FMath::Clamp(S, 0., L), Off = FMath::Abs(Q) + FMath::Abs(S - On1);
		if (Off < Best && (S > 0. || I > 0)) { Best = Off; Ahead = Gone + (I + 1 == Way.Num() ? FMath::Max(S, 0.) : On1); Side = Q; }
		Gone += L; P = Way[I];
	}
	return Best < 1e11 && Ahead < Reach;
}
double ACallowayCar::Meets(const ACallowayCar& Other, double Reach, float Later) const
{
	const FVector F = Other.GetActorForwardVector(), M = Other.GetActorLocation() + F * (Other.Speed * Later), P = GetActorLocation() - LaneRight * SideNow; if (FMath::Abs(M.Z - P.Z) > 350.) return 1e9;
	const int32 Near = Way.Num(); const auto Point = [this, Near](int32 I) { const FVector& Q = I < Near ? Way[I] : Beyond[I - Near]; return calloway::fahrt::V2{Q.X, Q.Y}; };
	return calloway::verkehr::Streift({P.X, P.Y}, Near + Beyond.Num(), Point, Body.HalbL, Body.HalbB, Aside, SideNow, {{M.X, M.Y}, {F.X, F.Y}, Other.Body.HalbL, Other.Body.HalbB}, Reach);
}
calloway::verkehr::FKasten ACallowayCar::Box() const { const FVector P = GetActorLocation(), F = GetActorForwardVector(); const FVector2D H = HalfSize(); return {{P.X, P.Y}, {F.X, F.Y}, H.X, H.Y}; }
double ACallowayCar::Behind(const ACallowayCar& Other) const
{
	const FVector To = Other.GetActorLocation() - GetActorLocation(), F = GetActorForwardVector(), G = Other.GetActorForwardVector(); if (FMath::Abs(To.Z) > 380.) return 1e9;
	return calloway::verkehr::Dahinter({To.X, To.Y}, {F.X, F.Y}, Body.HalbL, Body.HalbB, {G.X, G.Y}, Other.Body.HalbL, Other.Body.HalbB);
}
void ACallowayCar::StartRoaming(const calloway::fluss::FFahrt& Where, float Along, float InCruise)
{
	namespace F = calloway::fluss; if (!Where.Da()) return;
	Road = Where; Cruise = InCruise; bRoams = true; Speed = InCruise * .6f; StuckTime = SideNow = Aside = YieldTime = 0.f; Bend = 0; Way.Reset(); MendTyres(); BlinkSeed = FMath::FRand(); DazedUntil = 0.f; bRamp = F::Bahn(Road);
	Lay(F::Spurweg(Road, Along)); const FVector From = Way[0]; if (Way.Num() > 1) Way.RemoveAt(0); else Lay(F::Bogen(Road, F::Weiter(Road)[0]));
	const double High = bRamp ? RoadLevel(From, 1e6) : 0.; Spring = {}; Spring.Hoch = High;
	SetActorTransform(FTransform(FRotator(0, (Way[0] - From).Rotation().Yaw, 0), FVector(From.X, From.Y, High + 75.))); LaneRight = GetActorRightVector(); PickNext(); MeasureWay();
}
void ACallowayCar::Fetch(const std::vector<calloway::FPoint>& Points)
{
	if (Points.size() < 2) return;
	bRoams = false; Halt(); Way.Reset(); Beyond.Reset(); SideNow = Aside = StuckTime = 0.f; Blink = 0; Gap = 1e9f; DazedUntil = 0.f; Lay(Points); const FVector From = Way[0]; Way.RemoveAt(0);
	SetActorTransform(FTransform(FRotator(0, (Way[0] - From).Rotation().Yaw, 0), FVector(From.X, From.Y, 75.))); LaneRight = GetActorRightVector(); Spring = {}; Speed = 850.f; bFetched = true; MeasureWay();
}
void ACallowayCar::StopFetch() { bFetched = bBlocked = false; Way.Reset(); StuckTime = 0.f; Halt(); Drive(0, 0, true); }
/** Vorgefahren werden: dem Weg nach, vor Kurven und Hindernissen langsamer, am Ende weich bis an den Bordstein. */
void ACallowayCar::Glide(float DT)
{
	DT = FMath::Min(DT, .05f); MeasureWay(); if (Way.Num() == 0 || ToGo <= 3.) { StopFetch(); return; }
	const float Now = GetWorld()->GetTimeSeconds(); double Want = FMath::Min(calloway::bringen::Tempo(ToGo), calloway::bringen::Tempo(static_cast<double>(Gap) - 130.));
	{
		FVector A = GetActorLocation(); double Far = 0., Was = 0., Long = 0.; bool bHave = false;
		for (const FVector& Q : Way)
		{
			const FVector D = Q - A; const double L = D.Size2D(); if (L < 1.) continue;
			const double Yaw = FMath::Atan2(D.Y, D.X); if (bHave) { const double Fast = calloway::fluss::Kurventempo(static_cast<float>(FMath::FindDeltaAngleRadians(Was, Yaw)), static_cast<float>((L + Long) * .005)); Want = FMath::Min(Want, FMath::Sqrt(Fast * Fast + 2. * 260. * Far)); }
			bHave = true; Was = Yaw; Long = L; Far += L; A = Q; if (Far > 5000.) break;
		}
	}
	Drive(0, 0, Want < Speed - 8.); Speed = FMath::FInterpConstantTo(Speed, static_cast<float>(Want), DT, Want < Speed ? 900.f : 260.f);
	FVector P = GetActorLocation(); const FVector Old = P; double Left = Speed * DT; TArray<FVector> Then0 = Way;
	while (Left > 0. && Then0.Num() > 0) { const FVector To = Then0[0] - P; const double D = To.Size2D(); if (D <= Left) { P.X = Then0[0].X; P.Y = Then0[0].Y; Then0.RemoveAt(0); Left -= D; continue; } P += To.GetSafeNormal2D() * Left; Left = 0.; }
	const FVector Ahead = Then0.Num() > 0 ? Then0[0] - P : GetActorForwardVector(); const FRotator Turned = FMath::RInterpTo(GetActorRotation(), FRotator(0, Ahead.Size2D() > 25. ? Ahead.Rotation().Yaw : GetActorRotation().Yaw, 0), DT, TurnRate(Speed));
	bShut = false;
	if (const ACallowayMode* Mode = Speed > 0.f ? GetWorld()->GetAuthGameMode<ACallowayMode>() : nullptr)
	{
		calloway::verkehr::FKasten Bin = Box(), Then = Bin; const FVector Nose = Turned.Vector(); Then.Ort = {P.X, P.Y}; Then.Vorn = {Nose.X, Nose.Y};
		Mode->EachCar([&](const ACallowayCar& O) { if (!bShut && &O != this && FVector::DistSquared2D(O.GetActorLocation(), Old) < 700. * 700. && calloway::verkehr::Versperrt(Bin, Then, O.Box())) bShut = true; });
	}
	if (bShut) Speed = 0.f; else { Way = Then0; SetActorLocationAndRotation(P, Turned); }
	LaneRight = GetActorRightVector(); bBlocked = bShut || Gap < 420.f; StuckTime = Speed < 30.f ? StuckTime + DT : 0.f;
	if (ToGo < 2600.) { Blink = 1; BlinkUntil = Now + .4f; }
	Settle(DT);
}
bool ACallowayCar::IsDazed() const { return IsOut() || GetWorld()->GetTimeSeconds() < DazedUntil; }
// ---------------------------------------------------------------- Niemand mehr am Steuer
void ACallowayCar::KnockOut(float Seconds)
{
	const float Now = GetWorld()->GetTimeSeconds(); const bool bWas = IsOut(); if (IsDead()) return;
	if (!bWas) { Adopt(); OutSince = Now; OutPull = FMath::FRandRange(.00012f, .0004f) * (FMath::FRand() < .7f ? 1.f : -1.f); HornFrom = Now + .5f; bBlocked = bAtLight = bQueued = bYields = false; StuckTime = SideNow = Aside = 0.f; if (!bMine) Blink = 0; }
	OutState = Seconds > 0.f ? 1 : 2; OutUntil = Now + Seconds;
}
float ACallowayCar::OutFor() const { return IsDead() ? 1e6f : IsOut() ? FMath::Max(0.f, OutUntil - static_cast<float>(GetWorld()->GetTimeSeconds())) : 0.f; }
bool ACallowayCar::CanGoOn() const
{
	if (!bRoams || Way.Num() == 0 || !Rubber.Heil() || Damage() >= .45f || Bend > 0 || ToGo <= 1300.) return false;
	double Ahead = 0., Side = 0.; if (!OnWay(GetActorLocation(), 2500., Ahead, Side)) return FMath::Abs(SideNow) < 260.f;
	int32 I = 0; while (I + 1 < Way.Num() && FVector::Dist2D(Way[I], GetActorLocation()) < 300.) ++I;
	return FMath::Abs(Side) < 260. && FVector::DotProduct(GetActorForwardVector(), (Way[I] - GetActorLocation()).GetSafeNormal2D()) > .8;
}
void ACallowayCar::WakeUp()
{
	OutState = 0; HornFrom = -1.f; if (!bRoams) return;
	// Dorthin schauen, wo die Spur ist: Von hier aus schwenkt er wie nach dem Ueberholen wieder hinein
	Halt(); const FVector P = GetActorLocation(); LaneRight = GetActorRightVector(); SideNow = Aside = 0.f; int32 Best = 0; double Near = 1e12, Side = 0.; FVector Right = LaneRight;
	for (int32 I = 0; I + 1 < Way.Num(); ++I)
	{
		const FVector D = Way[I + 1] - Way[I]; const double L = D.Size2D(); if (L < 1.) continue; const FVector F(D.X / L, D.Y / L, 0), To = P - Way[I]; const double S = FVector::DotProduct(To, F), Q = -To.X * F.Y + To.Y * F.X, Off = FMath::Abs(Q) + FMath::Max(0., FMath::Max(-S, S - L));
		if (Off < Near) { Near = Off; Best = S > L - 80. ? I + 2 : S > -80. ? I + 1 : I; Side = Q; Right = FVector(-F.Y, F.X, 0); }
	}
	if (Near < 900.) { LaneRight = Right; SideNow = static_cast<float>(Side); for (int32 I = 0; I < Best && Way.Num() > 1; ++I) { Way.RemoveAt(0); if (Bend > 0) --Bend; } }
	MeasureWay();
}
void ACallowayCar::Abandon() { OutState = 0; HornFrom = -1.f; Seat(TEXT("")); StopRoaming(); Blink = 2; }
void ACallowayCar::HideDriver() { if (Driver) Driver->SetVisibility(false); }

void ACallowayCar::Hunt(const AActor* InPrey) { Prey = InPrey; bToPlace = false; Cruise = InPrey ? 1250.f : 850.f; }
void ACallowayCar::SendTo(const FVector& At, bool bLoud) { Prey = nullptr; DutyAt = At; bToPlace = true; bRushes = bLoud; Cruise = bLoud ? 1180.f : 620.f; }
void ACallowayCar::Started() { Beams->SetVisibility(true); AlarmUntil = -1.f; }

double ACallowayCar::RedAhead() const
{
	namespace F = calloway::fluss; if (!Road.Da() || Prey.IsValid() || (bToPlace && bRushes) || Hurry > 1.3f) return -1.;
	const int32 K = F::Ziel(Road); if (!F::Ampel(K)) return -1.; const double Line = ToGo - F::kLinie * 100. - 280.; // die Linie liegt vor dem Uebergang, gemessen bis zur Wagenmitte
	return calloway::ampel::Haelt(calloway::ampel::Bild(GetWorld()->GetTimeSeconds(), F::Gruppe(K, F::Zielarm(Road))), Line, Speed) ? FMath::Max(0., Line) : -1.;
}

void ACallowayCar::Roam(float DT)
{
	const float Now = GetWorld()->GetTimeSeconds();
	if (Now < DazedUntil) { bBlocked = false; Roll(DT); return; } // gerammt: rutscht, statt auf der Spur zu kleben
	if (Way.Num() == 0 && !Road.Da()) return;
	{
		// Hoehe: in der Stadt eben, auf Rampen und Autobahn nach der Fahrbahn unter Vorder- und Hinterachse
		const FVector At = GetActorLocation(), Ahead = GetActorForwardVector() * 150.; const double Front = bRamp ? RoadLevel(At + Ahead, At.Z + 75.) : 0., Back = bRamp ? RoadLevel(At - Ahead, At.Z + 75.) : 0., Mid = (Front + Back) * .5;
		if (!Rubber.Heil() || bRamp || FMath::Abs(Spring.Hoch) + FMath::Abs(Spring.Nick) + FMath::Abs(Spring.Roll) > .002)
		{
			if (bRamp && FMath::Abs(Spring.Hoch - Mid) < 60.) Spring.Hoch = FMath::Lerp(Spring.Hoch, Mid, FMath::Min(1., DT * 12.)); // die Feder allein hinkt am Hang hinterher
			double Ground[4]; for (int32 I = 0; I < 4; ++I) Ground[I] = (I < 2 ? Front : Back) - Rubber.Sack(I); Spring.Schritt(Ground, 303., 148., 0., 0., FMath::Min(DT, .05f)); FVector Low = At; Low.Z = 75.0 + Spring.Hoch; SetActorLocation(Low);
		}
	}
	namespace V = calloway::verkehr;
	namespace N = calloway::fluss; MeasureWay(); const bool bFree = N::Schnell(Road);
	const bool bHunts = Prey.IsValid() || (bToPlace && bRushes) || Hurry > 1.3f || Cruise > 1200.f, bCurve = Bend > 0; const double Red = RedAhead(); bAtLight = Red >= 0. && Red < 60.;
	// Mit plattem Reifen eiert er in der Spur und wird langsamer. Wer nicht flieht und nicht jagt, haelt bald mit Warnblinker am Rand.
	const float Limp = Rubber.Heil() ? 0.f : FMath::Clamp(static_cast<float>(Rubber.Zug()) * 80.f + 11.f * FMath::Sin(Now * 2.6f + BlinkSeed * 6.f) + static_cast<float>(Rubber.Zug()) * 170.f * FMath::Exp(-(Now - FlatAt) * 1.4f), -34.f, 34.f) * FMath::Min(1.f, Speed / 500.f);
	if (!bStranded && !bPolice && !bHunts && (bPullsOver || (!Rubber.Heil() && Now - FlatAt > 5.f + 5.f * BlinkSeed)) && ToGo > 900. && !bCurve) bStranded = true;
	const float Beside = (bStranded ? FMath::Max(Aside, bFree ? 200.f : 45.f) : Aside) + Limp;
	// Wunschtempo: Reisetempo, vor und in dem Bogen langsamer, neben der Spur vorsichtig
	const calloway::netz::FStrasse& Here = N::Auf(Road); const bool bCalm = N::Ampel(N::Ziel(Road)) || N::Bahn(Road) || ToGo > 1500. || Turn != V::Geradeaus;
	double Wish = Cruise * Hurry * (bHunts ? 1. : bCalm ? 1. : .72); if (!bHunts) Wish *= bFree ? 1.85 : N::Bahn(Road) ? 1.25 : Here.Klasse == calloway::netz::EKlasse::Neben ? .78 : 1.; else if (bFree) Wish *= 1.35;
	Wish *= Rubber.Tempo(); if (bStranded) Wish = FMath::Min(Wish, 260.);
	// Kurven: so schnell, dass er bis zur engsten Stelle der naechsten 80 Meter weich herunterkommt
	{
		FVector A = GetActorLocation() - LaneRight * SideNow; double Far = 0., Was = 0., Long = 0.; bool bHave = false;
		const auto Slow = [&](const FVector& Q) { const FVector D = Q - A; const double L = D.Size2D(); if (L < 1.) return; const double Yaw = FMath::Atan2(D.Y, D.X); if (bHave) { const double Kink = FMath::FindDeltaAngleRadians(Was, Yaw), Fast = N::Kurventempo(static_cast<float>(Kink), static_cast<float>((L + Long) * .005)) * (bHunts ? 1.5 : 1.); Wish = FMath::Min(Wish, FMath::Sqrt(Fast * Fast + 2. * 300. * Far)); } bHave = true; Was = Yaw; Long = L; Far += L; A = Q; };
		for (const FVector& Q : Way) { Slow(Q); if (Far > 8000.) break; }
		if (Far < 6000. && Turn != V::Geradeaus && ToGo < 6000.) Wish = FMath::Min(Wish, V::TempoVorBogen(ToGo, Turn) * (bHunts ? 1.5 : 1.)); // der Bogen liegt noch nicht auf dem Weg
	}
	if (FMath::Abs(Beside - SideNow) > 40.f) Wish = FMath::Min(Wish, 330.);
	// Vorfahrt achten: an der Kante der Kreuzung warten, aber nicht ewig
	YieldTime = bYields && Speed < 30.f ? YieldTime + DT : bYields ? YieldTime : 0.f; ClearTime = !bKeepsClear ? 0.f : Speed < 30.f ? ClearTime + DT : ClearTime;
	// Gewartet wird vor dem Ueberweg. Wer die Linie schon hinter sich hat, faehrt bis an die Kante vor
	const double Line = ToGo - N::kLinie * 100. - 280.; const bool bLine = Line > -20., bGives = (bYields && YieldTime < 7.f) || (bKeepsClear && ClearTime < 25.f && bLine); const double Wait = bGives && !bCurve && ToGo > 60. ? FMath::Max(0., bLine ? Line : ToGo - 300.) : -1.;
	double Limit = Red >= 0. ? calloway::ampel::Tempo(Red) : 1e6; if (Wait >= 0.) Limit = FMath::Min(Limit, calloway::ampel::Tempo(Wait)); if (bStranded && SideNow > 185.f) Limit = FMath::Min(Limit, FMath::Max(0., Speed - 320. * DT));
	if (BackLeft > 0.f)
	{	// Rueckwaerts, im Schritt, geradeaus. Danach wartet er, bis der andere durch ist.
		const float Step = FMath::Min(BackLeft, 170.f * DT * FMath::Clamp(BackLeft / 90.f, .25f, 1.f)); BackLeft = BackLeft - Step < 2.f ? 0.f : BackLeft - Step; Speed = Foot = StuckTime = 0.f; bBlocked = false; HoldUntil = Now + 4.f;
		SetActorLocation(GetActorLocation() - GetActorForwardVector() * Step); MeasureWay(); return;
	}
	const double Push = V::Folge(Speed, FMath::Max(80., Wish), Now < HoldUntil ? 1. : Gap, Now < HoldUntil ? 0. : GapPace); Foot = static_cast<float>(V::Fuss(Foot, Push, DT)); if (Speed < 5.f && Foot < 0.f) Foot = 0.f; Speed = FMath::Max(0.f, Speed + (bHunts ? static_cast<float>(Push) * 2.f : Foot) * DT);
	if (Speed > Limit) Speed = FMath::FInterpConstantTo(Speed, static_cast<float>(Limit), DT, 2200.f);
	// Die letzte Sperre, egal wie eilig er es hat: Kein Schritt darf ihn in einen anderen Wagen schieben
	bShut = false;
	if (const ACallowayMode* Mode = Speed > 0.f ? GetWorld()->GetAuthGameMode<ACallowayMode>() : nullptr)
	{
		const float Side1 = static_cast<float>(V::Schwenk(SideNow, Beside, Speed, DT)); const FVector At = GetActorLocation(), To = Way.Num() > 0 ? Way[0] - (At - LaneRight * SideNow) : GetActorForwardVector(); const bool bFar = To.Size2D() > 40.f;
		const float Turned = Speed > 30.f && DT > 1e-4f ? FMath::RadiansToDegrees(FMath::Atan2((Side1 - SideNow) / DT, Speed)) : 0.f; const FRotator Then1 = FMath::RInterpTo(GetActorRotation(), FRotator(0, (bFar ? To.Rotation().Yaw : GetActorRotation().Yaw) + Turned, 0), DT, TurnRate(Speed));
		const FVector Step = (bFar ? To.GetSafeNormal2D() : GetActorForwardVector()) * (Speed * DT) + LaneRight * (Side1 - SideNow), Nose1 = Then1.Vector(); V::FKasten Bin = Box(), Werde = Bin; Werde.Ort = {At.X + Step.X, At.Y + Step.Y}; Werde.Vorn = {Nose1.X, Nose1.Y};
		Mode->EachCar([&](const ACallowayCar& O) { if (!bShut && &O != this && FMath::Abs(O.GetActorLocation().Z - At.Z) < 250. && FVector::DistSquared2D(O.GetActorLocation(), At) < 700. * 700. && V::Versperrt(Bin, Werde, O.Box())) bShut = true; });
		if (bShut) Speed = Foot = 0.f;
	}
	bBlocked = bShut || (Gap < 420.f + Speed * .35f && GapPace < Speed + 40.f); StuckTime = bBlocked && Speed < 40.f && !bQueued ? StuckTime + DT : 0.f;
	// Blinker: vor der Kreuzung, im Bogen, beim Ausscheren und beim Einscheren
	if (bStranded) { Blink = 2; BlinkUntil = Now + .5f; }
	else if (FMath::Abs(Beside - SideNow) > 40.f) { Blink = Beside < SideNow ? -1 : 1; BlinkUntil = Now + .5f; }
	else if (ToGo >= -30. && ToGo < V::kBlinkt && Turn != V::Geradeaus && !bCurve) { Blink = Turn == V::Rechts ? 1 : -1; BlinkUntil = Now + .7f; }
	else if (bCurve && Blink != 0) BlinkUntil = Now + .35f;
	if (Now > BlinkUntil) Blink = 0;
	// Der Weg laeuft auf der Spur, der Wagen darf daneben fahren
	const float Was = SideNow; SideNow = static_cast<float>(V::Schwenk(SideNow, Beside, Speed, DT)); float Left = Speed * DT; FVector P = GetActorLocation() - LaneRight * Was;
	while (Left > 0.f)
	{
		if (Way.Num() == 0)
		{
			if (OnDuty() || !Next.Da()) PickNext();
			const std::vector<calloway::FPoint> Arc = N::Bogen(Road, Next); bRamp = N::Bahn(Road) || N::Bahn(Next); Lay(Arc); Bend = Way.Num(); Road = Next; Lay(N::Spurweg(Road)); PickNext(); YieldTime = 0.f;
		}
		const FVector To = Way[0] - P; const float D = To.Size2D();
		if (D <= Left) { P = Way[0]; Way.RemoveAt(0); if (Bend > 0 && --Bend == 0) bRamp = N::Bahn(Road); Left -= D; continue; }
		P += To.GetSafeNormal2D() * Left; Left = 0.f;
	}
	MeasureWay(); const FVector Way0 = Way.Num() > 0 ? Way[0] - P : GetActorForwardVector(); const float Drift = DT > 1e-4f && Speed > 30.f ? FMath::RadiansToDegrees(FMath::Atan2((SideNow - Was) / DT, Speed)) : 0.f;
	const FRotator Yaw(0, (Way0.Size2D() > 40.f ? Way0.Rotation().Yaw : GetActorRotation().Yaw - Drift) + Drift, 0);
	SetActorRotation(FMath::RInterpTo(GetActorRotation(), Yaw, DT, TurnRate(Speed))); LaneRight = Way0.Size2D() > 40.f && FMath::Abs(SideNow) > .5f ? FVector(FMath::Lerp(LaneRight, FVector(-Way0.GetSafeNormal2D().Y, Way0.GetSafeNormal2D().X, 0), FMath::Min(1.f, DT * 6.f))).GetSafeNormal2D() : GetActorRightVector();
	P.Z = GetActorLocation().Z; SetActorLocation(P + LaneRight * SideNow);
}
