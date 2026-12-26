#include "CallowayFighter.h"
#include "AIController.h"
#include "CallowayInstance.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "ReferenceSkeleton.h"
#include "Components/PointLightComponent.h"
#include "Components/PoseableMeshComponent.h"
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

namespace
{
	using FTurn = calloway::griff::Q; using FPoint3 = calloway::griff::V; using calloway::griff::Um;
	FPoint3 In(const FVector& P) { return {P.X, P.Y, P.Z}; }
	FVector Out(const FPoint3& P) { return FVector(P.X, P.Y, P.Z); }
	FTurn In(const FQuat& R) { return {R.X, R.Y, R.Z, R.W}; }
	FQuat Out(const FTurn& R) { return FQuat(R.X, R.Y, R.Z, R.W); }
	/** Figuren aus Tools/menschen_bauen.py. Der Hut sitzt vom Kopfknochen aus vor und ueber dem Kopf (cm), dazu Laenge und Breite. Die Werte misst das Werkzeug. */
	struct FFigure { const TCHAR* Name; float Front, Up, Long, Wide; };
	const FFigure Figures[] = {
		{TEXT("Lucian"), 1.10f, 7.60f, 1.051f, .938f}, {TEXT("Leib1"), 1.14f, 9.07f, 1.149f, 1.020f}, {TEXT("Leib2"), 1.35f, 8.27f, 1.126f, 1.009f}, {TEXT("LeibF"), .80f, 7.43f, 1.005f, .974f},
		{TEXT("Gang1"), .91f, 7.45f, 1.046f, .907f}, {TEXT("Gang2"), .99f, 6.82f, 1.038f, .940f}, {TEXT("Gang3"), -.27f, 7.88f, 1.043f, .908f},
		{TEXT("Mann1"), 1.06f, 7.35f, 1.018f, .911f}, {TEXT("Mann2"), .66f, 8.06f, 1.046f, .959f}, {TEXT("Mann3"), .93f, 7.04f, 1.022f, .971f}, {TEXT("Mann4"), -.06f, 7.45f, 1.033f, .893f},
		{TEXT("Frau1"), .60f, 6.71f, .952f, .932f}, {TEXT("Frau2"), .05f, 7.87f, .966f, .890f}, {TEXT("Frau3"), .41f, 7.00f, .954f, .887f}, {TEXT("Frau4"), .81f, 6.82f, .992f, .948f}, {TEXT("Frau5"), .24f, 7.73f, .947f, .879f}};
	constexpr int32 FirstGang = 4, FirstMan = 7, FirstWoman = 11, FigureCount = 16;
	constexpr float PunchTime = .62f;
	const TCHAR* const GunNames[] = {TEXT("SM_Waffe_Pistole"), TEXT("SM_Waffe_Revolver"), TEXT("SM_Waffe_Flinte"), TEXT("SM_Waffe_Karabiner"), TEXT("SM_Waffe_Trommel"), TEXT("SM_Waffe_Fluester")};
	/** Skelett als Liste fuer den Spielkern, Lage im Raum der ganzen Figur. */
	std::vector<calloway::figur::FKnochen> BonesOf(const FReferenceSkeleton& S, TArray<FVector>* Scale)
	{
		std::vector<calloway::figur::FKnochen> R; TArray<FTransform> All; const TArray<FTransform>& Local = S.GetRefBonePose();
		for (int32 I = 0; I < S.GetNum(); ++I)
		{
			const int32 Up = S.GetParentIndex(I); All.Add(Up < 0 ? Local[I] : Local[I] * All[Up]);
			R.push_back({std::string(TCHAR_TO_UTF8(*S.GetBoneName(I).ToString())), Up, In(All[I].GetLocation()), In(All[I].GetRotation())}); if (Scale) Scale->Add(All[I].GetScale3D());
		}
		return R;
	}
	/** Baut Lage und Drehung aus einer Vorn- und einer Oben-Achse. */
	FTransform Placed(const FPoint3& At, const FPoint3& Front, const FPoint3& Up) { return FTransform(FRotationMatrix::MakeFromXZ(Out(Front), Out(Up)).ToQuat(), Out(At)); }
}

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
	Brim = Part(TEXT("Krempe")); Crown = Part(TEXT("Hut")); Gun = Part(TEXT("Waffe")); Tracer = Part(TEXT("Spur")); ShoeL = Part(TEXT("SchuhLinks")); ShoeR = Part(TEXT("SchuhRechts"));
	Tracer->SetUsingAbsoluteLocation(true); Tracer->SetUsingAbsoluteRotation(true); Tracer->SetUsingAbsoluteScale(true);
	Flash = CreateDefaultSubobject<UPointLightComponent>(TEXT("Blitz"));
	Flash->SetupAttachment(RootComponent); Flash->SetRelativeLocation(FVector(85, 20, 48)); Flash->SetVisibility(false);
	Flash->LightColor = FColor(255, 190, 110); Flash->Intensity = 9000.f; Flash->AttenuationRadius = 900.f; Flash->CastShadows = false;
	Body = CreateDefaultSubobject<UPoseableMeshComponent>(TEXT("Figur"));
	Body->SetupAttachment(GetMesh()); Body->SetCollisionProfileName(TEXT("NoCollision")); Body->SetVisibility(false); Body->SetCanEverAffectNavigation(false);
	for (TObjectPtr<UStaticMeshComponent>* C : {&Headgear, &Handset, &Chair})
	{
		*C = CreateDefaultSubobject<UStaticMeshComponent>(C == &Headgear ? TEXT("Kopfbedeckung") : C == &Handset ? TEXT("Telefon") : TEXT("Stuhl")); (*C)->SetupAttachment(Body); (*C)->SetCollisionProfileName(TEXT("NoCollision")); (*C)->SetVisibility(false);
	}
	// Schwacher Schein des Bildschirms auf Gesicht und Hand
	ScreenGlow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Bildschirmlicht"));
	ScreenGlow->SetupAttachment(Body); ScreenGlow->SetVisibility(false); ScreenGlow->IntensityUnits = ELightUnits::Candelas; ScreenGlow->Intensity = .16f; ScreenGlow->LightColor = FColor(165, 195, 255); ScreenGlow->AttenuationRadius = 110.f; ScreenGlow->CastShadows = false;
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
		if (USkeletalMesh* Doll = LoadObject<USkeletalMesh>(nullptr, *Object)) { GetMesh()->SetSkeletalMesh(Doll); break; }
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
	// Zuerst die eigenen, angezogenen Figuren. MetaHumans gibt es bisher nur in T-Shirt und kurzer Hose, sie springen ein, wenn die eigenen fehlen.
	bFigure = WearFigure(PickFigure(Kind, InName, bWoman));
	if (bFigure)
	{
		Gun->AttachToComponent(Body, FAttachmentTransformRules::KeepRelativeTransform); SetGun(0);
		Tint(Tracer, TEXT("Cube"), FLinearColor(1.f, .7f, .3f), TEXT("M_LampeWarm")); Tracer->SetVisibility(false);
		if (bHat) WearHat(bWoman ? 1 : FMath::FRand() < .72f || Kind == ECallowayRole::Boss ? 0 : 1, FLinearColor(.013f, .012f, .012f));
		return;
	}
	bMetaHuman = WearMetaHuman(Kind == ECallowayRole::Boss ? TEXT("Lucian Calloway") : InName);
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
	// Koerper und Kleidung uebernehmen die Pose des unsichtbaren Bewegungsskeletts, das Gesicht holt sie sich vom Koerper.
	TArray<USkeletalMeshComponent*> Parts; MetaHuman->GetComponents(Parts);
	for (USkeletalMeshComponent* C : Parts) if (!C->GetName().Contains(TEXT("Face"))) C->SetLeaderPoseComponent(GetMesh());
	GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	GetMesh()->SetVisibility(false, false);
	return true;
}
int32 ACallowayFighter::PickFigure(ECallowayRole InPart, const FString& InName, bool bWoman)
{
	struct FCast { const TCHAR* Name; const TCHAR* Figure; };
	static const FCast Cast0[] = {{TEXT("Isaak Brandt"), TEXT("Leib1")}, {TEXT("Mara Voss"), TEXT("Frau4")}, {TEXT("Noor Adler"), TEXT("LeibF")}, {TEXT("Helene Falk"), TEXT("Frau2")}, {TEXT("Vivienne Morel"), TEXT("Frau3")}, {TEXT("Rocco Krahl"), TEXT("Gang3")}, {TEXT("Viktor Saal"), TEXT("Mann2")},
		{TEXT("Jonas Voss"), TEXT("Mann1")}, {TEXT("Elias Thorn"), TEXT("Mann3")}, {TEXT("Tilda Rahn"), TEXT("LeibF")}, {TEXT("Yara Demir"), TEXT("Frau5")}, {TEXT("Lotte Prinz"), TEXT("Frau1")}, {TEXT("Ada Stern"), TEXT("Frau2")}};
	for (const FCast& C : Cast0) if (InName == C.Name) for (int32 I = 0; I < FigureCount; ++I) if (FString(Figures[I].Name) == C.Figure) return I;
	for (int32 I = 0; I < FigureCount; ++I) if (InName == Figures[I].Name) return I;
	uint32 Sum = 7; for (const TCHAR C : InName) Sum = Sum * 31u + static_cast<uint32>(C); // Wer einen Namen hat, sieht immer gleich aus
	switch (InPart)
	{
	case ECallowayRole::Boss: return 0;
	case ECallowayRole::Guard: return bWoman ? 3 : 1 + static_cast<int32>(Sum % 2u);
	case ECallowayRole::Enemy: { static int32 Turn = 0; return FirstGang + Turn++ % (FirstMan - FirstGang); } // der Reihe nach, damit nicht dreimal derselbe dasteht
	default: break;
	}
	const bool bAny = InName.StartsWith(TEXT("Passant")); const int32 First = bWoman ? FirstWoman : FirstMan, Many = bWoman ? FigureCount - FirstWoman : FirstWoman - FirstMan;
	return First + (bAny ? FMath::RandRange(0, Many - 1) : static_cast<int32>(Sum % static_cast<uint32>(Many)));
}
bool ACallowayFighter::WearFigure(int32 Index)
{
	const FFigure& F = Figures[Index]; USkeletalMesh* Dressed = UCallowayInstance::Figure(FString(TEXT("SK_")) + F.Name); const USkeletalMesh* Doll = GetMesh()->GetSkeletalMeshAsset();
	if (!Dressed || !Doll) return false;
	if (!Dressed->GetSkeleton()) { UE_LOG(LogTemp, Error, TEXT("Calloway: %s hat kein Skelett, bitte Einrichten.bat starten"), Figures[Index].Name); return false; }
	BoneScale.Reset(); const std::vector<calloway::figur::FKnochen> Own = BonesOf(Dressed->GetRefSkeleton(), &BoneScale), Source = BonesOf(Doll->GetRefSkeleton(), nullptr);
	if (!Rig.Baue(Source, Own) || !Rig.Haltbar()) return false;
	Mimic.Baue(Rig); Seed = FMath::FRand(); HairBefore.Reset(); bHairHidden = false;
	SourceBones = static_cast<int32>(Source.size()); BoneHead = Rig.Knochen(calloway::griff::Kopf); FigureIndex = Index;
	Body->SetSkinnedAssetAndUpdate(Dressed); if (Body->BoneSpaceTransforms.Num() != static_cast<int32>(Own.size())) Body->BoneSpaceTransforms = Dressed->GetRefSkeleton().GetRefBonePose();
	if (UStaticMesh* M = UCallowayInstance::Model(TEXT("SM_Telefon"))) Handset->SetStaticMesh(M);
	// Die Figur setzt ihre Pose, nachdem dieser Akteur gerechnet hat, sonst hinkt sie ein Bild hinterher.
	Body->AddTickPrerequisiteActor(this); Body->SetVisibility(true); GetMesh()->SetVisibility(false, false);
	GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones; GetMesh()->SetForcedLOD(1); // sonst fehlen in der Ferne die Finger
	return true;
}
void ACallowayFighter::WearHat(int32 Shape, const FLinearColor& Color)
{
	static const TCHAR* const Names[] = {TEXT("SM_Hut_Fedora"), TEXT("SM_Hut_Melone"), TEXT("SM_Hut_Zylinder"), TEXT("SM_Hut_Stroh")};
	UStaticMesh* M = UCallowayInstance::Model(Names[FMath::Clamp(Shape, 0, 3)]); if (!M || !bFigure) return;
	Headgear->SetStaticMesh(M); Headgear->SetVisibility(true); HatShape = Shape;
	if (Shape != 3) if (const int32 Slot = Headgear->GetMaterialIndex(TEXT("Filz")); Slot >= 0) if (UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(UCallowayInstance::Material(TEXT("M_Filz")), this)) { D->SetVectorParameterValue(TEXT("Color"), Color); Headgear->SetMaterial(Slot, D); }
	// Was unter dem Hut liegt, verschwindet, damit nichts durchsticht
	ShowHair(false);
}
/** Unter dem Hut ist der Schopf unsichtbar. Nimmt die Figur den Hut ab, kommt er zurueck. */
void ACallowayFighter::ShowHair(bool bShow)
{
	if (!bFigure || bHairHidden == !bShow) return;
	bHairHidden = !bShow; int32 N = 0;
	for (const TCHAR* Name : {TEXT("Scheitel"), TEXT("Straehnen")})
	{
		const int32 Slot = Body->GetMaterialIndex(Name); if (HairBefore.Num() <= N) HairBefore.Add(Slot < 0 ? nullptr : Body->GetMaterial(Slot));
		if (Slot >= 0) { if (bShow) Body->SetMaterial(Slot, HairBefore[N]); else Body->SetMaterial(Slot, UCallowayInstance::Material(TEXT("M_Unsichtbar"))); }
		++N;
	}
}
void ACallowayFighter::Stage(bool bOn)
{
	bStage = bOn; if (bOn) return;
	Play.Ende(); Hush();
}
void ACallowayFighter::TakeSeat(bool bSitNow)
{
	UStaticMesh* M = bFigure ? UCallowayInstance::Model(TEXT("SM_Stuhl")) : nullptr; if (!M) return;
	Chair->SetStaticMesh(M); Chair->SetVisibility(true); if (bSitNow) Play.Platz();
}
void ACallowayFighter::CutScene()
{
	Play = calloway::szene::FSpiel(); Chair->SetVisibility(false); Gun->SetVisibility(false); Hush();
}
float ACallowayFighter::Seated() const { return static_cast<float>(calloway::szene::Weich(Play.Sitz)); }
FVector ACallowayFighter::HeadPoint() const
{
	if (bFigure && !HeadAt.IsZero()) return Body->GetComponentTransform().TransformPosition(HeadAt); // wo der Kopf wirklich ist
	const float S = Seated(); return GetActorLocation() + FVector(0, 0, 74.f - 37.f * S) - GetActorForwardVector() * (12.f * S);
}
void ACallowayFighter::Act(const std::string& Word)
{
	const bool bProp = Word.rfind("hut", 0) == 0 || Word.rfind("waffe", 0) == 0; if (bProp && (!bFigure || !Headgear->IsVisible())) return;
	if ((Word == "hut_waffe" || Word == "hut_zeigt") && Play.bSitz && GunForm > 0) { const int32 Was = GunForm; SetGun(0); GunBefore = Was; } // unter einen Hut passt nur eine Pistole
	Play.Tue(Word);
}
void ACallowayFighter::Talk(const std::string& VoiceId, const std::string& Text, float Seconds) { TalkLips = calloway::szene::Lippen(VoiceId); TalkText = Text; TalkFrom = GetWorld()->GetTimeSeconds(); TalkUntil = TalkFrom + Seconds; }
FVector ACallowayFighter::HatPoint() const { return Headgear->IsVisible() ? Headgear->GetComponentLocation() : GetActorLocation() + FVector(0, 0, 80); }
void ACallowayFighter::Dye(const FLinearColor& Color, float Strength)
{
	const int32 Slot = bFigure ? Body->GetMaterialIndex(TEXT("Stoff")) : -1; if (Slot < 0) return;
	if (UMaterialInstanceDynamic* M = Body->CreateDynamicMaterialInstance(Slot)) { M->SetVectorParameterValue(TEXT("Farbe"), Color); M->SetScalarParameterValue(TEXT("Stark"), Strength); }
}
/** Uebertraegt die Bewegung des unsichtbaren Skeletts auf die Figur und legt Telefon, Waffe, Schlag oder Gruss darueber. */
void ACallowayFighter::Pose(float DeltaSeconds)
{
	if (!bFigure || bRiding) return;
	const float Now = GetWorld()->GetTimeSeconds(), Pace = static_cast<float>(GetVelocity().Size2D());
	const bool bFree = !bDown && !bLies && Now >= CombatUntil && Now - PunchAt > PunchTime;
	const auto Ease = [DeltaSeconds](float& What, float To, float Seconds) { What = FMath::FInterpConstantTo(What, To, DeltaSeconds, 1.f / Seconds); return What * What * (3.f - 2.f * What); };
	const float Hold = Ease(PhoneHold, bFree && Pace < 480.f && Phone != ECallowayPhone::Away ? 1.f : 0.f, .42f), Ear = Ease(PhoneEar, Phone == ECallowayPhone::Ear ? 1.f : 0.f, .55f);
	const float Raise = Ease(GunHold, !bDown && !bLies && Now < CombatUntil && Kind != ECallowayRole::Civilian ? 1.f : 0.f, .22f), Guard = Ease(GuardHold, !bDown && !bLies && Now >= CombatUntil && Now - PunchAt < PunchTime + .9f ? 1.f : 0.f, Now - PunchAt < PunchTime ? .13f : .35f), Wave = Ease(WaveHold, bFree && Now < WaveUntil ? 1.f : 0.f, .35f);
	const float Planted = Ease(StandHold, Pace < 60.f && !GetCharacterMovement()->IsFalling() ? 1.f : 0.f, .20f); // nur im Stehen stellen sich die Beine mit auf
	const bool bTalking = Now < TalkUntil; const calloway::szene::FMund Mouth = !bTalking ? calloway::szene::FMund() : TalkLips ? calloway::szene::MundAus(TalkLips, Now - TalkFrom) : calloway::szene::MundAusText(TalkText, Now - TalkFrom, FMath::Max(.3f, TalkUntil - TalkFrom - .35f));
	if (Raise > .001f || bDown || bLies) { Play = calloway::szene::FSpiel(); } else Play.Weiter(DeltaSeconds, Mouth.Offen);
	if (GunBefore >= 0 && Play.Zug <= 0. && !Play.bWaffe) { const int32 Back = GunBefore; GunBefore = -1; SetGun(Back); }
	const bool bActing = Raise <= .001f && !bDown && !bLies && (bStage || !Play.Ruhig());
	Handset->SetVisibility(PhoneHold > .12f); ScreenGlow->SetVisibility(PhoneHold > .5f && PhoneEar < .6f); if (!bActing || Play.Zug <= 0.) Gun->SetVisibility(GunHold > .25f);
	if (Headgear->IsVisible()) ShowHair(Play.Barhaupt());
	// In der Ferne reicht jede dritte Pose
	const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0); const bool bFar = Cam && FVector::Dist2D(Cam->GetCameraLocation(), GetActorLocation()) > 6000.0;
	if (bFar && ++SkipPose % 3) return;
	const TArray<FTransform>& P = GetMesh()->GetComponentSpaceTransforms(); if (P.Num() != SourceBones) return;
	Rig.Rechne([&P](int I) { return In(P[I].GetLocation()); }, [&P](int I) { return In(P[I].GetRotation()); }, !bLies && !GetMesh()->IsSimulatingPhysics());
	const FTransform Space = GetMesh()->GetComponentTransform();
	if (!bLies && !bDown) calloway::griff::Ruhestand(Rig, Planted);
	const float Sore = Ease(HurtHold, bFree && !bActing && Now < HurtUntil ? 1.f : 0.f, .7f) * (1.f - Raise) * (1.f - Guard) * (1.f - Hold) * (1.f - Wave);
	if (Sore > .001f) calloway::griff::Verletzt(Rig, Sore, Now); // schont den Arm, bis er sich erholt hat
	if (Raise > .001f)
	{
		const FPoint3 Way = calloway::griff::Eins(In(Space.InverseTransformVectorNoScale(AimPoint - Body->GetComponentLocation() - FVector(0, 0, 140))));
		const calloway::griff::Waffe W = calloway::griff::Ziele(Rig, Raise, Way, GunForm, Planted); Gun->SetRelativeTransform(Placed(W.Ort, W.Vorn, W.Oben));
	}
	else if (Hold > .001f)
	{
		const calloway::griff::Telefon T = calloway::griff::Greife(Rig, Hold, Ear); Handset->SetRelativeTransform(Placed(T.Mitte, T.Schirm, T.Oben)); ScreenGlow->SetRelativeLocation(Out(T.Mitte + T.Schirm * 7.));
	}
	else if (Wave > .001f) calloway::griff::Winke(Rig, Wave, Now);
	if (Guard > .001f && Raise <= .001f) calloway::griff::Schlage(Rig, Guard, FMath::Min(1.f, (Now - PunchAt) / PunchTime), bPunchRight, Planted, Now, PunchReach);
	calloway::szene::FAuftritt Scene;
	if (bActing)
	{
		calloway::szene::FHutsitz Sits; Sits.Ort = {0, Figures[FigureIndex].Front, Figures[FigureIndex].Up}; Scene = calloway::szene::Spiele(Rig, Play, Sits, Now, Seed);
		if (Play.Zug > 0.) { Gun->SetVisibility(Scene.bWaffeDa); if (Scene.bWaffeDa) Gun->SetRelativeTransform(Placed(Scene.Pistole.Ort, Scene.Pistole.Vorn, Scene.Pistole.Oben)); }
		if (Chair->IsVisible()) Chair->SetRelativeTransform(Placed({0, Scene.Stuhl, 0}, {0, 1, 0}, {0, 0, 1}));
	}
	if (!bLies && !bDown && Now - FlinchAt < .9f) calloway::griff::Getroffen(Rig, Now - FlinchAt, FlinchForce, FlinchSide, Planted);
	// Gesicht: nur in der Naehe, von weitem sieht es niemand
	if (!bFar && !bLies && Mimic.Da() && Cam && FVector::Dist(Cam->GetCameraLocation(), GetActorLocation()) < 1600.0)
	{
		calloway::szene::FGesicht Face; Face.Mund = Mouth; Face.Laune = Play.Laune; Face.Lidschlag = bDown ? 1. : calloway::szene::Blinzeln(Now, Seed); const FPoint3 Eyes = calloway::szene::Augenspiel(Now, Seed); Face.BlickX = Eyes.X; Face.BlickY = Eyes.Y - .22 * Hold * (1.f - Ear);
		Mimic.Lege(Rig, Face);
	}
	const std::vector<calloway::figur::FKnochen>& Rest = Rig.Grund(); TArray<FTransform>& To = Body->BoneSpaceTransforms; TArray<FTransform> All; All.Reserve(To.Num());
	const float Up01 = Now - UpSince; const bool bBlend = Up01 < 1.1f && GetUpFrom.Num() == To.Num(); const float Mix01 = FMath::Clamp(Up01 / 1.1f, 0.f, 1.f), Mix = Mix01 * Mix01 * (3.f - 2.f * Mix01);
	for (int32 I = 0; I < To.Num(); ++I)
	{
		const size_t N = static_cast<size_t>(I); All.Add(FTransform(Out(Rig.Drehs[N]), Out(Rig.Orte[N]), BoneScale[I]));
		const int32 E = Rest[N].Eltern; const FTransform Local = E < 0 ? All[I] : All[I].GetRelativeTransform(All[E]);
		if (bBlend) To[I].Blend(GetUpFrom[I], Local, Mix); else To[I] = Local;
	}
	if (BoneHead >= 0) { const FVector Eyes = All[BoneHead].GetLocation() + FVector(0, 0, 4); HeadAt = HeadAt.IsZero() || FVector::Dist(HeadAt, Eyes) > 25.f ? Eyes : FMath::Lerp(HeadAt, Eyes, FMath::Clamp(DeltaSeconds * 3.f, 0.f, 1.f)); }
	Body->SetBoneTransformByName(Body->GetBoneName(0), FTransform(To[0]), EBoneSpaces::ComponentSpace); // meldet die neue Pose an
	if (Headgear->IsVisible() && bActing && (Play.Hut > 0. || Play.Sitz > 0.))
	{
		const FFigure& F = Figures[FigureIndex]; Headgear->SetRelativeTransform(FTransform(Out(Scene.Hut.Lage * Um({0, 0, 1}, UE_PI * .5f)), Out(Scene.Hut.Ort), FVector(F.Long, F.Wide, (F.Long + F.Wide) * .5f)));
	}
	else if (Headgear->IsVisible())
	{
		const FFigure& F = Figures[FigureIndex]; const size_t N = static_cast<size_t>(BoneHead); FTransform Head = All[BoneHead];
		if (bBlend) { Head = To[BoneHead]; for (int32 E = Rest[N].Eltern; E >= 0; E = Rest[static_cast<size_t>(E)].Eltern) Head = Head * To[E]; }
		const FTurn Turn = In(Head.GetRotation()) * calloway::griff::Zurueck(Rest[N].Dreh); const FPoint3 At = In(Head.GetLocation()) + calloway::griff::Dreh(Turn, {0, F.Front, F.Up});
		Headgear->SetRelativeTransform(FTransform(Out(Turn * Um({0, 0, 1}, UE_PI * .5f) * Um({1, 0, 0}, -.05) * Um({0, 1, 0}, -.13)), Out(At), FVector(F.Long, F.Wide, (F.Long + F.Wide) * .5f)));
	}
}

