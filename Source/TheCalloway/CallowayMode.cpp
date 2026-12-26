#include "CallowayMode.h"
#include "Core/CallowayLage.h"
#include "CallowayCar.h"
#include "CallowayCity.h"
#include "CallowayFighter.h"
#include "CallowayInstance.h"
#include "CallowayUi.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMeshActor.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Sound/SoundBase.h"

struct FCallowayLook { const TCHAR* Name; FLinearColor Suit; bool bWoman; };
static FCallowayLook CallowayLookOf(const FString& Name)
{
	static const FCallowayLook All[] = {
		{TEXT("Mara Voss"), FLinearColor(.05f, .07f, .06f), true}, {TEXT("Isaak Brandt"), FLinearColor(.012f, .012f, .013f), false},
		{TEXT("Noor Adler"), FLinearColor(.03f, .035f, .025f), true}, {TEXT("Helene Falk"), FLinearColor(.16f, .11f, .06f), true},
		{TEXT("Vivienne Morel"), FLinearColor(.22f, .01f, .03f), true}, {TEXT("Rocco Krahl"), FLinearColor(.05f, .02f, .08f), false},
		{TEXT("Viktor Saal"), FLinearColor(.12f, .12f, .13f), false}, {TEXT("Jonas Voss"), FLinearColor(.08f, .06f, .04f), false},
		{TEXT("Elias Thorn"), FLinearColor(.3f, .28f, .25f), false}, {TEXT("Tilda Rahn"), FLinearColor(.02f, .02f, .025f), true},
		{TEXT("Yara Demir"), FLinearColor(.02f, .02f, .025f), true}, {TEXT("Lotte Prinz"), FLinearColor(.02f, .02f, .025f), true}, {TEXT("Ada Stern"), FLinearColor(.02f, .02f, .025f), true}};
	for (const FCallowayLook& L : All) if (Name == L.Name) return L;
	return {TEXT(""), FLinearColor(.014f, .014f, .016f), false};
}

ACallowayMode::ACallowayMode()
{
	PrimaryActorTick.bCanEverTick = true;
	DefaultPawnClass = nullptr; HUDClass = nullptr; PlayerControllerClass = ACallowayPlayer::StaticClass();
}
UCallowayInstance& ACallowayMode::Instance() const { return *CastChecked<UCallowayInstance>(GetGameInstance()); }
calloway::FGame& ACallowayMode::Game() const { return Instance().Game; }
void ACallowayMode::Save() const
{
	if (bPhotos || Ui == ECallowayUi::Menu) return;
	Instance().SaveGame(); UCallowayInstance::Options().Clock = FMath::RoundToInt32(Hours * 60.0); UCallowayInstance::SaveOptions();
}
void ACallowayMode::Blip(const TCHAR* Name) const { if (USoundBase* S = UCallowayInstance::Sound(Name)) UGameplayStatics::PlaySound2D(this, S, .7f * UCallowayInstance::Options().WorldLevel()); }

void ACallowayMode::Loop(TObjectPtr<UAudioComponent>& Slot, const TCHAR* Name, float Volume)
{
	if (USoundBase* S = UCallowayInstance::Sound(Name)) Slot = UGameplayStatics::SpawnSound2D(this, S, Volume * FMath::Max(.001f, UCallowayInstance::Options().WorldLevel()), 1.f, 0.f, nullptr, false, false);
}

ACallowayFighter* ACallowayMode::SpawnFighter(const FVector& At)
{
	FActorSpawnParameters P; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	return GetWorld()->SpawnActor<ACallowayFighter>(ACallowayFighter::StaticClass(), At + FVector(0, 0, 110), FRotator::ZeroRotator, P);
}
AStaticMeshActor* ACallowayMode::SpawnProp(const TCHAR* Shape, const TCHAR* Material, const FVector& At, const FVector& Scale)
{
	AStaticMeshActor* A = GetWorld()->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), At, FRotator::ZeroRotator);
	if (!A) return nullptr;
	UStaticMeshComponent* C = A->GetStaticMeshComponent();
	C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(UCallowayInstance::Shape(Shape)); C->SetMaterial(0, UCallowayInstance::Material(Material));
	C->SetCollisionProfileName(TEXT("NoCollision")); C->SetCastShadow(false); A->SetActorScale3D(Scale);
	return A;
}

void ACallowayMode::BeginPlay()
{
	Super::BeginPlay();
	City = GetWorld()->SpawnActor<ACallowayCity>();
	const FVector Start = ACallowayCity::LocationPoint(0);
	Boss = SpawnFighter(Start);
	Boss->Setup(ECallowayRole::Boss, Game().BossStats(), FLinearColor(.012f, .015f, .03f), true, false, TEXT("Lucian"));
	SyncCar(); Car->SetActorTransform(ACallowayCity::Parking(ACallowayCity::Off(Start, FVector(900, 0, 0)))); Car->AddActorWorldOffset(FVector(0, 0, 75)); Car->SetActorHiddenInGame(true); // im Menue stuende er hinter den Knoepfen
	Film = GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), ACallowayCity::Off(Start, FVector(-1500, -260, 170)), FRotator(7, 8 + ACallowayCity::Twist(ACallowayCity::ToPlan(Start)), 0));
	Film->GetCameraComponent()->bConstrainAspectRatio = false; Film->GetCameraComponent()->SetFieldOfView(62.f);
	const auto Light = [this](const FLinearColor& Color, float Candela)
	{
		UPointLightComponent* L = NewObject<UPointLightComponent>(Film); L->SetMobility(EComponentMobility::Movable); L->SetupAttachment(Film->GetCameraComponent()); L->SetUsingAbsoluteLocation(true);
		L->IntensityUnits = ELightUnits::Candelas; L->Intensity = Candela; L->LightColor = Color.ToFColor(true); L->AttenuationRadius = 480.f; L->SourceRadius = 18.f; L->CastShadows = false; L->VolumetricScatteringIntensity = 0.f; L->SetVisibility(false); L->RegisterComponent(); return L;
	};
	KeyLight = Light(FLinearColor(1.f, .76f, .54f), 9.f); RimLight = Light(FLinearColor(.36f, .56f, 1.f), 26.f);
	Beam = SpawnProp(TEXT("Cylinder"), TEXT("M_Lichtstrahl"), Start, FVector(1.1f, 1.1f, 60.f));
	if (Beam) Beam->SetActorHiddenInGame(true); // erst ein Auftrag zeigt den Strahl, nie das Menue
	Boss->SetActorRotation(FRotator(0, 212, 0));
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) { PC->Possess(Boss); PC->SetViewTarget(Film); }
	Widget = SNew(SCallowayUi).Mode(this);
	if (UGameViewportClient* V = GetWorld()->GetGameViewport()) V->AddViewportWidgetContent(Widget.ToSharedRef(), 10);
	Loop(RainPlayer, TEXT("Regen"), .9f); SyncRadio();
	SetUi(ECallowayUi::Menu); bPhotos = FParse::Param(FCommandLine::Get(), TEXT("CallowayFotos"));
}
void ACallowayMode::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Ui != ECallowayUi::Menu) Save();
	if (Widget.IsValid()) if (UGameViewportClient* V = GetWorld()->GetGameViewport()) V->RemoveViewportWidgetContent(Widget.ToSharedRef());
	Widget.Reset();
	Super::EndPlay(Reason);
}

void ACallowayMode::SetUi(ECallowayUi In)
{
	Ui = In; if (Ui != ECallowayUi::Phone) UGameplayStatics::SetGamePaused(this, false);
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC) return;
	if (Ui == ECallowayUi::Play || Ui == ECallowayUi::Phone || Ui == ECallowayUi::Place) FilmLight(false);
	const bool bMouse = Ui == ECallowayUi::Menu || Ui == ECallowayUi::Phone || Ui == ECallowayUi::Place || ShowsChoices();
	PC->SetShowMouseCursor(bMouse);
	if (bMouse) { FInputModeGameAndUI Mode; Mode.SetHideCursorDuringCapture(false); PC->SetInputMode(Mode); }
	else PC->SetInputMode(FInputModeGameOnly());
	if (Ui == ECallowayUi::Play || Ui == ECallowayUi::Phone || Ui == ECallowayUi::Place) PC->SetViewTargetWithBlend(View(), .35f);
}

void ACallowayMode::StartGame(bool bNew)
{
	if (bNew && !bPhotos) Instance().KeepOldSave(); // der alte Stand bleibt zum Zurueckholen liegen
	const bool bLoaded = !bNew && Instance().LoadGame(); if (!bLoaded) Instance().NewGame();
	if (!bPhotos) Hours = bLoaded ? UCallowayInstance::Options().Clock / 60.0 : calloway::kErsteStunde;
	UpdateWorld(0.f, true);
	LastKey.Reset(); if (bDriving) EnterOrLeaveCar();
	OutfitKey.Reset(); bWaypoint = bLoose = bThenPlace = false; SyncCar(); SyncOutfit(); Car->SetActorHiddenInGame(false);
	const int32 Loc = Game().MissionLocation();
	const FVector Door = ACallowayCity::LocationPoint(Loc < 0 ? 0 : Loc); Boss->TeleportTo(ACallowayCity::Off(Door, FVector(-1500, 0, 110)), ACallowayCity::Facing(Door, 0.f)); CallCar();
	Boss->Revive(); Trail.Reset(); FadeAlpha = 1.f; bFadeOut = false; FadeRide = -1;
	SetUi(ECallowayUi::Play);
}
void ACallowayMode::Quit() { if (Ui != ECallowayUi::Menu) Save(); UKismetSystemLibrary::QuitGame(this, GetWorld()->GetFirstPlayerController(), EQuitPreference::Quit, false); }
void ACallowayMode::TogglePhone()
{
	if (Ui == ECallowayUi::Play) { Blip(TEXT("Tippen")); SetUi(ECallowayUi::Phone); }
	else if (Ui == ECallowayUi::Phone || Ui == ECallowayUi::Place) SetUi(ECallowayUi::Play);
	if (Widget.IsValid()) Widget->Refresh();
}
/** Escape: Telefon auf der Seite mit den Einstellungen, die Welt steht so lange still. Beim Telefon ueber Tab laeuft sie weiter. */
void ACallowayMode::PauseGame()
{
	if (Ui != ECallowayUi::Play) { TogglePhone(); return; }
	TogglePhone(); if (Widget.IsValid()) Widget->OpenSystem(); UGameplayStatics::SetGamePaused(this, true);
}
bool ACallowayMode::Ringing() const { return (Ui == ECallowayUi::Play || Ui == ECallowayUi::Phone) && (Game().Offered() || Game().Step().Kind == calloway::EStep::Call); }
FString ACallowayMode::Caller() const
{
	if (Ui == ECallowayUi::Talk && bLoose) for (const calloway::FLine& L : Lines) if (L.Who != "Lucian") return UStr(L.Who);
	return Game().Offered() ? FString(TEXT("Unbekannt")) : UStr(Game().Step().Who);
}
bool ACallowayMode::CanTalk() const { return Ui == ECallowayUi::Play && !bDriving && Partner && Game().Step().Kind == calloway::EStep::Talk && FVector::Dist2D(Partner->GetActorLocation(), Boss->GetActorLocation()) < 420.f; }
void ACallowayMode::Interact()
{
	if (Ui == ECallowayUi::Talk) NextLine();
	else if (Ringing()) { if (Game().Offered() && !Game().AcceptOffer()) return; BeginTalk(true); }
	else if (CanTalk()) BeginTalk(false);
	else if (SpotShop >= 0 || SpotHideout >= 0 || SpotEstate >= 0) OpenPlace(SpotShop, SpotHideout, SpotEstate);
}

