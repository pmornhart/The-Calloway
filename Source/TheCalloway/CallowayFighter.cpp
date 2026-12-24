#include "CallowayFighter.h"
#include "AIController.h"
#include "CallowayInstance.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "Sound/SoundBase.h"

ACallowayFighter::ACallowayFighter()
{
	PrimaryActorTick.bCanEverTick = true;
	AIControllerClass = AAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::Disabled;
	GetCapsuleComponent()->InitCapsuleSize(38.f, 92.f);
	GetMesh()->SetRelativeLocationAndRotation(FVector(0, 0, -92), FRotator(0, -90, 0));
	bUseControllerRotationYaw = false;
	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bOrientRotationToMovement = true; Move->RotationRate = FRotator(0, 620, 0);
	Move->MaxWalkSpeed = 430.f; Move->BrakingDecelerationWalking = 1800.f; Move->bRunPhysicsWithNoController = true; Move->GetNavAgentPropertiesRef().bCanCrouch = true;
	Arm = CreateDefaultSubobject<USpringArmComponent>(TEXT("Arm"));
	Arm->SetupAttachment(RootComponent); Arm->TargetArmLength = 330.f; Arm->SocketOffset = FVector(0, 62, 46);
	Arm->bUsePawnControlRotation = true; Arm->bEnableCameraLag = true; Arm->CameraLagSpeed = 14.f; Arm->ProbeSize = 14.f;
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Kamera"));
	Camera->SetupAttachment(Arm); Camera->SetFieldOfView(78.f);
	Head = Part(TEXT("Kopf")); Hair = Part(TEXT("Haare")); Brim = Part(TEXT("Krempe")); Crown = Part(TEXT("Hut")); Gun = Part(TEXT("Waffe")); Tracer = Part(TEXT("Spur"));
	Tracer->SetUsingAbsoluteLocation(true); Tracer->SetUsingAbsoluteRotation(true); Tracer->SetUsingAbsoluteScale(true);
	Flash = CreateDefaultSubobject<UPointLightComponent>(TEXT("Blitz"));
	Flash->SetupAttachment(RootComponent); Flash->SetRelativeLocation(FVector(85, 20, 48)); Flash->SetVisibility(false);
	Flash->LightColor = FColor(255, 190, 110); Flash->Intensity = 9000.f; Flash->AttenuationRadius = 900.f; Flash->CastShadows = false;
}

UStaticMeshComponent* ACallowayFighter::Part(const TCHAR* PartName)
{
	UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(PartName);
	C->SetupAttachment(RootComponent); C->SetCollisionProfileName(TEXT("NoCollision")); C->SetVisibility(false);
	return C;
}
void ACallowayFighter::Tint(UStaticMeshComponent* To, const TCHAR* Shape, const FLinearColor& Color, const TCHAR* Material)
{
	To->SetStaticMesh(UCallowayInstance::Shape(Shape));
	if (UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(UCallowayInstance::Material(Material), this)) { M->SetVectorParameterValue(TEXT("Color"), Color); To->SetMaterial(0, M); }
	To->SetVisibility(true);
}

void ACallowayFighter::BeginPlay() { Super::BeginPlay(); AimPoint = GetActorLocation() + GetActorForwardVector() * 1000.f; }