void ACallowayFighter::Flinch(float Force, float Side) { FlinchAt = GetWorld()->GetTimeSeconds(); FlinchForce = Force; FlinchSide = Side; }
bool ACallowayFighter::Punch(float Reach)
{
	const float Now = GetWorld()->GetTimeSeconds(); if (bDown || bLies || bRiding || Now - PunchAt < PunchTime * .82f) return false;
	PunchAt = Now; PunchReach = Reach; bPunchRight = !bPunchRight; bPunchOpen = true; CombatUntil = FMath::Min(CombatUntil, Now); return true;
}
bool ACallowayFighter::FistLands()
{
	if (!bPunchOpen || GetWorld()->GetTimeSeconds() - PunchAt < PunchTime * .36f) return false;
	bPunchOpen = false; return true;
}
void ACallowayFighter::KnockDown(const FVector& Way)
{
	if (bDown || bLies || bRiding) return;
	const float Now = GetWorld()->GetTimeSeconds(); GetCharacterMovement()->StopMovementImmediately(); bPanic = true; bTalksWalking = false; FearUntil = Now + 12.f; Phone = ECallowayPhone::Away; WaveUntil = HoldUntil = 0.f;
	if (!GetMesh()->GetPhysicsAsset()) { LaunchCharacter(Way * 260.f + FVector(0, 0, 120), true, true); return; }
	bLies = true; UpAt = Now + FMath::FRandRange(2.6f, 3.8f); GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision); GetCharacterMovement()->DisableMovement();
	GetMesh()->SetCollisionProfileName(TEXT("Ragdoll")); GetMesh()->SetSimulatePhysics(true); GetMesh()->AddImpulse(Way * 260.f + FVector(0, 0, 60), TEXT("spine_03"), true);
}
/** Aus dem Liegen weich in die normale Bewegung zurueck. */
void ACallowayFighter::StandUp()
{
	const FVector Hip = GetMesh()->GetSocketLocation(TEXT("pelvis")); GetUpFrom.Reset(); FTransform World; const int32 Bone = bFigure ? Body->GetBoneIndex(TEXT("pelvis")) : -1;
	if (bFigure) { for (const FTransform& T : Body->BoneSpaceTransforms) GetUpFrom.Add(T); if (Bone >= 0) World = Body->GetSocketTransform(TEXT("pelvis")); }
	GetMesh()->SetSimulatePhysics(false); GetMesh()->SetCollisionProfileName(TEXT("CharacterMesh"));
	SetActorLocation(FVector(Hip.X, Hip.Y, FMath::Max(Hip.Z, 0.0) + 100.0)); GetMesh()->AttachToComponent(GetCapsuleComponent(), FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	GetMesh()->SetRelativeLocationAndRotation(FVector(0, 0, -92), FRotator(0, -90, 0)); GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics); GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	if (Bone >= 0) { const int32 Up = Rig.Grund()[static_cast<size_t>(Bone)].Eltern; FTransform Root; for (int32 E = Up; E >= 0; E = Rig.Grund()[static_cast<size_t>(E)].Eltern) Root = Root * Body->BoneSpaceTransforms[E]; GetUpFrom[Bone] = World.GetRelativeTransform(Root * Body->GetComponentTransform()); }
	bLies = false; UpSince = GetWorld()->GetTimeSeconds(); HoldUntil = UpSince + 1.f; HurtUntil = UpSince + 14.f;
}
void ACallowayFighter::Greet(const FVector& To, float Seconds, bool bWave) { const float Now = GetWorld()->GetTimeSeconds(); GreetPoint = To; HoldUntil = Now + Seconds; if (bWave) WaveUntil = Now + Seconds - .4f; }
void ACallowayFighter::AimAt(const FVector& Point) { if (bDown || bRiding) return; AimPoint = Point; CombatUntil = FMath::Max(CombatUntil, static_cast<float>(GetWorld()->GetTimeSeconds()) + .35f); }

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
	if (bFigure) { bDressed = true; return; }
	// Einmal nach der ersten Pose: den Hut aufrecht setzen und dann fest am Kopfknochen befestigen.
	static const FName Bone(TEXT("head"));
	const bool bBone = GetMesh()->DoesSocketExist(Bone);
	const FVector At = bBone ? GetMesh()->GetSocketLocation(Bone) : GetActorLocation() + FVector(0, 0, 72);
	const FVector F = GetActorForwardVector(); const FRotator Rot = GetActorRotation();
	const auto Put = [&](UStaticMeshComponent* C, const FVector& Offset, const FVector& Scale, float Pitch)
	{
		C->SetWorldLocationAndRotation(At + F * Offset.X + FVector(0, 0, Offset.Z), Rot + FRotator(Pitch, 0, 0)); C->SetWorldScale3D(Scale);
		if (bBone) C->AttachToComponent(GetMesh(), FAttachmentTransformRules::KeepWorldTransform, Bone);
	};
	const float Tall = HatShape == 2 ? .26f : HatShape == 3 ? .08f : HatShape == 1 ? .13f : .10f, Wide = HatShape == 3 ? 1.15f : HatShape == 1 ? .82f : HatShape == 2 ? .85f : 1.f;
	Put(Brim, FVector(2.f, 0, 13.f), FVector(.40f * Wide, .35f * Wide, .008f), -5); Put(Crown, FVector(1.f, 0, 12.5f + Tall * 50.f), FVector(.245f, .205f, Tall), -5);
	for (UStaticMeshComponent* C : {ShoeL.Get(), ShoeR.Get()})
	{
		const FName Foot(C == ShoeL.Get() ? TEXT("foot_l") : TEXT("foot_r")); if (!GetMesh()->DoesSocketExist(Foot)) { C->SetVisibility(false); continue; }
		const FVector P = GetMesh()->GetSocketLocation(Foot); C->SetWorldLocationAndRotation(P + F * 7.f - FVector(0, 0, 5), Rot); C->SetWorldScale3D(FVector(.31f, .115f, .11f)); C->AttachToComponent(GetMesh(), FAttachmentTransformRules::KeepWorldTransform, Foot);
	}
	bDressed = true;
}