// ---------------------------------------------------------------- Gespraeche
void ACallowayMode::BeginTalk(bool bOnPhone)
{
	bLoose = false; bCall = bOnPhone; bChoosing = false; Chosen = -1; LineIndex = 0; Lines = Game().VisibleLines(Game().Step().Lines);
	if (RingPlayer) { RingPlayer->Stop(); RingPlayer = nullptr; }
	Boss->GetCharacterMovement()->StopMovementImmediately(); if (bDriving) Car->Drive(0, 0, true);
	SetUi(ECallowayUi::Talk);
	if (Lines.empty()) { EndTalk(); return; }
	StageScene(true); BeginLine();
}
void ACallowayMode::BeginLine()
{
	const calloway::FLine& L = Lines[static_cast<size_t>(LineIndex)];
	LineTime = 0.f; LineLength = 1.4f + .055f * UStr(L.Text).Len();
	if (VoicePlayer) VoicePlayer->Stop();
	if (USoundBase* V = UCallowayInstance::Voice(L.Voice)) { VoicePlayer = UGameplayStatics::SpawnSound2D(this, V, UCallowayInstance::Options().VoiceLevel()); LineLength = V->GetDuration() + .35f; }
	StartCues(L); if (ACallowayFighter* Who = SpeakerHere()) Who->Talk(L.Voice, L.Text, LineLength);
	Frame();
}
ACallowayFighter* ACallowayMode::SpeakerHere() const
{
	if (Lines.empty()) return nullptr;
	const FString Name = UStr(Lines[static_cast<size_t>(LineIndex)].Who); if (Name == TEXT("Lucian")) return bDriving ? nullptr : Boss.Get();
	if (bCall) return nullptr;
	if (Partner && Partner->DisplayName == Name) return Partner;
	if (Keeper && Keeper->DisplayName == Name) return Keeper;
	for (ACallowayFighter* G : Guards) if (G && G->DisplayName == Name && !G->IsRiding()) return G;
	return nullptr;
}
/** Stellt beide auf Armlaenge gegenueber und schaltet das Schauspiel ein. Danach setzt Lucian den Hut von selbst wieder auf. */
void ACallowayMode::StageScene(bool bOn)
{
	if (!bOn) LeaveRoom();
	if (bOn && !bDriving) Boss->Stage(true);
	if (!bOn) Boss->Stage(false);
	if (Partner && !bCall && !bLoose)
	{
		Partner->Stage(bOn); if (!bOn) return;
		const FVector P = Partner->GetActorLocation(); FVector Way = (Boss->GetActorLocation() - P).GetSafeNormal2D(); if (Way.IsNearlyZero()) Way = Partner->GetActorForwardVector();
		FVector At = P + Way * 168.f; At.Z = Boss->GetActorLocation().Z; Boss->SetActorLocation(At); Boss->SetActorRotation((-Way).Rotation()); Partner->SetActorRotation(Way.Rotation());
		if (const calloway::szene::FRaum* R = Room ? Room : calloway::szene::Raum(Game().Mission().Id, Game().Step().Who)) EnterRoom(*R);
	}
	else if (Partner && !bOn) Partner->Stage(false);
}
/** Schnitt ins Zimmer: Beide sitzen am runden Tisch oder stehen daran. Fehlen die Modelle, bleibt die Szene auf der Strasse. */
bool ACallowayMode::EnterRoom(const calloway::szene::FRaum& In)
{
	namespace Sz = calloway::szene;
	const FString Name = FString(TEXT("SM_Raum_")) + UStr(In.Name); UStaticMesh* Walls = UCallowayInstance::Model(*Name); if (!Walls || !Boss->HasFigure() || !Partner->HasFigure()) return false;
	Room = &In; bInRoom = true; BossBack = Boss->GetActorTransform(); PartnerBack = Partner->GetActorTransform();
	RoomAt = FVector(BossBack.GetLocation().X, BossBack.GetLocation().Y, 40000.f); City->Indoors(true);
	const bool bTable = In.Art < 2, bCold = std::string(In.Name) == "Turm" || std::string(In.Name) == "Halle";
	const auto Prop = [this](UStaticMesh* What, float Up)
	{
		AStaticMeshActor* A = What ? GetWorld()->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), RoomAt + FVector(0, 0, Up), FRotator::ZeroRotator) : nullptr; if (!A) return;
		UStaticMeshComponent* C = A->GetStaticMeshComponent(); C->SetMobility(EComponentMobility::Movable); C->SetStaticMesh(What); C->SetCollisionProfileName(TEXT("NoCollision")); RoomProps.Add(A);
	};
	Prop(Walls, 0.f); if (bTable) { Prop(UCallowayInstance::Model(TEXT("SM_Tisch")), 0.f); Prop(UCallowayInstance::Model(TEXT("SM_Glaeser")), static_cast<float>(Sz::tisch::Hoch) + .1f); }
	const auto Lamp = [this](const FVector& Where, const FLinearColor& Color, float Candela, bool bShadow)
	{
		UPointLightComponent* L = NewObject<UPointLightComponent>(Film); L->SetMobility(EComponentMobility::Movable); L->SetupAttachment(Film->GetCameraComponent()); L->SetUsingAbsoluteLocation(true);
		L->IntensityUnits = ELightUnits::Candelas; L->Intensity = Candela; L->LightColor = Color.ToFColor(true); L->AttenuationRadius = 700.f; L->SourceRadius = 5.f; L->CastShadows = bShadow; L->VolumetricScatteringIntensity = 0.f; L->RegisterComponent(); L->SetWorldLocation(RoomAt + Where); RoomLights.Add(L);
	};
	// Haengelampe ueber dem Tisch, Wandlampen, Schein von der schoenen Wand oder vom Fenster
	const FLinearColor Warm(1.f, .66f, .36f), Cold(.34f, .52f, 1.f);
	Lamp(FVector(0, 0, 191), FLinearColor(1.f, .72f, .42f), 9.f, true); Lamp(FVector(0, 0, 272), Warm, 2.6f, false); Lamp(FVector(-240, 215, 215), bCold ? Cold : Warm, 5.f, false); Lamp(FVector(240, 215, 215), bCold ? Cold : Warm, 5.f, false); Lamp(FVector(330, -20, 205), Warm, 2.2f, false); Lamp(FVector(-330, 60, 205), Warm, 2.2f, false);
	if (std::string(In.Name) == "Salon") Lamp(FVector(0, 245, 45), FLinearColor(1.f, .30f, .07f), 7.f, false);
	const float Half = bTable ? static_cast<float>(Sz::tisch::Mitte) : 84.f; ACallowayFighter* Both[2] = {Boss, Partner};
	for (int32 I = 0; I < 2; ++I)
	{
		ACallowayFighter* F = Both[I]; const float Side1 = I == 0 ? 1.f : -1.f; F->GetCharacterMovement()->StopMovementImmediately(); F->GetCharacterMovement()->DisableMovement();
		F->SetActorLocationAndRotation(RoomAt + FVector(Half * Side1, 0, 92), FRotator(0, I == 0 ? 180.f : 0.f, 0)); if (bTable) F->TakeSeat(In.Art == 0);
	}
	FadeAlpha = 1.f; bFadeOut = false; return true;
}
void ACallowayMode::LeaveRoom()
{
	Room = nullptr; if (!bInRoom) return;
	bInRoom = false; City->Indoors(false);
	for (AStaticMeshActor* A : RoomProps) if (A) A->Destroy();
	for (UPointLightComponent* L : RoomLights) if (L) L->DestroyComponent();
	RoomProps.Reset(); RoomLights.Reset(); KeyLight->SetIntensity(9.f); RimLight->SetIntensity(26.f); RimLight->SetLightColor(FLinearColor(.36f, .56f, 1.f));
	Boss->CutScene(); Boss->SetActorTransform(BossBack); Boss->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	if (Partner) { Partner->CutScene(); Partner->SetActorTransform(PartnerBack); Partner->GetCharacterMovement()->SetMovementMode(MOVE_Walking); }
	FadeAlpha = 1.f; bFadeOut = false;
}
void ACallowayMode::StartCues(const calloway::FLine& Line)
{
	namespace Sz = calloway::szene; const Sz::FRegie* R = Sz::Regie(Line.Voice); const bool bLucian = Line.Who == "Lucian"; Cues.clear();
	if (R) Cues = Sz::Worte(R->Worte); else if (!bCall) for (const std::string& W : Sz::VonSelbst(Line.Text)) Cues.push_back({bLucian, W, 0.});
	// Wer zuhoert, nimmt die Haende herunter, wenn die Regie nichts anderes sagt
	if (R) { for (const bool bWho : {true, false}) { bool bSaid = false; for (const Sz::FWort& W : Cues) bSaid = bSaid || W.bLucian == bWho; if (!bSaid && bWho != bLucian) Cues.push_back({bWho, "arme_runter", 0.}); } }
	// Ein Griff zum Hut braucht seine Zeit, auch wenn der Satz kurz ist
	for (const Sz::FWort& W : Cues) if (W.Was.rfind("hut", 0) == 0 || W.Was.rfind("waffe", 0) == 0) LineLength = FMath::Max(LineLength, static_cast<float>(W.Wann) + (W.Was == "hut_waffe" ? 3.4f : 2.f));
	Cut = R && R->Kamera > 0 ? R->Kamera : LineIndex == 0 && Chosen < 0 ? Sz::Totale : LineIndex % 4 == 1 ? Sz::Schulter1 : LineIndex % 4 == 3 ? Sz::Gross : Sz::Nah;
	PlayCues(false);
}
void ACallowayMode::PlayCues(bool bAll)
{
	std::vector<calloway::szene::FWort> Later;
	for (const calloway::szene::FWort& W : Cues) { if (!bAll && W.Wann > LineTime) { Later.push_back(W); continue; } ACallowayFighter* Who = W.bLucian ? Boss.Get() : bCall ? nullptr : Partner.Get(); if (Who) Who->Act(W.Was); }
	Cues.swap(Later);
}
void ACallowayMode::Focus(const FVector& Eye, const FVector& On, float Blende)
{
	FPostProcessSettings& P = Film->GetCameraComponent()->PostProcessSettings; const bool bSoft = Blende > 0.f;
	P.bOverride_DepthOfFieldFstop = P.bOverride_DepthOfFieldFocalDistance = P.bOverride_VignetteIntensity = bSoft; if (!bSoft) return;
	P.DepthOfFieldFstop = Blende; P.DepthOfFieldFocalDistance = static_cast<float>(FVector::Dist(Eye, On)); P.VignetteIntensity = .55f;
}
void ACallowayMode::FilmLight(bool bOn) { for (UPointLightComponent* L : {KeyLight.Get(), RimLight.Get()}) if (L) L->SetVisibility(bOn); }
void ACallowayMode::FrameMenu()
{
	const FVector B = Boss->GetActorLocation(); const float T = GetWorld()->GetTimeSeconds();
	Shot(B + FVector(-300.f + 10.f * FMath::Sin(T * .11f), -78.f + 16.f * FMath::Sin(T * .17f), 38), B + FVector(0, -62, 34), 44.f, Boss);
}
void ACallowayMode::Shot(const FVector& Eye, const FVector& Target, float Fov, const AActor* About, bool bFree)
{
	APlayerController* PC = GetWorld()->GetFirstPlayerController(); if (!PC || !Film) return;
	FCollisionQueryParams Q; Q.AddIgnoredActor(About); if (Car) Q.AddIgnoredActor(Car); FHitResult Hit; FVector At = Eye;
	if (!bFree && GetWorld()->LineTraceSingleByObjectType(Hit, Target, Eye, FCollisionObjectQueryParams(ECC_WorldStatic), Q)) At = Hit.ImpactPoint + (Target - Eye).GetSafeNormal() * 25.f;
	Focus(At, Target, 0.f); Film->SetActorLocationAndRotation(At, (Target - At).Rotation()); Film->GetCameraComponent()->SetFieldOfView(Fov); PC->SetViewTarget(Film);
	const ACallowayFighter* Who = Cast<const ACallowayFighter>(About); FilmLight(Who && !bFree); if (!Who || !KeyLight || !RimLight) return;
	const FVector On = Who->HeadPoint() - FVector(0, 0, 14), To = (At - On).GetSafeNormal2D(), Across = FVector::CrossProduct(FVector::UpVector, To);
	KeyLight->SetWorldLocation(On + To * 165.f + Across * 125.f + FVector(0, 0, 44)); RimLight->SetWorldLocation(On - To * 135.f - Across * 95.f + FVector(0, 0, 70));
	if (bInRoom) { KeyLight->SetIntensity(3.6f); RimLight->SetIntensity(9.f); RimLight->SetLightColor(FLinearColor(1.f, .62f, .34f)); }
}
void ACallowayMode::Frame()
{
	if (Lines.empty() && !bChoosing) return;
	if (bCall) { FrameCall(); return; }
	if (bLoose || !Partner) return;
	// Schuss und Gegenschuss wie im Film: Die Kamera zeigt immer, wer gerade spricht, und faehrt dabei langsam heran.
	namespace Sz = calloway::szene; const bool bLucian = bChoosing || SpeakerHere() != Partner; // auch wenn jemand spricht, der gerade nicht im Bild steht
	const FVector A = Boss->GetActorLocation(), B = Partner->GetActorLocation(); const FVector Way = (B - A).GetSafeNormal2D();
	Boss->SetActorRotation(Way.Rotation()); Partner->SetActorRotation((-Way).Rotation());
	const float T = FMath::Clamp(LineTime / FMath::Max(1.f, LineLength), 0.f, 1.f);
	const FVector Across = FVector::CrossProduct(FVector::UpVector, Way), Low(0, 0, -30.f * FMath::Min(Boss->Seated(), Partner->Seated())), Mid = (A + B) * .5f + FVector(0, 0, 45) + Low;
	// Dir: wohin die gezeigte Figur schaut. Side: immer dieselbe Seite der Achse, sonst springen die Blicke. Kopf rund 76 ueber der Mitte.
	const FVector Me = bLucian ? A : B, Dir = bLucian ? Way : -Way, Side = Across, Head = (bLucian ? Boss : Partner)->HeadPoint(); const ACallowayFighter* Who = bLucian ? Boss : Partner; const float Ease = T * T * (3.f - 2.f * T);
	FVector Eye, On; float Fov = 34.f, Blende = 2.4f;
	// Im Zimmer steht die Kamera naeher, sonst waere sie hinter der Wand, und ueber dem Tisch statt darunter
	const bool bTable = bInRoom && Room && Room->Art < 2; const int32 Take = bChoosing ? static_cast<int32>(Sz::Nah) : Cut;
	if (bInRoom && Take == Sz::Totale) { On = Mid + FVector(0, 0, 4); Eye = Mid + Across * (292.f - 50.f * Ease) + Way * (52.f - 60.f * Ease) + FVector(0, 0, 34.f - 22.f * Ease); Fov = 62.f; Blende = 5.6f; }
	else if (bTable && Take == Sz::Tief) { On = Head - FVector(0, 0, 12); Eye = Me + Dir * (142.f - 12.f * Ease) + Side * 66.f + FVector(0, 0, 2.f + 6.f * Ease); Fov = 38.f; Blende = 2.6f; }
	else if (bTable && Take == Sz::Haende)
	{	// Erst Hut und Waffe auf dem Tisch, dann hinauf zum Gesicht
		const float Up = FMath::Clamp((T - .62f) / .3f, 0.f, 1.f), Rise = Up * Up * (3.f - 2.f * Up); Who = Boss;
		On = FMath::Lerp(A + Way * 36.f + FVector(0, 0, -8), Boss->HeadPoint() - FVector(0, 0, 6), Rise); Eye = A + Way * (128.f - 8.f * T) + Side * 74.f + FVector(0, 0, 50.f - 4.f * Rise); Fov = 42.f; Blende = 2.8f;
	}
	else switch (Take)
	{
	case Sz::Totale: On = Mid + FVector(0, 0, 8); Eye = Mid + Across * (400.f - 70.f * Ease) + Way * (90.f - 60.f * Ease) + FVector(0, 0, 30.f - 25.f * Ease); Fov = 44.f; Blende = 5.6f; break;
	case Sz::Paar1: On = Mid + FVector(0, 0, 18); Eye = Mid + Across * (270.f - 25.f * Ease) + Way * (12.f - 24.f * Ease) + FVector(0, 0, 22); Fov = 42.f; Blende = 4.f; break;
	case Sz::Schulter1: On = Head - FVector(0, 0, 8); Eye = Head + Dir * (268.f - 14.f * Ease) + Side * 62.f + FVector(0, 0, 9); Fov = 28.f; Blende = 2.f; break;
	case Sz::Gross: On = Head + FVector(0, 0, 1); Eye = Head + Dir * (118.f - 14.f * Ease) + Side * 34.f + FVector(0, 0, 1); Fov = 25.f; Blende = 1.8f; break;
	case Sz::Tief: On = Head - FVector(0, 0, 22.f - 8.f * Ease); Eye = Me + Dir * (152.f - 14.f * Ease) + Side * 58.f + FVector(0, 0, -42.f + 8.f * Ease); Fov = 44.f; Blende = 2.8f; break;
	case Sz::Haende:
	{	// Erst die Haende mit Hut und Waffe, dann hinauf zum Gesicht
		const float Up = FMath::Clamp((T - .45f) / .4f, 0.f, 1.f), Rise = Up * Up * (3.f - 2.f * Up); const FVector HeadB = Boss->HeadPoint() - FVector(0, 0, 3);
		On = FMath::Lerp(A + Way * 22.f + FVector(0, 0, 22), HeadB, Rise); Eye = A + Way * 140.f + Side * (72.f - 12.f * T) + FVector(0, 0, 26.f + 34.f * Rise); Fov = 36.f; Blende = 2.f; Who = Boss; break;
	}
	default: On = Head - FVector(0, 0, 9); Eye = Head + Dir * (158.f - 16.f * Ease) + Side * 52.f + FVector(0, 0, 2); Fov = 33.f; Blende = 2.2f; break;
	}
	// Die Kamera atmet ein wenig, wie von Hand gefuehrt
	const float Now = GetWorld()->GetTimeSeconds(); Eye += FVector(FMath::Sin(Now * .71f) + .4f * FMath::Sin(Now * 1.9f), FMath::Sin(Now * .53f + 2.f), .7f * FMath::Sin(Now * .97f + 1.f) + .3f * FMath::Sin(Now * 2.3f)) * (Fov < 30.f ? .45f : .9f);
	Shot(Eye, On, Fov, Who); Focus(Film->GetActorLocation(), (Take == Sz::Totale || Take == Sz::Paar1) ? Mid : On, Blende);
}
/** Telefonat: Die Kamera kreist langsam um Lucian. Weit, halbnah, nah, je nach Zeile. */
void ACallowayMode::FrameCall()
{
	const float T = FMath::Clamp(LineTime / FMath::Max(1.f, LineLength), 0.f, 1.f); const int32 Take = bChoosing ? 2 : LineIndex % 4;
	const FVector F = View()->GetActorForwardVector(), R = View()->GetActorRightVector(), C = View()->GetActorLocation();
	if (bDriving) { const FVector On = C + FVector(0, 0, 60); Shot(On + F * (Take % 2 ? 620.f - 60.f * T : 200.f) + R * (Take % 2 ? 260.f : 480.f - 40.f * T) + FVector(0, 0, 70), On, 40.f, Car); return; }
	const FVector Head = Boss->HeadPoint();
	// Das Handy ist rechts. Nahe Bilder kommen von vorn links, damit Gesicht und Handy zu sehen sind.
	switch (Take)
	{
	case 0: Shot(Head + F * (430.f - 40.f * T) - R * (190.f - 40.f * T) + FVector(0, 0, 46.f - 20.f * T), Head - FVector(0, 0, 22), 48.f, Boss); break;
	case 1: Shot(Head + F * (150.f - 12.f * T) - R * 92.f + FVector(0, 0, 4), Head + R * 9.f, 38.f, Boss); break;
	case 2: Shot(Head + F * 205.f + R * (118.f - 24.f * T) + FVector(0, 0, 10), Head - R * 12.f - FVector(0, 0, 8), 40.f, Boss); break;
	default: Shot(Head - F * (170.f - 20.f * T) - R * 74.f + FVector(0, 0, 20), Head + F * 220.f + R * 26.f, 52.f, Boss); break;
	}
}
void ACallowayMode::NextLine()
{
	if (Ui != ECallowayUi::Talk || bChoosing) return;
	PlayCues(true); if (ACallowayFighter* Who = SpeakerHere()) Who->Hush();
	if (LineIndex + 1 < static_cast<int32>(Lines.size())) { ++LineIndex; BeginLine(); return; }
	if (!bLoose && Chosen < 0 && !Game().Step().Choices.empty()) { bChoosing = true; Frame(); SetUi(ECallowayUi::Talk); if (Widget.IsValid()) Widget->Refresh(); return; }
	EndTalk();
}
void ACallowayMode::Choose(int32 Index)
{
	const auto& C = Game().Step().Choices;
	if (!bChoosing || Index < 0 || Index >= static_cast<int32>(C.size())) return;
	const calloway::FChoice& X = C[static_cast<size_t>(Index)];
	Chosen = Index; bChoosing = false; LineIndex = 0; Lines.clear();
	Lines.push_back({"", "Lucian", X.Text, X.Voice}); Lines.insert(Lines.end(), X.Reply.begin(), X.Reply.end());
	Blip(TEXT("Tippen")); SetUi(ECallowayUi::Talk); BeginLine();
}
void ACallowayMode::EndTalk()
{
	if (VoicePlayer) { VoicePlayer->Stop(); VoicePlayer = nullptr; }
	PlayCues(true); StageScene(false); Cues.clear();
	const bool bWasLoose = bLoose, bPlace = bThenPlace; bLoose = bThenPlace = bChoosing = false; Lines.clear();
	SetUi(bPlace ? ECallowayUi::Place : ECallowayUi::Play); if (!bWasLoose) Game().OnTalkDone(Chosen);
	if (bPlace && Widget.IsValid()) Widget->Refresh();
}
void ACallowayMode::Speak(const std::vector<calloway::FLine>& In, bool bOnPhone)
{
	if (In.empty()) return;
	if (RingPlayer) { RingPlayer->Stop(); RingPlayer = nullptr; }
	bLoose = true; bCall = bOnPhone; bChoosing = false; Chosen = -1; LineIndex = 0; Lines = In;
	Boss->GetCharacterMovement()->StopMovementImmediately(); if (bDriving) Car->Drive(0, 0, true);
	SetUi(ECallowayUi::Talk); StageScene(true); BeginLine();
}
void ACallowayMode::Mutter(const calloway::FLine& L)
{
	if (Ui == ECallowayUi::Talk) return;
	Say(UStr(L.Who) + TEXT(":\n") + UStr(L.Text), 4.f);
	if (VoicePlayer) VoicePlayer->Stop();
	if (USoundBase* V = UCallowayInstance::Voice(L.Voice)) VoicePlayer = UGameplayStatics::SpawnSound2D(this, V, UCallowayInstance::Options().VoiceLevel());
}
FString ACallowayMode::Speaker() const { return Ui == ECallowayUi::Talk && !bChoosing && !Lines.empty() ? UStr(Lines[static_cast<size_t>(LineIndex)].Who) : FString(); }
FString ACallowayMode::Subtitle() const { return Ui == ECallowayUi::Talk && !bChoosing && !Lines.empty() ? UStr(Lines[static_cast<size_t>(LineIndex)].Text) : FString(); }

