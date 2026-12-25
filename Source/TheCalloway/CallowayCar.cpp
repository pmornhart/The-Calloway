#include "CallowayCar.h"
#include "CallowayCity.h"
#include "CallowayInstance.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundBase.h"

ACallowayCar::ACallowayCar()
{
	PrimaryActorTick.bCanEverTick = true;
	AutoPossessAI = EAutoPossessAI::Disabled;
	Hull = CreateDefaultSubobject<UBoxComponent>(TEXT("Rumpf"));
	RootComponent = Hull; Hull->SetBoxExtent(FVector(270, 95, 60));
	Hull->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics); Hull->SetCollisionObjectType(ECC_Vehicle);
	Hull->SetCollisionResponseToAllChannels(ECR_Ignore); Hull->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block); Hull->SetCollisionResponseToChannel(ECC_Vehicle, ECR_Block); Hull->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	Hull->SetCanEverAffectNavigation(false);
	Arm = CreateDefaultSubobject<USpringArmComponent>(TEXT("Arm"));
	Arm->SetupAttachment(RootComponent); Arm->TargetArmLength = 720.f; Arm->SocketOffset = FVector(0, 0, 130); Arm->ProbeSize = 16.f; Arm->bUsePawnControlRotation = false;
	Arm->SetUsingAbsoluteRotation(true); Arm->bEnableCameraLag = true; Arm->CameraLagSpeed = 12.f; Arm->SetRelativeRotation(FRotator(-9, 0, 0));
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Kamera"));
	Camera->SetupAttachment(Arm); Camera->SetFieldOfView(80.f);
	Beams = CreateDefaultSubobject<USpotLightComponent>(TEXT("Scheinwerfer"));
	Beams->SetupAttachment(RootComponent); Beams->SetRelativeLocationAndRotation(FVector(290, 0, 0), FRotator(-6, 0, 0));
	Beams->IntensityUnits = ELightUnits::Candelas; Beams->Intensity = 5200.f; Beams->AttenuationRadius = 5200.f; Beams->InnerConeAngle = 14.f; Beams->OuterConeAngle = 34.f;
	Beams->LightColor = FColor(255, 232, 196); Beams->VolumetricScatteringIntensity = 1.5f; Beams->SetVisibility(false);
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

void ACallowayCar::Paint(const FLinearColor& Color, bool bPlayerCar, int32 Form, bool bInPolice)
{
	const FLinearColor Dark(.004f, .005f, .007f), Chrome(.35f, .35f, .37f), White(.62f, .62f, .6f); const FRotator Flat = FRotator::ZeroRotator;
	// Langer Wagen im Stil der Dreissiger: Haube, Kabine, Kotfluegel, Trittbrett. Rumpfmitte liegt 75 cm ueber der Strasse.
	struct FShape { float Long, High, CabinX, Cabin; };
	static const FShape Shapes[] = {{1.f, 1.f, -65.f, 250.f}, {.96f, .9f, -100.f, 175.f}, {.92f, .8f, -110.f, 0.f}, {1.f, 1.2f, 40.f, 120.f}, {1.14f, 1.08f, -80.f, 320.f}};
	const FShape& S = Shapes[FMath::Clamp(Form, 0, 4)]; const float L = S.Long; bPolice = bInPolice;
	Hull->SetBoxExtent(FVector(270.f * L, 95, 60));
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
	if (Form == 3) Part(TEXT("Cube"), TEXT("M_Wagenlack"), FVector(-150, 0, 72), FVector(250, 176, 160), Flat, Color * .8f);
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
	Beams->SetVisibility(bPlayerCar);
	if (!bPlayerCar) { Arm->Deactivate(); Camera->Deactivate(); }
	if (USoundBase* Loop = bPlayerCar || bPolice ? UCallowayInstance::Sound(bPolice ? TEXT("Sirene") : TEXT("Motor")) : nullptr)
	{
		Engine = NewObject<UAudioComponent>(this); Engine->SetupAttachment(RootComponent); Engine->SetSound(Loop); Engine->bAutoActivate = false;
		// Die Sirene kommt aus ihrer Richtung und wird mit der Entfernung leiser
		if (bPolice) { Engine->bOverrideAttenuation = true; Engine->AttenuationOverrides.bAttenuate = true; Engine->AttenuationOverrides.bSpatialize = true; Engine->AttenuationOverrides.FalloffDistance = 12000.f; }
		Engine->RegisterComponent();
	}
}