void ACallowayFighter::SetStats(const calloway::FFighterStats& Fresh) { const float Part01 = Health / FMath::Max(1.f, Stats.Health); Stats = Fresh; Health = Fresh.Health * Part01; }

void ACallowayFighter::SetGun(int32 Form)
{
	if (bFigure)
	{
		const int32 Want = FMath::Clamp(Form, 0, 5); if (GunBefore >= 0) { GunBefore = Want; return; }
		if (bGunReady && Want == GunForm) return;
		if (UStaticMesh* M = UCallowayInstance::Model(GunNames[Want])) { Gun->SetStaticMesh(M); Gun->SetRelativeScale3D(FVector(1.)); }
		GunForm = Want; bGunReady = true; return;
	}
	if (GunForm == Form) return;
	static const FVector Sizes[] = {FVector(.22f, .035f, .055f), FVector(.26f, .04f, .06f), FVector(.78f, .06f, .055f), FVector(.95f, .04f, .06f), FVector(.62f, .06f, .1f), FVector(.36f, .035f, .05f)};
	GunForm = FMath::Clamp(Form, 0, 5); Gun->SetWorldScale3D(Sizes[GunForm]);
}
void ACallowayFighter::SetOutfit(const FLinearColor& Suit, const FLinearColor& Hat, int32 Shape, bool bShoes, const FLinearColor& Shoes)
{
	if (bFigure)
	{
		// Etwas heller als im Laden, sonst verschwindet der Anzug nachts im Schwarz
		Dye(Suit * 1.5f + FLinearColor(.008f, .008f, .009f, 0.f), 1.f); WearHat(Shape, Hat * 1.4f + FLinearColor(.004f, .004f, .004f, 0.f));
		if (const int32 Slot = Body->GetMaterialIndex(TEXT("Schuhe")); Slot >= 0) if (UMaterialInstanceDynamic* M = Body->CreateDynamicMaterialInstance(Slot)) { M->SetVectorParameterValue(TEXT("Farbe"), bShoes ? Shoes : FLinearColor(.014f, .011f, .010f)); M->SetScalarParameterValue(TEXT("Stark"), 1.f); }
		return;
	}
	if (!bMetaHuman) for (int32 I = 0; I < GetMesh()->GetNumMaterials(); ++I) if (UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(UCallowayInstance::Material(TEXT("M_Stoff")), this)) { M->SetVectorParameterValue(TEXT("Color"), Suit); GetMesh()->SetMaterial(I, M); }
	Tint(Brim, TEXT("Cylinder"), Hat, TEXT("M_Stoff")); Tint(Crown, Shape == 1 ? TEXT("Sphere") : TEXT("Cylinder"), Hat, TEXT("M_Stoff"));
	Tint(ShoeL, TEXT("Sphere"), Shoes, TEXT("M_Wagenlack")); Tint(ShoeR, TEXT("Sphere"), Shoes, TEXT("M_Wagenlack")); ShoeL->SetVisibility(bShoes); ShoeR->SetVisibility(bShoes);
	HatShape = Shape; bDressed = false; // beim naechsten Bild neu aufsetzen
}