// ---------------------------------------------------------------- Missionen
float ACallowayMode::TargetMeters() const { const int32 L = Game().MissionLocation(); return L < 0 || !Boss ? -1.f : FVector::Dist2D(Boss->GetActorLocation(), ACallowayCity::LocationPoint(L)) / 100.f; }
int32 ACallowayMode::BossCell() const
{
	if (!Boss) return -1;
	const FVector P = ACallowayCity::ToPlan(Boss->GetActorLocation()) / ACallowayCity::CellSize;
	const int32 X = FMath::Clamp(FMath::FloorToInt32(P.X + ACallowayCity::CellsX * .5f), 0, ACallowayCity::CellsX - 1), Y = FMath::Clamp(FMath::FloorToInt32(P.Y + ACallowayCity::CellsY * .5f), 0, ACallowayCity::CellsY - 1);
	return Y * ACallowayCity::CellsX + X;
}
void ACallowayMode::Say(const FString& Text, float Seconds) { ToastText = Text; ToastUntil = GetWorld()->GetTimeSeconds() + Seconds; }
AActor* ACallowayMode::View() const { return bDriving ? static_cast<AActor*>(Car.Get()) : static_cast<AActor*>(Boss.Get()); }
FString ACallowayMode::Hint() const
{
	if (Ui != ECallowayUi::Play || !Boss) return FString();
	if (Ringing()) return TEXT("[E] Anruf annehmen");
	if (SpotShop >= 0) return FString(TEXT("[E] ")) + UStr(calloway::Shops()[static_cast<size_t>(SpotShop)].Name);
	if (SpotHideout >= 0) return FString(TEXT("[E] Versteck: ")) + UStr(calloway::Hideouts()[static_cast<size_t>(SpotHideout)].Name);
	if (SpotEstate >= 0) return FString(TEXT("[E] ")) + UStr(calloway::Estates()[static_cast<size_t>(SpotEstate)].Name);
	const calloway::EStep K = Game().Step().Kind; const float D = TargetMeters();
	if (bWaypoint) return FString::Printf(TEXT("%d m bis %s, folge den blauen Pfeilen."), FMath::RoundToInt32(FVector::Dist2D(Boss->GetActorLocation(), Waypoint) / 100.f), *WaypointName);
	switch (K)
	{
	case calloway::EStep::Free: if (CanStealCar()) return TEXT("[F] Wagen nehmen"); return TEXT("[Tab] Telefon: Such dir einen Auftrag aus oder fahr einfach herum.");
	case calloway::EStep::Watch: return D < 10.f ? TEXT("Zu nah dran. Geh ein Stück weg.") : D > 60.f ? TEXT("Zu weit weg. Geh näher heran.") : TEXT("Gut so. Bleib in dieser Entfernung.");
	case calloway::EStep::Chase: return bDriving ? FString::Printf(TEXT("Bleib dran: %d m Abstand, höchstens 30 m zählen."), Runner ? FMath::RoundToInt32(FVector::Dist2D(Runner->GetActorLocation(), Boss->GetActorLocation()) / 100.f) : 0) : FString(TEXT("[F] Steig ein und fahr hinterher!"));
	default: break;
	}
	if (bDriving && D >= 0.f && D < 12.f && K != calloway::EStep::Goto && K != calloway::EStep::Race) return TEXT("[F] Aussteigen");
	if (D > 60.f) return FString::Printf(TEXT("%d m, folge den blauen Pfeilen.%s"), FMath::RoundToInt32(D), bDriving ? TEXT("") : CanStealCar() ? TEXT("  [F] Wagen nehmen") : CanEnterCar() ? TEXT("  [F] Einsteigen") : TEXT("  [C] Wagen rufen"));
	return CanStealCar() ? TEXT("[F] Wagen nehmen") : CanEnterCar() ? TEXT("[F] Einsteigen") : FString();
}