void ACallowayFighter::Setup(ECallowayRole InRole, const calloway::FFighterStats& InStats, const FLinearColor& Suit, bool bHat, bool bWoman, const FString& InName)
{
	Kind = InRole; Stats = InStats; Health = InStats.Health; DisplayName = InName; bWearsHat = bHat;
	if (Kind != ECallowayRole::Boss) { Arm->Deactivate(); Camera->Deactivate(); SpawnDefaultController(); }

	const TCHAR* Meshes[] = {bWoman ? TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple") : TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple"), TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny")};
	const TCHAR* Anims[] = {TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed"), TEXT("/Game/Characters/Mannequins/Animations/ABP_Manny")};
	for (const TCHAR* Path : Meshes)
	{
		if (!FPackageName::DoesPackageExist(Path)) continue;
		const FString Object = FString(Path) + TEXT(".") + FPackageName::GetShortName(FString(Path));
		if (USkeletalMesh* Body = LoadObject<USkeletalMesh>(nullptr, *Object)) { GetMesh()->SetSkeletalMesh(Body); break; }
	}
	for (const TCHAR* Path : Anims)
	{
		if (!FPackageName::DoesPackageExist(Path)) continue;
		const FString Object = FString(Path) + TEXT(".") + FPackageName::GetShortName(FString(Path)) + TEXT("_C");
		if (UClass* Class = LoadObject<UClass>(nullptr, *Object)) { GetMesh()->SetAnimInstanceClass(Class); break; }
	}
	for (int32 I = 0; I < GetMesh()->GetNumMaterials(); ++I)
	{
		if (UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(UCallowayInstance::Material(TEXT("M_Stoff")), this)) { M->SetVectorParameterValue(TEXT("Color"), Suit); GetMesh()->SetMaterial(I, M); }
	}
	bMetaHuman = WearMetaHuman(Kind == ECallowayRole::Boss ? TEXT("Lucian Calloway") : InName);
	if (!bMetaHuman) Tint(Head, TEXT("Sphere"), FLinearColor(.44f, .27f, .19f), TEXT("M_Haut"));
	if (!bMetaHuman) Tint(Hair, TEXT("Sphere"), bWoman ? FLinearColor(.07f, .025f, .012f) : FLinearColor(.015f, .012f, .01f), TEXT("M_Stoff"));
	if (bHat) { Tint(Brim, TEXT("Cylinder"), FLinearColor(.012f, .012f, .016f), TEXT("M_Stoff")); Tint(Crown, TEXT("Cylinder"), FLinearColor(.012f, .012f, .016f), TEXT("M_Stoff")); }
	Tint(Gun, TEXT("Cube"), FLinearColor(.02f, .02f, .022f), TEXT("M_Metall")); Gun->SetWorldScale3D(FVector(.22f, .035f, .055f)); Gun->SetVisibility(false);
	Tint(Tracer, TEXT("Cube"), FLinearColor(1.f, .7f, .3f), TEXT("M_LampeWarm")); Tracer->SetVisibility(false);
}

bool ACallowayFighter::WearMetaHuman(const FString& InName)
{
	FString Key = InName; Key.ReplaceInline(TEXT(" "), TEXT("_"));
	const FString Package = FString::Printf(TEXT("/Game/Personen/%s/BP_%s"), *Key, *Key);
	if (!FPackageName::DoesPackageExist(Package)) return false;
	UClass* Class = LoadObject<UClass>(nullptr, *(Package + TEXT(".BP_") + Key + TEXT("_C")));
	if (!Class) return false;
	FActorSpawnParameters P; P.Owner = this; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	MetaHuman = GetWorld()->SpawnActor<AActor>(Class, GetActorTransform(), P);
	if (!MetaHuman) return false;
	MetaHuman->SetActorEnableCollision(false);
	MetaHuman->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	// Der Koerper uebernimmt die Pose des unsichtbaren Bewegungsskeletts, Gesicht und Kleidung haengen am Koerper.
	TArray<USkeletalMeshComponent*> Parts; MetaHuman->GetComponents(Parts);
	for (USkeletalMeshComponent* C : Parts) if (C->GetName().Contains(TEXT("Body"))) C->SetLeaderPoseComponent(GetMesh());
	GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	GetMesh()->SetVisibility(false, false);
	return true;
}
void ACallowayFighter::Ride(AActor* Car)
{
	if (bRiding == (Car != nullptr)) return;
	bRiding = Car != nullptr; SetActorHiddenInGame(bRiding); if (MetaHuman) MetaHuman->SetActorHiddenInGame(bRiding);
	GetCharacterMovement()->StopMovementImmediately();
	if (bRiding)
	{
		if (bDown) Revive();
		SetActorEnableCollision(false); GetCharacterMovement()->DisableMovement(); AttachToActor(Car, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	}
	else { DetachFromActor(FDetachmentTransformRules::KeepWorldTransform); SetActorRotation(FRotator(0, GetActorRotation().Yaw, 0)); SetActorEnableCollision(true); GetCharacterMovement()->SetMovementMode(MOVE_Walking); }
}
void ACallowayFighter::Destroyed() { if (MetaHuman) MetaHuman->Destroy(); Super::Destroyed(); }

void ACallowayFighter::Dress()
{
	// Einmal nach der ersten Pose: Kopf und Hut aufrecht setzen und dann fest am Kopfknochen befestigen.
	static const FName Bone(TEXT("head"));
	const bool bBone = GetMesh()->DoesSocketExist(Bone);
	const FVector At = bBone ? GetMesh()->GetSocketLocation(Bone) : GetActorLocation() + FVector(0, 0, 72);
	const FVector F = GetActorForwardVector(); const FRotator Rot = GetActorRotation();
	const auto Put = [&](UStaticMeshComponent* C, const FVector& Offset, const FVector& Scale, float Pitch)
	{
		C->SetWorldLocationAndRotation(At + F * Offset.X + FVector(0, 0, Offset.Z), Rot + FRotator(Pitch, 0, 0)); C->SetWorldScale3D(Scale);
		if (bBone) C->AttachToComponent(GetMesh(), FAttachmentTransformRules::KeepWorldTransform, Bone);
	};
	Put(Head, FVector(3, 0, 8), FVector(.215f, .185f, .27f), 0); Put(Hair, FVector(0, 0, 11), FVector(.225f, .2f, .25f), 0);
	Put(Brim, FVector(2, 0, 16), FVector(.44f, .38f, .012f), -4); Put(Crown, FVector(1, 0, 21.5f), FVector(.235f, .2f, .12f), -4);
	bDressed = true;
}

void ACallowayFighter::SetStats(const calloway::FFighterStats& In) { const float Part01 = Health / FMath::Max(1.f, Stats.Health); Stats = In; Health = In.Health * Part01; }

bool ACallowayFighter::Shoot(const FVector& Aim, ACallowayFighter* Victim)
{
	const float Now = GetWorld()->GetTimeSeconds();
	if (bDown || bRiding || Now < NextShot) return false;
	NextShot = Now + Stats.Interval; FlashOff = Now + .05f; CombatUntil = Now + 4.f; AimPoint = Aim;
	const FVector From = GetActorLocation() + GetActorForwardVector() * 70.f + FVector(0, 0, 45), Way = Aim - From;
	Tracer->SetWorldLocationAndRotation(From + Way * .5f, Way.Rotation()); Tracer->SetWorldScale3D(FVector(Way.Size() / 100.f, .012f, .012f));
	Tracer->SetVisibility(true); Flash->SetVisibility(true);
	if (USoundBase* S = UCallowayInstance::Sound(TEXT("Schuss"))) UGameplayStatics::PlaySoundAtLocation(this, S, From, Kind == ECallowayRole::Boss ? .8f : .45f, FMath::FRandRange(.93f, 1.07f));
	if (Victim) Victim->Hurt(Stats.Damage);
	return true;
}

void ACallowayFighter::Hurt(float Damage)
{
	if (bDown || bRiding || Kind == ECallowayRole::Civilian) return;
	LastHurt = GetWorld()->GetTimeSeconds(); CombatUntil = LastHurt + 4.f; Health = FMath::Max(0.f, Health - Damage);
	if (Health > 0.f) return;
	bDown = true; GetCharacterMovement()->StopMovementImmediately();
	if (Kind == ECallowayRole::Enemy)
	{
		GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision); GetCharacterMovement()->DisableMovement();
		if (GetMesh()->GetPhysicsAsset()) { GetMesh()->SetCollisionProfileName(TEXT("Ragdoll")); GetMesh()->SetSimulatePhysics(true); GetMesh()->AddImpulse(-GetActorForwardVector() * 220.f, NAME_None, true); }
		SetLifeSpan(7.f);
	}
	else ReviveAt = LastHurt + 7.f; // Bodyguards sterben nie, sie gehen in die Knie und kommen wieder hoch.
	if (Kind == ECallowayRole::Guard) Crouch();
}
void ACallowayFighter::Revive() { bDown = false; Health = Stats.Health; UnCrouch(); }

void ACallowayFighter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Now = GetWorld()->GetTimeSeconds();
	if (!bDressed && GetGameTimeSinceCreation() > .15f) Dress();
	if (FlashOff > 0.f && Now > FlashOff) { FlashOff = 0.f; Tracer->SetVisibility(false); Flash->SetVisibility(false); }
	const bool bArmed = Now < CombatUntil && !bDown && Kind != ECallowayRole::Civilian;
	Gun->SetVisibility(bArmed);
	if (bArmed)
	{
		static const FName Hand(TEXT("hand_r"));
		const FVector At = GetMesh()->DoesSocketExist(Hand) ? GetMesh()->GetSocketLocation(Hand) : GetActorLocation() + GetActorForwardVector() * 45.f + FVector(0, 0, 35);
		Gun->SetWorldLocationAndRotation(At + GetActorForwardVector() * 12.f, (AimPoint - At).Rotation());
	}
	if (bDown) { if (Kind == ECallowayRole::Guard && Now > ReviveAt) Revive(); return; }
	if (Kind != ECallowayRole::Enemy && Now - LastHurt > 4.f) Health = FMath::Min(Stats.Health, Health + Stats.Health * .18f * DeltaSeconds);
	if (bRiding) return;
	if (Kind == ECallowayRole::Guard || Kind == ECallowayRole::Enemy || bWalks) Think(DeltaSeconds);
}