bool ACallowayFighter::Shoot(const FVector& Aim, ACallowayFighter* Victim)
{
	const float Now = GetWorld()->GetTimeSeconds();
	if (bDown || bRiding || bLies || Now < NextShot) return false;
	NextShot = (Now - NextShot < .1f ? NextShot : Now) + Stats.Interval; FlashOff = Now + .05f; CombatUntil = Now + 4.f; AimPoint = Aim;
	const FVector From = GetActorLocation() + GetActorForwardVector() * 70.f + FVector(0, 0, 45), Way = Aim - From;
	Tracer->SetWorldLocationAndRotation(From + Way * .5f, Way.Rotation()); Tracer->SetWorldScale3D(FVector(Way.Size() / 100.f, .012f, .012f));
	Tracer->SetVisibility(true); Flash->SetVisibility(GunForm != 5);
	UCallowayInstance::SoundAt(this, GunForm == 5 ? TEXT("Plopp") : GunForm == 2 || GunForm == 3 ? TEXT("Flinte") : TEXT("Schuss"), From, Kind == ECallowayRole::Boss ? .9f : .7f, GunForm == 5 ? 3000.f : 16000.f, FMath::FRandRange(.94f, 1.06f));
	if (Victim) Victim->Hurt(Stats.Damage);
	return true;
}