// ---------------------------------------------------------------- Wagen
ACallowayCar* ACallowayMode::CarToSteal() const
{
	if (bDriving || !Boss || Boss->bDown || bFadeOut) return nullptr;
	ACallowayCar* Best = nullptr; double Far = 430.0;
	for (const TArray<TObjectPtr<ACallowayCar>>* List : {&Traffic, &Parked}) for (ACallowayCar* C : *List) if (C && !C->IsPolice() && FMath::Abs(C->Speed) < 480.f) { const double D = FVector::Dist2D(C->GetActorLocation(), Boss->GetActorLocation()); if (D < Far) { Far = D; Best = C; } }
	return Best;
}
bool ACallowayMode::CanStealCar() const
{
	const ACallowayCar* C = CarToSteal(); if (!C) return City && City->NearParked(Boss->GetActorLocation()) && !bDriving && !Boss->bDown && !CanEnterCar();
	return !CanEnterCar() || FVector::Dist2D(C->GetActorLocation(), Boss->GetActorLocation()) < FVector::Dist2D(Car->GetActorLocation(), Boss->GetActorLocation());
}
/** Fahrer raus, Lucian rein. Der fremde Wagen faehrt genau wie der eigene, damit Verfolgungen gleich leicht bleiben. */
void ACallowayMode::StealCar(ACallowayCar& C)
{
	Traffic.Remove(&C); Parked.Remove(&C); if (OwnCar) DropStolen();
	const FVector At = C.GetActorLocation(), R = C.GetActorRightVector();
	if (!C.Seated().IsEmpty())
	{
		// Die Fahrerin oder der Fahrer landet auf der Strasse, rappelt sich auf und rennt weg
		ACallowayFighter* W = SpawnFighter(FVector(At.X, At.Y, 0) - R * 185.f - C.GetActorForwardVector() * 20.f);
		W->Setup(ECallowayRole::Civilian, {100.f, 0.f, 1.f}, FLinearColor(.03f, .03f, .035f), false, C.Seated().StartsWith(TEXT("Frau")), C.Seated()); W->bWalks = true; W->SetActorRotation((-R).Rotation()); W->KnockDown(-R); const FVector Spot = ACallowayCity::ToPlan(At);
		Walkers.Add(W); WalkerGoals.Add(FIntVector(FMath::Clamp(FMath::FloorToInt32(Spot.X / ACallowayCity::CellSize + ACallowayCity::CellsX * .5f), 0, ACallowayCity::CellsX - 1), FMath::Clamp(FMath::FloorToInt32(Spot.Y / ACallowayCity::CellSize + ACallowayCity::CellsY * .5f), 0, ACallowayCity::CellsY - 1), FMath::RandRange(0, 3)));
		PanicUntil = FMath::Max(PanicUntil, static_cast<float>(GetWorld()->GetTimeSeconds()) + 3.f);
	}
	C.Seat(TEXT("")); C.TakeOver(); const calloway::FCarType& Mine = Game().CarType(); C.Tune(Mine.TopKmh / .036f, Mine.Accel, Mine.Turn);
	OwnCar = Car; Car = &C; Game().OnCrime(calloway::ECrime::Diebstahl);
}
void ACallowayMode::DropStolen()
{
	if (!OwnCar) return;
	if (Car) { Car->Speed = 0.f; Car->Drive(0, 0, true); Parked.Add(Car); }
	Car = OwnCar; OwnCar = nullptr;
}
void ACallowayMode::SeatDriver() { if (Car) Car->Seat(bDriving ? TEXT("Lucian") : TEXT("")); }
bool ACallowayMode::CanEnterCar() const { return !bDriving && Car && Boss && !Boss->bDown && FVector::Dist2D(Car->GetActorLocation(), Boss->GetActorLocation()) < 480.f; }
void ACallowayMode::CallCar()
{
	if (bDriving || !Car) return;
	DropStolen(); // gerufen wird immer der eigene Wagen
	FTransform T = ACallowayCity::Parking(Boss->GetActorLocation()); T.AddToTranslation(FVector(0, 0, 75));
	Car->Speed = 0.f; Car->Drive(0, 0, true); Car->SetActorTransform(T);
	// Steht dort schon ein Fahrzeug, macht der Verkehr Platz.
	for (int32 I = Traffic.Num() - 1; I >= 0; --I) if (!Traffic[I] || FVector::Dist2D(Traffic[I]->GetActorLocation(), T.GetLocation()) < 900.f) { if (Traffic[I]) Traffic[I]->Destroy(); Traffic.RemoveAt(I); }
	if (Ui != ECallowayUi::Menu) Blip(TEXT("Wagen"));
}
void ACallowayMode::PlaceTeam(const FVector& At, float Yaw)
{
	const FRotator R(0, Yaw, 0); Trail.Reset();
	for (int32 I = 0; I < Guards.Num(); ++I) if (Guards[I]) { Guards[I]->Ride(nullptr); Guards[I]->TeleportTo(At - R.Vector() * (170.f + 120.f * (I / 2)) + FRotationMatrix(R).GetUnitAxis(EAxis::Y) * (I % 2 ? 150.f : -150.f), R); }
}
void ACallowayMode::EnterOrLeaveCar()
{
	if (!Car || !Boss || Boss->bDown) return;
	if (bDriving)
	{
		// Dort aussteigen, wo wirklich Platz ist: links, rechts, hinten, vorn.
		const FVector C = Car->GetActorLocation(), F = Car->GetActorForwardVector(), R = Car->GetActorRightVector(); bDriving = false; SeatDriver(); Car->Drive(0, 0, true); Car->Speed = 0.f;
		Blip(TEXT("Wagentuer")); Boss->Ride(nullptr); const FRotator Yaw(0, Car->GetActorRotation().Yaw, 0);
		for (const FVector& Way : {R * -190.f, R * 190.f, F * -420.f, F * 420.f}) if (Boss->TeleportTo(FVector(C.X, C.Y, 112) + Way, Yaw)) break;
		PlaceTeam(Boss->GetActorLocation(), Yaw.Yaw);
	}
	else
	{
		if (CanStealCar())
		{
			ACallowayCar* Prey = CarToSteal(); FTransform T; int32 Look = 0; FLinearColor Color;
			if (!Prey && City->TakeParked(Boss->GetActorLocation(), T, Look, Color)) { Prey = GetWorld()->SpawnActor<ACallowayCar>(); Prey->Paint(Color, false, Look); Prey->SetActorTransform(T); }
			if (Prey) StealCar(*Prey);
		}
		if (!CanEnterCar()) { if (FVector::Dist2D(Car->GetActorLocation(), Boss->GetActorLocation()) > 480.f) CallCar(); return; }
		bDriving = true; SeatDriver(); Boss->Ride(Car); Blip(TEXT("Wagentuer"));
		for (ACallowayFighter* G : Guards) if (G && G != Partner) G->Ride(Car);
		Blip(TEXT("Wagen"));
	}
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) { PC->SetControlRotation(FRotator(-8, Car->GetActorRotation().Yaw, 0)); if (Ui == ECallowayUi::Play || Ui == ECallowayUi::Phone) PC->SetViewTargetWithBlend(View(), .35f); }
}
void ACallowayMode::SpawnRunner()
{
	// Der Fluchtwagen startet an der naechsten Kreuzung in Blickrichtung, damit man ihn sofort sieht.
	const FVector P = ACallowayCity::ToPlan(Boss->GetActorLocation()), F = FRotator(0, -ACallowayCity::Twist(P), 0).RotateVector(View()->GetActorForwardVector()); const float S = ACallowayCity::CellSize;
	const int32 D = FMath::Abs(F.X) > FMath::Abs(F.Y) ? (F.X > 0 ? 0 : 2) : (F.Y > 0 ? 1 : 3);
	const FVector Ahead = P + F * 2500.f;
	int32 X = FMath::Clamp(FMath::RoundToInt32(Ahead.X / S + ACallowayCity::CellsX * .5f), 1, ACallowayCity::CellsX - 1), Y = FMath::Clamp(FMath::RoundToInt32(Ahead.Y / S + ACallowayCity::CellsY * .5f), 1, ACallowayCity::CellsY - 1);
	if (!Runner) { Runner = GetWorld()->SpawnActor<ACallowayCar>(); Runner->Paint(FLinearColor(.25f, .006f, .01f), false); }
	Runner->StartRoaming(X, Y, D, 1350.f);
}

void ACallowayMode::ClearStep()
{
	for (AStaticMeshActor* C : Crates) if (C) C->Destroy();
	Crates.Reset();
	for (ACallowayFighter* E : Enemies) if (E && !E->bDown) E->Destroy();
	Enemies.Reset();
	for (ACallowayFighter* X : Suspects) if (X) X->Destroy();
	Suspects.Reset();
	if (Partner) { if (!bPartnerIsGuard) Partner->Destroy(); else if (bDriving) Partner->Ride(Car); Partner = nullptr; }
	bPartnerIsGuard = false;
	if (Runner) { Runner->Destroy(); Runner = nullptr; }
	if (RingPlayer) { RingPlayer->Stop(); RingPlayer = nullptr; }
}
void ACallowayMode::SyncStep()
{
	calloway::FGame& G = Game();
	const FString Key = FString::Printf(TEXT("%d/%d/%d/%d/%d/%d"), G.Active, G.MissionIndex, G.StepIndex, G.SideJobs, static_cast<int32>(G.Done.size()), G.Events);
	if (LastKey == Key) return;
	LastKey = Key; if (G.PoliceOn()) bWaypoint = bWaypoint && G.Active == -1; else bWaypoint = false;
	ClearStep(); Save(); NextSpawn = GetWorld()->GetTimeSeconds() + .6f; NextNavi = 0.f;
	const calloway::FStep& S = G.Step(); const int32 L = G.MissionLocation();
	const FVector P = L < 0 ? Boss->GetActorLocation() : ACallowayCity::LocationPoint(L);
	if (Beam) { Beam->SetActorHiddenInGame(L < 0 || S.Kind == calloway::EStep::Call || S.Kind == calloway::EStep::Free || S.Kind == calloway::EStep::Chase); Beam->SetActorLocation(P + FVector(0, 0, 3000)); }
	if (S.Kind == calloway::EStep::Call) Loop(RingPlayer, TEXT("Klingeln"), .8f);
	if (S.Kind == calloway::EStep::Talk)
	{
		const FString Name = UStr(S.Who); const FCallowayLook Look = CallowayLookOf(Name);
		for (ACallowayFighter* X : Guards) if (X && X->DisplayName == Name) { Partner = X; bPartnerIsGuard = true; }
		if (bPartnerIsGuard) { Partner->Ride(nullptr); Partner->TeleportTo(ACallowayCity::Off(P, FVector(0, 160, 110)), ACallowayCity::Facing(P, -90.f)); Partner->FollowTarget = ACallowayCity::Off(P, FVector(0, 160, 0)); }
		else { Partner = SpawnFighter(ACallowayCity::Off(P, FVector(0, 160, 0))); Partner->Setup(ECallowayRole::Civilian, {100.f, 0.f, 1.f}, Look.Suit, false, Look.bWoman, Name); Partner->SetActorRotation(ACallowayCity::Facing(P, -90.f)); }
	}
	if (S.Kind == calloway::EStep::Collect) for (int32 I = 0; I < S.Amount; ++I) Crates.Add(SpawnProp(TEXT("Cube"), TEXT("M_Kiste"), ACallowayCity::Off(P, FVector((I - (S.Amount - 1) * .5f) * 650.f, I % 2 ? 230.f : -230.f, 45)), FVector(.9f, .7f, .7f)));
	if (S.Kind == calloway::EStep::Watch) for (int32 I = 0; I < 3; ++I)
	{
		ACallowayFighter* X = SpawnFighter(ACallowayCity::Off(P, FVector(I * 110.f - 110.f, I == 1 ? 210.f : 90.f, 0)));
		X->Setup(ECallowayRole::Civilian, {100.f, 0.f, 1.f}, FLinearColor(.05f, .05f, .06f), I == 1, false, TEXT("Zielperson")); X->SetActorRotation(ACallowayCity::Facing(P, I == 0 ? 0.f : I == 1 ? -90.f : 180.f)); Suspects.Add(X);
	}
	if (S.Kind == calloway::EStep::Chase)
	{
		if (!bDriving && FVector::Dist2D(Car->GetActorLocation(), Boss->GetActorLocation()) > 2500.f) CallCar();
		SpawnRunner();
	}
	if (Widget.IsValid()) Widget->Refresh();
}
void ACallowayMode::SyncGuards()
{
	const calloway::FGame& G = Game(); TArray<FString> Want;
	for (const calloway::FGuard& X : G.Guards) if (X.Active) Want.Add(UStr(X.Name));
	for (int32 I = Guards.Num() - 1; I >= 0; --I) if (!Guards[I] || !Want.Contains(Guards[I]->DisplayName)) { if (Guards[I] && Guards[I] == Partner) continue; if (Guards[I]) Guards[I]->Destroy(); Guards.RemoveAt(I); }
	for (const calloway::FGuard& X : G.Guards)
	{
		if (!X.Active) continue;
		const FString Name = UStr(X.Name); ACallowayFighter* Found = nullptr;
		for (ACallowayFighter* A : Guards) if (A->DisplayName == Name) Found = A;
		if (Found) { Found->SetStats(G.GuardStats(X)); continue; }
		const FCallowayLook Look = CallowayLookOf(Name);
		if (Partner && !bPartnerIsGuard && Partner->DisplayName == Name) continue; // steht gerade schon als Gespraechspartner da
		ACallowayFighter* A = SpawnFighter(Boss->GetActorLocation() - Boss->GetActorForwardVector() * 260.f - FVector(0, 0, 90));
		A->Setup(ECallowayRole::Guard, G.GuardStats(X), Look.Suit, false, Look.bWoman, Name); Guards.Add(A); if (bDriving) A->Ride(Car);
	}
	Boss->SetStats(G.ShotStats()); Boss->SetGun(G.Gun().Form);
}
void ACallowayMode::SpawnEnemy(int32 Gang, const FVector& Around)
{
	static const FLinearColor Suits[] = {FLinearColor(.035f, .02f, .06f), FLinearColor(.07f, .075f, .08f), FLinearColor(.1f, .008f, .012f)};
	// Jede Bezirksbande traegt ihre eigene, gedeckte Farbe.
	const FLinearColor Suit = Gang >= 0 && Gang < 3 ? Suits[Gang] : FLinearColor::MakeFromHSV8(static_cast<uint8>(Gang * 47 % 256), 150, 60);
	const FVector At = ACallowayCity::Off(Around, FVector((FMath::RandBool() ? 1.f : -1.f) * FMath::FRandRange(1500.f, 2300.f), FMath::FRandRange(-500.f, 250.f), 0));
	ACallowayFighter* E = SpawnFighter(At);
	E->Setup(ECallowayRole::Enemy, Game().EnemyStats(), Suit, false, false, UStr(calloway::GangName(Gang)));
	Enemies.Add(E);
}
void ACallowayMode::UpdateFighters()
{
	const FVector B = Boss->GetActorLocation();
	if (Trail.Num() == 0 || FVector::Dist2D(Trail.Last(), B) > 90.f) { Trail.Add(B); if (Trail.Num() > 24) Trail.RemoveAt(0); }
	const FVector F = Boss->GetActorForwardVector(), R = Boss->GetActorRightVector();
	for (int32 I = 0; I < Guards.Num(); ++I)
	{
		ACallowayFighter* G = Guards[I]; if (G == Partner || G->IsRiding()) continue; const float Dist = FVector::Dist2D(G->GetActorLocation(), B);
		// Nah am Boss: Formation. Weiter weg: seiner Spur nachlaufen, damit Hausecken kein Problem sind.
		G->FollowTarget = Dist < 700.f || Dist > 3500.f ? B - F * (150.f + 90.f * (I / 2)) + R * ((I % 2 ? 1.f : -1.f) * 150.f) - FVector(0, 0, 10) : Trail[FMath::Max(0, Trail.Num() - 3 - I)];
		ACallowayFighter* Best = nullptr; float BestD = 2400.f;
		for (ACallowayFighter* E : Enemies) if (E && !E->bDown) { const float D = FVector::Dist2D(E->GetActorLocation(), G->GetActorLocation()); if (D < BestD) { BestD = D; Best = E; } }
		G->Target = Best;
	}
	for (int32 I = Enemies.Num() - 1; I >= 0; --I)
	{
		ACallowayFighter* E = Enemies[I];
		// Angefahren: Bei Tempo reicht ein Treffer mit der Stossstange.
		if (E && !E->bDown && bDriving && FMath::Abs(Car->Speed) > 550.f) { const FVector To = E->GetActorLocation() - Car->GetActorLocation(); if (FMath::Abs(FVector::DotProduct(To, Car->GetActorForwardVector())) < 400.f && FMath::Abs(FVector::DotProduct(To, Car->GetActorRightVector())) < 150.f) E->Hurt(E->Stats.Health * 2.f); }
		if (!E || E->bDown) { Enemies.RemoveAt(I); if (E) { Game().OnKill(); SyncStep(); if (Enemies.Num() < I) break; } continue; }
		if (E->Target.IsValid() && !E->Target->bDown) continue;
		const int32 Pick = FMath::RandRange(0, Guards.Num()); ACallowayFighter* T = Pick == 0 ? Boss.Get() : Guards[Pick - 1].Get();
		E->Target = T->bDown ? Boss.Get() : T;
	}
}
void ACallowayMode::UpdateMission()
{
	calloway::FGame& G = Game(); const calloway::FStep& S = G.Step(); const float Now = GetWorld()->GetTimeSeconds();
	const int32 L = G.MissionLocation(); const FVector P = L < 0 ? Boss->GetActorLocation() : ACallowayCity::LocationPoint(L);
	const float Dist = FVector::Dist2D(P, Boss->GetActorLocation());
	switch (S.Kind)
	{
	case calloway::EStep::Goto:
	case calloway::EStep::Race: if (Dist < (bDriving ? 1300.f : 700.f)) { Blip(TEXT("Erfolg")); G.OnArrived(L); } break;
	case calloway::EStep::Chase: if (Runner && FVector::Dist2D(Runner->GetActorLocation(), Boss->GetActorLocation()) > (bDriving ? 28000.f : 60000.f)) SpawnRunner(); break;
	case calloway::EStep::Fight:
	case calloway::EStep::Defend:
	{
		const bool bFight = S.Kind == calloway::EStep::Fight; const int32 Total = G.EnemyCount(bFight ? S.Amount : 3);
		const int32 Left = bFight ? Total - G.Progress - Enemies.Num() : Total - Enemies.Num();
		if (Dist < 3200.f && Left > 0 && Enemies.Num() < 5 + Guards.Num() && Now > NextSpawn) { NextSpawn = Now + (bFight ? 1.1f : 2.6f); SpawnEnemy(S.Gang, P); }
		break;
	}
	case calloway::EStep::Collect:
		for (int32 I = Crates.Num() - 1; I >= 0; --I)
		{
			if (!Crates[I] || FVector::Dist2D(Crates[I]->GetActorLocation(), Boss->GetActorLocation()) > 170.f) continue;
			Crates[I]->Destroy(); Crates.RemoveAt(I); Blip(TEXT("Kasse")); G.OnCollect(); break;
		}
		break;
	default: break;
	}
}
bool ACallowayMode::StepActive() const
{
	const float D = TargetMeters();
	switch (Game().Step().Kind)
	{
	case calloway::EStep::Defend: return D < 45.f;
	case calloway::EStep::Watch: return D >= 10.f && D <= 60.f;
	case calloway::EStep::Chase: return Runner && bDriving && FVector::Dist2D(Runner->GetActorLocation(), Car->GetActorLocation()) < 3000.f;
	default: return Ui == ECallowayUi::Play; // Rennuhr haelt an, solange das Telefon offen ist
	}
}