void ACallowayFighter::Think(float DeltaSeconds)
{
	const FVector Me = GetActorLocation(); const float Now = GetWorld()->GetTimeSeconds();
	ACallowayFighter* T = Target.Get();
	UCharacterMovementComponent* Move = GetCharacterMovement();
	if (Now > StrafeFlip) { StrafeFlip = Now + FMath::FRandRange(1.2f, 3.f); StrafeSide = FMath::RandBool() ? 1.f : -1.f; }
	if (T && !T->bDown)
	{
		const FVector To = T->GetActorLocation() - Me; const float Dist = To.Size2D(); const FVector Dir = To.GetSafeNormal2D();
		Move->bOrientRotationToMovement = false; SetActorRotation(FMath::RInterpTo(GetActorRotation(), Dir.Rotation(), DeltaSeconds, 9.f));
		Move->MaxWalkSpeed = Dist > 1300.f ? 520.f : 210.f;
		FVector Wish = FVector::CrossProduct(FVector::UpVector, Dir) * StrafeSide * .7f;
		if (Dist > 1000.f) Wish += Dir; else if (Dist < 480.f) Wish -= Dir;
		AddMovementInput(Wish.GetSafeNormal());
		if (Dist < 1900.f && Now >= NextShot)
		{
			FCollisionQueryParams Q; Q.AddIgnoredActor(this); FHitResult Hit;
			const bool bBlocked = GetWorld()->LineTraceSingleByObjectType(Hit, Me + FVector(0, 0, 50), T->GetActorLocation() + FVector(0, 0, 40), FCollisionObjectQueryParams(ECC_WorldStatic), Q);
			const bool bHit = FMath::FRand() < (Kind == ECallowayRole::Enemy ? .35f : .5f);
			if (!bBlocked) Shoot(T->GetActorLocation() + (bHit ? FVector(0, 0, 30) : FVector(FMath::FRandRange(-90.f, 90.f), FMath::FRandRange(-90.f, 90.f), 95)), bHit ? T : nullptr);
			if (Kind == ECallowayRole::Enemy) NextShot += FMath::FRandRange(0.f, .5f);
		}
		return;
	}
	Move->bOrientRotationToMovement = true;
	if (bWalks) { Move->MaxWalkSpeed = bPanic ? 560.f : 150.f; AddMovementInput((FollowTarget - Me).GetSafeNormal2D()); return; }
	if (Kind == ECallowayRole::Guard)
	{
		const float Dist = FVector::Dist2D(Me, FollowTarget);
		if (Dist > 3500.f) { TeleportTo(FollowTarget + FVector(0, 0, 100), GetActorRotation()); return; }
		Move->MaxWalkSpeed = Dist > 420.f ? 720.f : 430.f;
		if (Dist > 130.f) AddMovementInput((FollowTarget - Me).GetSafeNormal2D());
	}
}
