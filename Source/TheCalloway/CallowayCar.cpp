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

void ACallowayCar::Paint(const FLinearColor& Color, bool bPlayerCar)
{
	const FLinearColor Dark(.004f, .005f, .007f), Chrome(.35f, .35f, .37f); const FRotator Flat = FRotator::ZeroRotator;
	// Langer Wagen im Stil der Dreissiger: Haube, Kabine, Kotfluegel, Trittbrett. Rumpfmitte liegt 75 cm ueber der Strasse.
	Part(TEXT("Cube"), TEXT("M_Wagenlack"), FVector(-20, 0, -12), FVector(500, 150, 62), Flat, Color);
	Part(TEXT("Cylinder"), TEXT("M_Wagenlack"), FVector(150, 0, 12), FVector(96, 96, 230), FRotator(90, 0, 0), Color);
	Part(TEXT("Cube"), TEXT("M_DunklesGlas"), FVector(-65, 0, 48), FVector(250, 140, 56), Flat, Dark);
	Part(TEXT("Cube"), TEXT("M_DunklesGlas"), FVector(62, 0, 40), FVector(10, 132, 66), FRotator(18, 0, 0), Dark);
	Part(TEXT("Cube"), TEXT("M_Wagenlack"), FVector(-70, 0, 80), FVector(262, 146, 12), Flat, Color);
	Part(TEXT("Cylinder"), TEXT("M_Wagenlack"), FVector(-190, 0, 22), FVector(110, 110, 144), FRotator(0, 0, 90), Color);
	for (const float Y : {-70.f, 70.f})
	{
		Part(TEXT("Cube"), TEXT("M_Metall"), FVector(-5, Y * 1.22f, -38), FVector(210, 30, 6), Flat, Dark);
		Part(TEXT("Cube"), TEXT("M_Wagenlack"), FVector(-65, Y * .98f, 50), FVector(12, 8, 58), Flat, Color);
		for (const float X : {-180.f, 170.f})
		{
			Part(TEXT("Cylinder"), TEXT("M_DunklesGlas"), FVector(X, Y * 1.18f, -40), FVector(72, 72, 24), FRotator(0, 0, 90), Dark);
			Part(TEXT("Cylinder"), TEXT("M_Metall"), FVector(X, Y * 1.36f, -40), FVector(36, 36, 6), FRotator(0, 0, 90), Chrome);
			Part(TEXT("Sphere"), TEXT("M_Wagenlack"), FVector(X, Y * 1.16f, -22), FVector(118, 38, 74), Flat, Color);
		}
		Part(TEXT("Sphere"), TEXT("M_LampeWarm"), FVector(262, Y * .86f, 0), FVector(18, 30, 30), Flat, FLinearColor::White);
		BrakeLights.Add(Part(TEXT("Sphere"), TEXT("M_NeonRot"), FVector(-268, Y * .8f, -8), FVector(8, 20, 14), Flat, FLinearColor::Red));
	}
	Part(TEXT("Cube"), TEXT("M_Metall"), FVector(266, 0, -4), FVector(12, 62, 70), Flat, Chrome);
	for (const float X : {-272.f, 282.f}) Part(TEXT("Cube"), TEXT("M_Metall"), FVector(X, 0, -34), FVector(10, 176, 12), Flat, Chrome);
	Beams->SetVisibility(bPlayerCar);
	if (!bPlayerCar) { Arm->Deactivate(); Camera->Deactivate(); }
	if (USoundBase* S = bPlayerCar ? UCallowayInstance::Sound(TEXT("Motor")) : nullptr)
	{
		Engine = NewObject<UAudioComponent>(this); Engine->SetupAttachment(RootComponent); Engine->SetSound(S); Engine->bAutoActivate = false; Engine->RegisterComponent();
	}
}

void ACallowayCar::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bRoams) Roam(DeltaSeconds); else Roll(DeltaSeconds);
	const bool bStopping = bBrake || bBlocked || Throttle * Speed < -1.f;
	for (UStaticMeshComponent* L : BrakeLights) L->SetRelativeScale3D(bStopping ? FVector(.1f, .28f, .2f) : FVector(.06f, .16f, .11f));
	if (!Engine) return;
	const bool bOn = Beams->IsVisible() && (FMath::Abs(Speed) > 5.f || FMath::Abs(Throttle) > .01f);
	if (bOn && !Engine->IsPlaying()) Engine->Play(); else if (!bOn && Engine->IsPlaying()) Engine->FadeOut(.6f, 0.f);
	Engine->SetPitchMultiplier(.75f + 1.1f * FMath::Abs(Speed) / MaxSpeed); Engine->SetVolumeMultiplier(.3f + .3f * FMath::Abs(Throttle));
}

void ACallowayCar::Roll(float DT)
{
	DT = FMath::Min(DT, .05f);
	const float Part01 = FMath::Abs(Speed) / MaxSpeed;
	if (bBrake) Speed = FMath::FInterpConstantTo(Speed, 0.f, DT, 2600.f);
	else if (Throttle * Speed < 0.f) Speed += Throttle * 2400.f * DT;
	else if (FMath::Abs(Throttle) > .01f) Speed = FMath::Clamp(Speed + Throttle * 1050.f * (1.f - Part01 * .75f) * DT, -700.f, MaxSpeed);
	else Speed = FMath::FInterpConstantTo(Speed, 0.f, DT, 420.f);
	if (FMath::Abs(Speed) < 1.f) return;
	const float Grip = FMath::Clamp(FMath::Abs(Speed) / 500.f, 0.f, 1.f) * FMath::Lerp(1.f, .5f, Part01) * (bBrake ? 1.5f : 1.f);
	Lean = FMath::FInterpTo(Lean, Steer, DT, 7.f);
	AddActorWorldRotation(FRotator(0, Lean * 92.f * Grip * FMath::Sign(Speed) * DT, 0));
	FVector Move = GetActorForwardVector() * Speed * DT; FHitResult Hit;
	AddActorWorldOffset(Move, true, &Hit);
	if (!Hit.bBlockingHit) return;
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