// ---------------------------------------------------------------- Leben in der Stadt
void ACallowayMode::UpdateTraffic()
{
	const FVector B = Boss->GetActorLocation(); const float Now = GetWorld()->GetTimeSeconds(), S = ACallowayCity::CellSize;
	for (int32 I = Traffic.Num() - 1; I >= 0; --I) if (!Traffic[I] || FVector::Dist2D(Traffic[I]->GetActorLocation(), B) > 30000.f || (Traffic[I]->StuckTime > 20.f && FVector::Dist2D(Traffic[I]->GetActorLocation(), B) > 9000.f)) { if (Traffic[I]) Traffic[I]->Destroy(); Traffic.RemoveAt(I); }
	for (int32 I = Parked.Num() - 1; I >= 0; --I) if (!Parked[I] || FVector::Dist2D(Parked[I]->GetActorLocation(), B) > 14000.f || Parked.Num() > 6) { if (Parked[I]) Parked[I]->Destroy(); Parked.RemoveAt(I); }
	int32 Patrols = 0; for (ACallowayCar* C : Traffic) Patrols += C->IsPolice() ? 1 : 0;
	const bool bPatrol = Patrols < FMath::Max(2, static_cast<int32>(Game().Wanted()));
	if (Traffic.Num() < (bPatrol ? 28 : 24) && Now > NextLife)
	{
		// Neue Autos nur ausser Sichtweite, 120 bis 240 m entfernt
		NextLife = Now + .25f; const FVector Spot = ACallowayCity::ToPlan(B); const float A = FMath::FRandRange(0.f, 2.f * UE_PI), D = FMath::FRandRange(12000.f, 24000.f);
		const int32 X = FMath::RoundToInt32((Spot.X + FMath::Cos(A) * D) / S + ACallowayCity::CellsX * .5f), Y = FMath::RoundToInt32((Spot.Y + FMath::Sin(A) * D) / S + ACallowayCity::CellsY * .5f), Way = FMath::RandRange(0, 3);
		static const FIntPoint Dirs[4] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}}; const int32 TX = X + Dirs[Way].X, TY = Y + Dirs[Way].Y;
		if (FMath::Min(FMath::Min(X, TX), FMath::Min(Y, TY)) >= 0 && FMath::Max(X, TX) <= ACallowayCity::CellsX && FMath::Max(Y, TY) <= ACallowayCity::CellsY)
		{
			static const FLinearColor Colors[] = {FLinearColor(.01f, .01f, .012f), FLinearColor(.09f, .012f, .012f), FLinearColor(.012f, .03f, .07f), FLinearColor(.14f, .13f, .11f), FLinearColor(.015f, .045f, .025f), FLinearColor(.20f, .16f, .09f), FLinearColor(.05f, .05f, .055f), FLinearColor(.10f, .035f, .012f)};
			ACallowayCar* C = GetWorld()->SpawnActor<ACallowayCar>(); if (bPatrol) C->Paint(FLinearColor(.008f, .008f, .01f), false, 0, true); 
			else if (FMath::FRand() < .18f) C->Paint(FLinearColor(.42f, .24f, .02f), false, -1);
			else C->Paint(Colors[FMath::RandRange(0, 7)], false, FMath::RandRange(0, 4));
			static const TCHAR* const Drivers[] = {TEXT("Mann1"), TEXT("Mann3"), TEXT("Frau3")}; C->Seat(Drivers[bPatrol ? 0 : FMath::RandRange(0, 2)]);
			C->StartRoaming(X, Y, Way, FMath::FRandRange(750.f, 1050.f)); Traffic.Add(C);
		}
	}
	// Bremsen, wenn jemand davor steht. Zwei Autos, die aufeinander warten, werden nach ein paar Sekunden mutig.
	const auto Ahead = [](const ACallowayCar* C, const FVector& At, float Extra) { const FVector To = At - C->GetActorLocation(); const float F = FVector::DotProduct(To, C->GetActorForwardVector()); return F > 0.f && F < 420.f + Extra + C->Speed * .75f && FMath::Abs(FVector::DotProduct(To, C->GetActorRightVector())) < 190.f; };
	for (ACallowayCar* C : Traffic)
	{
		bool bPerson = !Boss->IsRiding() && Ahead(C, B, 0.f), bCarAhead = Car && Ahead(C, Car->GetActorLocation(), 260.f);
		for (const TArray<TObjectPtr<ACallowayFighter>>* List : {&Guards, &Enemies, &Walkers, &Suspects}) for (ACallowayFighter* X : *List) if (X && !X->IsRiding() && !X->bDown) bPerson |= Ahead(C, X->GetActorLocation(), 0.f);
		if (Partner) bPerson |= Ahead(C, Partner->GetActorLocation(), 0.f);
		for (ACallowayCar* O : Traffic) if (O && O != C) bCarAhead |= Ahead(C, O->GetActorLocation(), 260.f);
		for (ACallowayCar* O : Parked) if (O) bCarAhead |= Ahead(C, O->GetActorLocation(), 260.f);
		if (OwnCar) bCarAhead |= Ahead(C, OwnCar->GetActorLocation(), 260.f);
		C->bBlocked = bPerson || bCarAhead;
		if (!bPerson && !(C->IsPolice() && Game().Wanted() > 0) && C->StuckTime > 4.f) C->PatienceUntil = Now + 2.f;
		if (bPerson) C->PatienceUntil = 0.f;
	}
}
void ACallowayMode::UpdateWalkers()
{
	const FVector B = Boss->GetActorLocation(); const float Now = GetWorld()->GetTimeSeconds(), S = ACallowayCity::CellSize;
	if (Enemies.Num() > 0) PanicUntil = Now + 6.f;
	const auto Corner = [](const FIntVector& G) { const float E = (ACallowayCity::CellSize - ACallowayCity::Street) * .5f - 150.f; const FVector C = ACallowayCity::ToPlan(ACallowayCity::CellCenter(G.X, G.Y)); return ACallowayCity::ToWorld(C + FVector(G.Z == 0 || G.Z == 3 ? -E : E, G.Z < 2 ? -E : E, 0)); };
	for (int32 I = Walkers.Num() - 1; I >= 0; --I)
	{
		ACallowayFighter* W = Walkers[I];
		if (!W || FVector::Dist2D(W->GetActorLocation(), B) > 13000.f) { if (W) W->Destroy(); Walkers.RemoveAt(I); WalkerGoals.RemoveAt(I); continue; }
		if (FVector::Dist2D(W->GetActorLocation(), Corner(WalkerGoals[I])) < 160.f) { WalkerGoals[I].Z = (WalkerGoals[I].Z + 1) & 3; Stroll(I); }
		if (!W->IsWaiting() && !W->bTalksWalking) W->Phone = ECallowayPhone::Away;
		const float Near = FVector::Dist2D(W->GetActorLocation(), B); W->bPanic = (Now < PanicUntil && Near < 4500.f) || Now < W->FearUntil;
		// Port Halden kennt Lucian: Wer ihm begegnet, bleibt kurz stehen, viele heben die Hand
		if (!W->bPanic && !W->bGreeted && !bDriving && Near < 520.f && !W->IsKnockedDown()) { W->bGreeted = true; if (FMath::FRand() < .7f) W->Greet(B, FMath::FRandRange(1.8f, 2.8f), FMath::FRand() < .75f); }
		// Wer Angst hat oder den Wagen kommen sieht, laeuft weg, sonst weiter um den Block.
		const bool bCarComes = bDriving && FMath::Abs(Car->Speed) > 300.f && FVector::Dist2D(W->GetActorLocation(), Car->GetActorLocation() + Car->GetActorForwardVector() * 500.f) < 700.f;
		if (bCarComes) W->bPanic = true;
		W->FollowTarget = W->bPanic ? W->GetActorLocation() + (W->GetActorLocation() - (bCarComes ? Car->GetActorLocation() : B)).GetSafeNormal2D() * 800.f : Corner(WalkerGoals[I]);
	}
	if (Walkers.Num() >= 20 || (bDriving && FMath::Abs(Car->Speed) > 1200.f) || Now < PanicUntil) return;
	const float A = FMath::FRandRange(0.f, 2.f * UE_PI), D = FMath::FRandRange(3800.f, 10000.f); const FVector Spot = ACallowayCity::ToPlan(B);
	const FIntVector Goal(FMath::FloorToInt32((Spot.X + FMath::Cos(A) * D) / S + ACallowayCity::CellsX * .5f), FMath::FloorToInt32((Spot.Y + FMath::Sin(A) * D) / S + ACallowayCity::CellsY * .5f), FMath::RandRange(0, 3));
	if (Goal.X < 0 || Goal.Y < 0 || Goal.X >= ACallowayCity::CellsX || Goal.Y >= ACallowayCity::CellsY) return;
	// Irgendwo entlang der Haeuserzeile, nah nur hinter der Kamera, damit niemand vor den Augen auftaucht
	const FVector From = Corner(FIntVector(Goal.X, Goal.Y, (Goal.Z + 3) & 3)), At = From + (Corner(Goal) - From) * FMath::FRandRange(0.f, .7f);
	if (FVector::Dist2D(At, B) < 3000.f) return;
	if (const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0)) if (FVector::Dist2D(At, B) < 7000.f && FVector::DotProduct((At - Cam->GetCameraLocation()).GetSafeNormal(), Cam->GetCameraRotation().Vector()) > .4f) return;
	ACallowayFighter* W = SpawnFighter(At);
	W->Setup(ECallowayRole::Civilian, {100.f, 0.f, 1.f}, FLinearColor::MakeFromHSV8(static_cast<uint8>(FMath::RandRange(0, 255)), 90, static_cast<uint8>(FMath::RandRange(25, 95))), FMath::FRand() < .4f, FMath::RandBool(), FString::Printf(TEXT("Passant %d"), FMath::RandRange(1, 8)));
	static const FLinearColor Cloth[] = {FLinearColor(.035f, .033f, .032f), FLinearColor(.05f, .032f, .018f), FLinearColor(.022f, .03f, .055f), FLinearColor(.075f, .068f, .055f), FLinearColor(.03f, .042f, .03f), FLinearColor(.055f, .014f, .018f), FLinearColor(.095f, .08f, .055f), FLinearColor(.045f, .045f, .052f)};
	W->Dye(Cloth[FMath::RandRange(0, 7)], FMath::FRandRange(.55f, .95f)); W->WalkPace = FMath::FRandRange(118.f, 178.f); const float Tall = FMath::FRandRange(.96f, 1.035f); W->SetActorScale3D(FVector(Tall, Tall, Tall));
	if (FMath::FRand() < .1f) { W->bTalksWalking = true; W->Phone = ECallowayPhone::Ear; }
	W->bWalks = true; W->FollowTarget = Corner(Goal); Walkers.Add(W); WalkerGoals.Add(Goal);
}
/** An der Ecke angekommen: weitergehen oder kurz stehen bleiben, aufs Telefon schauen, telefonieren, mit jemandem reden. */
void ACallowayMode::Stroll(int32 Index)
{
	ACallowayFighter* W = Walkers[Index]; if (W->bPanic || W->bTalksWalking || FMath::FRand() < .5f) return;
	const FVector At = W->GetActorLocation(); W->Greet(At + W->GetActorForwardVector() * 400.f, FMath::FRandRange(5.f, 12.f), false);
	for (ACallowayFighter* O : Walkers) if (O && O != W && !O->bPanic && !O->IsKnockedDown() && FVector::Dist2D(O->GetActorLocation(), At) < 700.f)
	{
		const float Seconds = FMath::FRandRange(6.f, 12.f); W->Greet(O->GetActorLocation(), Seconds, true); O->Greet(At, Seconds, FMath::RandBool()); W->EndWaveIn(2.f); O->EndWaveIn(2.4f); return;
	}
	W->Phone = FMath::FRand() < .6f ? ECallowayPhone::Look : ECallowayPhone::Ear;
}
void ACallowayMode::UpdatePages()
{
	const FVector B = Boss->GetActorLocation(); calloway::FGame& G = Game();
	for (int32 I = 0; I < calloway::kPages; ++I)
	{
		const FVector P = ACallowayCity::PagePoint(I); const float D = FVector::Dist2D(P, B); const bool bShow = D < 9000.f && !G.Pages.count(I);
		TObjectPtr<AStaticMeshActor>* Prop = PageProps.Find(I);
		if (bShow && !Prop) PageProps.Add(I, SpawnProp(TEXT("Cube"), TEXT("M_Buchseite"), P + FVector(0, 0, 120), FVector(.03f, .42f, .58f)));
		else if (!bShow && Prop) { if (*Prop) (*Prop)->Destroy(); PageProps.Remove(I); }
		if (bShow && !bDriving && D < 190.f && G.OnPage(I)) { Blip(TEXT("Erfolg")); Save(); }
	}
}
void ACallowayMode::UpdateNavi()
{
	Road.clear(); TArray<FVector> Points; const calloway::EStep K = Game().Step().Kind; const int32 L = Game().MissionLocation();
	if (bWaypoint && FVector::Dist2D(Boss->GetActorLocation(), Waypoint) < 1500.f) bWaypoint = false;
	if (bWaypoint || (L >= 0 && K != calloway::EStep::Chase && K != calloway::EStep::Call && TargetMeters() > 45.f))
	{
		// Gerechnet wird auf dem geraden Plan, gefahren und gezeichnet auf den gebogenen Strassen
		const FVector B = ACallowayCity::ToPlan(Boss->GetActorLocation()), T = ACallowayCity::ToPlan(bWaypoint ? Waypoint : ACallowayCity::LocationPoint(L));
		Road = calloway::GebogenerWeg(calloway::Route({static_cast<float>(B.X) / 100.f, static_cast<float>(B.Y) / 100.f}, {static_cast<float>(T.X) / 100.f, static_cast<float>(T.Y) / 100.f}));
		float Rest = 600.f;
		for (size_t I = 1; I < Road.size() && Points.Num() < 27; ++I)
		{
			const FVector P(Road[I - 1].X * 100.f, Road[I - 1].Y * 100.f, 0), Q(Road[I].X * 100.f, Road[I].Y * 100.f, 0); const float Len = FVector::Dist2D(P, Q);
			while (Rest < Len && Points.Num() < 27) { Points.Add(P + (Q - P) * (Rest / Len)); Rest += 900.f; }
			Rest -= Len;
		}
	}
	if (City) City->ShowRoute(Points);
}
void ACallowayMode::Ride(int32 Location)
{
	if (InCombat() || bFadeOut) { Say(TEXT("Erst, wenn die Straße frei ist.")); return; }
	if (Game().Wanted() > 0) { Say(TEXT("Erst die Polizei abhängen.")); return; }
	if (!Game().Businesses.count(Location)) return;
	FadeRide = Location; bFadeOut = true; Blip(TEXT("Wagen")); SetUi(ECallowayUi::Play);
}
void ACallowayMode::UpdateFade(float DeltaSeconds)
{
	FadeAlpha = FMath::Clamp(FadeAlpha + (bFadeOut ? 1.8f : -1.1f) * DeltaSeconds, 0.f, 1.f);
	if (!bFadeOut || FadeAlpha < 1.f) return;
	bFadeOut = false;
	if (FadeRide >= 0)
	{
		// Eine kurze Strecke vor dem Ziel aussteigen, der Auftritt gehoert dazu.
		if (bDriving) EnterOrLeaveCar();
		const FVector Door = ACallowayCity::LocationPoint(FadeRide), P = ACallowayCity::Off(Door, FVector(-1500, 0, 110)); const FRotator Look = ACallowayCity::Facing(Door, 0.f);
		Boss->TeleportTo(P, Look); PlaceTeam(P, Look.Yaw); CallCar();
		if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) PC->SetControlRotation(FRotator(-6, Look.Yaw, 0));
		FadeRide = -1;
	}
	else if (FadeRide == FadeArrest || FadeRide == FadeSleep)
	{
		const bool bSleep = FadeRide == FadeSleep; FadeRide = FadeRevive; Boss->Revive();
		if (bDriving) EnterOrLeaveCar();
		Hours = bSleep ? calloway::UhrBis(Hours, 8.0) : Hours + 5.0; UpdateWorld(0.f, true); // ausgeschlafen ist es Morgen, auf der Wache vergeht die halbe Nacht
		const int32 Flat = calloway::FindEstate(Game().Home);
		const FVector Door = Flat >= 0 ? ACallowayCity::EstatePoint(Flat) : ACallowayCity::HideoutPoint(FMath::Max(0, static_cast<int32>(calloway::FindHideout(Game().Home)))), P = ACallowayCity::Off(Door, FVector(0, -150, 110)); const FRotator Look = ACallowayCity::Facing(Door, -90.f);
		Boss->TeleportTo(P, Look); PlaceTeam(P, Look.Yaw); CallCar(); Save();
		const calloway::FPoliceTalk& T = calloway::PoliceTalk();
		if (!bSleep) Speak(T.Arrest, false); else if (!T.Home.empty()) Mutter(T.Home[static_cast<size_t>(Shouts++) % T.Home.size()]);
	}
	else { Game().OnBossDown(); LastKey.Reset(); Boss->Revive(true); DownSince = -1.f; const int32 L = Game().MissionLocation(); if (L >= 0) { const FVector Door = ACallowayCity::LocationPoint(L); Boss->TeleportTo(ACallowayCity::Off(Door, FVector(-900, 0, 110)), ACallowayCity::Facing(Door, 0.f)); } }
}

