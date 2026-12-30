#include "CallowayFighter.h"
#include "CallowayTakt.h"
#include "Core/CallowayUebergabe.h"
#include <algorithm>
#include <map>
#include <utility>
#include "CallowayCity.h"
#include "AIController.h"
#include "CallowayInstance.h"
#include "CallowayMode.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "ReferenceSkeleton.h"
#include "Components/PointLightComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "Sound/SoundBase.h"
#include "Engine/HitResult.h"
#include "Materials/MaterialInterface.h"
#include "CollisionQueryParams.h"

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
		{TEXT("Lucian"), 1.05f, 7.54f, 1.053f, 0.938f}, {TEXT("Leib1"), 0.84f, 9.83f, 1.162f, 1.018f}, {TEXT("Leib2"), 1.35f, 8.18f, 1.126f, 1.009f}, {TEXT("LeibF"), 0.80f, 7.43f, 1.005f, 0.974f},
		{TEXT("Gang1"), 0.91f, 7.42f, 1.046f, 0.880f}, {TEXT("Gang2"), 0.99f, 6.82f, 1.038f, 0.940f}, {TEXT("Gang3"), -0.12f, 7.88f, 1.027f, 0.904f},
		{TEXT("Mann1"), 1.06f, 7.26f, 1.018f, 0.922f}, {TEXT("Mann2"), 0.60f, 9.23f, 1.037f, 0.969f}, {TEXT("Mann3"), 0.94f, 6.94f, 1.023f, 1.022f}, {TEXT("Mann4"), -0.06f, 7.27f, 1.033f, 0.893f},
		{TEXT("Frau1"), 0.64f, 5.95f, 0.954f, 0.936f}, {TEXT("Frau2"), 0.07f, 8.29f, 0.964f, 0.928f}, {TEXT("Frau3"), 0.44f, 6.87f, 0.958f, 0.887f}, {TEXT("Frau4"), 0.81f, 6.82f, 0.992f, 0.948f}, {TEXT("Frau5"), 0.27f, 7.49f, 0.943f, 0.920f}};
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
	/** Vom Griff bis zur Muendung, gemessen an den Modellen. */
	constexpr float Barrel[] = {17.5f, 23.5f, 75.f, 71.f, 45.5f, 33.5f};
	/** Kurze Waffen gehen im Wagen. Am Steuer bleibt nur eine Hand, deshalb dort keine Maschinenpistole. */
	bool FitsInCar(int32 Form, bool bSteers) { return Form == 0 || Form == 1 || Form == 5 || (Form == 4 && !bSteers); }
	/** Der Platz im Raum der Figur: vorn +Y, links +X. */
	calloway::griff::FSitz SeatOf(const FCarPlace& P)
	{
		const auto To = [&P](const FVector& X) { return FPoint3{P.Hip.Y - X.Y, X.X - P.Hip.X, X.Z}; };
		calloway::griff::FSitz S; S.Huefte = To(P.Hip); S.Lenkrad = To(P.Wheel); S.Griff = To(P.Handle); S.Angel = To(P.Hinge); S.Kante = P.Sill; S.Dach = P.Roof; S.Boden = P.Floor; S.Kranz = P.Rim; S.Auf = FMath::DegreesToRadians(P.DoorAngle); S.Lehne = FMath::DegreesToRadians(P.Lean); S.Himmel = P.Ceiling; S.bLinks = P.Hip.Y < 0.0; S.bLenkt = P.bSteers; for (int32 I = 0; I < 7; ++I) S.Wand[I] = P.DoorWall[I]; return S;
	}
	/** Alle Flecken der Stadt zusammen. Der aelteste verschwindet zuerst. */
	TArray<TWeakObjectPtr<AStaticMeshActor>>& BloodSpots() { static TArray<TWeakObjectPtr<AStaticMeshActor>> All; return All; }
	constexpr int32 MaxSpots = 24, DropCount = 7;
	/** Baut Lage und Drehung aus einer Vorn- und einer Oben-Achse. */
	FTransform Placed(const FPoint3& At, const FPoint3& Front, const FPoint3& Up) { return FTransform(FRotationMatrix::MakeFromXZ(Out(Front), Out(Up)).ToQuat(), Out(At)); }
}

FTransform ACallowayFighter::BrollyAt() const { return Brolly ? Brolly->GetComponentTransform() : GetActorTransform(); }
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
	Move->MaxWalkSpeed = 430.f; Move->BrakingDecelerationWalking = 1800.f; Move->bRunPhysicsWithNoController = true; Move->JumpZVelocity = 420.f; Move->AirControl = .3f; Move->GetNavAgentPropertiesRef().bCanCrouch = true;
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
	// Jeder Name nur einmal: Ein doppelter bringt Unreal schon beim Start zum Absturz.
	struct FHeld { TObjectPtr<UStaticMeshComponent>* To; const TCHAR* Name; };
	const FHeld Held[] = {{&Headgear, TEXT("Kopfbedeckung")}, {&Handset, TEXT("Telefon")}, {&Chair, TEXT("Stuhl")}, {&Brolly, TEXT("Schirm")}, {&Load, TEXT("Last")}, {&LoadHalf, TEXT("LastHaelfte")}};
	for (const FHeld& H : Held) { UStaticMeshComponent* C = Part(H.Name); C->SetupAttachment(Body); *H.To = C; }
	MagNew = Part(TEXT("MagazinNeu")); MagOld = Part(TEXT("MagazinAlt")); MagNew->SetupAttachment(Body); MagOld->SetupAttachment(Body);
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

