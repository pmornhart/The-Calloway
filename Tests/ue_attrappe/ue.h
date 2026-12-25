// Attrappe der benutzten Unreal-Schnittstellen. Damit prueft Tests/ue_pruefen.sh Schreibweise und Typen ohne Unreal.
// Sie fuehrt nichts aus und ersetzt keinen echten Build.
#pragma once
#include <cmath>
#include <cstdint>
#include <functional>
#include <initializer_list>
#include <memory>
#include <string>
#include <type_traits>
#include <vector>
#define UCLASS(...)
#define UENUM(...)
#define UPROPERTY(...)
#define UFUNCTION(...)
#define GB2_(F, L) F##_##L
#define GB1_(F, L) GB2_(F, L)
#define GENERATED_BODY(...) GB1_(CURRENT_FILE_ID, __LINE__)
#define TEXT(X) u##X
#define check(X)
#define UE_PI 3.1415926f
using int32 = int32_t; using int64 = int64_t; using uint8 = uint8_t; using uint32 = uint32_t; using TCHAR = char16_t;
// Namen von Feldern der echten Unreal-Klassen. Eine oertliche Variable gleichen Namens bricht den echten Build (C4458), hier faellt sie so schon vorher auf.
struct FVerdeckt {};
struct UClass; struct UWorld; struct AActor; struct UObject;
template <class T> std::remove_reference_t<T>&& MoveTemp(T&& X) { return static_cast<std::remove_reference_t<T>&&>(X); }
template <class T> struct TObjectPtr { T* P = nullptr; TObjectPtr() = default; TObjectPtr(T* X) : P(X) {} TObjectPtr(decltype(nullptr)) {} template <class U> requires std::is_convertible_v<U*, T*> TObjectPtr(const TObjectPtr<U>& X) : P(X.P) {} operator T*() const { return P; } T* operator->() const { return P; } T& operator*() const { return *P; } T* Get() const { return P; } };
template <class T> struct TWeakObjectPtr { TWeakObjectPtr() = default; TWeakObjectPtr(T*) {} TWeakObjectPtr(const TObjectPtr<T>&) {} bool IsValid() const; T* Get() const; T* operator->() const; T& operator*() const; };
template <class T> struct TSubclassOf { TSubclassOf() = default; TSubclassOf(UClass*) {} };
template <class T> struct TArray
{ void Append(std::initializer_list<T>);
	TArray() = default; TArray(std::initializer_list<T>); int32 Num() const; T& operator[](int32); const T& operator[](int32) const; int32 Add(const T&); template <class... A> int32 Emplace(A&&...); void Reset(); void Reserve(int32); void SetNum(int32); void RemoveAt(int32); T Pop(); T& Last(); const T& Last() const; bool IsValidIndex(int32) const; bool Contains(const T&) const; int32 Remove(const T&); template <class F> void Sort(F) {} T* begin(); T* end(); const T* begin() const; const T* end() const;
};
template <class K, class V> struct TPair { K Key; V Value; TPair() = default; TPair(const K&, const V&); };
template <class K, class V> struct TMap { V& Add(const K&, const V&); V* Find(const K&); const V* Find(const K&) const; V& FindOrAdd(const K&); int32 Remove(const K&); int32 Num() const; TPair<K, V>* begin(); TPair<K, V>* end(); };
template <class T> struct TFunction; template <class R, class... A> struct TFunction<R(A...)> { TFunction() = default; template <class F> requires std::is_invocable_r_v<R, const F&, A...> TFunction(F) {} R operator()(A...) const; };
// Wie in Unreal: Platzhalter und Typen muessen schon beim Uebersetzen zusammenpassen.
template <class A> constexpr char KindOf() { using T = std::decay_t<A>; return std::is_same_v<T, const TCHAR*> || std::is_same_v<T, TCHAR*> ? 's' : std::is_floating_point_v<T> ? 'f' : std::is_integral_v<T> && sizeof(T) <= 4 ? 'd' : std::is_integral_v<T> ? 'l' : '?'; }
void FormatPasstNicht();
template <class... A> struct TFmt { template <int N> consteval TFmt(const TCHAR (&F)[N]) { const char K[] = {KindOf<A>()..., 0}; int I = 0; for (int P = 0; P + 1 < N; ++P) { if (F[P] != u'%') continue; ++P; if (F[P] == u'%') continue; while (F[P] == u'.' || (F[P] >= u'0' && F[P] <= u'9')) ++P; char W = static_cast<char>(F[P]); if (W == 'l') { P += 2; W = 'l'; } if (K[I] != W) FormatPasstNicht(); ++I; } if (I != sizeof...(A)) FormatPasstNicht(); } };
struct FString
{
	FString() = default; FString(const TCHAR*); template <class... A> static FString Printf(TFmt<std::type_identity_t<A>...>, A...) { return {}; }
	const TCHAR* operator*() const; bool IsEmpty() const; int32 Len() const; const TCHAR* begin() const; const TCHAR* end() const; bool StartsWith(const FString&) const; FString Left(int32) const; FString ToUpper() const; void ReplaceInline(const TCHAR*, const TCHAR*); bool Contains(const TCHAR*) const; void Reset(); static FString SanitizeFloat(double); bool operator==(const FString&) const; bool operator==(const TCHAR*) const; FString& operator+=(const FString&);
};
FString operator+(const FString&, const FString&); FString operator+(const FString&, const TCHAR*); FString operator+(const TCHAR*, const FString&); FString operator/(const FString&, const FString&); FString operator/(const FString&, const TCHAR*);
inline const TCHAR* CallowayWide(const char*) { return nullptr; }
inline const char* CallowayNarrow(const TCHAR*) { return nullptr; }
#define UTF8_TO_TCHAR(X) CallowayWide(X)
#define TCHAR_TO_UTF8(X) CallowayNarrow(X)
struct FName { FName() = default; FName(const TCHAR*); FString ToString() const; }; inline const FName NAME_None;
struct FText { static FText FromString(const FString&); static FText GetEmpty(); static FText AsNumber(int64); FString ToString() const; };
struct FVector2D { double X, Y; FVector2D(double, double); FVector2D operator/(double) const; }; struct FBox2D { FVector2D Min, Max; FBox2D(const FVector2D&, const FVector2D&); };
struct FRotator; struct FQuat; struct FVector4 { FVector4(double, double, double, double); };
struct FVector
{
	double X = 0, Y = 0, Z = 0; FVector() = default; FVector(double A, double B, double C) : X(A), Y(B), Z(C) {} explicit FVector(double A) : X(A), Y(A), Z(A) {}
	static const FVector ZeroVector, UpVector; FVector operator+(const FVector&) const; FVector operator-(const FVector&) const; FVector operator*(double) const; FVector operator/(double) const; FVector operator-() const; FVector& operator+=(const FVector&); FVector& operator-=(const FVector&);
	double Size() const; double Size2D() const; FVector GetSafeNormal() const; FVector GetSafeNormal2D() const; FVector GetClampedToMaxSize(double) const; FRotator Rotation() const;
	static double Dist(const FVector&, const FVector&); static double Dist2D(const FVector&, const FVector&); static double DotProduct(const FVector&, const FVector&); static FVector CrossProduct(const FVector&, const FVector&); static FVector VectorPlaneProject(const FVector&, const FVector&);
};
FVector operator*(double, const FVector&);
struct FRotator { double Pitch = 0, Yaw = 0, Roll = 0; FRotator() = default; FRotator(double A, double B, double C) : Pitch(A), Yaw(B), Roll(C) {} static const FRotator ZeroRotator; FVector Vector() const; FVector RotateVector(const FVector&) const; FRotator operator+(const FRotator&) const; };
struct FQuat { double X, Y, Z, W; FQuat() = default; FQuat(double, double, double, double); FQuat(const FVector&, double); FQuat operator*(const FQuat&) const; };
struct EAxis { enum Type { X, Y, Z }; }; struct FRotationMatrix { explicit FRotationMatrix(const FRotator&); FVector GetUnitAxis(EAxis::Type) const; static FRotationMatrix MakeFromXZ(const FVector&, const FVector&); FQuat ToQuat() const; };
struct FTransform { FTransform() = default; FTransform(const FRotator&, const FVector&, const FVector& = FVector(1.)); FTransform(const FQuat&, const FVector&, const FVector& = FVector(1.)); FTransform operator*(const FTransform&) const; FQuat GetRotation() const; FVector GetScale3D() const; FTransform GetRelativeTransform(const FTransform&) const; void Blend(const FTransform&, const FTransform&, float); FVector InverseTransformVectorNoScale(const FVector&) const; FVector GetLocation() const; void AddToTranslation(const FVector&); };
struct FIntPoint { int32 X, Y; FIntPoint(int32 A, int32 B) : X(A), Y(B) {} }; struct FIntVector { int32 X = 0, Y = 0, Z = 0; FIntVector() = default; FIntVector(int32, int32, int32); };
struct FColor { uint8 R = 0, G = 0, B = 0, A = 255; FColor() = default; FColor(uint8, uint8, uint8, uint8 = 255); static const FColor White; };
struct FLinearColor { float R = 0, G = 0, B = 0, A = 1; FLinearColor() = default; constexpr FLinearColor(float X, float Y, float Z, float W = 1.f) : R(X), G(Y), B(Z), A(W) {} FLinearColor(const FColor&); FLinearColor operator*(float) const; FLinearColor operator+(const FLinearColor&) const; FString ToString() const; FColor ToFColor(bool) const; static FLinearColor MakeFromHSV8(uint8, uint8, uint8); static const FLinearColor White, Red; };
template <class... T> concept Mix = (std::is_floating_point_v<T> && ...) || (std::is_same_v<T, std::common_type_t<T...>> && ...);
struct FMath
{
	template <class A> static A Abs(A); template <class A> static A Sign(A); template <class A, class B, class C> requires Mix<A, B, C> static std::common_type_t<A, B, C> Clamp(A, B, C); template <class A, class B> requires Mix<A, B> static std::common_type_t<A, B> Max(A, B); template <class A, class B> requires Mix<A, B> static std::common_type_t<A, B> Min(A, B);
	template <class A, class B, class C> static std::common_type_t<A, B> Lerp(A, B, C); static double Fmod(double, double); static float Cos(float); static float Sin(float); static float Pow(float, float); static float DegreesToRadians(float); static int32 FloorToInt32(double); static double FloorToDouble(double); static int32 RoundToInt(float); static int32 RoundToInt32(double);
	static float FRand(); static float FRandRange(float, float); static int32 RandRange(int32, int32); static bool RandBool(); static float FInterpTo(float, float, float, float); static float FInterpConstantTo(float, float, float, float); static FVector VInterpTo(const FVector&, const FVector&, float, float); static FRotator RInterpTo(const FRotator&, const FRotator&, float, float); static float ClampAngle(double, float, float); template <class A, class B> static std::common_type_t<A, B> FindDeltaAngleDegrees(A, B);
};
struct FRandomStream { explicit FRandomStream(int32); float FRand(); float FRandRange(float, float); int32 RandRange(int32, int32); };
struct FDateTime { static FDateTime Now(); FString ToString(const TCHAR*) const; };
template <class T> struct TSharedRef; template <class T> struct TSharedPtr { TSharedPtr() = default; TSharedPtr(decltype(nullptr)) {} template <class U> requires std::is_convertible_v<U*, T*> TSharedPtr(const TSharedRef<U>&) {} bool IsValid() const; void Reset(); T* Get() const; T* operator->() const; T& operator*() const; TSharedRef<T> ToSharedRef() const; };
template <class T> struct TSharedRef { TSharedRef() = default; template <class U> requires std::is_convertible_v<U*, T*> TSharedRef(const TSharedRef<U>&) {} T* operator->() const; T& operator*() const; T& Get() const; };
template <class T, class... A> TSharedPtr<T> MakeShared(A&&... X) { if (false) T(std::forward<A>(X)...); return {}; }
// ---- Objekte
struct UObject { UWorld* GetWorld() const; FString GetName() const; virtual ~UObject() = default; }; struct UClass : UObject {}; struct USoundBase : UObject { float GetDuration(); }; struct UMaterialInterface : UObject {}; struct FBox { FVector GetExtent() const; }; struct UStaticMesh : UObject { FBox GetBoundingBox() const; }; struct FReferenceSkeleton { int32 GetNum() const; FName GetBoneName(int32) const; int32 GetParentIndex(int32) const; const TArray<FTransform>& GetRefBonePose() const; }; struct USkinnedAsset : UObject {}; struct USkeletalMesh : USkinnedAsset { const FReferenceSkeleton& GetRefSkeleton() const; struct USkeleton* GetSkeleton() const; }; struct UFont : UObject {}; struct UPhysicsAsset : UObject {};
struct UMaterialInstanceDynamic : UMaterialInterface { static UMaterialInstanceDynamic* Create(UMaterialInterface*, UObject*); void SetVectorParameterValue(FName, FLinearColor); void SetScalarParameterValue(FName, float); };
template <class T> T* LoadObject(UObject*, const TCHAR*); template <class T> T* NewObject(UObject*); template <class T> T* Cast(UObject*); template <class T> T* Cast(const UObject*); template <class T> T* CastChecked(UObject*);
namespace EEndPlayReason { enum Type { Quit }; } enum class ESpawnActorCollisionHandlingMethod : uint8 { AlwaysSpawn, AdjustIfPossibleButAlwaysSpawn }; enum class EAutoPossessAI : uint8 { Disabled };
struct FActorSpawnParameters { AActor* Owner = nullptr; ESpawnActorCollisionHandlingMethod SpawnCollisionHandlingOverride; };
enum ECollisionChannel { ECC_WorldStatic, ECC_Pawn, ECC_Vehicle }; enum ECollisionResponse { ECR_Ignore, ECR_Block }; namespace ECollisionEnabled { enum Type { NoCollision, QueryAndPhysics }; } namespace EComponentMobility { enum Type { Movable }; }
struct FHitResult { bool bBlockingHit, bStartPenetrating; float PenetrationDepth, Time; FVector Normal, ImpactPoint; AActor* GetActor() const; }; struct FCollisionQueryParams { void AddIgnoredActor(const AActor*); }; struct FCollisionObjectQueryParams { FCollisionObjectQueryParams(ECollisionChannel); };
struct FAttachmentTransformRules { static const FAttachmentTransformRules KeepRelativeTransform, KeepWorldTransform, SnapToTargetNotIncludingScale; }; struct FDetachmentTransformRules { static const FDetachmentTransformRules KeepWorldTransform; };
struct UActorComponent : UObject { void RegisterComponent(); void DestroyComponent(bool = false); void AddTickPrerequisiteActor(AActor*); void Activate(bool = false); void Deactivate(); };
struct USceneComponent : UActorComponent
{
	void SetupAttachment(USceneComponent*, FName = NAME_None); void SetMobility(EComponentMobility::Type); void SetRelativeRotation(FRotator); void SetRelativeRotation(const FQuat&); void SetRelativeTransform(const FTransform&); const FTransform& GetComponentTransform() const; FVector GetComponentLocation() const; FTransform GetSocketTransform(FName) const; void SetRelativeLocation(FVector); void SetRelativeScale3D(FVector); void SetRelativeLocationAndRotation(FVector, FRotator); void SetWorldLocation(FVector); void SetWorldRotation(FRotator); void SetWorldLocationAndRotation(FVector, FRotator); void SetWorldScale3D(FVector); void SetVisibility(bool, bool = false); bool IsVisible() const;
	void SetUsingAbsoluteLocation(bool); void SetUsingAbsoluteRotation(bool); void SetUsingAbsoluteScale(bool); bool AttachToComponent(USceneComponent*, const FAttachmentTransformRules&, FName = NAME_None); bool DoesSocketExist(FName) const; FVector GetSocketLocation(FName) const;
};
struct UPrimitiveComponent : USceneComponent { void SetCollisionProfileName(FName); void SetCastShadow(bool); void SetMaterial(int32, UMaterialInterface*); int32 GetNumMaterials() const; int32 GetMaterialIndex(FName) const; UMaterialInstanceDynamic* CreateDynamicMaterialInstance(int32); bool IsSimulatingPhysics(FName = NAME_None) const; void SetCullDistance(float); void SetCollisionEnabled(ECollisionEnabled::Type); void SetCollisionObjectType(ECollisionChannel); void SetCollisionResponseToAllChannels(ECollisionResponse); void SetCollisionResponseToChannel(ECollisionChannel, ECollisionResponse); void SetCanEverAffectNavigation(bool); void SetSimulatePhysics(bool); void AddImpulse(FVector, FName, bool); };
struct UBoxComponent : UPrimitiveComponent { void SetBoxExtent(FVector); }; struct UCapsuleComponent : UPrimitiveComponent { void InitCapsuleSize(float, float); }; struct UStaticMeshComponent : UPrimitiveComponent { bool SetStaticMesh(UStaticMesh*); };
struct UInstancedStaticMeshComponent : UStaticMeshComponent { int32 AddInstance(const FTransform&, bool = false); TArray<int32> AddInstances(const TArray<FTransform>&, bool, bool = false, bool = true); void SetCullDistances(int32, int32); bool UpdateInstanceTransform(int32, const FTransform&, bool, bool, bool); }; struct UHierarchicalInstancedStaticMeshComponent : UInstancedStaticMeshComponent {};
struct FProcMeshTangent {}; struct UProceduralMeshComponent : UPrimitiveComponent { void CreateMeshSection(int32, const TArray<FVector>&, const TArray<int32>&, const TArray<FVector>&, const TArray<FVector2D>&, const TArray<FVector2D>&, const TArray<FVector2D>&, const TArray<FVector2D>&, const TArray<FColor>&, const TArray<FProcMeshTangent>&, bool); };
enum class ELightUnits : uint8 { Candelas };
struct ULightComponent : USceneComponent { float Intensity, VolumetricScatteringIntensity; FColor LightColor; bool CastShadows; void SetIntensity(float); void SetCastShadows(bool); void SetVolumetricScatteringIntensity(float); void SetLightColor(FLinearColor, bool = true); }; struct UDirectionalLightComponent : ULightComponent { int32 ForwardShadingPriority; }; struct UPointLightComponent : ULightComponent { ELightUnits IntensityUnits; float AttenuationRadius, SourceRadius; void SetAttenuationRadius(float); }; struct USpotLightComponent : UPointLightComponent { float InnerConeAngle, OuterConeAngle; }; struct USkyLightComponent : USceneComponent { float Intensity; void RecaptureSky(); };
struct UExponentialHeightFogComponent : USceneComponent { void SetFogDensity(float); void SetFogHeightFalloff(float); void SetFogMaxOpacity(float); void SetVolumetricFog(bool); void SetVolumetricFogScatteringDistribution(float); void SetVolumetricFogExtinctionScale(float); void SetFogInscatteringColor(FLinearColor); };
struct FPostProcessSettings { bool bOverride_AutoExposureMinBrightness, bOverride_AutoExposureMaxBrightness, bOverride_AutoExposureBias, bOverride_BloomIntensity, bOverride_VignetteIntensity, bOverride_FilmGrainIntensity, bOverride_SceneFringeIntensity, bOverride_ColorContrast, bOverride_ColorGainShadows, bOverride_ColorGainHighlights; float AutoExposureMinBrightness, AutoExposureMaxBrightness, AutoExposureBias, BloomIntensity, VignetteIntensity, FilmGrainIntensity, SceneFringeIntensity; FVector4 ColorContrast, ColorGainShadows, ColorGainHighlights; };
struct UPostProcessComponent : USceneComponent { FPostProcessSettings Settings; bool bUnbound; };
enum EHorizTextAligment { EHTA_Center }; enum EVerticalTextAligment { EVRTA_TextCenter }; struct UTextRenderComponent : UPrimitiveComponent { void SetFont(UFont*); void SetTextMaterial(UMaterialInterface*); void SetHorizontalAlignment(EHorizTextAligment); void SetVerticalAlignment(EVerticalTextAligment); void SetWorldSize(float); void SetTextRenderColor(FColor); void SetText(const FText&); };
enum class EVisibilityBasedAnimTickOption : uint8 { AlwaysTickPoseAndRefreshBones };
struct USkinnedMeshComponent : UPrimitiveComponent { EVisibilityBasedAnimTickOption VisibilityBasedAnimTickOption; void SetLeaderPoseComponent(USkinnedMeshComponent*, bool = false); UPhysicsAsset* GetPhysicsAsset() const; void SetForcedLOD(int32); const TArray<FTransform>& GetComponentSpaceTransforms() const; void SetSkinnedAssetAndUpdate(USkinnedAsset*, bool = true); int32 GetBoneIndex(FName) const; FName GetBoneName(int32) const; };
namespace EBoneSpaces { enum Type { WorldSpace, ComponentSpace }; } struct UPoseableMeshComponent : USkinnedMeshComponent { TArray<FTransform> BoneSpaceTransforms; void SetBoneTransformByName(FName, const FTransform&, EBoneSpaces::Type); }; struct USkeletalMeshComponent : USkinnedMeshComponent { void SetSkeletalMesh(USkeletalMesh*, bool = true); USkeletalMesh* GetSkeletalMeshAsset() const; void SetAnimInstanceClass(UClass*); };
struct USpringArmComponent : USceneComponent { float TargetArmLength, CameraLagSpeed, ProbeSize; FVector SocketOffset; bool bUsePawnControlRotation, bEnableCameraLag; }; struct UCameraComponent : USceneComponent { bool bConstrainAspectRatio; void SetFieldOfView(float); };
struct FSoundAttenuationSettings { bool bAttenuate, bSpatialize; float FalloffDistance; };
struct UAudioComponent : USceneComponent { bool bAutoDestroy, bAutoActivate, bOverrideAttenuation; FSoundAttenuationSettings AttenuationOverrides; void FadeIn(float, float = 1.f, float = 0.f); void Play(float = 0.f); void Stop(); bool IsPlaying() const; void FadeOut(float, float); void SetSound(USoundBase*); void SetPitchMultiplier(float); void SetVolumeMultiplier(float); };
struct FNavAgentProperties { bool bCanCrouch; }; enum EMovementMode { MOVE_Walking };
struct UCharacterMovementComponent : UActorComponent { bool IsFalling() const; bool bOrientRotationToMovement, bRunPhysicsWithNoController; FRotator RotationRate; float MaxWalkSpeed, BrakingDecelerationWalking; FNavAgentProperties& GetNavAgentPropertiesRef(); void StopMovementImmediately(); void DisableMovement(); void SetMovementMode(EMovementMode, uint8 = 0); };
struct FActorTickFunction { bool bCanEverTick; };
struct AActor : UObject
{ FVerdeckt ActorGuid, Children, CreationTime, CustomTimeDilation, DataLayers, InitialLifeSpan, InputComponent, InputPriority, InstanceComponents, Instigator, Layers, NetPriority, OnActorHit, OnClicked, OnDestroyed, OnReleased, Owner, PivotOffset, RemoteRole, Role, SpriteScale, Tags, bBlockInput, bCanBeDamaged, bEditable, bHidden;
	USceneComponent* RootComponent; FActorTickFunction PrimaryActorTick; virtual void BeginPlay(); virtual void Tick(float); virtual void Destroyed(); virtual void EndPlay(const EEndPlayReason::Type); template <class T> T* CreateDefaultSubobject(FName); bool Destroy(bool = false, bool = true); void SetLifeSpan(float); float GetGameTimeSinceCreation() const;
	FVector GetActorLocation() const; FVector GetVelocity() const; FRotator GetActorRotation() const; FTransform GetActorTransform() const; FVector GetActorForwardVector() const; FVector GetActorRightVector() const; bool SetActorLocation(const FVector&); bool SetActorRotation(FRotator); bool SetActorLocationAndRotation(FVector, FRotator); bool SetActorTransform(const FTransform&); void SetActorScale3D(FVector); void AddActorWorldOffset(FVector, bool = false, FHitResult* = nullptr); void AddActorWorldRotation(FRotator); virtual bool TeleportTo(const FVector&, const FRotator&, bool = false, bool = false);
	void SetActorHiddenInGame(bool); void SetActorEnableCollision(bool); void AttachToActor(AActor*, const FAttachmentTransformRules&, FName = NAME_None); bool AttachToComponent(USceneComponent*, const FAttachmentTransformRules&, FName = NAME_None); void DetachFromActor(const FDetachmentTransformRules&); template <class T> void GetComponents(TArray<T*>&) const;
};
struct AStaticMeshActor : AActor { static UClass* StaticClass(); UStaticMeshComponent* GetStaticMeshComponent() const; }; struct ACameraActor : AActor { static UClass* StaticClass(); UCameraComponent* GetCameraComponent() const; }; struct APlayerCameraManager : AActor { FVector GetCameraLocation() const; FRotator GetCameraRotation() const; };
struct AController : AActor { FVerdeckt Character, ControlRotation, OldPawn, OnNewPawn, Pawn, PlayerState, StartSpot, StateName, TransformComponent; FRotator GetControlRotation() const; void SetControlRotation(const FRotator&); virtual void Possess(struct APawn*); struct APawn* GetPawn() const; }; struct AAIController : AController { static UClass* StaticClass(); };
struct APawn : AActor { FVerdeckt BaseEyeHeight, Controller, LastHitBy, PlayerState; UClass* AIControllerClass; EAutoPossessAI AutoPossessAI; bool bUseControllerRotationYaw; void SpawnDefaultController(); void AddMovementInput(FVector, float = 1.f, bool = false); };
struct ACharacter : APawn { FVerdeckt ArrowComponent, CapsuleComponent, CharacterMovement, JumpMaxHoldTime, LandedDelegate, Mesh, SavedRootMotion, bPressedJump; USkeletalMeshComponent* GetMesh() const; UCapsuleComponent* GetCapsuleComponent() const; UCharacterMovementComponent* GetCharacterMovement() const; void Crouch(bool = false); void UnCrouch(bool = false); void LaunchCharacter(FVector, bool, bool); };
struct FKey {}; struct EKeys { static const FKey W, A, S, D, E, F, C, Q, R, V, Up, Down, Left, Right, Tab, Escape, F5, One, Two, Three, SpaceBar, LeftShift, LeftMouseButton, RightMouseButton, Gamepad_FaceButton_Left, Gamepad_FaceButton_Top, Gamepad_FaceButton_Right, Gamepad_DPad_Down, Gamepad_DPad_Right, Gamepad_LeftShoulder, Gamepad_LeftX, Gamepad_LeftY, Gamepad_RightX, Gamepad_RightY, Gamepad_LeftTriggerAxis, Gamepad_RightTriggerAxis, Gamepad_LeftThumbstick, Gamepad_RightShoulder; };
struct FInputModeDataBase {}; struct FInputModeGameAndUI : FInputModeDataBase { void SetHideCursorDuringCapture(bool); }; struct FInputModeGameOnly : FInputModeDataBase {};
struct APlayerController : AController { FVerdeckt HiddenActors, MuteList, MyHUD, Player, PlayerCameraManager, PlayerInput, RotationInput, SpawnLocation, TargetViewRotation, bShowMouseCursor; virtual void PlayerTick(float); void SetShowMouseCursor(bool); void SetInputMode(const FInputModeDataBase&); void SetViewTarget(AActor*); void SetViewTargetWithBlend(AActor*, float = 0.f); bool WasInputKeyJustPressed(FKey) const; bool IsInputKeyDown(FKey) const; float GetInputAnalogKeyState(FKey) const; void GetInputMouseDelta(float&, float&) const; void GetPlayerViewPoint(FVector&, FRotator&) const; };
struct AGameModeBase : AActor { FVerdeckt GameSession, GameState, OptionsString, Pausers, bPauseable; UClass *DefaultPawnClass, *HUDClass, *PlayerControllerClass; virtual void RestartPlayer(AController*); struct UGameInstance* GetGameInstance() const; }; struct UGameInstance : UObject { FVerdeckt LocalPlayers, OnlineSession, TimerManager;};
struct SWidget; struct UGameViewportClient : UObject { void AddViewportWidgetContent(TSharedRef<SWidget>, int32); void RemoveViewportWidgetContent(TSharedRef<SWidget>); };
struct UWorld : UObject { template <class T> T* SpawnActor(); template <class T> T* SpawnActor(UClass*, const FVector&, const FRotator&, const FActorSpawnParameters& = {}); template <class T> T* SpawnActor(UClass*, const FTransform&, const FActorSpawnParameters& = {}); double GetTimeSeconds() const; APlayerController* GetFirstPlayerController() const; UGameViewportClient* GetGameViewport() const; template <class T> T* GetAuthGameMode() const; bool LineTraceSingleByObjectType(FHitResult&, const FVector&, const FVector&, const FCollisionObjectQueryParams&, const FCollisionQueryParams&) const; };
struct UGameplayStatics { static APlayerCameraManager* GetPlayerCameraManager(const UObject*, int32); static void PlaySound2D(const UObject*, USoundBase*, float = 1.f); static UAudioComponent* SpawnSound2D(const UObject*, USoundBase*, float = 1.f, float = 1.f, float = 0.f, void* = nullptr, bool = false, bool = true); static void PlaySoundAtLocation(const UObject*, USoundBase*, FVector, float, float); };
namespace EQuitPreference { enum Type { Quit }; } struct UKismetSystemLibrary { static void QuitGame(const UObject*, APlayerController*, EQuitPreference::Type, bool); };
struct FPackageName { static bool DoesPackageExist(const FString&); static FString GetShortName(const FString&); }; struct FPaths { static FString ProjectSavedDir(); static FString ProjectContentDir(); static bool FileExists(const FString&); static FString ConvertRelativePathToFull(const FString&); }; struct FCommandLine { static const TCHAR* Get(); }; struct FParse { static bool Param(const TCHAR*, const TCHAR*); }; struct FScreenshotRequest { static void RequestScreenshot(const FString&, bool, bool); }; struct IFileManager { static IFileManager& Get(); bool FileExists(const TCHAR*); bool Move(const TCHAR*, const TCHAR*, bool, bool); };
struct FFileHelper { enum class EEncodingOptions { ForceUTF8WithoutBOM }; static bool LoadFileToString(FString&, const TCHAR*); static bool SaveStringToFile(const FString&, const TCHAR*, EEncodingOptions); };
// ---- Slate
struct FMargin { FMargin(float); FMargin(float, float); FMargin(float, float, float, float); }; struct FReply { static FReply Handled(); }; struct EVisibility { static const EVisibility Visible, Collapsed, Hidden, HitTestInvisible, SelfHitTestInvisible; }; struct FOptionalSize { FOptionalSize(float); };
struct UTexture2D : UObject { void AddToRoot(); }; struct FSlateBrush { FVector2D ImageSize{0, 0}; void SetResourceObject(UObject*); }; struct FSlateRoundedBoxBrush : FSlateBrush { FSlateRoundedBoxBrush(const FLinearColor&, float); }; struct FSlateColor { FSlateColor(const FLinearColor&); };
struct FButtonStyle { FButtonStyle& SetNormal(const FSlateBrush&); FButtonStyle& SetHovered(const FSlateBrush&); FButtonStyle& SetPressed(const FSlateBrush&); FButtonStyle& SetDisabled(const FSlateBrush&); FButtonStyle& SetNormalPadding(const FMargin&); FButtonStyle& SetPressedPadding(const FMargin&); };
struct FSlateFontInfo { int32 LetterSpacing; FSlateFontInfo(const FString&, float); FSlateFontInfo(const FSlateFontInfo&) = default; }; struct ISlateStyle { const FSlateBrush* GetBrush(const char*) const; }; struct FCoreStyle { static const ISlateStyle& Get(); static FSlateFontInfo GetDefaultFontStyle(const char*, float); };
template <class T> struct TAttribute { TAttribute() = default; template <class U> requires std::is_convertible_v<U, T> TAttribute(U) {} template <class F> static TAttribute CreateLambda(F X) { if (false) { T Y = X(); (void)Y; } return {}; } };
enum EHorizontalAlignment { HAlign_Left, HAlign_Center, HAlign_Right }; enum EVerticalAlignment { VAlign_Top, VAlign_Center, VAlign_Bottom }; namespace ETextJustify { enum Type { Left, Center }; }
struct SNullW; struct SWidget { void SetVisibility(TAttribute<EVisibility>); virtual ~SWidget() = default; };
template <class D> struct TSlotArgs { D& HAlign(EHorizontalAlignment); D& VAlign(EVerticalAlignment); D& Padding(TAttribute<FMargin>); D& Padding(float, float); D& Padding(float, float, float, float); D& AutoHeight(); D& AutoWidth(); D& FillHeight(float); D& FillWidth(float); D& operator[](TSharedRef<SWidget>); }; struct FSlot : TSlotArgs<FSlot> {};
#define A_(T, N) FArguments& N(TAttribute<T>); template <class F> FArguments& N##_Lambda(F X) { if (false) { T Y = X(); (void)Y; } return *this; }
template <class W> struct TArgs { using FArguments = W; W& IsEnabled(TAttribute<bool>); W& Visibility(TAttribute<EVisibility>); template <class F> W& Visibility_Lambda(F X) { if (false) { EVisibility Y = X(); (void)Y; } return static_cast<W&>(*this); } W& operator+(const FSlot&); W& operator[](TSharedRef<SWidget>); };
#define SLOT_ static FSlot Slot(); FSlot& AddSlot();
struct SBox : SWidget { struct FArguments : TArgs<FArguments> { A_(FOptionalSize, WidthOverride) A_(FOptionalSize, HeightOverride) A_(FMargin, Padding) FArguments& HAlign(EHorizontalAlignment); FArguments& VAlign(EVerticalAlignment); }; void SetContent(TSharedRef<SWidget>); };
struct SDPIScaler : SWidget { struct FArguments : TArgs<FArguments> { A_(float, DPIScale) }; };
struct SBorder : SWidget { struct FArguments : TArgs<FArguments> { A_(const FSlateBrush*, BorderImage) A_(FSlateColor, BorderBackgroundColor) A_(FMargin, Padding) FArguments& HAlign(EHorizontalAlignment); FArguments& VAlign(EVerticalAlignment); }; };
struct SImage : SWidget { struct FArguments : TArgs<FArguments> { A_(const FSlateBrush*, Image) A_(FSlateColor, ColorAndOpacity) }; };
struct STextBlock : SWidget { struct FArguments : TArgs<FArguments> { A_(FText, Text) A_(FSlateFontInfo, Font) A_(FSlateColor, ColorAndOpacity) A_(bool, AutoWrapText) A_(FVector2D, ShadowOffset) A_(FLinearColor, ShadowColorAndOpacity) A_(ETextJustify::Type, Justification) }; };
struct SButton : SWidget { struct FArguments : TArgs<FArguments> { FArguments& IsFocusable(bool); FArguments& ButtonStyle(const FButtonStyle*); FArguments& HAlign(EHorizontalAlignment); FArguments& VAlign(EVerticalAlignment); A_(FMargin, ContentPadding) template <class F> FArguments& OnClicked_Lambda(F X) { if (false) { FReply Y = X(); (void)Y; } return *this; } }; };
struct SVerticalBox : SWidget { struct FArguments : TArgs<FArguments> {}; SLOT_ }; struct SHorizontalBox : SWidget { struct FArguments : TArgs<FArguments> {}; SLOT_ }; struct SOverlay : SWidget { struct FArguments : TArgs<FArguments> {}; SLOT_ }; struct SScrollBox : SWidget { struct FArguments : TArgs<FArguments> {}; SLOT_ };
struct SUniformGridPanel : SWidget { struct FArguments : TArgs<FArguments> { A_(FMargin, SlotPadding) }; FSlot& AddSlot(int32, int32); };
struct SCompoundWidget : SWidget { FSlot ChildSlot; };
#define SLATE_BEGIN_ARGS(W) struct FArguments : TArgs<FArguments> { using WidgetArgsType = FArguments; FArguments()
#define SLATE_ARGUMENT(T, N) T _##N; FArguments& N(T X) { _##N = X; return *this; }
#define SLATE_END_ARGS() };
template <class W> struct TDecl { template <class A> TSharedRef<W> operator<<=(A&&) const { return {}; } }; template <class W, class P> struct TDeclOut { template <class A> TSharedRef<W> operator<<=(A&&) const { return {}; } }; template <class W> TDecl<W> MakeDecl(); template <class W, class P> TDeclOut<W, P> MakeDeclOut(P&);
#define SNew(W) MakeDecl<W>() <<= W::FArguments()
#define SAssignNew(P, W) MakeDeclOut<W>(P) <<= W::FArguments()
#define UE_LOG(Category, Verbosity, Format, ...) (void)FString::Printf(Format, ##__VA_ARGS__)