// ---------------------------------------------------------------- Offene Stadt
static FLinearColor CallowayRgb(int32 C) { return FLinearColor(FColor(static_cast<uint8>((C >> 16) & 255), static_cast<uint8>((C >> 8) & 255), static_cast<uint8>(C & 255))); }

/** Baut den gewaehlten Wagen neu, wenn sich Wagen oder Lack geaendert haben. Er steht danach genau dort, wo der alte stand. */
void ACallowayMode::SyncCar()
{
	const FString Key = FString::Printf(TEXT("%s/%d"), *UStr(Game().Car), Game().CarColor());
	if ((Car && Key == CarKey) || Boss->bDown) return;
	const bool bWas = bDriving; if (bWas) EnterOrLeaveCar();
	DropStolen();
	const bool bHad = Car != nullptr; const FTransform T = bHad ? Car->GetActorTransform() : FTransform(FRotator::ZeroRotator, FVector::ZeroVector);
	if (Car) Car->Destroy();
	const calloway::FCarType& C = Game().CarType(); CarKey = Key;
	Car = GetWorld()->SpawnActor<ACallowayCar>(); Car->Paint(CallowayRgb(Game().CarColor()), true, C.Form); Car->Tune(C.TopKmh / .036f, C.Accel, C.Turn);
	if (bHad) Car->SetActorTransform(T);
	if (bWas) EnterOrLeaveCar();
}
void ACallowayMode::SyncOutfit()
{
	const calloway::FGame& G = Game(); const FString Key = UStr(G.Worn[0] + "/" + G.Worn[1] + "/" + G.Worn[2]);
	if (Key == OutfitKey) return;
	OutfitKey = Key;
	const auto Tone = [&G](int32 Slot, const FLinearColor& Start) { const int32 I = calloway::FindGood(G.Worn[Slot]); return I < 0 ? Start : CallowayRgb(calloway::Goods()[static_cast<size_t>(I)].Color); };
	const std::string& Hat = G.Worn[1];
	Boss->SetOutfit(Tone(0, FLinearColor(.012f, .015f, .03f)), Tone(1, FLinearColor(.012f, .012f, .016f)), Hat == "melone" ? 1 : Hat == "zylinder" ? 2 : Hat == "strohhut" ? 3 : 0, !G.Worn[2].empty(), Tone(2, FLinearColor(.01f, .01f, .01f)));
}
void ACallowayMode::Tune(const std::string& Station) { if (Game().SetRadio(Station)) { SyncRadio(); Save(); } }
/** Startet den gewaehlten Sender. Im Gespraech wird er leiser, im Wagen lauter. */
void ACallowayMode::SyncRadio()
{
	FString Name; for (const calloway::FStation& S : calloway::Stations()) if (S.Id == Game().Radio) Name = UStr(S.Sound);
	if (Name != RadioKey) { RadioKey = Name; if (MusicPlayer) { MusicPlayer->Stop(); MusicPlayer = nullptr; } if (!Name.IsEmpty()) Loop(MusicPlayer, *Name, 1.f); }
	if (MusicPlayer) MusicPlayer->SetVolumeMultiplier((Ui == ECallowayUi::Talk ? .1f : bDriving ? .55f : Name == TEXT("Musik") ? .35f : .22f) * FMath::Max(.001f, UCallowayInstance::Options().MusicLevel()));
}
void ACallowayMode::RestoreSave() { if (Ui == ECallowayUi::Menu) Instance().SwapOldSave(); }
void ACallowayMode::SoundCheck() { SyncRadio(); if (Boss) UpdateAmbience(0.f); }
/** Was die Stadt gerade von sich gibt: Verkehr ueberall, dazu Hafen, Bahnhof, Menschen, Fabrik und die Baesse vor den Clubs. */
void ACallowayMode::UpdateAmbience(float DeltaSeconds)
{
	enum { Stadt, Hafen, Bahnhof, Menge, Club, Traufe, Industrie, Anzahl };
	static const TCHAR* Names[Anzahl] = {TEXT("Amb_Stadt"), TEXT("Amb_Hafen"), TEXT("Amb_Bahnhof"), TEXT("Amb_Menge"), TEXT("Amb_Club"), TEXT("Amb_Traufe"), TEXT("Amb_Industrie")};
	if (Beds.Num() != Anzahl) { Beds.SetNum(Anzahl); BedLevel.SetNum(Anzahl); }
	const FVector B = View()->GetActorLocation(); const int32 Cell = FMath::Max(0, BossCell());
	const std::string& D = calloway::Districts()[static_cast<size_t>(calloway::DistrictAt(Cell % ACallowayCity::CellsX, Cell / ACallowayCity::CellsX))].Id;
	const bool bWater = D == "hafen" || D == "kanal" || D == "speicher", bQuiet = D == "villen";
	float Want[Anzahl] = {bQuiet ? .25f : .6f, D == "hafen" ? .8f : bWater ? .4f : 0.f, D == "bahnhof" ? .5f : 0.f, D == "theater" || D == "galerie" || D == "casino" || D == "oper" || D == "altstadt" ? .3f : 0.f, 0.f, (bQuiet ? .5f : .28f) * FMath::Max(Heaven.Regen, Heaven.Nass * .45f), D == "kessel" ? .7f : D == "speicher" ? .35f : 0.f};
	for (int32 I = 0; I < static_cast<int32>(calloway::Estates().size()); ++I) if (calloway::Estates()[static_cast<size_t>(I)].Club) Want[Club] = FMath::Max(Want[Club], 1.f - static_cast<float>(FVector::Dist2D(ACallowayCity::EstatePoint(I), B)) / 4500.f);
	const float Level = UCallowayInstance::Options().WorldLevel(); const bool bTalk = Ui == ECallowayUi::Talk; const float Duck = (bDriving ? .3f : 1.f) * (bInRoom ? .16f : bTalk ? .45f : 1.f);   // im Wagen gedaempft, unter Gespraechen leiser
	for (int32 I = 0; I < Anzahl; ++I)
	{
		BedLevel[I] = FMath::FInterpTo(BedLevel[I], Want[I] * Duck, DeltaSeconds, .9f);
		if (BedLevel[I] < .01f) { if (Beds[I]) { Beds[I]->Stop(); Beds[I] = nullptr; } continue; }
		if (!Beds[I]) Loop(Beds[I], Names[I], 1.f);
		if (Beds[I]) Beds[I]->SetVolumeMultiplier(FMath::Max(.001f, BedLevel[I] * Level));
	}
	if (RainPlayer) RainPlayer->SetVolumeMultiplier(FMath::Max(.001f, (bDriving ? .5f : bInRoom ? .14f : bTalk ? .6f : 1.f) * FMath::Sqrt(Heaven.Regen) * Level));
	const float Now = GetWorld()->GetTimeSeconds(); const auto Around = [&B](float Far) { const float A = FMath::FRandRange(0.f, 6.283f); return B + FVector(FMath::Cos(A) * Far, FMath::Sin(A) * Far, 150.f); };
	if (Now > NextPassing) { NextPassing = Now + FMath::FRandRange(9.f, 24.f); if (!bQuiet) UCallowayInstance::SoundAt(City, FMath::RandBool() ? TEXT("Vorbei1") : TEXT("Vorbei2"), Around(1900.f), .5f * Duck, 7000.f, FMath::FRandRange(.9f, 1.08f)); }
	if (Now > NextFar) { NextFar = Now + FMath::FRandRange(25.f, 70.f); UCallowayInstance::SoundAt(City, bWater ? (FMath::RandBool() ? TEXT("Schiffshorn") : TEXT("Moewen")) : TEXT("Hupe"), Around(6000.f), .7f * Duck, 14000.f, FMath::FRandRange(.9f, 1.05f)); }
	// Gewitter: erst der Blitz, dann der Donner, je weiter weg desto spaeter und leiser
	if (Now > NextThunder && Heaven.Gewitter > .5f) { NextThunder = Now + FMath::FRandRange(12.f, 34.f); FlashAt = Now; BoomFar = FMath::FRand(); BoomAt = Now + .7f + 2.6f * BoomFar; }
	if (BoomAt > 0.f && Now > BoomAt) { BoomAt = -1.f; UCallowayInstance::SoundAt(City, FMath::RandBool() ? TEXT("Donner1") : TEXT("Donner2"), Around(3000.f + 9000.f * BoomFar), (1.1f - .5f * BoomFar) * Duck, 30000.f, FMath::FRandRange(.85f, 1.f)); }
}
// ---------------------------------------------------------------- Uhr, Himmel und Karte
void ACallowayMode::UpdateWorld(float DeltaSeconds, bool bNow)
{
	// Die Uhr laeuft nur im freien Spiel. In Gespraechen und Menues bleibt das Licht, wie es ist, und beim Fotolauf steht sie.
	if (!bPhotos && Ui != ECallowayUi::Talk && Ui != ECallowayUi::Menu) Hours = calloway::UhrWeiter(Hours, DeltaSeconds);
	Heaven = FixedSky >= 0 ? calloway::WeltMit(Hours, static_cast<calloway::EWetter>(FixedSky)) : calloway::Welt(Hours);
	const float Since = static_cast<float>(GetWorld()->GetTimeSeconds()) - FlashAt, Flash = Since < 0.f || Since > 1.2f ? 0.f : FMath::Exp(-Since * 11.f) + (Since > .16f ? .75f * FMath::Exp((.16f - Since) * 6.f) : 0.f);
	if (City) City->SetWorld(Heaven, FMath::Min(Flash, 1.f), bNow);
}
void ACallowayMode::Force(double Hour, calloway::EWetter Kind) { Hours = Hour; FixedSky = static_cast<int32>(Kind); UpdateWorld(0.f, true); }
FString ACallowayMode::Clock() const { const int32 M = FMath::FloorToInt32(Hours * 60.0) % 1440; return FString::Printf(TEXT("%02d:%02d"), M / 60, M % 60); }
FString ACallowayMode::Sky() const { return UStr(calloway::WetterName(FixedSky >= 0 ? static_cast<calloway::EWetter>(FixedSky) : calloway::Wetter(Hours))); }
void ACallowayMode::MapView(calloway::FKartenblick& Out) const
{
	if (!Boss) return;
	const AActor* Me = View(); const FVector P = Me->GetActorLocation(); Out.Ich = {static_cast<float>(P.X) / 100.f, static_cast<float>(P.Y) / 100.f}; Out.Blick = static_cast<float>(Me->GetActorRotation().Yaw); Out.Weg = Road;
	const int32 L = Game().MissionLocation(), Cell = BossCell(); if (Cell >= 0) Out.Bezirk = calloway::DistrictAt(Cell % ACallowayCity::CellsX, Cell / ACallowayCity::CellsX);
	if (!bWaypoint && L < 0) return;
	const FVector T = bWaypoint ? Waypoint : ACallowayCity::LocationPoint(L); Out.bZiel = true; Out.Ziel = {static_cast<float>(T.X) / 100.f, static_cast<float>(T.Y) / 100.f};
}
void ACallowayMode::SetWaypoint(const FVector& At, const FString& Name) { Waypoint = At; WaypointName = Name; bWaypoint = true; NextNavi = 0.f; }
int32 ACallowayMode::NearestLocation() const
{
	int32 Best = 0; double Far = 1e12;
	for (int32 I = 0; I < calloway::kLocations; ++I) { const double D = FVector::Dist2D(ACallowayCity::LocationPoint(I), Boss->GetActorLocation()); if (D < Far) { Far = D; Best = I; } }
	return Best;
}
void ACallowayMode::UpdateSpots()
{
	const FVector B = Boss->GetActorLocation(); SpotShop = SpotHideout = SpotEstate = -1;
	int32 Close = -1; double Far = 6000.0;
	for (int32 I = 0; I < static_cast<int32>(calloway::Shops().size()); ++I) { const double D = FVector::Dist2D(ACallowayCity::ShopPoint(I), B); if (D < Far) { Far = D; Close = I; } }
	if (!bDriving && Close >= 0 && Far < 330.0) SpotShop = Close;
	if (!bDriving && SpotShop < 0) for (int32 I = 0; I < static_cast<int32>(calloway::Hideouts().size()); ++I) if (FVector::Dist2D(ACallowayCity::HideoutPoint(I), B) < 330.0) SpotHideout = I;
	if (!bDriving && SpotShop < 0 && SpotHideout < 0) for (int32 I = 0; I < static_cast<int32>(calloway::Estates().size()); ++I) if (FVector::Dist2D(ACallowayCity::EstatePoint(I), B) < 330.0) SpotEstate = I;
	if (Close == KeeperShop) return;
	// Der Haendler steht vor seiner Tuer, sobald man in die Naehe kommt.
	if (Keeper) { Keeper->Destroy(); Keeper = nullptr; }
	KeeperShop = Close; if (Close < 0) return;
	const FString Name = UStr(calloway::Shops()[static_cast<size_t>(Close)].Keeper); const FCallowayLook Look = CallowayLookOf(Name);
	Keeper = SpawnFighter(ACallowayCity::Off(ACallowayCity::ShopPoint(Close), FVector(170, 30, 0)));
	Keeper->Setup(ECallowayRole::Civilian, {100.f, 0.f, 1.f}, FLinearColor::MakeFromHSV8(static_cast<uint8>(Close * 61 % 256), 90, 70), false, Look.bWoman || Name.Contains(TEXT("in ")), Name); Keeper->SetActorRotation(ACallowayCity::Facing(ACallowayCity::ShopPoint(Close), -120.f));
}
void ACallowayMode::OpenPlace(int32 Shop, int32 Hideout, int32 Estate)
{
	if (InCombat() || (Shop >= 0 && !Game().ShopOpen(Shop))) { Say(Game().Wanted() >= 2 ? TEXT("Die Tür bleibt zu, solange die Polizei dich jagt.") : TEXT("Nicht jetzt.")); return; }
	PlaceShop = Shop; PlaceHideout = Shop >= 0 ? -1 : Hideout; PlaceEstate = Shop >= 0 || Hideout >= 0 ? -1 : Estate; bThanked = false; Blip(Shop >= 0 ? TEXT("Ladentuer") : TEXT("Tippen"));
	if (Shop >= 0 && Game().VisitShop(Shop)) { bThenPlace = true; Speak(calloway::Shops()[static_cast<size_t>(Shop)].Hello, false); return; }
	SetUi(ECallowayUi::Place); if (Widget.IsValid()) Widget->Refresh();
}
void ACallowayMode::BuyHere(int32 Good)
{
	calloway::FGame& G = Game(); if (OpenShop() < 0 || !G.Buy(PlaceShop, Good)) return;
	const calloway::FShop& S = calloway::Shops()[static_cast<size_t>(PlaceShop)];
	if (calloway::Goods()[static_cast<size_t>(Good)].Kind == calloway::EGood::Essen) Boss->Health = Boss->Stats.Health;
	if (G.PageHint >= 0) SetWaypoint(ACallowayCity::PagePoint(G.PageHint), TEXT("zur Buchseite"));
	if (!bThanked && !S.Thanks.empty()) { bThanked = true; Mutter(S.Thanks.front()); }
	SyncCar(); SyncOutfit();
}
void ACallowayMode::SleepHere()
{
	if (bFadeOut || !(OpenEstate() >= 0 ? Game().EnterEstate(PlaceEstate) : OpenHideout() >= 0 && Game().EnterHideout(PlaceHideout))) return;
	SetUi(ECallowayUi::Play); FadeRide = FadeSleep; bFadeOut = true;
}
void ACallowayMode::BribePolice()
{
	const auto& Calls = calloway::PoliceTalk().Bribe;
	if (Game().Bribe() && !Calls.empty()) Speak(Calls[static_cast<size_t>(Shouts++) % Calls.size()], true);
}
void ACallowayMode::PlayerShot() { Game().OnShot(bPoliceNear); PanicUntil = GetWorld()->GetTimeSeconds() + 6.f; }
void ACallowayMode::Reload() { Game().Reload(); }
void ACallowayMode::NextGun() { if (Game().NextGun()) { Blip(TEXT("Tippen")); Say(UStr(Game().Gun().Name), 1.2f); } }
void ACallowayMode::UpdatePolice(float DeltaSeconds)
{
	calloway::FGame& G = Game(); if (Boss->bDown || bFadeOut) return;
	const float Now = GetWorld()->GetTimeSeconds(); const FVector B = View()->GetActorLocation();
	const double Pace = bDriving ? FMath::Abs(Car->Speed) : Boss->GetVelocity().Size2D();
	if (ACallowayCar* Hit = Car->Rammed.Get()) { Car->Rammed = nullptr; if (Hit->IsPolice() && Now > NextRam) { NextRam = Now + 3.f; G.OnCrime(calloway::ECrime::StreifeGerammt); } }
	// Die naechsten Streifen jagen, so viele wie die Stufe sagt. Sie schiessen nie, sie nehmen nur fest.
	TArray<ACallowayCar*> Patrols; for (ACallowayCar* C : Traffic) if (C && C->IsPolice()) Patrols.Add(C);
	Patrols.Sort([&B](const ACallowayCar& X, const ACallowayCar& Y) { return FVector::Dist2D(X.GetActorLocation(), B) < FVector::Dist2D(Y.GetActorLocation(), B); });
	const double Nearest = Patrols.Num() > 0 ? FVector::Dist2D(Patrols[0]->GetActorLocation(), B) : 1e12; bPoliceNear = Nearest < 8000.0;
	const int32 Hunters = G.PoliceOn() ? static_cast<int32>(G.Wanted()) : 0;
	for (int32 I = 0; I < Patrols.Num(); ++I)
	{
		Patrols[I]->Hunt(I < Hunters ? View() : nullptr);
		if (I < Hunters && Pace < 300.0 && FVector::Dist2D(Patrols[I]->GetActorLocation(), B) < 900.0) { Patrols[I]->bBlocked = true; Patrols[I]->PatienceUntil = 0.f; }
	}
	const bool bWasSeen = G.Seen();
	if (G.OnPolice(DeltaSeconds, bPoliceNear, Nearest < 1000.0 && Pace < 300.0)) { SetUi(ECallowayUi::Play); FadeRide = FadeArrest; bFadeOut = true; return; }
	const auto& Cries = calloway::PoliceTalk().Shouts;
	if (G.Seen() && !bWasSeen && Now > NextShout && !Cries.empty()) { NextShout = Now + 14.f; Blip(TEXT("Tippen")); Mutter(Cries[static_cast<size_t>(Shouts++) % Cries.size()]); }
}