void ACallowayFighter::Enlist(const calloway::FFighterStats& InStats) { Kind = ECallowayRole::Guard; Frail = 0.f; bWalks = bPanic = bPistol = false; FearUntil = 0.f; Health = InStats.Health; SetStats(InStats); }
void ACallowayFighter::Setup(ECallowayRole InRole, const calloway::FFighterStats& InStats, const FLinearColor& Suit, bool bHat, bool bWoman, const FString& InName)
{
	Kind = InRole; Stats = InStats; Health = InStats.Health; DisplayName = InName; bWearsHat = bHat; VoiceKind = (bWoman ? 2 : 0) + FMath::RandRange(0, 1); VoicePitch = FMath::FRandRange(.93f, 1.07f);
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
	bFigure = WearFigure(PickFigure(Kind, InName, bWoman, InName.StartsWith(TEXT("Passant")) ? FacesNear(GetWorld(), GetActorLocation()) : std::vector<std::string>()));
	if (bFigure)
	{
		Gun->AttachToComponent(Body, FAttachmentTransformRules::KeepRelativeTransform); SetGun(0);
		Tint(Tracer, TEXT("Cube"), FLinearColor(1.f, .7f, .3f), TEXT("M_LampeWarm")); Tracer->SetVisibility(false);
		if (InName == TEXT("Der Archivar")) WearHat(4, FLinearColor(.42f, .36f, .27f));
		else if (bHat) WearHat(bWoman ? 1 : FMath::FRand() < .72f || Kind == ECallowayRole::Boss ? 0 : 1, FLinearColor(.013f, .012f, .012f));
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
std::vector<std::string> ACallowayFighter::FacesNear(const UWorld* World, const FVector& At)
{
	std::vector<std::string> R; if (!World) return R;
	for (TActorIterator<ACallowayFighter> It(World); It; ++It)
	{
		const ACallowayFighter* X = *It; if (!X || !X->bFigure || X->FigureIndex < 0 || X->Kind != ECallowayRole::Civilian || FVector::DistSquared2D(X->GetActorLocation(), At) > 16000. * 16000.) continue;
		const FString& Name = X->DisplayName; if (Name.IsEmpty() || Name.StartsWith(TEXT("Passant")) || Name.StartsWith(TEXT("Polizist")) || Name == Figures[X->FigureIndex].Name) continue;
		R.push_back(TCHAR_TO_UTF8(Figures[X->FigureIndex].Name));
	}
	return R;
}
bool ACallowayFighter::LooksLike(const std::vector<std::string>& Faces) const { return FigureIndex >= 0 && std::find(Faces.begin(), Faces.end(), std::string(TCHAR_TO_UTF8(Figures[FigureIndex].Name))) != Faces.end(); }
int32 ACallowayFighter::PickFigure(ECallowayRole InPart, const FString& InName, bool bWoman, const std::vector<std::string>& Taken)
{
	struct FCast { const TCHAR* Name; const TCHAR* Figure; };
	static const FCast Cast0[] = {{TEXT("Isaak Brandt"), TEXT("Leib1")}, {TEXT("Mara Voss"), TEXT("Frau4")}, {TEXT("Noor Adler"), TEXT("LeibF")}, {TEXT("Helene Falk"), TEXT("Frau2")}, {TEXT("Vivienne Morel"), TEXT("Frau3")}, {TEXT("Rocco Krahl"), TEXT("Gang3")}, {TEXT("Viktor Saal"), TEXT("Mann2")},
		{TEXT("Jonas Voss"), TEXT("Mann3")}, {TEXT("Elias Thorn"), TEXT("Mann1")}, {TEXT("Der Archivar"), TEXT("Mann1")}, {TEXT("Kriminalrat Dorn"), TEXT("Mann4")}, {TEXT("Bürgermeister Wendt"), TEXT("Mann3")}, {TEXT("Richter Benning"), TEXT("Mann2")}, {TEXT("Friedhofsgärtner Moritz"), TEXT("Gang1")}, {TEXT("Pfarrer Lorenz"), TEXT("Leib2")}, {TEXT("Käthe Onken"), TEXT("Frau5")}, {TEXT("Tilda Rahn"), TEXT("LeibF")}, {TEXT("Yara Demir"), TEXT("Frau5")}, {TEXT("Lotte Prinz"), TEXT("Frau1")}, {TEXT("Ada Stern"), TEXT("Frau2")}};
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
	const int32 Pick = First + static_cast<int32>(Sum % static_cast<uint32>(Many)); if (!bAny && !calloway::passant::Einmalig(TCHAR_TO_UTF8(Figures[Pick].Name))) return Pick;
	const std::string Face = calloway::passant::Gesicht(bWoman, bAny ? static_cast<unsigned>(FMath::RandRange(0, 9999)) : Sum / static_cast<uint32>(Many), Taken); // sonst liefen Elias und Mara scheinbar ueberall herum
	for (int32 I = 0; I < FigureCount; ++I) if (Face == TCHAR_TO_UTF8(Figures[I].Name)) return I;
	return First;
}
bool ACallowayFighter::WearFigure(int32 Index)
{
	const FFigure& F = Figures[Index]; USkeletalMesh* Dressed = UCallowayInstance::Figure(FString(TEXT("SK_")) + F.Name); const USkeletalMesh* Doll = GetMesh()->GetSkeletalMeshAsset();
	if (!Dressed || !Doll) return false;
	if (!Dressed->GetSkeleton()) { UE_LOG(LogTemp, Error, TEXT("Calloway: %s hat kein Skelett, bitte Einrichten.bat starten"), Figures[Index].Name); return false; }
	// Das Skelett je Figur nur einmal ausrechnen: Alle paar Sekunden kommt jemand um die Ecke
	struct FKept { calloway::figur::FUmzug Rig; TArray<FVector> Scale; size_t Own = 0, Source = 0; bool bGood = false; }; static std::map<std::pair<int32, const void*>, FKept> Kept;
	auto Old = Kept.find({Index, Doll}); if (Old == Kept.end())
	{
		FKept K; const std::vector<calloway::figur::FKnochen> Bones = BonesOf(Dressed->GetRefSkeleton(), &K.Scale), From = BonesOf(Doll->GetRefSkeleton(), nullptr);
		K.Own = Bones.size(); K.Source = From.size(); K.bGood = K.Rig.Baue(From, Bones) && K.Rig.Haltbar(); K.Rig.Busen = calloway::griff::Brustmass(TCHAR_TO_UTF8(F.Name)); Old = Kept.emplace(std::make_pair(Index, static_cast<const void*>(Doll)), std::move(K)).first;
	}
	if (!Old->second.bGood) return false;
	Rig = Old->second.Rig; BoneScale = Old->second.Scale;
	Mimic.Baue(Rig); Seed = FMath::FRand(); HairBefore.Reset(); YoungLook.Reset(); bHairHidden = false;
	SourceBones = static_cast<int32>(Old->second.Source); BoneHead = Rig.Knochen(calloway::griff::Kopf); FigureIndex = Index;
	Body->SetSkinnedAssetAndUpdate(Dressed); if (Body->BoneSpaceTransforms.Num() != static_cast<int32>(Old->second.Own)) Body->BoneSpaceTransforms = Dressed->GetRefSkeleton().GetRefBonePose();
	if (UStaticMesh* M = UCallowayInstance::Model(TEXT("SM_Telefon"))) Handset->SetStaticMesh(M);
	// Die Figur setzt ihre Pose, nachdem dieser Akteur gerechnet hat, sonst hinkt sie ein Bild hinterher.
	// Auch die Puppe rechnet immer erst danach. Ohne feste Reihenfolge war sie mal schon beim neuen Bild, mal noch beim alten, und der ganze Koerper zuckte.
	Body->AddTickPrerequisiteActor(this); GetMesh()->AddTickPrerequisiteActor(this); Calm.Neu(); CalmArm[0].Neu(); CalmArm[1].Neu();
	for (const bool bR : {true, false}) { ArmBones[bR ? 0 : 1].clear(); Rig.Ast(bR ? calloway::griff::Schluessel : calloway::griff::SchluesselL, ArmBones[bR ? 0 : 1]); }
	Body->SetVisibility(true); GetMesh()->SetVisibility(false, false);
	GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones; GetMesh()->SetForcedLOD(1); // sonst fehlen in der Ferne die Finger
	return true;
}
void ACallowayFighter::WearHat(int32 Shape, const FLinearColor& Color)
{
	static const TCHAR* const Names[] = {TEXT("SM_Hut_Fedora"), TEXT("SM_Hut_Melone"), TEXT("SM_Hut_Zylinder"), TEXT("SM_Hut_Stroh"), TEXT("SM_Maske_Eule"), TEXT("SM_Hut_Krone"), TEXT("SM_Hut_Narr")};
	UStaticMesh* M = UCallowayInstance::Model(Names[FMath::Clamp(Shape, 0, 6)]); if (!M || !bFigure) return;
	Headgear->SetStaticMesh(M); Headgear->SetVisibility(true); HatShape = Shape;
	if (Shape != 3) if (const int32 Slot = Headgear->GetMaterialIndex(TEXT("Filz")); Slot >= 0) if (UMaterialInstanceDynamic* D = UMaterialInstanceDynamic::Create(UCallowayInstance::Material(TEXT("M_Filz")), this)) { D->SetVectorParameterValue(TEXT("Color"), Color); Headgear->SetMaterial(Slot, D); }
	// Was unter dem Hut liegt, verschwindet, damit nichts durchsticht
	ShowHair(Shape == 4 || Shape == 5); // eine Maske deckt nur das Gesicht, eine Krone sitzt auf dem Haar
}
void ACallowayFighter::Headwear(bool bOn)
{
	if (!bFigure || (Headgear->IsVisible() && HatShape == 4)) return;
	bWearsHat = bOn; if (bOn) { if (!Headgear->IsVisible()) WearHat(0, FLinearColor(.013f, .012f, .012f)); return; }
	Headgear->SetVisibility(false); ShowHair(true);
}
/** Unter einem niedrigen Dach passt kein Hut auf den Kopf. Er liegt waehrend der Fahrt auf der Rueckbank. */
void ACallowayFighter::StowHat()
{
	const bool bIn = bRiding && (RideNow == ECallowayRide::Sits || RideAt > .42f), bOff = bWearsHat && bIn && HatShape != 4 && RidePlace.Ceiling - RidePlace.Hip.Z < 100.0;
	if (bOff == bHatStowed) return;
	bHatStowed = bOff; Headgear->SetHiddenInGame(bOff); if (bOff) ShowHair(true);
}
/** Glatt rasiert (Vorgeschichte) oder mit Bart. Der Bart gehoert zum Hautbild der Figur, siehe Tools/bart_malen.py. */
void ACallowayFighter::Shave(bool bSmooth)
{
	if (!bFigure) return;
	// Jung: glatt rasiert und dunkles Haar. Zwoelf Jahre spaeter: grauer Bart, graues Haar. Unter dem Hut merkt sich der Schopf sein Material nur.
	const TCHAR* Names[] = {TEXT("Haut"), TEXT("Scheitel"), TEXT("Haar"), TEXT("Straehnen"), TEXT("Haarkarte")}; const TCHAR* Greys[] = {TEXT("MI_Lucian_HautGrau"), TEXT("MI_Lucian_HautGrau"), TEXT("MI_Lucian_HaarGrau"), TEXT("MI_Lucian_StraehnenGrau"), TEXT("MI_Lucian_HaarkarteGrau")};
	for (int32 I = 0; I < 5; ++I)
	{
		int32 Slot = Body->GetMaterialIndex(Names[I]); if (Slot < 0) Slot = Body->GetMaterialIndex(*(FString(TEXT("F_")) + Names[I]));
		const int32 Kept = I == 1 ? 0 : I == 3 ? 1 : -1; const bool bUnder = Kept >= 0 && bHairHidden && HairBefore.Num() > Kept;
		if (YoungLook.Num() <= I) YoungLook.Add(Slot < 0 ? nullptr : bUnder ? HairBefore[Kept].Get() : Body->GetMaterial(Slot));
		if (Slot < 0) continue;
		UMaterialInterface* To = bSmooth ? (I == 0 ? UCallowayInstance::FigureSkin(TEXT("MI_Lucian_HautGlatt")) : YoungLook[I].Get()) : UCallowayInstance::FigureSkin(Greys[I]); if (!To) To = YoungLook[I];
		if (!To) continue;
		if (Kept >= 0 && HairBefore.Num() > Kept) HairBefore[Kept] = To;
		if (!bUnder) Body->SetMaterial(Slot, To);
	}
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
void ACallowayFighter::Stage(bool bOn, bool bSilent)
{
	bStage = bOn; if (bOn) return;
	Play.Ende(); if (bSilent) Hush();
}
void ACallowayFighter::TakeSeat(bool bSitNow, bool bBench)
{
	UStaticMesh* M = bFigure ? UCallowayInstance::Model(bBench ? TEXT("SM_Bank") : TEXT("SM_Stuhl")) : nullptr; if (!M) return;
	Chair->SetStaticMesh(M); Chair->SetVisibility(true); if (bSitNow) Play.Platz();
}
void ACallowayFighter::SitNow() { if (bFigure) Play.Platz(); }
void ACallowayFighter::HideSeat() { Chair->SetVisibility(false); }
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
	if (Word == "liest") { ReadBook(); return; }
	if (Word == "leer") { LetGo(); return; }
	if (Word.rfind("traegt_", 0) == 0) { Carry(calloway::vorgang::Heisst(Word)); return; }
	const bool bProp = Word.rfind("hut", 0) == 0 || Word.rfind("waffe", 0) == 0; if (bProp && (!bFigure || (Word != "waffe_droht" && !Play.bDroht && (!Headgear->IsVisible() || HatShape == 4)))) return; // zum Drohen braucht er keinen Hut
	if ((Word == "waffe_droht" || Word == "hut_waffe" || Word == "hut_zeigt") && Play.bSitz && GunForm > 0) { const int32 Was = GunForm; SetGun(0); GunBefore = Was; } // unter einen Hut passt nur eine Pistole
	Play.Tue(Word);
}
void ACallowayFighter::LookTo(const FVector* At)
{
	if (!At) { Play.ZielSeit = Play.ZielHoch = 0.; return; }
	const FVector To = GetActorTransform().InverseTransformVectorNoScale(*At - HeadPoint()); const double Side = FMath::Atan2(To.Y, To.X), Up = FMath::Atan2(To.Z, FMath::Max(1., To.Size2D()));
	Play.ZielSeit = FMath::Abs(Side) > 2.2 ? 0. : FMath::Clamp(Side, -1.05, 1.05); Play.ZielHoch = FMath::Abs(Side) > 2.2 ? 0. : FMath::Clamp(Up, -.42, .35); // wer hinter ihm steht, den sieht er nicht an
}
void ACallowayFighter::Talk(const std::string& VoiceId, const std::string& Text, float Seconds) { TalkLips = calloway::szene::Lippen(VoiceId); TalkText = Text; TalkFrom = GetWorld()->GetTimeSeconds(); TalkUntil = TalkFrom + Seconds; }
void ACallowayFighter::Sticks(std::vector<calloway::blick::FStab>& Out, bool bSelf) const
{
	if (!bFigure || !bLimbs || IsHidden()) return;
	const FTransform T = Body->GetComponentTransform(); const auto W = [&T](const FVector& V) { const FVector X = T.TransformPosition(V); return calloway::blick::P3{X.X, X.Y, X.Z}; };
	const auto Put = [&Out, &W](const FVector& A, const FVector& B, double Thick) { Out.push_back({W(A), W(B), Thick}); };
	for (int32 I = 0; I < 2; ++I) { if (bSelf && !(bBrolly && I == 0)) continue; const FVector Elbow = Limbs[I * 3 + 1], Wrist = Limbs[I * 3 + 2]; if (!bSelf) Put(Limbs[I * 3], Elbow, 7.); Put(Elbow, Wrist + (Wrist - Elbow).GetSafeNormal() * 14., 6.); }
	if (!bSelf) { Put(Limbs[6], Limbs[7] - FVector(0, 0, 12), 19.); Put(Limbs[7], Limbs[8] + FVector(0, 0, 14), 11.); }
	if (bBrolly) { const FTransform B = Brolly->GetComponentTransform(); const FVector Foot = B.GetLocation(), Top = B.TransformPosition(FVector(0, 0, 62)); Out.push_back({{Foot.X, Foot.Y, Foot.Z}, {Top.X, Top.Y, Top.Z}, 2.}); } // nur der Stock, der Bezug ist ueber dem Kopf
}
void ACallowayFighter::Listen(float Seconds) { ListenFrom = GetWorld()->GetTimeSeconds(); ListenUntil = ListenFrom + Seconds; }
FVector ACallowayFighter::HatPoint() const { return Headgear->IsVisible() ? Headgear->GetComponentLocation() : GetActorLocation() + FVector(0, 0, 80); }
FVector ACallowayFighter::GunPoint() const { return Gun->IsVisible() ? Gun->GetComponentLocation() : GetActorLocation() + GetActorForwardVector() * 30.f; }
void ACallowayFighter::Dye(const FLinearColor& Color, float Strength)
{
	const int32 Slot = bFigure ? Body->GetMaterialIndex(TEXT("Stoff")) : -1; if (Slot < 0) return;
	if (UMaterialInstanceDynamic* M = Body->CreateDynamicMaterialInstance(Slot)) { M->SetVectorParameterValue(TEXT("Farbe"), Color); M->SetScalarParameterValue(TEXT("Stark"), Strength); }
}
/** Uebertraegt die Bewegung des unsichtbaren Skeletts auf die Figur und legt Telefon, Waffe, Schlag oder Gruss darueber. */
void ACallowayFighter::Pose(float DeltaSeconds)
{
	if (!bFigure || (bRiding && RideNow == ECallowayRide::None)) return;
	const float Now = GetWorld()->GetTimeSeconds(), Pace = static_cast<float>(GetVelocity().Size2D());
	const bool bFree = !bDown && !bLies && !(bRiding && SlumpNow > .001f) && (Now >= CombatUntil || bRiding) && Now - PunchAt > PunchTime;
	const auto Ease = [DeltaSeconds](float& What, float To, float Seconds) { What = FMath::FInterpConstantTo(What, To, DeltaSeconds, 1.f / Seconds); return What * What * (3.f - 2.f * What); };
	const float Hold = Ease(PhoneHold, bFree && Pace < 480.f && Phone != ECallowayPhone::Away && (!bRiding || (RideNow == ECallowayRide::Sits && CarAim <= .001f)) ? 1.f : 0.f, .42f), Ear = Ease(PhoneEar, Phone == ECallowayPhone::Ear ? 1.f : 0.f, .55f);
	const float Raise = Ease(GunHold, !bDown && !bLies && !bRiding && !bCuffed && !bSwim && Now < CombatUntil && (Kind != ECallowayRole::Civilian || bPistol) ? 1.f : 0.f, .22f), Guard = Ease(GuardHold, !bDown && !bLies && !bRiding && Now >= CombatUntil && Now - PunchAt < PunchTime + .9f ? 1.f : 0.f, Now - PunchAt < PunchTime ? .13f : .35f), Wave = Ease(WaveHold, bFree && !bRiding && Now < WaveUntil ? 1.f : 0.f, .35f);
	const float Planted = Ease(StandHold, Pace < 60.f && !bSwim && !GetCharacterMovement()->IsFalling() ? 1.f : 0.f, .20f); // nur im Stehen stellen sich die Beine mit auf
	PushHold = FMath::FInterpConstantTo(PushHold, Pace < 14.f ? 1.f : 0.f, DeltaSeconds, 3.5f); // wer einen Wagen schiebt, geht auch bei ganz kleinem Tempo
	// Sprung: erst nach einem Moment, sonst zuckt die Figur an jedem Bordstein
	bool bNewAir = false; const bool bAirborne = !bDown && !bLies && !bRiding && GetCharacterMovement()->IsFalling(); const float Climb = static_cast<float>(GetVelocity().Z);
	if (bAirborne) { if (AirSince < 0.f) { AirSince = Now; AirRun = FMath::Clamp((Pace - 120.f) / 260.f, 0.f, 1.f); bNewAir = true; } FallPace = FMath::Max(0.f, -Climb); }
	else if (AirSince >= 0.f) { if (Now - AirSince > .22f) { LandAt = Now; LandForce = FMath::Clamp((FallPace - 150.f) / 650.f, .15f, 1.f) * (Pace > 300.f ? .6f : 1.f); } AirSince = -1.f; FallPace = 0.f; }
	const float Air = Ease(AirHold, bAirborne && (Climb > 150.f || Now - AirSince > .12f) ? 1.f : 0.f, .14f);
	const bool bTalking = Now < TalkUntil; const calloway::szene::FMund Mouth = !bTalking ? calloway::szene::FMund() : TalkLips ? calloway::szene::MundAus(TalkLips, Now - TalkFrom) : calloway::szene::MundAusText(TalkText, Now - TalkFrom, FMath::Max(.3f, TalkUntil - TalkFrom - .35f));
	if (Raise > .001f || bDown || bLies) { Play = calloway::szene::FSpiel(); } else { Play.bRechteVoll = Phone != ECallowayPhone::Away || PhoneHold > .001f; Play.Stand = PushHold; Play.Weiter(DeltaSeconds, Mouth.Offen); }
	if (GunBefore >= 0 && Play.Zug <= 0. && !Play.bWaffe && Play.Droh <= 0. && !Play.bDroht && !bRiding) { const int32 Back = GunBefore; GunBefore = -1; SetGun(Back); }
	const bool bActing = Raise <= .001f && !bDown && !bLies && !bRiding && (bStage || !Play.Ruhig());
	const bool bSettled = !bRiding || RideNow == ECallowayRide::Sits; Handset->SetVisibility(bSettled && PhoneHold > .12f); ScreenGlow->SetVisibility(bSettled && PhoneHold > .5f && PhoneEar < .6f); if (!bActing || (Play.Zug <= 0. && Play.Droh <= 0.)) Gun->SetVisibility((!bRiding && GunHold > .25f) || CarAim > .22f);
	StowHat(); if (Headgear->IsVisible()) ShowHair(HatShape == 4 || HatShape == 5 || Play.Barhaupt());
	// In der Ferne reicht jede dritte Pose
	const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0); const double Off = Cam ? FVector::Dist2D(Cam->GetCameraLocation(), GetActorLocation()) : 0.; const int32 Level = Off > 6000.0 ? 2 : Off > 2800.0 ? 1 : 0;
	if (Level != FarLevel)
	{	// Von weitem weniger oft rechnen und keinen Schatten mehr werfen, das sieht man dort nicht
		FarLevel = Level; GetMesh()->SetComponentTickInterval(Level == 2 ? .04f : 0.f); if (bWalks) GetCharacterMovement()->SetComponentTickInterval(Level == 2 ? .05f : Level == 1 ? .025f : 0.f);
		Body->SetCastShadow(Level < 2); Headgear->SetCastShadow(Level < 2);
	}
	if (Level > 0 && (++SkipPose % (Level + 1) || !Body->WasRecentlyRendered(.4f))) return; // hinter der Kamera gar nicht
	const TArray<FTransform>& P = GetMesh()->GetComponentSpaceTransforms(); if (P.Num() != SourceBones) return;
	Rig.Rechne([&P](int I) { return In(P[I].GetLocation()); }, [&P](int I) { return In(P[I].GetRotation()); }, !bLies && !GetMesh()->IsSimulatingPhysics());
	const FTransform Space = GetMesh()->GetComponentTransform();
	// In Filmszenen und Zimmern steht die Puppe nicht auf einem Boden, dort bleibt sie mitten in einer Bewegung haengen oder steht starr mit abgespreizten Armen. Dann steht, geht und rennt die Figur aus eigener Kraft.
	const EMovementMode Mode = GetCharacterMovement()->MovementMode; const bool bUpright = !bLies && !bDown && !bRiding && !bSwim, bOwnWay = bUpright && (Mode == MOVE_Flying || Mode == MOVE_None), bStiff = bUpright && (Rig.Starr([&P](int I) { return In(P[I].GetRotation()); }) || (Pace < 12.f && Planted >= 1.f && calloway::griff::Verrenkt(Rig))); const float Beat = FMath::Clamp(Now - GaitAt, 0.f, .2f); GaitAt = Now; StiffFor = bStiff ? StiffFor + Beat : 0.f;
	if (bOwnWay || StiffFor > .25f)
	{
		Rig.Grundstellung();
		const FVector Way = Space.InverseTransformVectorNoScale(GetVelocity()); const double Wide = calloway::griff::Schritt(Pace, calloway::griff::Beinlang(Rig)).Weite; GaitTurn = FMath::Fmod(GaitTurn + (Wide > 1. ? Pace * Beat / Wide : 0.), 1.); GaitGo = FMath::FInterpConstantTo(GaitGo, Pace > 12.f ? 1.f : 0.f, Beat, 4.f);
		calloway::griff::Eigengang(Rig, In(FVector(Way.X, Way.Y, 0)), Pace, GaitTurn, Now + Seed * 9., GaitGo);
		static bool bTold = false; if (!bTold && !bOwnWay) { bTold = true; UE_LOG(LogTemp, Warning, TEXT("Calloway: Die Bewegungen der Puppe fehlen, die Figuren gehen aus eigener Kraft. AnimInstance %s"), GetMesh()->GetAnimInstance() ? TEXT("da") : TEXT("fehlt")); }
	}
	if (!bLies && !bDown) calloway::griff::Ruhestand(Rig, bRiding ? 1.f : Planted);
	// Gerade stehen und gehen. Beim Rennen und beim Zielen darf er sich nach vorn legen.
	if (!bLies && !bDown) calloway::griff::Aufrecht(Rig, bRiding ? 1. : FMath::Clamp(1.f - (Pace - 200.f) / 300.f, .15f, .9f) * (1.f - .6f * Raise) * (1.f - .7f * Guard), bRiding ? 0. : 1.);
	if (bUpright) calloway::griff::Anlegen(Rig, (1.f - Raise) * (1.f - Guard) * (1.f - Air), FMath::Clamp((Pace - 220.f) / 300.f, 0.f, 1.f)); // die Arme haengen am Koerper
	const bool bLow = DuckWish > .01f && !bRiding && !bDown && !bLies && !bAirborne; if (bLow) DuckDeep = FMath::FInterpConstantTo(DuckDeep, FMath::Clamp((DuckWish - .35f) / .65f, 0.f, 1.f), DeltaSeconds, 3.5f);
	// Vor einer Mauer bleiben die Schuhe davor, auch mitten im Schritt
	if (IsPlayerControlled() && !bRiding && !bLies && !bDown && !bSwim && Level < 2 && !GetCharacterMovement()->IsFalling())
	{
		FHitResult Hit; FCollisionQueryParams Q; Q.AddIgnoredActor(this); const FVector Shin = GetActorLocation() - FVector(0, 0, 62), Ahead = GetActorForwardVector() * 85.f;
		if (GetWorld()->LineTraceSingleByObjectType(Hit, Shin, Shin + Ahead, FCollisionObjectQueryParams(ECC_WorldStatic), Q) && FMath::Abs(Hit.Normal.Z) < .3) calloway::griff::VorWand(Rig, In(Space.InverseTransformPosition(Hit.ImpactPoint)), In(Space.InverseTransformVectorNoScale(Hit.Normal)), 48.);
	}
	const float Low = Ease(DuckHold, bLow ? 1.f : 0.f, .26f); if (Low > .001f && !bRiding && !bLies && !bDown) calloway::griff::Geduckt(Rig, Low, DuckDeep, Planted);
	if (bRiding) PoseInCar(DeltaSeconds, Hold, Ear);
	if (bNewAir) bLeadLeft = Rig.Ort(calloway::griff::FussL).Y > Rig.Ort(calloway::griff::Fuss).Y; // das Bein, das gerade vorn ist, springt voraus
	const float Dip = Ease(LeapHold, LeapAt >= 0.f ? 1.f : 0.f, LeapAt >= 0.f ? .09f : .12f); if (Dip > .001f && !bRiding && !bLies && !bDown) calloway::griff::Absprung(Rig, Dip * (1.f - Air), LeapDeep);
	if (Air > .001f) calloway::griff::InDerLuft(Rig, Air, Climb / 450.f, Now, AirRun, bLeadLeft);
	const float Wet = Ease(SwimHold, bSwim && !bDown && !bLies && !bRiding ? 1.f : 0.f, .30f); if (Wet > .001f)
	{	// Wer stehen bleibt, tritt Wasser. Auf der Leiter gehen Haende und Fuesse abwechselnd hoch.
		const float Rung = Ease(ClimbHold, SwimClimb >= 0.f && SwimClimb < .72f ? 1.f : 0.f, .22f), Free = SwimClimb >= .72f ? 0.f : 1.f - Rung; SwimPace = FMath::FInterpTo(SwimPace, FMath::Clamp((Pace - 30.f) / 90.f, 0.f, 1.f), DeltaSeconds, 3.5f); SwimTurn += DeltaSeconds * (1.7f + Pace * .016f);
		calloway::griff::Schwimmen(Rig, Wet * Free, SwimPace, SwimTurn); calloway::griff::Leiter(Rig, Rung, FMath::Max(0.f, SwimClimb));
	}
	else { SwimPace = SwimTurn = ClimbHold = 0.f; }
	if (!bRiding && !bLies && !bDown && Now - LandAt < calloway::griff::LandeZeit) calloway::griff::Landung(Rig, Now - LandAt, LandForce);
	const float Sore = Ease(HurtHold, bFree && !bActing && Now < HurtUntil ? 1.f : 0.f, .7f) * (1.f - Raise) * (1.f - Guard) * (1.f - Hold) * (1.f - Wave);
	if (Sore > .001f) calloway::griff::Verletzt(Rig, Sore, Now); // schont den Arm, bis er sich erholt hat
	// Rumpf und Beine duerfen nie springen. Danach erst greifen die Haende, damit alles in der Hand liegen bleibt.
	const bool bCalm = Level == 0 && !bRiding && !bLies && !bDown && FVector::Dist(CalmAt, GetActorLocation()) < 100.; CalmAt = GetActorLocation(); const bool bOwnGait = bOwnWay || StiffFor > .25f; RunFor = Pace > 60.f && bOwnGait == bOwnBefore && Air <= .001f ? RunFor + Beat : 0.f; bOwnBefore = bOwnGait; if (bCalm) Rig.Beruhige(Calm, DeltaSeconds, 1., {}, RunFor > .3f); else Calm.Neu(); // wer gleichmaessig laeuft, wird nicht gebremst
	if (Raise > .001f)
	{
		const FPoint3 Way = calloway::griff::Eins(In(Space.InverseTransformVectorNoScale(AimPoint - Body->GetComponentLocation() - FVector(0, 0, 140))));
		calloway::griff::Waffe W;
		if (ReloadAt >= 0.f) { const calloway::griff::FLaden L = calloway::griff::Lade(Rig, Raise, Way, GunForm, FMath::Min(1.f, (Now - ReloadAt) / ReloadTime), Planted, ReloadTime); W = L.W; ShowMags(L); }
		else W = calloway::griff::Ziele(Rig, Raise, Way, GunForm, Planted);
		Gun->SetRelativeTransform(Placed(W.Ort, W.Vorn, W.Oben));
	}
	else if (Wave > .001f && Hold <= .001f) calloway::griff::Winke(Rig, Wave, Now);
	if (Guard > .001f && Raise <= .001f) calloway::griff::Schlage(Rig, Guard, FMath::Min(1.f, (Now - PunchAt) / PunchTime), bPunchRight, Planted, Now, PunchReach);
	if (ReloadAt >= 0.f && (Now - ReloadAt >= ReloadTime || Raise <= .001f)) { ReloadAt = -1.f; ShowMags({}); }
	const float Tied = Ease(CuffHold, bCuffed && !bRiding && !bDown && !bLies ? 1.f : 0.f, .9f); if (Tied > .001f) calloway::griff::Gefesselt(Rig, Tied);
	calloway::szene::FAuftritt Scene;
	if (bActing)
	{
		calloway::szene::FHutsitz Sits; Sits.Ort = {0, Figures[FigureIndex].Front, Figures[FigureIndex].Up}; Scene = calloway::szene::Spiele(Rig, Play, Sits, Now, Seed);
		if (Play.Zug > 0. || Play.Droh > 0.) { Gun->SetVisibility(Scene.bWaffeDa); if (Scene.bWaffeDa) Gun->SetRelativeTransform(Placed(Scene.Pistole.Ort, Scene.Pistole.Vorn, Scene.Pistole.Oben)); }
		if (Chair->IsVisible()) Chair->SetRelativeTransform(Placed({0, Scene.Stuhl, 0}, {0, 1, 0}, {0, 0, 1}));
	}
	const bool bStill = bMourns && !bBrolly && !bRiding && !bLies && !bDown && Raise <= .001f && Hold <= .001f; const float Folded = Ease(FoldHold, bStill && Play.Geste == calloway::szene::Keine && Play.Hut <= 0. ? 1.f : 0.f, .8f); // wer redet, nimmt die Haende auseinander
	if (bStill && Folded > .001f) calloway::griff::Andacht(Rig, Folded);
	const bool bShade = bBrolly && !bRiding && !bLies && !bDown && Raise <= .001f; if (bShade && !Brolly->GetStaticMesh()) Brolly->SetStaticMesh(UCallowayInstance::Model(TEXT("SM_Schirm"))); Brolly->SetVisibility(bShade && Now > BrollyAway); BrollyOpen = bShade ? FMath::Min(1.f, BrollyOpen + DeltaSeconds / .5f) : 0.f;
	if (bShade) { const calloway::griff::FStock K = calloway::griff::Beschirmt(Rig, 1., Now + Seed * 9.); Brolly->SetRelativeTransform(Placed(K.Ort, calloway::griff::Quer({0, 1, 0}, K.Oben), K.Oben)); const double Wide = .12 + .88 * calloway::griff::Glatt(BrollyOpen); Brolly->SetRelativeScale3D(FVector(Wide, Wide, 1)); } // er spannt ihn auf
	// Tuer: eine Hand, bei einer Fluegeltuer genau in der Mitte beide
	float Shoves[2] = {0.f, 0.f}; for (int32 I = 0; I < 2; ++I)
	{
		Shoves[I] = Ease(DoorHold[I], bFree && !bActing && Raise <= .001f && Now < DoorUntil[I] && (I || Hold <= .001f) ? 1.f : 0.f, Now < DoorUntil[I] ? .20f : .28f);
		if (Shoves[I] > .001f) calloway::griff::Druecke(Rig, I == 0, In(Space.InverseTransformPosition(DoorAt[I])), In(Space.InverseTransformVectorNoScale(DoorWay[I])), Shoves[I]);
	}
	// Was er traegt: Kiste, Koffer, Umschlag, Notizbuch. Kleines holt er aus dem Mantel und steckt es dort wieder ein.
	using ED = calloway::vorgang::EDing; const bool bHands = bLoadOn && bFree && Raise <= .001f && Hold <= .001f, bCoat = FitsCoat(LoadIs), bBook = LoadIs == ED::Buch && bLoadWrites; const float CoatEnd = static_cast<float>(bBook ? calloway::griff::kBuchZeit : calloway::griff::kMantel);
	// Die Hutschachtel traegt er vor dem Bauch. Setzt er sich, stellt er sie mitten auf den Tisch und hat die Haende frei.
	const auto OnTable = [this](float Much) { namespace Gr = calloway::griff; const double Down = Gr::Glatt(Play.Sitz); Gr::FLast K = Gr::Trage(Rig, Much * (1. - Down), 18.); const calloway::szene::FTafel& Desk = Play.Tafel; K.Ort = K.Ort * (1. - Down) + Gr::V{0, Desk.Mitte, Desk.Hoch} * Down; return K; };
	const float Whole = Ease(LoadHold, bHands && !bCoat ? 1.f : 0.f, .32f), Reach = Ease(ReachHold, bLoadReach ? 1.f : 0.f, .45f); CoatTime = bCoat ? FMath::Clamp(CoatTime + (bHands ? DeltaSeconds : -DeltaSeconds), 0.f, CoatEnd) : 0.f; if (bRiding || bLies || bDown) CoatTime = bLoadOn ? CoatTime : 0.f;
	const bool bPocket = bCoat && CoatTime > 0.f && !bRiding && !bLies && !bDown && Raise <= .001f, bSeen = bCoat ? bPocket && CoatTime > calloway::griff::kMantelSicht : Whole > .35f && LoadIs != ED::Nichts; const float Holds = bPocket ? FMath::Clamp(CoatTime / .3f, 0.f, 1.f) : Whole;
	Load->SetVisibility(bSeen); LoadHalf->SetVisibility(bSeen && bBook); calloway::griff::FLast Kept;
	if (bPocket && bBook)
	{
		const calloway::griff::FBuch K = calloway::griff::Notizbuch(Rig, CoatTime, Now + Seed * 9., !bLoadReads, 7. * Play.Sitz); const FTransform Base = Placed(K.Lage.Ort, K.Lage.Vorn, K.Lage.Oben);
		// Zugeklappt liegt eine Haelfte auf der anderen, das Scharnier ist der Ruecken
		const double Side = LoadHalf->GetStaticMesh() && LoadHalf->GetStaticMesh()->GetBounds().Origin.Y < 0. ? 1. : -1., Shut = 1. - K.Auf; const FQuat Fold(FVector(1, 0, 0), -Side * UE_PI * Shut); const FVector Hinge(0, 0, 1.25), Slide(0, -Side * 5.2 * Shut, 0);
		Load->SetRelativeTransform(FTransform(FQuat::Identity, Slide) * Base); LoadHalf->SetRelativeTransform(FTransform(Fold, Hinge - Fold.RotateVector(Hinge) + Slide) * Base);
	}
	else if (Holds > .001f)
	{
		const bool bGrip = LoadIs == ED::Koffer || LoadIs == ED::Geige || LoadIs == ED::Schluessel || LoadIs == ED::Schirm;
		if (bPocket) { Kept = calloway::griff::Halte(Rig, calloway::griff::Glatt((CoatTime - .5) / .4), Reach, bGrip, 13. * Play.Sitz); calloway::griff::Mantel(Rig, CoatTime); if (!bGrip) Kept = calloway::griff::InHand(Rig, LoadGrip); else { calloway::griff::V F1, N1; Kept.Ort = calloway::griff::Handmitte(Rig, {true}, F1, N1); } }
		else { Kept = LoadIs == ED::Kiste ? calloway::griff::Trage(Rig, Holds) : LoadIs == ED::Paket ? OnTable(Holds) : bLoadWrites ? calloway::griff::Notiere(Rig, Holds, Now + Seed * 9., !bLoadReads, 7. * Play.Sitz) : calloway::griff::Halte(Rig, Holds, Reach, bGrip, 13. * Play.Sitz);  }
		Load->SetRelativeTransform(Placed(Kept.Ort, Kept.Vorn, Kept.Oben));
	}
	// Von Hand zu Hand: Beide greifen zu, erst dann laesst der eine los
	if (Pass.bOn && (bRiding || bLies || bDown || Raise > .001f || Now - Pass.Since > calloway::griff::kUebergabe)) Pass.bOn = false;
	if (Pass.bOn && Now > Pass.Since)
	{
		namespace Gr = calloway::griff; const double T = Now - Pass.Since, M = Gr::TreffMenge(Pass.bGiver, T), Fest = Gr::Glatt((M - .75) / .25); const bool bMine = Pass.bGiver == (T < Gr::kWechsel);
		const Gr::FLast Both = Gr::Uebergib(Rig, {In(Space.InverseTransformPosition(Pass.At)), In(Space.InverseTransformVectorNoScale(Pass.Way)), Pass.bGiver, Pass.bShade, Pass.Grip}, T);
		if (Pass.bShade && bShade && bMine)
		{	// Der Schirm bleibt offen und haengt an der Faust. Der andere fasst ihn etwas hoeher und rutscht beim Heben nach unten.
			Gr::V F1, N1; Gr::V T1 = Gr::Eins(Rig.Ort(Gr::Zeige1) - Rig.Ort(Gr::Klein1)); T1 = Gr::Eins(T1 + Gr::V{0, 0, 1.2}); const Gr::V Grip = Gr::Handmitte(Rig, {true}, F1, N1) - T1 * (Pass.bGiver ? 0. : Pass.Grip * M), Stick = Gr::Eins(Gr::Misch(T1, Gr::V{0, 0, 1}, Fest)), Foot = Gr::Misch(Grip, Both.Ort, Fest);
			Brolly->SetRelativeTransform(Placed(Foot, Gr::Quer({0, 1, 0}, Stick), Stick));
		}
		else if (!Pass.bShade && bSeen && bMine)
		{
			const Gr::FLast Mine = Gr::InHand(Rig, LoadGrip); const Gr::V Front = Gr::Eins(Gr::Misch(Mine.Vorn, Both.Vorn, Fest)), Up = Gr::Quer(Gr::Misch(Mine.Oben, Both.Oben, Fest), Front); Load->SetRelativeTransform(Placed(Gr::Misch(Mine.Ort, Both.Ort, Fest), Front, Up));
		}
	}
	// Das Telefon zuletzt: Erst wenn er wirklich sitzt oder steht, ist klar, wo Kopf und Hand sind. Sonst schwebt es in der Luft.
	if (Hold > .001f && !bRiding && Raise <= .001f)
	{
		const calloway::griff::Telefon T = calloway::griff::Greife(Rig, Hold, Ear); Handset->SetRelativeTransform(Placed(T.Mitte, T.Schirm, T.Oben)); ScreenGlow->SetRelativeLocation(Out(T.Mitte + T.Schirm * 7.));
	}
	if (!bLies && !bDown && !bRiding && Now - FlinchAt < .9f) calloway::griff::Getroffen(Rig, Now - FlinchAt, FlinchForce, FlinchSide, Planted);
	// Haende: Gelenk und Handflaeche leben mit. Wer etwas haelt, haelt es still.
	if (Level < 2 && !bLies && !bDown && !bRiding)
	{
		const float Busy = FMath::Max3(Raise, Guard, FMath::Max3(Wave * .5f, Tied, Wet > .01f || Air > .5f ? 1.f : bStill ? Folded : 0.f)), RightBusy = FMath::Max3(Busy, FMath::Max3(Hold, Shoves[0], Holds), bShade || Pass.bOn ? 1.f : 0.f), LeftBusy = FMath::Max3(Busy, Sore, FMath::Max(Shoves[1], LoadIs == calloway::vorgang::EDing::Kiste || LoadIs == calloway::vorgang::EDing::Paket || bLoadWrites ? Holds : 0.f));
		// Leere Arme ebenso, etwa wenn eine Geste mittendrin abbricht. Wer etwas haelt, bleibt genau dort, wo er zufasst.
		for (const bool bR : {true, false}) { calloway::figur::FRuhe& C = CalmArm[bR ? 0 : 1]; if (bCalm) Rig.Beruhige(C, DeltaSeconds, (1. - FMath::Min(1.f, (bR ? RightBusy : LeftBusy) * 1.5f)) * Play.Handfrei(bR), ArmBones[bR ? 0 : 1]); else C.Neu(); }
		calloway::griff::Lebe(Rig, HandLife, DeltaSeconds, Now, Seed, (1. - FMath::Min(1.f, RightBusy * 1.5f)) * Play.Handfrei(true), (1. - FMath::Min(1.f, LeftBusy * 1.5f)) * Play.Handfrei(false));
	}
	else { HandLife.bDa = false; CalmArm[0].Neu(); CalmArm[1].Neu(); }
	// Gesicht: nur in der Naehe, von weitem sieht es niemand
	if (Level < 2 && !bLies && Mimic.Da() && Cam && FVector::Dist(Cam->GetCameraLocation(), GetActorLocation()) < 1600.0)
	{
		calloway::szene::FGesicht Face; Face.Mund = Mouth; Face.Mund.Offen = FMath::Min(1., Mouth.Offen * (bStage ? .82 : 1.25)); /* im freien Spiel steht die Kamera weiter weg, in Szenen reicht weniger */ Face.Laune = Play.Laune; Face.Lidschlag = bDown ? 1. : SlumpNow > .15f ? FMath::Min(1.f, SlumpNow * 1.6f) : FMath::Max(Play.Lider(), calloway::szene::Blinzeln(Now, Seed)); const FPoint3 Eyes = calloway::szene::Augenspiel(Now, Seed); Face.BlickX = Eyes.X; Face.BlickY = Eyes.Y - .22 * Hold * (1.f - Ear);
		Mimic.Lege(Rig, Face);
	}
	const std::vector<calloway::figur::FKnochen>& Rest = Rig.Grund(); TArray<FTransform>& To = Body->BoneSpaceTransforms; TArray<FTransform> All; All.Reserve(To.Num());
	const float Up01 = Now - UpSince; const bool bBlend = Up01 < BlendTime && GetUpFrom.Num() == To.Num(); const float Mix01 = FMath::Clamp(Up01 / BlendTime, 0.f, 1.f), Mix = Mix01 * Mix01 * (3.f - 2.f * Mix01);
	for (int32 I = 0; I < To.Num(); ++I)
	{
		const size_t N = static_cast<size_t>(I); All.Add(FTransform(Out(Rig.Drehs[N]), Out(Rig.Orte[N]), BoneScale[I]));
		const int32 E = Rest[N].Eltern; const FTransform Local = E < 0 ? All[I] : All[I].GetRelativeTransform(All[E]);
		if (bBlend) To[I].Blend(GetUpFrom[I], Local, Mix); else To[I] = Local;
	}
	{ using namespace calloway::griff; const calloway::griff::Arm R{true}, L{false}; const FPoint3 At[9] = {Rig.Ort(R.Knochen(Oberarm)), Rig.Ort(R.Knochen(Unterarm)), Rig.Ort(R.Knochen(Hand)), Rig.Ort(L.Knochen(Oberarm)), Rig.Ort(L.Knochen(Unterarm)), Rig.Ort(L.Knochen(Hand)), Rig.Ort(Becken), Rig.Ort(Hals), Rig.Ort(Kopf)}; for (int32 I = 0; I < 9; ++I) Limbs[I] = Out(At[I]); bLimbs = true; }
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
void ACallowayFighter::KnockDown(const FVector& Way, float Wucht)
{
	if (bDown || bLies || bRiding) return;
	Wucht = FMath::Clamp(Wucht, .4f, 3.2f); RideNow = ECallowayRide::None; const float Lift = 60.f + 130.f * FMath::Max(0.f, Wucht - 1.f);
	const float Now = GetWorld()->GetTimeSeconds(); GetCharacterMovement()->StopMovementImmediately(); bPanic = true; bTalksWalking = false; FearUntil = Now + 12.f; Phone = ECallowayPhone::Away; WaveUntil = HoldUntil = 0.f;
	if (!GetMesh()->GetPhysicsAsset()) { LaunchCharacter(Way * 260.f * Wucht + FVector(0, 0, 60.f + Lift), true, true); return; }
	bLies = true; UpAt = Now + FMath::FRandRange(2.6f, 3.8f) + .7f * FMath::Max(0.f, Wucht - 1.f); GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision); GetCharacterMovement()->DisableMovement();
	GetMesh()->SetCollisionProfileName(TEXT("Ragdoll")); GetMesh()->SetSimulatePhysics(true); GetMesh()->AddImpulse(Way * 260.f * Wucht + FVector(0, 0, Lift), TEXT("spine_03"), true);
	// Ein Wagen trifft unten an den Beinen: Huefte und Beine fliegen mit, der Koerper dreht sich ueber die Haube
	if (Wucht > 1.3f) { GetMesh()->AddImpulse(Way * 300.f * Wucht + FVector(0, 0, Lift * 1.2f), TEXT("pelvis"), true); for (const TCHAR* Leg : {TEXT("thigh_l"), TEXT("thigh_r")}) GetMesh()->AddImpulse(Way * 330.f * Wucht + FVector(0, 0, Lift * .7f), Leg, true); }
}
FTransform ACallowayFighter::Freeze()
{
	GetUpFrom.Reset(); if (!bFigure) return FTransform();
	for (const FTransform& T : Body->BoneSpaceTransforms) GetUpFrom.Add(T);
	return Body->GetSocketTransform(TEXT("pelvis"));
}
void ACallowayFighter::Loosen(const FTransform& Pelvis, float Seconds)
{
	const int32 Bone = bFigure ? Body->GetBoneIndex(TEXT("pelvis")) : -1; UpSince = GetWorld()->GetTimeSeconds(); BlendTime = Seconds; if (Bone < 0) return;
	FTransform Root; for (int32 E = Rig.Grund()[static_cast<size_t>(Bone)].Eltern; E >= 0; E = Rig.Grund()[static_cast<size_t>(E)].Eltern) Root = Root * Body->BoneSpaceTransforms[E];
	GetUpFrom[Bone] = Pelvis.GetRelativeTransform(Root * Body->GetComponentTransform());
}
/** Aus dem Liegen weich in die normale Bewegung zurueck. */
void ACallowayFighter::StandUp()
{
	const FVector Hip = GetMesh()->GetSocketLocation(TEXT("pelvis")); const FTransform World = Freeze();
	GetMesh()->SetSimulatePhysics(false); GetMesh()->SetCollisionProfileName(TEXT("CharacterMesh"));
	SetActorLocation(FVector(Hip.X, Hip.Y, FMath::Max(Hip.Z, static_cast<double>(ACallowayCity::GroundAt(GetWorld(), Hip, this))) + 100.0)); GetMesh()->AttachToComponent(GetCapsuleComponent(), FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	GetMesh()->SetRelativeLocationAndRotation(FVector(0, 0, -92), FRotator(0, -90, 0)); GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics); GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	Loosen(World, 1.1f); bLies = bLimp = false; HoldUntil = UpSince + 1.f; HurtUntil = UpSince + 14.f;
}
void ACallowayFighter::Greet(const FVector& To, float Seconds, bool bWave) { const float Now = GetWorld()->GetTimeSeconds(); GreetPoint = To; HoldUntil = Now + Seconds; if (bWave) WaveUntil = Now + Seconds - .4f; }
void ACallowayFighter::AimAt(const FVector& Point) { if (bDown || bRiding) return; AimPoint = Point; CombatUntil = FMath::Max(CombatUntil, static_cast<float>(GetWorld()->GetTimeSeconds()) + .35f); }

void ACallowayFighter::Ride(AActor* Car)
{
	if (RideNow == ECallowayRide::Walk) RideNow = ECallowayRide::None;
	if (bRiding == (Car != nullptr)) return;
	bRiding = Car != nullptr; RideNow = ECallowayRide::None; CarAim = 0.f; SetActorHiddenInGame(bRiding); if (MetaHuman) MetaHuman->SetActorHiddenInGame(bRiding);
	GetCharacterMovement()->StopMovementImmediately();
	if (bRiding)
	{
		if (bDown) Revive();
		SetActorEnableCollision(false); GetCharacterMovement()->DisableMovement(); AttachToActor(Car, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	}
	else { DetachFromActor(FDetachmentTransformRules::KeepWorldTransform); SetActorRotation(FRotator(0, GetActorRotation().Yaw, 0)); SetActorEnableCollision(true); GetCharacterMovement()->SetMovementMode(MOVE_Walking); }
}
// ---------------------------------------------------------------- Im Wagen, sichtbar
/** Haengt die Figur an ihren Platz. Die Haltung geht weich ueber. */
void ACallowayFighter::TakePlace(USceneComponent* On)
{
	if (bDown || bLies) Revive();
	const FTransform World = Freeze(); bRiding = true; RideOn = On; SetActorHiddenInGame(false); GetCharacterMovement()->StopMovementImmediately(); GetCharacterMovement()->DisableMovement(); SetActorEnableCollision(false);
	Play.Ende(); CarAim = SteerNow = SlumpNow = WireNow = 0.f; bHotwires = false; RideMost = 1.f; bSlumps = false; CarSide = 0; ReloadAt = -1.f; ShowMags({});
	AttachToComponent(On, FAttachmentTransformRules::SnapToTargetNotIncludingScale); RootComponent->SetRelativeLocationAndRotation(FVector(RidePlace.Hip.X, RidePlace.Hip.Y, RidePlace.Ground + 92.f), FRotator::ZeroRotator);
	Loosen(World, .40f);
}
void ACallowayFighter::EnterCar(USceneComponent* On, const FCarPlace& Place, float Seconds, bool bRear)
{
	if (!On || bRiding) return;
	bSlipsIn = bRear;
	if (!bFigure) { Ride(On->GetOwner()); return; }
	RidePlace = Place; RideSeat = SeatOf(Place); RideOn = On; RideTime = FMath::Max(.6f, Seconds * static_cast<float>(calloway::griff::Dauer(RideSeat))); RideAt = 0.f; RideNow = ECallowayRide::Walk;
	// Von der anderen Seite geht es um den Wagen herum
	const FVector Me = On->GetComponentTransform().InverseTransformPosition(GetActorLocation()); const double Side = Place.Hip.Y < 0.0 ? -1.0 : 1.0; bRoundCar = Me.Y * Side < 60.0;
	WalkEnd = GetWorld()->GetTimeSeconds() + FMath::Clamp(static_cast<float>(FVector::Dist2D(Me, Place.Handle)) / 300.f + (bRoundCar ? 2.2f : .6f), .6f, 5.f);
}
void ACallowayFighter::SitInCar(USceneComponent* On, const FCarPlace& Place)
{
	if (!On) return;
	if (!bFigure) { Ride(On->GetOwner()); return; }
	if (bRiding) Ride(nullptr);
	RidePlace = Place; RideSeat = SeatOf(Place); TakePlace(On); GetUpFrom.Reset(); RideAt = 1.f; RideNow = ECallowayRide::Sits;
}
void ACallowayFighter::LeaveCar(float Seconds)
{
	if (RideNow == ECallowayRide::Walk) { RideNow = ECallowayRide::None; return; }
	if (RideNow == ECallowayRide::None) { Ride(nullptr); return; }
	if (RideNow == ECallowayRide::Out) return;
	RideTime = FMath::Max(.6f, Seconds * static_cast<float>(calloway::griff::Dauer(RideSeat))); const FTransform World = Freeze(); Loosen(World, .25f); RideNow = ECallowayRide::Out; CarAim = 0.f; Phone = ECallowayPhone::Away;
}
float ACallowayFighter::DoorOpen() const { return RideNow == ECallowayRide::In || RideNow == ECallowayRide::Out ? static_cast<float>(calloway::griff::Tuer(RideAt)) : 0.f; }
void ACallowayFighter::LieFor(float Seconds) { if (!bLies) return; UpAt = GetWorld()->GetTimeSeconds() + Seconds; bLimp = true; }
/** Steht wieder auf der Strasse, genau dort, wo die Bewegung aufhoert. */
void ACallowayFighter::StepOut()
{
	const FTransform World = Freeze(), Space = GetMesh()->GetComponentTransform(); const FVector Spot = Space.TransformPosition(Out(calloway::griff::Einstieg(RideSeat))) + FVector(0, 0, 94), Outward = GetActorRightVector() * (RideSeat.bLinks ? -1.0 : 1.0);
	const FRotator Face(0, GetActorRotation().Yaw + FMath::RadiansToDegrees(static_cast<float>(calloway::griff::Einstiegsdrehung(RideSeat))), 0); Ride(nullptr);
	bool bStands = false; for (const double Step : {0.0, 18.0, 40.0, 70.0}) if (TeleportTo(Spot + Outward * Step, Face)) { bStands = true; break; }
	if (!bStands) SetActorLocationAndRotation(Spot + Outward * 20.0, Face);
	Loosen(World, .35f);
}
/** Weg zur Tuer, dann laeuft die Bewegung ab. */
void ACallowayFighter::StepRide(float DeltaSeconds)
{
	if (RideNow == ECallowayRide::None) return;
	USceneComponent* On = RideOn.Get(); if (!On || bDown) { if (bRiding) Ride(nullptr); RideNow = ECallowayRide::None; return; }
	if (RideNow == ECallowayRide::Walk)
	{
		const FTransform& Space = On->GetComponentTransform(); const FVector Me = Space.InverseTransformPosition(GetActorLocation()); const double Side = RideSeat.bLinks ? -1.0 : 1.0;
		const calloway::griff::V St = calloway::griff::Einstieg(RideSeat); const FVector Door(RidePlace.Hip.X + St.Y, RidePlace.Hip.Y - St.X, 0);
		if (bRoundCar && Me.Y * Side > 60.0) bRoundCar = false;
		const double End = (Me.X < 0.0 ? -1.0 : 1.0) * (RidePlace.HalfLength + 75.0); // erst vor oder hinter den Wagen, dann hinueber
		const FVector Goal = !bRoundCar ? Door : FMath::Abs(Me.X) < RidePlace.HalfLength + 45.0 ? FVector(End, Me.Y, 0) : FVector(End, Side * 130.0, 0); const FVector To = Goal - FVector(Me.X, Me.Y, 0);
		if ((!bRoundCar && To.Size2D() < 34.0) || GetWorld()->GetTimeSeconds() > WalkEnd)
		{
			if (Kind != ECallowayRole::Boss && FVector::Dist2D(Me, Door) > 170.0) { RideNow = ECallowayRide::None; return; } // nicht angekommen: Er bleibt draussen, statt in den Wagen zu springen
			if (bSlipsIn) { AActor* In = On->GetOwner(); RideNow = ECallowayRide::None; Ride(In); return; } // hinten sieht ihn niemand sitzen
			TakePlace(On); RideAt = 0.f; RideNow = ECallowayRide::In; return;
		}
		GetCharacterMovement()->bOrientRotationToMovement = true; GetCharacterMovement()->MaxWalkSpeed = To.Size2D() > 260.0 ? 430.f : 230.f; AddMovementInput((Space.TransformPosition(Goal) - Space.TransformPosition(FVector(Me.X, Me.Y, 0))).GetSafeNormal2D(), 1.f, true); return;
	}
	if (RideNow == ECallowayRide::In) { RideAt = FMath::Min(RideMost, RideAt + DeltaSeconds / RideTime); if (RideAt >= 1.f) RideNow = ECallowayRide::Sits; }
	else if (RideNow == ECallowayRide::Out) RideAt = FMath::Max(0.f, RideAt - DeltaSeconds / RideTime);
	if (RideNow == ECallowayRide::Out && RideAt <= 0.f) StepOut();
}
void ACallowayFighter::AimFromCar(const FVector& Point, bool bAim)
{
	if (!bAim || bSlumps || RideNow != ECallowayRide::Sits) return;
	CarPoint = Point; CarAimUntil = FMath::Max(CarAimUntil, static_cast<float>(GetWorld()->GetTimeSeconds()) + .15f);
}
FVector ACallowayFighter::Muzzle() const { return Gun->GetComponentTransform().TransformPosition(FVector(Barrel[GunForm], 0, 3.5)); }
void ACallowayFighter::PoseInCar(float DeltaSeconds, float Hold, float Ear)
{
	const float Now = GetWorld()->GetTimeSeconds(); SteerNow = FMath::FInterpTo(SteerNow, SteerWish, DeltaSeconds, 7.f);
	if (RideNow != ECallowayRide::Sits) { calloway::griff::Einsteigen(Rig, RideAt, RideSeat); return; }
	// Zielen: die Richtung folgt weich. Wechselt die Hand, sinkt erst die eine, dann hebt sich die andere.
	const FTransform Space = GetMesh()->GetComponentTransform(); const FVector Chest = Space.TransformPosition(FVector(0, 0, RideSeat.Huefte.Z + 48.));
	FVector Wish = Space.InverseTransformVectorNoScale(CarPoint - Chest).GetSafeNormal(); bool bAims = Now < CarAimUntil && !Wish.IsZero();
	if (bAims)
	{
		CarWay = CarAim <= .02f ? Wish : FMath::VInterpTo(CarWay, Wish, DeltaSeconds, 11.f).GetSafeNormal(); if (CarWay.IsZero()) CarWay = Wish;
		const int32 Want = calloway::griff::SchussHand(RideSeat, In(Wish), CarSide); if (CarSide == 0 || CarAim <= .02f) CarSide = Want; else if (Want != CarSide) bAims = false;
		if (GunBefore >= 0 && CarAim <= .02f && FitsInCar(GunBefore, RideSeat.bLenkt)) { const int32 Back = GunBefore; GunBefore = -1; SetGun(Back); }
		if (!FitsInCar(GunForm, RideSeat.bLenkt)) { const int32 Was = GunForm; SetGun(0); GunBefore = Was; } // lange Waffen passen nicht durchs Fenster, dafuer hat jeder eine Pistole
	}
	CarAim = FMath::FInterpConstantTo(CarAim, bAims ? 1.f : 0.f, DeltaSeconds, 1.f / .45f);
	if (CarAim > .001f)
	{
		const calloway::griff::Waffe W = calloway::griff::AmSteuerZiele(Rig, RideSeat, SteerNow, In(CarWay), CarSide, CarAim, GunForm, Now); Gun->SetRelativeTransform(Placed(W.Ort, W.Vorn, W.Oben)); return;
	}
	// Bewusstlos: Er sackt schnell zusammen und kommt nur langsam wieder hoch
	WireNow = FMath::FInterpConstantTo(WireNow, bHotwires && !bSlumps ? 1.f : 0.f, DeltaSeconds, 1.25f);
	SlumpNow = FMath::FInterpConstantTo(SlumpNow, bSlumps ? 1.f : 0.f, DeltaSeconds, bSlumps ? 1.f / .75f : 1.f / 2.1f);
	if (SlumpNow > .001f) { const float X = SlumpNow; calloway::griff::Schlaff(Rig, RideSeat, SlumpMost * (bSlumps ? X * X * (1.6f - .6f * X) : X * X * (3.f - 2.f * X)), SlumpSide, bBreathes ? 1. : 0., Now, SteerNow); return; }
	if (WireNow > .001f && RideSeat.bLenkt) { calloway::griff::Kurzschluss(Rig, RideSeat, WireNow, Now); return; }
	const calloway::griff::Telefon T = calloway::griff::AmSteuer(Rig, RideSeat, SteerNow, Hold, Ear, Now);
	if (Hold > .001f) { Handset->SetRelativeTransform(Placed(T.Mitte, T.Schirm, T.Oben)); ScreenGlow->SetRelativeLocation(Out(T.Mitte + T.Schirm * 7.)); }
	// Unterhaltung: Wer spricht, redet mit Kopf und Hand, der andere schaut hinueber. Am Steuer geht der Blick nach einem Moment wieder auf die Strasse.
	const bool bSpeaks = Now < TalkUntil, bHears = !bSpeaks && Now < ListenUntil; const float Since = Now - (bSpeaks ? TalkFrom : ListenFrom); const bool bRoad = RideSeat.bLenkt && FMath::Fmod(Since, 4.2f) > 1.5f;
	TalkHold = FMath::FInterpConstantTo(TalkHold, bSpeaks ? 1.f : 0.f, DeltaSeconds, 1.f / .5f); TurnHold = FMath::FInterpConstantTo(TurnHold, (bSpeaks || bHears) && !bRoad && Hold <= .001f ? 1.f : 0.f, DeltaSeconds, 1.f / .6f);
	const auto Soft = [](float X) { return X * X * (3.f - 2.f * X); }; if (TalkHold > .001f || TurnHold > .001f) calloway::griff::RedeImWagen(Rig, RideSeat, Soft(TurnHold), Soft(TalkHold), Now, Hold <= .001f);
}

// ---------------------------------------------------------------- Nachladen
void ACallowayFighter::PlayReload(float Seconds)
{
	if (!bFigure || bDown || bLies || bRiding || Kind == ECallowayRole::Civilian) return;
	const float Now = GetWorld()->GetTimeSeconds(); ReloadAt = Now; ReloadTime = FMath::Max(Seconds, .95f); // kuerzer ist mit blossem Auge nicht zu sehen. Der naechste Schuss bricht die Bewegung ab
	if (GunHold <= .05f) AimPoint = GetActorLocation() + GetActorForwardVector() * 900.f;
	CombatUntil = FMath::Max(CombatUntil, Now + ReloadTime + .25f);
}
void ACallowayFighter::ShowMags(const calloway::griff::FLaden& L)
{
	if ((L.bNeu || L.bAlt) && MagShape != (L.bRund ? 1 : 0)) { MagShape = L.bRund ? 1 : 0; for (UStaticMeshComponent* M : {MagNew.Get(), MagOld.Get()}) Tint(M, L.bRund ? TEXT("Cylinder") : TEXT("Cube"), FLinearColor(.030f, .030f, .033f), TEXT("M_Metall")); }
	const auto Put = [&L](UStaticMeshComponent* M, bool bShow, const calloway::griff::Waffe& W)
	{
		M->SetVisibility(bShow); if (!bShow) return;
		// Der Zylinder steht in Unreal aufrecht, die Trommel liegt laengs
		if (L.bRund) M->SetRelativeTransform(FTransform(FRotationMatrix::MakeFromXZ(Out(W.Oben), Out(W.Vorn)).ToQuat(), Out(W.Ort), FVector(L.Mass.Z, L.Mass.Y, L.Mass.X) * .01));
		else M->SetRelativeTransform(FTransform(FRotationMatrix::MakeFromXZ(Out(W.Vorn), Out(W.Oben)).ToQuat(), Out(W.Ort), Out(L.Mass) * .01));
	};
	Put(MagNew, L.bNeu, L.Neu); Put(MagOld, L.bAlt, L.Alt);
}

// ---------------------------------------------------------------- Blut, sparsam
bool ACallowayFighter::ShowBlood() { return true; }
void ACallowayFighter::Bleed(const FVector& Way, bool bFalls)
{
	if (!ShowBlood() || !bFigure) return;
	const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0); if (!Cam || FVector::Dist2D(Cam->GetCameraLocation(), GetActorLocation()) > 4000.0) return;
	UMaterialInterface* Red = UCallowayInstance::Material(TEXT("M_Blut")); static const bool bOwn = FPackageName::DoesPackageExist(TEXT("/Game/Calloway/M_Blut"));
	if (!bOwn) if (UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(UCallowayInstance::Material(TEXT("M_Stoff")), this)) { M->SetVectorParameterValue(TEXT("Color"), FLinearColor(.055f, .002f, .002f)); Red = M; } // bis es das Material gibt
	// Feiner Spruehnebel: ein paar Tropfen, ein Drittel Sekunde lang
	const FVector Chest = GetActorLocation() + FVector(0, 0, 32) + Way * 12.; SprayAt = GetWorld()->GetTimeSeconds(); DropAt.Reset(); DropWay.Reset();
	for (int32 I = 0; I < DropCount; ++I)
	{
		if (I >= Drops.Num()) { UStaticMeshComponent* D = NewObject<UStaticMeshComponent>(this); D->SetupAttachment(RootComponent); D->SetStaticMesh(UCallowayInstance::Shape(TEXT("Sphere"))); D->SetCollisionProfileName(TEXT("NoCollision")); D->SetCastShadow(false); D->SetUsingAbsoluteLocation(true); D->SetUsingAbsoluteRotation(true); D->SetUsingAbsoluteScale(true); D->RegisterComponent(); Drops.Add(D); }
		DropAt.Add(Chest); DropWay.Add(Way * FMath::FRandRange(60.f, 190.f) + FVector(FMath::FRandRange(-70.f, 70.f), FMath::FRandRange(-70.f, 70.f), FMath::FRandRange(-10.f, 120.f)));
		Drops[I]->SetMaterial(0, Red); Drops[I]->SetWorldLocation(Chest); Drops[I]->SetWorldScale3D(FVector(FMath::FRandRange(.006f, .016f))); Drops[I]->SetVisibility(true);
	}
	StainHold = 1.f;
	// Kleine Flecken am Boden, hoechstens ein paar Dutzend in der ganzen Stadt
	TArray<TWeakObjectPtr<AStaticMeshActor>>& All = BloodSpots(); const int32 Number = bFalls ? 3 : 1;
	for (int32 I = 0; I < Number; ++I)
	{
		const FVector Over = GetActorLocation() + Way * FMath::FRandRange(15.f, 70.f) + FVector(FMath::FRandRange(-28.f, 28.f), FMath::FRandRange(-28.f, 28.f), 0);
		FHitResult Hit; if (!GetWorld()->LineTraceSingleByObjectType(Hit, Over, Over - FVector(0, 0, 220), FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionQueryParams()) || Hit.Normal.Z < .8) continue;
		AStaticMeshActor* Spot = GetWorld()->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), Hit.ImpactPoint + FVector(0, 0, .15 + .05 * I), FRotator(0, FMath::FRandRange(0.f, 360.f), 0)); if (!Spot) continue;
		UStaticMeshComponent* M = Spot->GetStaticMeshComponent(); M->SetMobility(EComponentMobility::Movable); M->SetStaticMesh(UCallowayInstance::Shape(TEXT("Cylinder"))); M->SetMaterial(0, Red); M->SetCollisionProfileName(TEXT("NoCollision")); M->SetCastShadow(false);
		const float Wide = FMath::FRandRange(.035f, .09f) * (bFalls && I == 0 ? 2.f : 1.f); M->SetWorldScale3D(FVector(Wide, Wide * FMath::FRandRange(.6f, .95f), .001f)); Spot->SetLifeSpan(FMath::FRandRange(22.f, 34.f)); All.Add(Spot);
	}
	while (All.Num() > MaxSpots) { if (AStaticMeshActor* Old = All[0].Get()) Old->Destroy(); All.RemoveAt(0); }
}
void ACallowayFighter::Mourn(bool bOn)
{
	bMourns = bOn; const int32 Slot = bFigure ? Body->GetMaterialIndex(TEXT("Stoff")) : -1;
	if (Slot >= 0) if (UMaterialInstanceDynamic* M = Body->CreateDynamicMaterialInstance(Slot)) M->SetScalarParameterValue(TEXT("Trauer"), bOn ? 1.f : 0.f);
}
/** Tropfen fallen, der Fleck im Stoff trocknet und verblasst. */
void ACallowayFighter::StepBlood(float DeltaSeconds)
{
	if (DropAt.Num() > 0)
	{
		const bool bOver = GetWorld()->GetTimeSeconds() - SprayAt > .34f;
		for (int32 I = 0; I < DropAt.Num(); ++I) { DropWay[I] = DropWay[I] + FVector(0, 0, -700.0 * DeltaSeconds); DropAt[I] = DropAt[I] + DropWay[I] * DeltaSeconds; if (bOver) Drops[I]->SetVisibility(false); else Drops[I]->SetWorldLocation(DropAt[I]); }
		if (bOver) { DropAt.Reset(); DropWay.Reset(); }
	}
	if (StainHold <= 0.f) return;
	StainHold = FMath::Max(0.f, StainHold - DeltaSeconds / 45.f); const int32 Slot = bFigure ? Body->GetMaterialIndex(TEXT("Stoff")) : -1;
	if (Slot >= 0) if (UMaterialInstanceDynamic* M = Body->CreateDynamicMaterialInstance(Slot)) M->SetScalarParameterValue(TEXT("Blut"), FMath::Min(1.f, StainHold * 1.6f));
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
		ReloadAt = -1.f; ShowMags({}); // andere Waffe, anderes Magazin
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
	if (bDown || bLies || Now < NextShot || (bRiding && (IsBoarding() || (Kind != ECallowayRole::Boss && Kind != ECallowayRole::Guard)))) return false;
	NextShot = (Now - NextShot < .1f ? NextShot : Now) + Stats.Interval; FlashOff = Now + .05f; if (!bRiding) CombatUntil = Now + 4.f; AimPoint = Aim;
	if (ReloadAt >= 0.f) { const FTransform World = Freeze(); ReloadAt = -1.f; ShowMags({}); Loosen(World, .16f); }
	FVector From = GetActorLocation() + GetActorForwardVector() * 70.f + FVector(0, 0, 45);
	if (bRiding)
	{
		// Aus der Waffe in der Hand. Ist sie noch nicht oben oder die Figur unsichtbar, von der Seite des Wagens aus, zu der geschossen wird
		if (RideNow == ECallowayRide::Sits) { CarPoint = Aim; CarAimUntil = Now + .9f; }
		From = CarAim > .75f ? Muzzle() : GetActorLocation() + (Aim - GetActorLocation()).GetSafeNormal2D() * (RideNow == ECallowayRide::Sits ? 62. : 95.) + FVector(0, 0, RideNow == ECallowayRide::Sits ? 22. : 42.);
	}
	else if (bFigure && GunHold > .85f) From = Muzzle();
	const FVector Way = Aim - From; Flash->SetWorldLocation(From + Way.GetSafeNormal() * 8.);
	Tracer->SetWorldLocationAndRotation(From + Way * .5f, Way.Rotation()); Tracer->SetWorldScale3D(FVector(Way.Size() / 100.f, .012f, .012f));
	Tracer->SetVisibility(true); Flash->SetVisibility(GunForm != 5);
	UCallowayInstance::SoundAt(this, GunForm == 5 ? TEXT("Plopp") : GunForm == 2 || GunForm == 3 ? TEXT("Flinte") : TEXT("Schuss"), From, Kind == ECallowayRole::Boss ? .9f : .7f, GunForm == 5 ? 3000.f : 16000.f, FMath::FRandRange(.94f, 1.06f));
	if (Victim) { const float Harm = Victim->Frail > 0.f ? Victim->Stats.Health * Victim->Frail : Stats.Damage; if (!Victim->bRiding && !Victim->bDown && (Victim->Kind != ECallowayRole::Civilian || Victim->Frail > 0.f)) Victim->Bleed(Way.GetSafeNormal2D(), Victim->Health <= Harm); Victim->Hurt(Harm); }
	if (ACallowayMode* Mode = GetWorld()->GetAuthGameMode<ACallowayMode>()) Mode->Bullet(From, Aim, this);
	return true;
}