void ACallowayCar::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bRoams) Roam(DeltaSeconds); else Roll(DeltaSeconds);
	const bool bStopping = bBrake || bBlocked || Throttle * Speed < -1.f;
	for (UStaticMeshComponent* L : BrakeLights) L->SetRelativeScale3D(bStopping ? FVector(.1f, .28f, .2f) : FVector(.06f, .16f, .11f));
	if (bPolice)
	{
		// Blaulicht wechselt links und rechts, die Sirene laeuft nur bei der Jagd
		const bool bHunts = Prey.IsValid(), bLeft = FMath::Fmod(GetWorld()->GetTimeSeconds(), .5) < .25;
		for (int32 I = 0; I < BlueLights.Num(); ++I) BlueLights[I]->SetRelativeScale3D(bHunts && (I == 0) == bLeft ? FVector(.3f, .46f, .26f) : FVector(.16f, .26f, .1f));
		SwitchEngine(bHunts, .8f);
		return;
	}
	if (Beams->IsVisible() && bBrake && FMath::Abs(Speed) > 1100.f && GetWorld()->GetTimeSeconds() > NextSkid) { NextSkid = GetWorld()->GetTimeSeconds() + 2.5f; UCallowayInstance::SoundAt(this, TEXT("Reifen"), GetActorLocation(), .5f, 6000.f, FMath::FRandRange(.94f, 1.05f)); }
	if (!Engine) return;
	const bool bOn = Beams->IsVisible() && (FMath::Abs(Speed) > 5.f || FMath::Abs(Throttle) > .01f);
	SwitchEngine(bOn, .6f);
	Engine->SetPitchMultiplier(.75f + 1.1f * FMath::Abs(Speed) / Top); Engine->SetVolumeMultiplier(.3f + .3f * FMath::Abs(Throttle));
}

void ACallowayCar::SwitchEngine(bool bOn, float FadeSeconds)
{
	if (!Engine || bOn == bEngineOn) return;
	bEngineOn = bOn; if (bOn) Engine->FadeIn(.15f); else Engine->FadeOut(FadeSeconds, 0.f);
}

void ACallowayCar::Roll(float DT)
{
	DT = FMath::Min(DT, .05f);
	const float Part01 = FMath::Abs(Speed) / Top;
	if (bBrake) Speed = FMath::FInterpConstantTo(Speed, 0.f, DT, 2600.f);
	else if (Throttle * Speed < 0.f) Speed += Throttle * 2400.f * DT;
	else if (FMath::Abs(Throttle) > .01f) Speed = FMath::Clamp(Speed + Throttle * Accel * (1.f - Part01 * .75f) * DT, -700.f, Top);
	else Speed = FMath::FInterpConstantTo(Speed, 0.f, DT, 420.f);
	if (FMath::Abs(Speed) < 1.f) return;
	const float Grip = FMath::Clamp(FMath::Abs(Speed) / 500.f, 0.f, 1.f) * FMath::Lerp(1.f, .5f, Part01) * (bBrake ? 1.5f : 1.f);
	Lean = FMath::FInterpTo(Lean, Steer, DT, 7.f);
	AddActorWorldRotation(FRotator(0, Lean * Steering * Grip * FMath::Sign(Speed) * DT, 0));
	FVector Move = GetActorForwardVector() * Speed * DT; FHitResult Hit;
	AddActorWorldOffset(Move, true, &Hit);
	if (!Hit.bBlockingHit) return;
	if (FMath::Abs(Speed) > 800.f) if (ACallowayCar* Other = Cast<ACallowayCar>(Hit.GetActor())) Rammed = Other;
	if (Hit.bStartPenetrating) { AddActorWorldOffset(FVector(Hit.Normal.X, Hit.Normal.Y, 0) * (Hit.PenetrationDepth + 2.f)); Speed *= .9f; return; }
	// An Waenden entlangrutschen, statt haengen zu bleiben.
	const FVector N = FVector(Hit.Normal.X, Hit.Normal.Y, 0).GetSafeNormal(); const float Front = FMath::Abs(FVector::DotProduct(N, GetActorForwardVector()));
	Move = FVector::VectorPlaneProject(Move * (1.f - Hit.Time), N) + N * 1.5f; AddActorWorldOffset(Move, true);
	Speed *= Front > .7f ? -.12f : 1.f - Front * 2.2f * DT;
	if (Front < .7f) AddActorWorldRotation(FRotator(0, FMath::Sign(FVector::CrossProduct(GetActorForwardVector(), N).Z) * 60.f * DT, 0));
}