void ACallowayFighter::Hurt(float Damage)
{
	if (bDown || bRiding || Kind == ECallowayRole::Civilian) return;
	LastHurt = GetWorld()->GetTimeSeconds(); if (LastHurt - FlinchAt > .25f) Flinch(Damage > 0.f ? .55f : 0.f, FMath::RandBool() ? 1.f : -1.f); CombatUntil = LastHurt + 4.f; Health = FMath::Max(0.f, Health - Damage); if (Health < Stats.Health * .5f) HurtUntil = LastHurt + 12.f;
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
void ACallowayFighter::Revive(bool bSore) { if (bLies) StandUp(); bDown = false; Health = Stats.Health; UnCrouch(); HurtUntil = bSore ? GetWorld()->GetTimeSeconds() + 12.f : -9.f; }

void ACallowayFighter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Now = GetWorld()->GetTimeSeconds();
	if (!bDressed && GetGameTimeSinceCreation() > .15f) Dress();
	if (FlashOff > 0.f && Now > FlashOff) { FlashOff = 0.f; Tracer->SetVisibility(false); Flash->SetVisibility(false); }
	if (bLies && Now > UpAt) StandUp();
	Pose(DeltaSeconds);
	const bool bArmed = Now < CombatUntil && !bDown && Kind != ECallowayRole::Civilian;
	if (!bFigure) Gun->SetVisibility(bArmed);
	if (bArmed && !bFigure)
	{
		static const FName Hand(TEXT("hand_r"));
		const FVector At = GetMesh()->DoesSocketExist(Hand) ? GetMesh()->GetSocketLocation(Hand) : GetActorLocation() + GetActorForwardVector() * 45.f + FVector(0, 0, 35);
		Gun->SetWorldLocationAndRotation(At + GetActorForwardVector() * 12.f, (AimPoint - At).Rotation());
	}
	if (bDown) { if (Kind == ECallowayRole::Guard && Now > ReviveAt) Revive(true); return; }
	if (Kind != ECallowayRole::Enemy && Now - LastHurt > 4.f) Health = FMath::Min(Stats.Health, Health + Stats.Health * .18f * DeltaSeconds);
	if (bRiding || bLies) return;
	// Schritte auf nassem Pflaster: nach gelaufener Strecke, nie zweimal derselbe Klang hintereinander
	const float Pace = static_cast<float>(GetVelocity().Size2D()); Stride += Pace * DeltaSeconds;
	if (Pace > 60.f && Stride > (Pace > 500.f ? 135.f : 78.f))
	{
		Stride = 0.f; LastStep = 1 + (LastStep + FMath::RandRange(0, 4)) % 6;
		const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0);
		if (Cam && FVector::Dist2D(Cam->GetCameraLocation(), GetActorLocation()) < 1800.0) UCallowayInstance::SoundAt(this, FString::Printf(TEXT("Schritt%d"), LastStep), GetActorLocation() - FVector(0, 0, 85), Kind == ECallowayRole::Boss ? .55f : .4f, 1800.f, FMath::FRandRange(.92f, 1.06f));
	}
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
	if (bWalks && Now < HoldUntil)
	{
		Move->bOrientRotationToMovement = false; SetActorRotation(FMath::RInterpTo(GetActorRotation(), (GreetPoint - Me).GetSafeNormal2D().Rotation(), DeltaSeconds, 5.f));
		if (!bPanic || Now - UpSince < 1.2f) return; Move->bOrientRotationToMovement = true;
	}
	if (bWalks) { Move->MaxWalkSpeed = bPanic ? 560.f : WalkPace; AddMovementInput((FollowTarget - Me).GetSafeNormal2D()); return; }
	if (Kind == ECallowayRole::Guard)
	{
		const float Dist = FVector::Dist2D(Me, FollowTarget);
		if (Dist > 3500.f) { TeleportTo(FollowTarget + FVector(0, 0, 100), GetActorRotation()); return; }
		Move->MaxWalkSpeed = Dist > 420.f ? 720.f : 430.f;
		if (Dist > 130.f) AddMovementInput((FollowTarget - Me).GetSafeNormal2D());
	}
}
bool ACallowayFighter::IsWaiting() const { return GetWorld()->GetTimeSeconds() < HoldUntil; }
void ACallowayFighter::EndWaveIn(float Seconds) { WaveUntil = FMath::Min(WaveUntil, static_cast<float>(GetWorld()->GetTimeSeconds()) + Seconds); }