void ACallowayFighter::Hurt(float Damage)
{
	if (bDown || bRiding || (Kind == ECallowayRole::Civilian && Frail <= 0.f)) return;
	LastHurt = GetWorld()->GetTimeSeconds(); if (LastHurt - FlinchAt > .25f) Flinch(Damage > 0.f ? .55f : 0.f, FMath::RandBool() ? 1.f : -1.f); CombatUntil = LastHurt + 4.f; Health = FMath::Max(0.f, Health - Damage); if (Health < Stats.Health * .5f) HurtUntil = LastHurt + 12.f;
	if (Health > 0.f) return;
	bDown = true; GetCharacterMovement()->StopMovementImmediately();
	if (Kind == ECallowayRole::Enemy || Kind == ECallowayRole::Civilian)
	{
		GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision); GetCharacterMovement()->DisableMovement();
		if (GetMesh()->GetPhysicsAsset()) { GetMesh()->SetCollisionProfileName(TEXT("Ragdoll")); GetMesh()->SetSimulatePhysics(true); GetMesh()->AddImpulse(-GetActorForwardVector() * 220.f, NAME_None, true); }
		SetLifeSpan(Kind == ECallowayRole::Enemy ? 7.f : 40.f);
	}
	else ReviveAt = LastHurt + 7.f; // Bodyguards sterben nie, sie gehen in die Knie und kommen wieder hoch.
	if (Kind == ECallowayRole::Guard) Crouch();
}
void ACallowayFighter::Revive(bool bSore) { if (bLies) StandUp(); bDown = false; Health = Stats.Health; UnCrouch(); HurtUntil = bSore ? GetWorld()->GetTimeSeconds() + 12.f : -9.f; }