/** Klingelt es, schaut Lucian kurz aufs Telefon. Offen haelt er es vor sich, im Gespraech am Ohr. */
void ACallowayMode::UpdatePhone()
{
	const float Now = GetWorld()->GetTimeSeconds(); const bool bRings = Ringing(); if (bRings && !bRang) RingSince = Now; bRang = bRings;
	Boss->Phone = OnPhoneCall() ? ECallowayPhone::Ear : Ui == ECallowayUi::Phone || (bRings && Now - RingSince < 5.f) ? ECallowayPhone::Look : ECallowayPhone::Away;
}
/** Wer als Naechstes im Weg der Faust steht: Gegner zuerst, dann Passanten. */
ACallowayFighter* ACallowayMode::InReach(float Reach, float Cone) const
{
	const FVector B = Boss->GetActorLocation(), F = Boss->GetActorForwardVector(); ACallowayFighter* Best = nullptr; double Far = Reach;
	for (const TArray<TObjectPtr<ACallowayFighter>>* List : {&Enemies, &Walkers})
	{
		for (ACallowayFighter* X : *List)
		{
			if (!X || X->bDown || X->IsKnockedDown()) continue;
			const FVector To = X->GetActorLocation() - B; const double D = To.Size2D(); if (D < Far && FVector::DotProduct(To.GetSafeNormal2D(), F) > Cone) { Far = D; Best = X; }
		}
		if (Best) break;
	}
	return Best;
}
void ACallowayMode::Strike()
{
	float Reach = 999.f;
	if (const ACallowayFighter* X = InReach(260.f, -.2f))
	{
		Reach = static_cast<float>(FVector::Dist2D(X->GetActorLocation(), Boss->GetActorLocation())) - 19.f; const FVector To = (X->GetActorLocation() - Boss->GetActorLocation()).GetSafeNormal2D(); Boss->SetActorRotation(To.Rotation());
		if (Reach < 58.f) { Boss->AddActorWorldOffset(To * (Reach - 58.f), true); Reach = 58.f; } // Nase an Nase kann niemand ausholen: einen Schritt zurueck
	}
	if (Boss->Punch(Reach)) UCallowayInstance::SoundAt(this, TEXT("Schritt3"), Boss->GetActorLocation(), .25f, 1500.f, 1.7f);
}
void ACallowayMode::UpdateFists()
{
	if (!Boss->FistLands()) return;
	ACallowayFighter* X = InReach(165.f, .45f); if (!X) return;
	UCallowayInstance::SoundAt(this, TEXT("Schlag"), X->GetActorLocation(), .8f, 3000.f, FMath::FRandRange(.92f, 1.08f)); const FVector Way = (X->GetActorLocation() - Boss->GetActorLocation()).GetSafeNormal2D();
	// Vier Schlaege je Gegner, damit ist die Faust nie besser als eine Waffe
	X->Flinch(1.f, Boss->PunchedRight() ? 1.f : -1.f);
	if (Enemies.Contains(X)) { X->Hurt(X->Stats.Health * .26f); return; }
	X->KnockDown(Way); PanicUntil = FMath::Max(PanicUntil, static_cast<float>(GetWorld()->GetTimeSeconds()) + 4.f); Game().OnCrime(calloway::ECrime::Schlag);
}
void ACallowayMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bPhotos) TakePhotos(DeltaSeconds);
	UpdateWorld(DeltaSeconds);
	if (Ui == ECallowayUi::Menu && Boss) FrameMenu();
	if (Ui == ECallowayUi::Menu || !Boss) return;
	const float Now = GetWorld()->GetTimeSeconds(); calloway::FGame& G = Game();
	FilmBars = FMath::FInterpConstantTo(FilmBars, Ui == ECallowayUi::Talk && !bCall && !bLoose && Partner ? 1.f : 0.f, DeltaSeconds, 2.2f);
	UpdateFade(DeltaSeconds); SyncRadio(); UpdateAmbience(DeltaSeconds); UpdatePhone(); UpdateFists();
	if (Ui == ECallowayUi::Talk)
	{
		LineTime += DeltaSeconds; PlayCues(false); Frame();
		if (!bChoosing && LineTime > LineLength) NextLine();
	}
	else
	{
		// Wo die Stadt gedehnt ist, sind die Strassen laenger. Dort laeuft die Rennuhr langsamer, damit nichts schwerer wird.
		G.OnTick(G.Step().Kind == calloway::EStep::Race ? DeltaSeconds / FMath::Max(1.f, ACallowayCity::Stretch(Boss->GetActorLocation())) : DeltaSeconds, StepActive());
		SyncStep(); SyncGuards(); UpdateFighters(); SyncStep(); UpdateMission(); SyncStep();
		UpdateTraffic(); UpdateWalkers(); UpdatePolice(DeltaSeconds); SyncCar(); SyncOutfit();
		if (G.OnRoam(DeltaSeconds, bDriving && FMath::Abs(Car->Speed) > 500.f, NearestLocation())) Loop(RingPlayer, TEXT("Klingeln"), .8f);
		if (RingPlayer && !G.Offered() && G.Step().Kind != calloway::EStep::Call) { RingPlayer->Stop(); RingPlayer = nullptr; }
		if (Now > NextSpot) { NextSpot = Now + .2f; UpdateSpots(); }
		const bool bNowReloads = G.ReloadLeft() > 0.f; if (bNowReloads && !bReloads) Blip(TEXT("Nachladen")); bReloads = bNowReloads;
		if (Ui == ECallowayUi::Place && (Boss->bDown || InCombat() || (PlaceShop >= 0 && !G.ShopOpen(PlaceShop)))) SetUi(ECallowayUi::Play);
		if (Now > NextNavi) { NextNavi = Now + .3f; UpdateNavi(); }
		if (Now > NextPages) { NextPages = Now + .2f; UpdatePages(); }
		if (Ui == ECallowayUi::Phone && bDriving) Car->Drive(0, 0, true);
		if (Boss->bDown && DownSince < 0.f) { DownSince = Now; Say(Guards.Num() == 0 ? TEXT("Kurz durchatmen. Gleich noch mal.") : TEXT("Deine Leute ziehen dich raus. Gleich noch mal."), 4.f); bFadeOut = true; FadeRide = -1; }
	}
	if (Now > ToastUntil)
	{
		ToastText.Reset();
		if (!G.Notices.empty()) { ToastText = UStr(G.Notices.front().Title + "\n" + G.Notices.front().Text); G.Notices.erase(G.Notices.begin()); ToastUntil = Now + 3.6f; Blip(TEXT("Erfolg")); }
	}
}