static const FIntPoint GDirs[4] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}};
static FVector CallowayNode(int32 X, int32 Y) { return FVector((X - ACallowayCity::CellsX * .5f) * ACallowayCity::CellSize, (Y - ACallowayCity::CellsY * .5f) * ACallowayCity::CellSize, 75.f); }

void ACallowayCar::StartRoaming(int32 NodeX, int32 NodeY, int32 Direction, float InCruise)
{
	NX = NodeX; NY = NodeY; Dir = Direction & 3; Cruise = InCruise; bRoams = true; Speed = InCruise * .6f; StuckTime = 0.f; Way.Reset();
	const FVector F(GDirs[Dir].X, GDirs[Dir].Y, 0), Right(-F.Y, F.X, 0);
	SetActorLocationAndRotation(CallowayNode(NX, NY) + F * 1500.f + Right * 360.f, F.Rotation());
	NX += GDirs[Dir].X; NY += GDirs[Dir].Y; // naechste Kreuzung
	Way.Add(CallowayNode(NX, NY) - F * 1150.f + Right * 360.f);
}

void ACallowayCar::Hunt(const AActor* InPrey) { Prey = InPrey; Cruise = InPrey ? 1250.f : 850.f; }

void ACallowayCar::Roam(float DT)
{
	const float Now = GetWorld()->GetTimeSeconds();
	const bool bStop = bBlocked && Now > PatienceUntil;
	StuckTime = bStop ? StuckTime + DT : 0.f;
	const FVector F0(GDirs[Dir].X, GDirs[Dir].Y, 0); const bool bTurning = FVector::DotProduct(GetActorForwardVector(), F0) < .93f;
	Speed = FMath::FInterpConstantTo(Speed, bStop ? 0.f : bTurning ? FMath::Min(Cruise, 700.f) : Cruise, DT, bStop ? 2200.f : 700.f);
	float Left = Speed * DT; FVector P = GetActorLocation();
	while (Left > 0.f)
	{
		if (Way.Num() == 0)
		{
			// An der Kreuzung: meist geradeaus, sonst abbiegen, nie wenden und nie aus der Karte
			const int32 Turn = FMath::RandRange(0, 9) < 6 ? 0 : FMath::RandBool() ? 1 : 3; int32 Next = Dir;
			for (const int32 T : {Turn, 0, 1, 3}) { const FIntPoint D = GDirs[(Dir + T) & 3]; if (NX + D.X >= 0 && NX + D.X <= ACallowayCity::CellsX && NY + D.Y >= 0 && NY + D.Y <= ACallowayCity::CellsY) { Next = (Dir + T) & 3; break; } }
			if (const AActor* To = Prey.Get())
			{
				// Jagd: die Abzweigung nehmen, die dem Ziel am naechsten kommt
				double Best = 1e12;
				for (const int32 T : {0, 1, 3})
				{
					const FIntPoint D = GDirs[(Dir + T) & 3]; if (NX + D.X < 0 || NX + D.X > ACallowayCity::CellsX || NY + D.Y < 0 || NY + D.Y > ACallowayCity::CellsY) continue;
					const double Far = FVector::Dist2D(CallowayNode(NX + D.X, NY + D.Y), To->GetActorLocation()); if (Far < Best) { Best = Far; Next = (Dir + T) & 3; }
				}
			}
			Dir = Next; const FVector F(GDirs[Dir].X, GDirs[Dir].Y, 0), Right(-F.Y, F.X, 0);
			Way.Add(CallowayNode(NX, NY) + F * 1150.f + Right * 360.f);
			NX += GDirs[Dir].X; NY += GDirs[Dir].Y;
			Way.Add(CallowayNode(NX, NY) - F * 1150.f + Right * 360.f);
		}
		const FVector To = Way[0] - P; const float D = To.Size2D();
		if (D <= Left) { P = Way[0]; Way.RemoveAt(0); Left -= D; continue; }
		P += To.GetSafeNormal2D() * Left; Left = 0.f;
	}
	const FVector Way0 = Way.Num() > 0 ? Way[0] - P : GetActorForwardVector();
	const FRotator Yaw(0, Way0.Size2D() > 40.f ? Way0.Rotation().Yaw : GetActorRotation().Yaw, 0);
	SetActorLocationAndRotation(P, FMath::RInterpTo(GetActorRotation(), Yaw, DT, 1.2f + Speed / 260.f));
}