void ACallowayFighter::Carry(calloway::vorgang::EDing What, bool bReach, bool bWrites)
{
	using ED = calloway::vorgang::EDing; bLoadReads = false; bLoadOn = What != ED::Nichts || bReach; bLoadReach = bReach; if (!bLoadOn) return; // die Hand geht erst zurueck, dann ist es weg
	const bool bSame = What == LoadIs && bWrites == bLoadWrites && Load->GetStaticMesh(); bLoadWrites = bWrites; if (bSame) return; CoatTime = LoadGrip = 0.f;
	LoadIs = What; const bool bBook = What == ED::Buch && bWrites; const auto Put = [](UStaticMeshComponent& To, const TCHAR* Name) { UStaticMesh* M = Name ? UCallowayInstance::Model(Name) : nullptr; To.SetStaticMesh(M); if (M) for (int32 I = 0; I < To.GetNumMaterials(); ++I) To.SetMaterial(I, M->GetMaterial(I)); };
	if (What == ED::Nichts) Put(*Load, nullptr); else Put(*Load, bBook ? TEXT("SM_Beute_BuchLinks") : UTF8_TO_TCHAR(calloway::vorgang::Modell(What))); Put(*LoadHalf, bBook ? TEXT("SM_Beute_BuchRechts") : nullptr);
}
void ACallowayFighter::HandOver(const FVector& At, const FVector& Way, bool bGiver, bool bShade, float Grip, float Delay)
{
	Pass.bOn = true; Pass.At = At; Pass.Way = Way; Pass.bGiver = bGiver; Pass.bShade = bShade; Pass.Grip = Grip; Pass.Since = GetWorld()->GetTimeSeconds() + Delay;
}
void ACallowayFighter::Passed(calloway::vorgang::EDing What, float Grip)
{
	if (What == calloway::vorgang::EDing::Schirm) { bBrolly = true; BrollyOpen = 1.f; return; }
	Released(); Carry(What); LoadGrip = Grip; CoatTime = static_cast<float>(calloway::griff::kMantel); LoadHold = FitsCoat(What) ? 0.f : 1.f;
}
void ACallowayFighter::Released() { bLoadOn = false; LoadHold = CoatTime = LoadGrip = 0.f; LoadIs = calloway::vorgang::EDing::Nichts; Load->SetVisibility(false); LoadHalf->SetVisibility(false); }
void ACallowayFighter::Leap()
{
	if (LeapAt >= 0.f || bDown || bLies || bRiding || bSwim || bCuffed || GetCharacterMovement()->IsFalling() || GetWorld()->GetTimeSeconds() - LandAt < .16f) return;
	LeapAt = GetWorld()->GetTimeSeconds(); LeapDeep = FMath::Clamp(1.f - static_cast<float>(GetVelocity().Size2D()) / 700.f, .35f, 1.f); // im Lauf reicht ein kurzer Druck
}
void ACallowayFighter::PushDoor(const FVector& Point, const FVector& Into)
{
	const float Now = GetWorld()->GetTimeSeconds(); const FVector P = GetMesh()->GetComponentTransform().InverseTransformPosition(Point); const int32 Side = P.X > 6. ? 1 : 0; // im Raum der Figur liegt rechts bei minus X
	if (Now >= DoorUntil[Side] && Now < DoorUntil[1 - Side] && FVector::Dist2D(DoorAt[1 - Side], Point) < 14.) { DoorAt[1 - Side] = Point; DoorWay[1 - Side] = Into; DoorUntil[1 - Side] = Now + .09f; return; } // dieselbe Stange, die Hand wechselt nicht mittendrin
	DoorAt[Side] = Point; DoorWay[Side] = Into; DoorUntil[Side] = Now + .09f;
}
void ACallowayFighter::SwingLeaf(calloway::tuer::FBlatt& Leaf, const FTransform& Frame, const FVector& Hinge, double Side, double Width, const TArray<ACallowayFighter*>& People, float DeltaSeconds, bool bShut)
{
	namespace T = calloway::tuer; std::vector<T::FGeher> Walkers; TArray<ACallowayFighter*> Who;
	for (ACallowayFighter* X : People)
	{
		if (!X || X->IsRiding() || X->bDown) continue; const FVector P = Frame.InverseTransformPosition(X->GetActorLocation()) - Hinge, V = Frame.InverseTransformVectorNoScale(X->GetVelocity());
		if (P.Z < -40. || P.Z > 230. || FMath::Abs(P.Y) > 320. || P.X * Side < -90. || P.X * Side > Width + 90. || (bShut && P.Y < 0. && FMath::Abs(Leaf.Winkel) < .35)) continue;
		Walkers.push_back({P.X * Side, P.Y, V.X * Side, V.Y}); Who.Add(X);
	}
	T::Weiter(Leaf, Walkers.data(), static_cast<int>(Walkers.size()), Width, DeltaSeconds, false);
	for (int32 I = 0; I < Who.Num(); ++I)
	{
		const T::FGeher& G = Walkers[static_cast<size_t>(I)]; const double Slow = T::Tempo(G.U - Width * .5, G.V, Width * .5, 999.); if (Slow < 999.) { Who[I]->DoorPace = static_cast<float>(Slow); Who[I]->DoorPaceAt = Who[I]->GetWorld()->GetTimeSeconds(); }
		if (const T::FGriff H = T::Hand(Leaf, G, Width); H.bDa) Who[I]->PushDoor(Frame.TransformPosition(Hinge + FVector(H.U * Side, H.V, T::kGriffHoch)), Frame.TransformVectorNoScale(FVector(H.VorU * Side, H.VorV, 0)));
	}
}
void ACallowayFighter::Tick(float DeltaSeconds)
{
	const FCallowayTakt::FMessung Takt(FCallowayTakt::Menschen);
	Super::Tick(DeltaSeconds);
	const float Now = GetWorld()->GetTimeSeconds();
	if (!bDressed && GetGameTimeSinceCreation() > .15f) Dress();
	if (FlashOff > 0.f && Now > FlashOff) { FlashOff = 0.f; Tracer->SetVisibility(false); Flash->SetVisibility(false); }
	if (bLies && Now > UpAt) StandUp();
	if (LeapAt >= 0.f)
	{	// erst Schwung holen, dann abspringen
		if (bDown || bLies || bRiding || bSwim || bCuffed || GetCharacterMovement()->IsFalling()) LeapAt = -1.f; else if (Now - LeapAt >= .10f * LeapDeep) { LeapAt = -1.f; Jump(); }
	}
	StepRide(DeltaSeconds); Pose(DeltaSeconds); StepBlood(DeltaSeconds);
	const bool bArmed = Now < CombatUntil && !bDown && (Kind != ECallowayRole::Civilian || bPistol);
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
	if (RideNow == ECallowayRide::None && (Kind == ECallowayRole::Guard || Kind == ECallowayRole::Enemy || bWalks)) Think(DeltaSeconds);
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
			// Wer hinter einem Wagen hockt, ist sicher: Die Kugel geht ins Blech
			const ACallowayMode* Mode = GetWorld()->GetAuthGameMode<ACallowayMode>(); const bool bShield = Mode && Mode->Shielded(Me, *T), bHit = !bShield && FMath::FRand() < (Kind == ECallowayRole::Guard ? .5f : .35f);
			if (!bBlocked) Shoot(T->GetActorLocation() + (bHit ? FVector(0, 0, T->Ducked() > .5f ? -15 : 30) : bShield ? FVector(FMath::FRandRange(-70.f, 70.f), FMath::FRandRange(-70.f, 70.f), FMath::FRandRange(-30.f, 45.f)) : FVector(FMath::FRandRange(-90.f, 90.f), FMath::FRandRange(-90.f, 90.f), 95)), bHit ? T : nullptr);
			if (Kind != ECallowayRole::Guard) NextShot += FMath::FRandRange(0.f, .5f);
		}
		return;
	}
	Move->bOrientRotationToMovement = true;
	if (bWalks && Now < HoldUntil)
	{
		Move->bOrientRotationToMovement = false; SetActorRotation(FMath::RInterpTo(GetActorRotation(), (GreetPoint - Me).GetSafeNormal2D().Rotation(), DeltaSeconds, 5.f));
		if (!bPanic || Now - UpSince < 1.2f) return; Move->bOrientRotationToMovement = true;
	}
	if (bWalks) { Move->MaxWalkSpeed = bPanic ? 560.f : WalkPace * Rush; AddMovementInput((FollowTarget - Me).GetSafeNormal2D()); return; }
	if (Kind == ECallowayRole::Guard)
	{
		const float Dist = FVector::Dist2D(Me, FollowTarget);
		if (Dist > 3500.f) { TeleportTo(ACallowayCity::BehindView(GetWorld(), FollowTarget) + FVector(0, 0, 10), GetActorRotation()); return; } // holt von hinten auf, nie mitten im Bild
		Move->MaxWalkSpeed = Dist > 420.f ? 720.f : 430.f;
		if (Dist > 130.f) AddMovementInput((FollowTarget - Me).GetSafeNormal2D());
	}
}
bool ACallowayFighter::AsNew() const
{
	return Kind == ECallowayRole::Civilian && bWalks && bFigure && !bDown && !bLies && !bRiding && !bSwim && !bStage && !bPistol && !bCuffed && !bLoadOn && !bBrolly && !Target.IsValid() && RideNow == ECallowayRide::None && StainHold <= 0.f && LastHurt < 0.f && UpSince < 0.f && Health >= Stats.Health && !GetAttachParentActor() && DisplayName.StartsWith(TEXT("Passant"));
}
void ACallowayFighter::Rest()
{
	Hush(); Phone = ECallowayPhone::Away; GetCharacterMovement()->StopMovementImmediately(); GetCharacterMovement()->SetComponentTickEnabled(false); GetMesh()->SetComponentTickEnabled(false);
	SetActorHiddenInGame(true); SetActorEnableCollision(false); SetActorTickEnabled(false); SetActorLocation(FVector(0, 0, -5000));
}
void ACallowayFighter::Again(const FVector& Ground)
{
	bPanic = bGreeted = bGroup = bWasPanic = bTalksWalking = false; Crosses = 0; Rush = 1.f; FearUntil = NextWord = HoldUntil = WaveUntil = 0.f; Patience = calloway::passant::FGeduld(); FollowTarget = Ground;
	SetActorTickEnabled(true); GetCharacterMovement()->SetComponentTickEnabled(true); GetMesh()->SetComponentTickEnabled(true); SetActorEnableCollision(true); SetActorHiddenInGame(false);
	if (const FVector Up = Ground + FVector(0, 0, 110); !TeleportTo(Up, GetActorRotation())) SetActorLocation(Up, false, nullptr, ETeleportType::TeleportPhysics); // steht dort schon etwas, sonst fiele er unter der Stadt ins Leere
}
bool ACallowayFighter::IsWaiting() const { return GetWorld()->GetTimeSeconds() < HoldUntil; }
void ACallowayFighter::EndWaveIn(float Seconds) { WaveUntil = FMath::Min(WaveUntil, static_cast<float>(GetWorld()->GetTimeSeconds()) + Seconds); }
void ACallowayFighter::ClearBrolly(const FVector& Eye, const FVector& Face)
{
	if (!bBrolly || !Brolly->GetStaticMesh()) return;
	const FVector Top = Brolly->GetComponentTransform().TransformPosition(FVector(0, 0, 75)), D = Face - Eye; const double T = FMath::Clamp(FVector::DotProduct(Top - Eye, D) / FMath::Max(1., D.SizeSquared()), 0., 1.);
	if (FVector::DistSquared(Top, Eye) > 95. * 95. && (T > .92 || FVector::DistSquared(Top, Eye + D * T) > 62. * 62.)) return;
	BrollyAway = GetWorld()->GetTimeSeconds() + .15f; Brolly->SetVisibility(false);
}