// ---------------------------------------------------------------- Steuerung
void ACallowayPlayer::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	ACallowayMode* Mode = GetWorld()->GetAuthGameMode<ACallowayMode>();
	ACallowayFighter* Boss = Cast<ACallowayFighter>(GetPawn());
	if (!Mode || !Boss || Mode->Ui == ECallowayUi::Menu || Mode->TakesPhotos()) return;
	if (WasInputKeyJustPressed(EKeys::E) || WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Left)) Mode->Interact();
	if (WasInputKeyJustPressed(EKeys::Escape) || WasInputKeyJustPressed(EKeys::Gamepad_Special_Right)) Mode->PauseGame();
	else if (WasInputKeyJustPressed(EKeys::Tab) || (WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Top) && !Mode->ShowsChoices())) Mode->TogglePhone();
	if (WasInputKeyJustPressed(EKeys::F5)) Mode->Save();
	if (Mode->Ui == ECallowayUi::Talk)
	{
		if (Mode->ShowsChoices())
		{
			const FKey Keys[] = {EKeys::One, EKeys::Two, EKeys::Three};
			const FKey Pads[] = {EKeys::Gamepad_FaceButton_Bottom, EKeys::Gamepad_FaceButton_Right, EKeys::Gamepad_FaceButton_Top};
			for (int32 I = 0; I < 3; ++I) if (WasInputKeyJustPressed(Keys[I]) || WasInputKeyJustPressed(Pads[I])) { Mode->Choose(I); break; }
		}
		else if (WasInputKeyJustPressed(EKeys::SpaceBar) || WasInputKeyJustPressed(EKeys::LeftMouseButton) || WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom)) Mode->NextLine();
		return;
	}
	PhoneLook(*Boss, Mode->Ui == ECallowayUi::Phone && !Mode->Driving() && !UGameplayStatics::IsGamePaused(this), DeltaTime); // in der Pause steht er still, dann bleibt auch die Kamera
	if (Mode->Ui != ECallowayUi::Play || Boss->bDown) return;
	if (WasInputKeyJustPressed(EKeys::F) || WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Right)) { Mode->EnterOrLeaveCar(); return; }
	if (WasInputKeyJustPressed(EKeys::C) || WasInputKeyJustPressed(EKeys::Gamepad_DPad_Down)) Mode->CallCar();
	if (WasInputKeyJustPressed(EKeys::Q) || WasInputKeyJustPressed(EKeys::Gamepad_LeftShoulder)) Mode->NextGun();
	if (WasInputKeyJustPressed(EKeys::R) || WasInputKeyJustPressed(EKeys::Gamepad_DPad_Right)) Mode->Reload();
	if (Mode->Driving()) Drive(*Mode->GetCar(), DeltaTime); else Walk(*Boss, DeltaTime);
}
void ACallowayPlayer::PhoneLook(ACallowayFighter& Boss, bool bOpen, float DeltaTime)
{
	if (bOpen)
	{
		if (!bPhoneLook) { bPhoneLook = true; LookBefore = GetControlRotation(); }
		// Von links ueber die Schulter: Bildschirm, Daumen und Gesicht sind zu sehen, rechts bleibt Platz fuer das grosse Telefon
		SetControlRotation(FMath::RInterpTo(GetControlRotation(), FRotator(-12, Boss.GetActorRotation().Yaw + 74.f, 0), DeltaTime, 3.6f));
		Boss.Arm->TargetArmLength = FMath::FInterpTo(Boss.Arm->TargetArmLength, 130.f, DeltaTime, 4.f); Boss.Camera->SetFieldOfView(56.f + (Boss.Arm->TargetArmLength - 130.f) * .11f);
		Boss.Arm->SocketOffset = FMath::VInterpTo(Boss.Arm->SocketOffset, FVector(0, 18, 58), DeltaTime, 4.f); return;
	}
	Boss.Arm->SocketOffset = FMath::VInterpTo(Boss.Arm->SocketOffset, FVector(0, 62, 46), DeltaTime, 8.f);
	if (!bPhoneLook) return;
	const FRotator Now = FMath::RInterpTo(GetControlRotation(), LookBefore, DeltaTime, 9.f); SetControlRotation(Now);
	float DX = 0.f, DY = 0.f; GetInputMouseDelta(DX, DY); if (FMath::Abs(DX) + FMath::Abs(DY) > .5f || FMath::Abs(FMath::FindDeltaAngleDegrees(Now.Yaw, LookBefore.Yaw)) < 2.0) bPhoneLook = false;
}
/** Mausbewegung mit der eingestellten Empfindlichkeit. */
void ACallowayPlayer::MouseMove(float& X, float& Y) const
{
	const FCallowayOptions& O = UCallowayInstance::Options(); GetInputMouseDelta(X, Y); X *= O.Mouse * .01f; Y *= O.Mouse * (O.bInvert ? -.01f : .01f);
}
void ACallowayPlayer::Drive(ACallowayCar& Car, float DeltaTime)
{
	const auto Pad = [this](const FKey& K) { const float V = GetInputAnalogKeyState(K); return FMath::Abs(V) < .15f ? 0.f : V; };
	const auto Down = [this](const FKey& A, const FKey& B) { return IsInputKeyDown(A) || IsInputKeyDown(B) ? 1.f : 0.f; };
	const float Gas = Down(EKeys::W, EKeys::Up) - Down(EKeys::S, EKeys::Down) + Pad(EKeys::Gamepad_RightTriggerAxis) - Pad(EKeys::Gamepad_LeftTriggerAxis), Turn = Down(EKeys::D, EKeys::Right) - Down(EKeys::A, EKeys::Left) + Pad(EKeys::Gamepad_LeftX);
	Car.Drive(FMath::Clamp(Gas, -1.f, 1.f), FMath::Clamp(Turn, -1.f, 1.f), IsInputKeyDown(EKeys::SpaceBar) || IsInputKeyDown(EKeys::Gamepad_RightShoulder));
	// Kamera: frei mit der Maus, nach kurzer Pause schwenkt sie wieder hinter den Wagen.
	float DX = 0.f, DY = 0.f; MouseMove(DX, DY); DX += Pad(EKeys::Gamepad_RightX) * 110.f * DeltaTime; DY += Pad(EKeys::Gamepad_RightY) * 80.f * DeltaTime;
	FRotator Look = GetControlRotation(); LookIdle = FMath::Abs(DX) + FMath::Abs(DY) > .01f ? 0.f : LookIdle + DeltaTime;
	Look.Yaw += DX * 1.3f; Look.Pitch = FMath::ClampAngle(Look.Pitch + DY * 1.3f, -45.f, 12.f); Look.Roll = 0.f;
	if (LookIdle > .9f && FMath::Abs(Car.Speed) > 150.f) Look = FMath::RInterpTo(Look, FRotator(-8, Car.GetActorRotation().Yaw + (Car.Speed < -150.f ? 180.f : 0.f), 0), DeltaTime, 3.2f);
	SetControlRotation(Look); Car.Arm->SetWorldRotation(Look); Car.Camera->SetFieldOfView(80.f + 14.f * FMath::Abs(Car.Speed) / ACallowayCar::MaxSpeed);
}
void ACallowayPlayer::Walk(ACallowayFighter& Boss, float DeltaTime)
{
	ACallowayMode* Mode = GetWorld()->GetAuthGameMode<ACallowayMode>();
	const auto Pad = [this](const FKey& K) { const float V = GetInputAnalogKeyState(K); return FMath::Abs(V) < .2f ? 0.f : V; };
	const auto Down = [this](const FKey& K) { return IsInputKeyDown(K) ? 1.f : 0.f; };
	const bool bAim = IsInputKeyDown(EKeys::RightMouseButton) || Pad(EKeys::Gamepad_LeftTriggerAxis) > .3f, bFire = IsInputKeyDown(EKeys::LeftMouseButton) || Pad(EKeys::Gamepad_RightTriggerAxis) > .3f;
	float DX = 0.f, DY = 0.f; MouseMove(DX, DY);
	const float Speed = bAim ? .7f : 1.3f;
	FRotator Look = GetControlRotation();
	Look.Yaw += DX * Speed + Pad(EKeys::Gamepad_RightX) * 150.f * DeltaTime; Look.Pitch = FMath::ClampAngle(Look.Pitch + DY * Speed + Pad(EKeys::Gamepad_RightY) * 100.f * DeltaTime, -55.f, 50.f);
	SetControlRotation(Look);
	const FRotator Yaw(0, Look.Yaw, 0);
	const FVector Wish = Yaw.RotateVector(FVector(Down(EKeys::W) - Down(EKeys::S) + Pad(EKeys::Gamepad_LeftY), Down(EKeys::D) - Down(EKeys::A) + Pad(EKeys::Gamepad_LeftX), 0)).GetClampedToMaxSize(1.f);
	Boss.AddMovementInput(Wish);
	UCharacterMovementComponent* Move = Boss.GetCharacterMovement();
	Move->MaxWalkSpeed = bAim ? 230.f : IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::Gamepad_LeftThumbstick) ? 760.f : 430.f;
	Move->bOrientRotationToMovement = !(bAim || bFire);
	if (bAim || bFire) Boss.SetActorRotation(FMath::RInterpTo(Boss.GetActorRotation(), Yaw, DeltaTime, 18.f));
	Zoom = FMath::FInterpTo(Zoom, bAim ? 1.f : 0.f, DeltaTime, 10.f);
	Boss.Arm->TargetArmLength = FMath::FInterpTo(Boss.Arm->TargetArmLength, FMath::Lerp(330.f, 190.f, Zoom), DeltaTime, 9.f); Boss.Camera->SetFieldOfView(FMath::Lerp(78.f, 58.f, Zoom));
	if (WasInputKeyJustPressed(EKeys::V) || WasInputKeyJustPressed(EKeys::Gamepad_RightShoulder)) { Mode->Strike(); return; }
	if (bAim && !bFire) { FVector From; FRotator Along; GetPlayerViewPoint(From, Along); Boss.AimAt(From + Along.Vector() * 4000.f); }
	if (!bFire) return;
	FVector Eye; FRotator View; GetPlayerViewPoint(Eye, View); const FVector Dir = View.Vector();
	// Zielhilfe: Der naechste Gegner im Kegel um das Fadenkreuz wird getroffen.
	ACallowayFighter* Victim = nullptr; float Best = FMath::Cos(FMath::DegreesToRadians(bAim ? 5.f : 3.5f));
	FCollisionQueryParams Q; Q.AddIgnoredActor(&Boss); FHitResult Hit;
	for (ACallowayFighter* E : Mode->GetEnemies())
	{
		if (!E || E->bDown) continue;
		const FVector To = E->GetActorLocation() + FVector(0, 0, 25) - Eye; const float Dot = FVector::DotProduct(To.GetSafeNormal(), Dir);
		if (Dot < Best || To.Size() > 4000.f || GetWorld()->LineTraceSingleByObjectType(Hit, Eye, Eye + To, FCollisionObjectQueryParams(ECC_WorldStatic), Q)) continue;
		Best = Dot; Victim = E;
	}
	FVector Aim = Eye + Dir * 4000.f;
	if (Victim) Aim = Victim->GetActorLocation() + FVector(0, 0, 25);
	else if (GetWorld()->LineTraceSingleByObjectType(Hit, Eye, Aim, FCollisionObjectQueryParams(ECC_WorldStatic), Q)) Aim = Hit.ImpactPoint;
	if (Mode->Game().CanShoot() && Boss.Shoot(Aim, Victim))
	{
		Mode->PlayerShot(); SetControlRotation(Look + FRotator(.25f, FMath::FRandRange(-.12f, .12f), 0));
	}
}
