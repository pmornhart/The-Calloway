#include "CallowayMode.h"
#include "CallowayTakt.h"
#include "Core/CallowayUebergabe.h"
#include "CollisionShape.h"
#include "CollisionQueryParams.h"
#include "Core/CallowayRunde.h"
#include "Core/CallowayLage.h"
#include "Core/CallowayLand.h"
#include "Core/CallowayNetz.h"
#include "Core/CallowayWeiser.h"
#include "CallowayCar.h"
#include "CallowayCity.h"
#include "Core/CallowayHausraum.h"
#include "CallowayFighter.h"
#include "CallowayInstance.h"
#include "CallowayUi.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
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
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Engine/StaticMesh.h"
#include "Engine/HitResult.h"
#include "Engine/Scene.h"
#include <utility>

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
	return {TEXT(""), FLinearColor(.014f, .014f, .016f), calloway::IsWoman(TCHAR_TO_UTF8(*Name))};
}

ACallowayMode::ACallowayMode()
{
	PrimaryActorTick.bCanEverTick = true;
	DefaultPawnClass = nullptr; HUDClass = nullptr; PlayerControllerClass = ACallowayPlayer::StaticClass();
}
UCallowayInstance& ACallowayMode::Instance() const { return *CastChecked<UCallowayInstance>(GetGameInstance()); }
calloway::FGame& ACallowayMode::Game() const { return Instance().Game; }
bool ACallowayMode::Save() const
{
	if (bPhotos || Ui == ECallowayUi::Menu) return false;
	FCallowayOptions& O = UCallowayInstance::Options(); O.Clock = FMath::RoundToInt32(Hours * 60.0);
	if (Boss && !bInRoom && !Boss->bDown) { const FVector P = View()->GetActorLocation(); O.PlaceX = FMath::RoundToInt32(P.X); O.PlaceY = FMath::RoundToInt32(P.Y); O.PlaceZ = FMath::RoundToInt32(P.Z); O.PlaceYaw = FMath::RoundToInt32(View()->GetActorRotation().Yaw); O.bPlace = true; }
	UCallowayInstance::SaveOptions(); return Instance().SaveGame();
}
void ACallowayMode::Blip(const TCHAR* Name) const { if (USoundBase* S = UCallowayInstance::Sound(Name)) UGameplayStatics::PlaySound2D(this, S, .7f * UCallowayInstance::Options().WorldLevel()); }

void ACallowayMode::Loop(TObjectPtr<UAudioComponent>& Slot, const TCHAR* Name, float Volume)
{
	if (USoundBase* S = UCallowayInstance::Sound(Name)) Slot = UGameplayStatics::SpawnSound2D(this, S, Volume * FMath::Max(.001f, UCallowayInstance::Options().WorldLevel()), 1.f, 0.f, nullptr, false, false);
}

ACallowayFighter* ACallowayMode::SpawnFighter(const FVector& At)
{
	const FCallowayTakt::FMessung Takt(FCallowayTakt::Figuren);
	FCallowayTakt::Neu(TEXT("Figur"));
	FActorSpawnParameters P; P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	// Zimmer liegen 400 m ueber der Stadt. Alles darunter steht auf dem echten Boden, auch am Berg und oben auf der Autobahn, wenn At dort oben liegt.
	const FVector Foot(At.X, At.Y, At.Z > 20000.0 ? At.Z : ACallowayCity::GroundAt(GetWorld(), At));
	return GetWorld()->SpawnActor<ACallowayFighter>(ACallowayFighter::StaticClass(), Foot + FVector(0, 0, 110), FRotator::ZeroRotator, P);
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
	City = GetWorld()->SpawnActor<ACallowayCity>(); if (UCallowayInstance* I = Cast<UCallowayInstance>(GetGameInstance())) I->Preload();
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
	KeyLight = Light(FLinearColor(1.f, .87f, .74f), 9.f); RimLight = Light(FLinearColor(.36f, .56f, 1.f), 11.f); FillLight = Light(FLinearColor(1.f, .93f, .86f), 1.f);
	KeyLight->SourceRadius = 26.f; KeyLight->SoftSourceRadius = 14.f; FillLight->SourceRadius = 7.f;
	KeyLight->ContactShadowLength = .05f; RimLight->ContactShadowLength = .03f; // feine Schatten unter Nase, Kinn, Kragen und Hutkrempe
	{	// Diese Kamera sieht man nur in Szenen und im Menue: feineres Licht, saubere Spiegelungen, weniger Farbsaum, etwas schaerfer
		FPostProcessSettings& P = Film->GetCameraComponent()->PostProcessSettings;
		P.bOverride_LumenFinalGatherQuality = true; P.LumenFinalGatherQuality = 2.f; P.bOverride_LumenReflectionQuality = true; P.LumenReflectionQuality = 2.f;
		P.bOverride_LumenSceneLightingQuality = true; P.LumenSceneLightingQuality = 1.6f; P.bOverride_LumenSceneDetail = true; P.LumenSceneDetail = 2.f;
		P.bOverride_Sharpen = true; P.Sharpen = .45f; P.bOverride_SceneFringeIntensity = true; P.SceneFringeIntensity = .08f; P.bOverride_FilmGrainIntensity = true; P.FilmGrainIntensity = .16f;
		P.bOverride_ColorContrast = true; P.ColorContrast = FVector4(1.05f, 1.05f, 1.05f, 1.f); P.bOverride_ColorSaturation = true; P.ColorSaturation = FVector4(1.02f, 1.02f, 1.02f, 1.f);
	}
	Beam = SpawnProp(TEXT("Cylinder"), TEXT("M_Ziel"), Start, FVector(2.6f, 2.6f, 1.1f));
	if (Beam) Beam->SetActorHiddenInGame(true); // erst ein Auftrag zeigt den Ring am Boden, nie das Menue
	Boss->GetCharacterMovement()->JumpZVelocity = 450.f; Boss->GetCharacterMovement()->GravityScale = 1.3f; Boss->GetCharacterMovement()->AirControl = .3f;
	Boss->SetActorRotation(FRotator(0, 212, 0));
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) { PC->Possess(Boss); PC->SetViewTarget(Film); }
	Widget = SNew(SCallowayUi).Mode(this);
	if (UGameViewportClient* V = GetWorld()->GetGameViewport()) V->AddViewportWidgetContent(Widget.ToSharedRef(), 10);
	Loop(RainPlayer, TEXT("Regen"), .9f); SyncRadio();
	SetUi(ECallowayUi::Menu); bPhotos = FParse::Param(FCommandLine::Get(), TEXT("CallowayFotos")); bWarm = FParse::Param(FCommandLine::Get(), TEXT("CallowayWarm"));
	if (!bPhotos) { ApplyBrightness(); if (!UCallowayInstance::Options().Output.IsEmpty()) UseDevice(UCallowayInstance::Options().Output); }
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
	Ui = In; if (In != ECallowayUi::Place) ShowPick = -1; const bool bFree = Ui == ECallowayUi::Play || Ui == ECallowayUi::Phone || Ui == ECallowayUi::Place;
	if (bFree) FilmLight(false);
	SyncInput();
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController(); PC && bFree) PC->SetViewTargetWithBlend(View(), bStay ? .9f : .45f);
}
void ACallowayMode::SyncInput()
{
	APlayerController* PC = GetWorld()->GetFirstPlayerController(); if (!PC) return;
	const bool bMouse = bPause || Ui == ECallowayUi::Menu || Ui == ECallowayUi::Phone || Ui == ECallowayUi::Place || ShowsChoices();
	PC->SetShowMouseCursor(bMouse);
	if (bMouse) { FInputModeGameAndUI Mode; Mode.SetHideCursorDuringCapture(false); PC->SetInputMode(Mode); }
	else PC->SetInputMode(FInputModeGameOnly());
}

void ACallowayMode::StartGame(bool bNew)
{
	if (bNew && !bPhotos) Instance().KeepOldSave(); // der alte Stand bleibt zum Zurueckholen liegen
	const bool bLoaded = !bNew && Instance().LoadGame(); if (!bLoaded) Instance().NewGame();
	MissionFrom = TMap<FString, FVector>(); DownSince = -1.f; PanicUntil = 0.f; ToastUntil = 0.f;
	if (!bPhotos) Hours = bLoaded ? UCallowayInstance::Options().Clock / 60.0 : Game().Mission().Clock >= 0 ? Game().Mission().Clock / 60.0 : calloway::kErsteStunde;
	UpdateWorld(0.f, true);
	LastKey.Reset(); ResetCalm(); CutDone = bLoaded ? Game().MissionIndex : -1; OutOfCar();
	OutfitKey.Reset(); bWaypoint = bLoose = bThenPlace = false; SyncCar(); SyncOutfit(); Car->SetActorHiddenInGame(false);
	const int32 Loc = Game().MissionLocation();
	const FVector Door = ACallowayCity::LocationPoint(Loc < 0 ? 0 : Loc); Boss->TeleportTo(ACallowayCity::Clearing(ACallowayCity::Off(Door, FVector(-1500, 0, 110))), ACallowayCity::Facing(Door, 0.f));
	// Fortsetzen: genau dort, wo man aufgehoert hat, nicht vor irgendeiner Haustuer
	if (const FCallowayOptions& O = UCallowayInstance::Options(); bLoaded && O.bPlace && !bPhotos)
	{
		const FVector Spot = ACallowayCity::Stand(GetWorld(), FVector(O.PlaceX, O.PlaceY, O.PlaceZ)); if (!calloway::AnLand({static_cast<float>(Spot.X) / 100.f, static_cast<float>(Spot.Y) / 100.f}) || !Boss->TeleportTo(Spot, FRotator(0, O.PlaceYaw, 0))) SetOnStreet(Spot);
	}
	CallCar(); if (FVector::Dist2D(Car->GetActorLocation(), Boss->GetActorLocation()) < 330.0) Boss->TeleportTo(Car->GetActorLocation() + Car->GetActorRightVector() * 260.f + FVector(0, 0, 37), FRotator(0, Car->GetActorRotation().Yaw, 0));
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) PC->SetControlRotation(FRotator(-8, Boss->GetActorRotation().Yaw, 0));
	Boss->Revive(); Trail.Reset(); LastGood.Reset(); ChatUntil = 0.f; for (ACallowayFighter* X : Officers) if (X) X->Destroy(); Officers.Reset(); FadeAlpha = 1.f; bFadeOut = false; FadeRide = -1;
	SetUi(ECallowayUi::Play);
}
void ACallowayMode::Quit() { if (Ui != ECallowayUi::Menu) Save(); UKismetSystemLibrary::QuitGame(this, GetWorld()->GetFirstPlayerController(), EQuitPreference::Quit, false); }
void ACallowayMode::TogglePhone()
{
	if (Ui == ECallowayUi::Play) { Blip(TEXT("Tippen")); SetUi(ECallowayUi::Phone); }
	else if (Ui == ECallowayUi::Phone || Ui == ECallowayUi::Place) SetUi(ECallowayUi::Play);
	if (Widget.IsValid()) Widget->Refresh();
}
void ACallowayMode::PauseGame()
{
	if (bPause) { SetPause(false); return; }
	if (Ui == ECallowayUi::Phone || Ui == ECallowayUi::Place) { TogglePhone(); return; }
	if (Ui != ECallowayUi::Menu) { Blip(TEXT("Tippen")); SetPause(true); }
}
void ACallowayMode::SetPause(bool bOn)
{
	if (bPause == bOn) return;
	bPause = bOn; if (!bPhotos) UGameplayStatics::SetGamePaused(this, bOn); // beim Fotolauf muss die Uhr weiterlaufen
	// Unreal haelt 2D-Toene in der Pause nicht von selbst an. Ohne das liefe die Stimme ohne Bild weiter.
	for (UAudioComponent* A : {VoicePlayer.Get(), RingPlayer.Get()}) if (IsValid(A)) A->SetPaused(bOn);
	for (UAudioComponent* A : ReelSounds) if (IsValid(A)) A->SetPaused(bOn);
	SyncInput(); if (Widget.IsValid()) Widget->OpenMenu();
}
void ACallowayMode::DropTalk()
{
	DialUntil = 0.f; if (Reel) { EndReel(false); return; }
	if (Ui != ECallowayUi::Talk) return;
	if (ACallowayFighter* Who = SpeakerHere()) Who->Hush();
	if (VoicePlayer) { VoicePlayer->Stop(); VoicePlayer = nullptr; }
	Cues.clear(); StageScene(false); bLoose = bThenPlace = bChoosing = bCall = false; Lines.clear(); FilmBars = 0.f; SetUi(ECallowayUi::Play);
}
FString ACallowayMode::MissionKey() const { const calloway::FGame& G = Game(); return FString::Printf(TEXT("%d/%d/%d/%d"), G.Active, G.MissionIndex, G.SideJobs, G.Events); }
void ACallowayMode::RestartMission()
{
	if (Ui == ECallowayUi::Menu || !Boss || !Game().CanRestart()) return;
	SetPause(false); DropTalk(); if (Ui != ECallowayUi::Play) SetUi(ECallowayUi::Play);
	if (Boss->bDown) Boss->Revive();
	OutOfCar();
	DownSince = -1.f; FadeRide = FadeRevive; bFadeOut = false; FadeAlpha = 1.f; bWaypoint = false; // kurz schwarz, dann blendet es von selbst auf
	ResetCalm(); Game().RestartMission(); CutDone = -1; Boss->Revive();
	if (const FVector* From = MissionFrom.Find(MissionKey())) { const FRotator Yaw(0, Boss->GetActorRotation().Yaw, 0); Boss->TeleportTo(ACallowayCity::Stand(GetWorld(), *From), Yaw); PlaceTeam(Boss->GetActorLocation(), Yaw.Yaw); CallCar(); }
	LastKey.Reset(); SyncStep(); Say(TEXT("Mission beginnt von vorn:\n") + UStr(Game().Mission().Title));
}
void ACallowayMode::ToMenu()
{
	if (Ui == ECallowayUi::Menu || !Boss) return;
	SetPause(false); DropTalk(); Save(); HouseRise(); CloseUpShop(); City->Shelter(false); ResetCalm(); if (Boss->bDown) Boss->Revive();
	OutOfCar();
	DropStolen(); FadeAlpha = 1.f; ClearStep(); LastKey.Reset(); Boss->Revive(); Boss->Phone = ECallowayPhone::Away;
	for (ACallowayFighter* G : Guards) if (G) G->Destroy();
	Guards.Reset(); if (Beam) Beam->SetActorHiddenInGame(true);
	if (Car) { Car->Drive(0, 0, true); Car->SetActorHiddenInGame(true); }
	bWaypoint = false; bFadeOut = false; FadeAlpha = FilmBars = 0.f; FadeRide = FadeRevive; DownSince = -1.f; ToastText.Reset();
	const FVector Start = ACallowayCity::LocationPoint(0); Boss->TeleportTo(ACallowayCity::Stand(GetWorld(), Start), FRotator(0, 212, 0));
	SetUi(ECallowayUi::Menu); if (Widget.IsValid()) Widget->OpenMenu();
}
// ---------------------------------------------------------------- Tonausgabe, Helligkeit, Menuetasten
void ACallowayMode::AskDevices() { FOnAudioOutputDevicesObtained Then; Then.BindDynamic(this, &ACallowayMode::GotDevices); UAudioMixerBlueprintLibrary::GetAvailableAudioOutputDevices(this, Then); }
void ACallowayMode::GotDevices(const TArray<FAudioOutputDeviceInfo>& In) { Outputs = In; if (Widget.IsValid()) Widget->Refresh(); }
void ACallowayMode::UseDevice(const FString& Id)
{
	FString To = Id; if (To.IsEmpty()) for (const FAudioOutputDeviceInfo& D : Outputs) if (D.bIsSystemDefault) To = D.DeviceId;
	FOnCompletedDeviceSwap Then; Then.BindDynamic(this, &ACallowayMode::DeviceDone); UAudioMixerBlueprintLibrary::SwapAudioOutputDevice(this, To, Then);
}
void ACallowayMode::DeviceDone(const FSwapAudioOutputResult&) { Blip(TEXT("Tippen")); AskDevices(); }
void ACallowayMode::ApplyBrightness() const { if (GEngine) GEngine->DisplayGamma = 2.2f * UCallowayInstance::Options().Bright * .01f; }
void ACallowayMode::MenuKeys(const APlayerController& PC)
{
	if (!Widget.IsValid()) return;
	const auto Hit = [&PC](const FKey& A, const FKey& B) { return PC.WasInputKeyJustPressed(A) || PC.WasInputKeyJustPressed(B); };
	const bool bBack = Hit(EKeys::Escape, EKeys::Gamepad_FaceButton_Right) || (bPause && PC.WasInputKeyJustPressed(EKeys::Gamepad_Special_Right));
	if (Widget->Listens())
	{
		if (bBack) { Widget->Caught(FKey()); return; }
		static TArray<FKey> All; if (All.Num() == 0) EKeys::GetAllKeys(All);
		for (const FKey& K : All) if (K.IsDigital() && !K.IsGamepadKey() && !K.IsMouseButton() && !K.IsTouch() && K != EKeys::AnyKey && PC.WasInputKeyJustPressed(K)) { Widget->Caught(K); return; }
		return; // Maustasten faengt die Oberflaeche selbst ab
	}
	if (bBack) Widget->Back();
	else if (Hit(EKeys::Up, EKeys::Gamepad_DPad_Up)) Widget->Move(-1);
	else if (Hit(EKeys::Down, EKeys::Gamepad_DPad_Down)) Widget->Move(1);
	else if (Hit(EKeys::Left, EKeys::Gamepad_DPad_Left)) Widget->Turn(-1);
	else if (Hit(EKeys::Right, EKeys::Gamepad_DPad_Right)) Widget->Turn(1);
	else if (Hit(EKeys::Enter, EKeys::Gamepad_FaceButton_Bottom)) Widget->Confirm();
}
bool ACallowayMode::Ringing() const { return (Ui == ECallowayUi::Play || Ui == ECallowayUi::Phone) && (Game().Offered() || Rings()); }
FString ACallowayMode::Caller() const
{
	if (Ui == ECallowayUi::Talk && bLoose) for (const calloway::FLine& L : Lines) if (L.Who != "Lucian") return UStr(L.Who);
	if (AsideCall()) return AsideWho;
	return Game().Offered() ? FString(TEXT("Unbekannt")) : UStr(Game().Step().Who);
}
bool ACallowayMode::CanTalk() const { return bStay ? RoomTalks() : Ui == ECallowayUi::Play && !bDriving && Partner && !Partner->IsRiding() && !Partner->IsBoarding() && Game().Step().Kind == calloway::EStep::Talk && FVector::Dist2D(Partner->GetActorLocation(), Boss->GetActorLocation()) < 480.f; }
void ACallowayMode::Interact()
{
	if (Ui == ECallowayUi::Talk) NextLine();
	else if (bStay) RoomAct();
	else if (CanTalk()) BeginTalk(false);
	else if (Ui == ECallowayUi::Play && Sits() && Game().Step().Kind == calloway::EStep::Sit) { if (!SitAct()) GetUp(); }
	else if (CanRest()) SitDown();
	else if (Ringing()) { if (Game().Offered() && !Game().AcceptOffer()) return; BeginTalk(true); }
	else if (Dials()) Dial();
	else if (Sits() || MeetTeller()) return;
	else if (bHouseSeat || ShopAct()) { if (bHouseSeat) HouseAct(); return; }
	else if (HouseAct()) return;
	else if (TillHere() <= 0 && CanVisit()) VisitHouse(true);
	else if (const int32 Near = CarAtHand(); Near >= 0) { PlaceShop = ShowShop; PlaceHideout = PlaceEstate = -1; if (Game().ShopOpen(ShowShop)) ShowCar(ShowGoods[Near]); else Say(TEXT("Nicht jetzt.")); }
	else if (SpotShop >= 0 || SpotHideout >= 0 || SpotEstate >= 0) OpenPlace(SpotShop, SpotHideout, SpotEstate);
	else if (TillHere() > 0) TakeTill();
	else if (ACallowayFighter* Who = Chatter()) Chat(*Who);
}

// ---------------------------------------------------------------- Gespraeche
void ACallowayMode::BeginTalk(bool bOnPhone)
{
	bLoose = false; bCall = bOnPhone; bChoosing = false; Chosen = -1; LineIndex = 0; Lines = Game().VisibleLines(Game().Step().Lines);
	if (RingPlayer) { RingPlayer->Stop(); RingPlayer = nullptr; }
	if (Partner && !bOnPhone) Partner->bWalks = false; // vielleicht war er noch auf dem Weg vom Wagen hierher
	Boss->GetCharacterMovement()->StopMovementImmediately(); bCallFree = bOnPhone && bDriving; if (bDriving && !bOnPhone) Car->Drive(0, 0, true);
	SetUi(ECallowayUi::Talk);
	if (Lines.empty()) { EndTalk(); return; }
	StageScene(true); CallThirds(); BeginLine();
}
void ACallowayMode::BeginLine()
{
	const calloway::FLine& L = Lines[static_cast<size_t>(LineIndex)];
	LineTime = 0.f; LineLength = 1.4f + .055f * UStr(L.Text).Len();
	if (VoicePlayer) VoicePlayer->Stop();
	if (USoundBase* V = UCallowayInstance::Voice(L.Voice)) 
	{
		// Wer sich hinter einer Maske oder einer unbekannten Nummer versteckt, verstellt die Stimme
		const float Pitch = L.Who == "Der Archivar" || L.Who == "Unbekannte Nummer" ? .87f : 1.f;
		VoicePlayer = UGameplayStatics::SpawnSound2D(this, V, UCallowayInstance::Options().VoiceLevel(), Pitch); LineLength = V->GetDuration() / Pitch + .35f;
	}
	if (LineIndex + 1 < static_cast<int32>(Lines.size())) UCallowayInstance::Fetch(Lines[static_cast<size_t>(LineIndex) + 1].Voice);
	const float Spoken = LineLength; StartCues(L); if (ACallowayFighter* Who = SpeakerHere()) Who->Talk(L.Voice, L.Text, Spoken);
	Frame();
}
ACallowayFighter* ACallowayMode::SpeakerHere() const
{
	if (Lines.empty()) return nullptr;
	const FString Name = UStr(Lines[static_cast<size_t>(LineIndex)].Who); if (Name == TEXT("Lucian")) return bDriving && Boss->RideStage() != ECallowayRide::Sits ? nullptr : Boss.Get();
	if (bCall) return nullptr;
	if (Partner && Partner->DisplayName == Name) return Partner;
	if (Keeper && Keeper->DisplayName == Name) return Keeper;
	for (const FRoomGuest& X : RoomGuests) if (X.Who.IsValid() && X.Who->DisplayName == Name) return X.Who.Get();
	if (Rider && Rider->DisplayName == Name && !Rider->bDown && (!Rider->IsRiding() || Rider->RideStage() == ECallowayRide::Sits)) return Rider;
	for (ACallowayFighter* G : Guards) if (G && G->DisplayName == Name && (!G->IsRiding() || G->RideStage() == ECallowayRide::Sits)) return G;
	return nullptr;
}
/** Steht dort ein Tisch oder eine Theke im Weg? Dann die naechste freie Stelle, sonst bleibt er, wo er selbst hingegangen ist. In einem Moebel schoebe ihn das Spiel jedes Bild ein Stueck heraus, und er zitterte. */
FVector ACallowayMode::StandAt(const ACallowayFighter& Who, const FVector& At, const FVector& Stood) const
{
	FCollisionQueryParams Q; Q.AddIgnoredActor(&Who); if (Partner) Q.AddIgnoredActor(Partner.Get()); const FQuat Flat(FVector(0, 0, 1), 0.0);
	const auto Free = [&](const FVector& X) { return !GetWorld()->OverlapBlockingTestByChannel(X + FVector(0, 0, 10), Flat, ECC_Pawn, FCollisionShape::MakeBox(FVector(38.5, 38.5, 66)), Q); }; // so breit wie sein Koerper im Spiel
	if (Free(At)) return At;
	if (FVector::Dist2D(At, Stood) > 4. && Free(Stood)) return Stood;
	for (const double Wide : {20., 38., 56., 78., 104.}) for (int32 I = 0; I < 12; ++I) { const double A = 2. * UE_PI * I / 12.; const FVector X = At + FVector(FMath::Cos(A) * Wide, FMath::Sin(A) * Wide, 0); if (Free(X)) return X; }
	return Stood;
}
/** Stellt beide auf Armlaenge gegenueber und schaltet das Schauspiel ein. Danach setzt Lucian den Hut von selbst wieder auf. */
void ACallowayMode::StageScene(bool bOn)
{
	if (bStay) { StageRoom(bOn); return; }
	if (bBench && bCall) return; // auf der Bank telefoniert er im Sitzen
	if (!bOn) LeaveRoom();
	if (bOn && !bDriving) Boss->Stage(true);
	if (!bOn) Boss->Stage(false);
	if (Partner && !bCall && !bLoose)
	{
		Partner->Stage(bOn); if (!bOn) return;
		const FVector P = Partner->GetActorLocation(); FVector Way = (Boss->GetActorLocation() - P).GetSafeNormal2D(); if (Way.IsNearlyZero()) Way = Partner->GetActorForwardVector();
		const FVector Stood = Boss->GetActorLocation(); FVector At = P + Way * (PrepareGifts() ? 116.f : 168.f); At.Z = Stood.Z;
		Boss->SetActorLocation(StandAt(*Boss, At, Stood)); Boss->SetActorRotation((-Way).Rotation()); Partner->SetActorRotation(Way.Rotation());
		// Ein paar Saetze im Vorbeigehen bleiben auf der Strasse. Ins Zimmer geht es nur, wenn er wirklich drinnen ist oder laenger geredet wird.
		const calloway::szene::FRaum* R = Room; if (!R && (Game().Inside() || (Game().Step().Lines.size() >= 7 && !ThirdOutside()))) R = calloway::szene::Raum(Game().Mission().Id, Game().Step().Who);
		if (R) EnterRoom(*R);
	}
	else if (Partner && !bOn) Partner->Stage(false);
}
/** Schnitt ins Zimmer: Beide sitzen am runden Tisch oder stehen daran. Fehlen die Modelle, bleibt die Szene auf der Strasse. */
bool ACallowayMode::EnterRoom(const calloway::szene::FRaum& Asked, int32 Location)
{
	const calloway::szene::FRaum& In = RealRoom(Asked, Location >= 0 ? Location : Game().MissionLocation());
	namespace Sz = calloway::szene;
	const FString Name = FString(TEXT("SM_Raum_")) + UStr(In.Name); UStaticMesh* Walls = UCallowayInstance::Model(*Name); if ((!Walls && !calloway::hausraum::ImHaus(In.Name)) || !Boss->HasFigure() || (Partner && !Partner->HasFigure())) return false;
	Room = &In; bInRoom = true; BossBack = Boss->GetActorTransform(); PartnerBack = Partner ? Partner->GetActorTransform() : BossBack;
	RoomAt = FVector(BossBack.GetLocation().X, BossBack.GetLocation().Y, 40000.f); City->Indoors(true);
	const bool bTable = In.Art < 2, bRow = In.Art == 3; RaiseRoom(In.Name, In.Art, RoomAt); if (calloway::hausraum::ImHaus(In.Name)) { RoomTall = calloway::hausraum::Hohes(In.Name); RoomLow = calloway::hausraum::Hindernisse(In.Name, In.Art); }
	const float Half = bTable ? static_cast<float>(Sz::tisch::Mitte) : 84.f; ACallowayFighter* Both[2] = {Boss, Partner};
	for (int32 I = 0; I < 2; ++I)
	{
		ACallowayFighter* F = Both[I]; if (!F) continue; const float Side1 = I == 0 ? 1.f : -1.f; F->GetCharacterMovement()->StopMovementImmediately(); F->GetCharacterMovement()->DisableMovement();
		const float Way0 = calloway::hausraum::ImHaus(In.Name) ? FMath::Abs(calloway::hausraum::Lucian(In.Name, In.Art).Ort.X) : Half;
		F->SetActorLocationAndRotation(RoomAt + FVector(Way0 * Side1, 0, 92), FRotator(0, I == 0 ? 180.f : 0.f, 0)); if (bTable) F->TakeSeat(In.Art == 0);
		if (bRow) { const calloway::hausraum::FPlatz P = I == 0 ? calloway::hausraum::Lucian(In.Name, 3) : calloway::hausraum::Gastgeber(In.Name, 3); F->SetActorLocationAndRotation(RoomAt + FVector(P.Ort.X, P.Ort.Y, 92), FRotator(0, P.Blick, 0)); F->NextTo(Side1); F->SitNow(); }
	}
	FadeAlpha = 1.f; bFadeOut = false; return true;
}
void ACallowayMode::LeaveRoom()
{
	Room = nullptr; RoomTall.clear(); RoomLow.clear(); if (!bInRoom) return;
	bInRoom = false; City->Indoors(false);
	for (AStaticMeshActor* A : RoomProps) if (A) A->Destroy();
	for (UPointLightComponent* L : RoomLights) if (L) L->DestroyComponent();
	RoomProps.Reset(); RoomLights.Reset(); KeyLight->SetIntensity(9.f); RimLight->SetIntensity(11.f); RimLight->SetLightColor(FLinearColor(.36f, .56f, 1.f));
	Boss->CutScene(); Boss->SetActorTransform(BossBack); Boss->SetActorLocation(StandAt(*Boss, BossBack.GetLocation(), BossBack.GetLocation())); Boss->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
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
	// Nachklingen lassen, dann erst antwortet der andere. Dazu spielen beide weiter, und die Kamera sieht auch einmal den Zuhoerer an.
	React = {}; const double Still = Sz::Nachhall(Line.Text, Cues, LineIndex + 1 >= static_cast<int32>(Lines.size()) && (bLoose || Chosen >= 0 || Game().Step().Choices.empty())); LineLength += static_cast<float>(Still);
	if (!bCall && Partner)
	{
		const bool bBoth = bLucian || SpeakerHere() == Partner; bool bProp = Gift.Since >= 0.f; for (const Sz::FWort& W : Cues) bProp = bProp || W.Was.rfind("hut", 0) == 0 || W.Was.rfind("waffe", 0) == 0 || W.Was.rfind("gibt_", 0) == 0 || W.Was == "setzen" || W.Was == "aufstehen";
		if (bBoth) { if (!bProp && Cut != Sz::Totale && Cut != Sz::Paar1 && Cut != Sz::Haende) React = Sz::Gegenschuss(LineLength, Still); Sz::Beleben(Cues, Line.Text, bLucian, LineLength, React); }
	}
	PlayCues(false);
}
void ACallowayMode::PlayCues(bool bAll)
{
	std::vector<calloway::szene::FWort> Later;
	for (const calloway::szene::FWort& W : Cues) { if (bAll && W.bNeben) continue; if (!bAll && W.Wann > LineTime) { Later.push_back(W); continue; } ACallowayFighter* Who = W.bLucian ? Boss.Get() : bCall ? nullptr : Partner.Get(); if (!Who) continue;
		if (W.Was.rfind("gibt_", 0) == 0) { ACallowayFighter* To = Who == Boss ? Partner.Get() : Boss.Get(); if (To) Give(*Who, *To, calloway::vorgang::Heisst(W.Was)); } else Who->Act(W.Was);
	}
	Cues.swap(Later); StepGift(bAll);
}
// ---------------------------------------------------------------- Uebergaben
/** Gibt es in diesem Gespraech eine Uebergabe? Dann stehen sie naeher beieinander. */
bool ACallowayMode::PrepareGifts()
{
	if (bCall) return false;
	for (const calloway::FLine& L : Lines) if (const calloway::szene::FRegie* R = calloway::szene::Regie(L.Voice)) for (const calloway::szene::FWort& W : calloway::szene::Worte(R->Worte)) if (W.Was.rfind("gibt_", 0) == 0) return true;
	return false;
}
/** Was jemand dabeihat, hat er schon, bevor man ihn trifft: das Paket unter dem Arm, den Schirm ueber dem Kopf. Nichts taucht erst im Gespraech auf. */
void ACallowayMode::BringThings()
{
	using ED = calloway::vorgang::EDing; bStepBrolly = false; const calloway::FStep& S = Game().Step(); if (S.Kind != calloway::EStep::Talk) return;
	for (const calloway::FLine& L : S.Lines) if (const calloway::szene::FRegie* R = calloway::szene::Regie(L.Voice)) for (const calloway::szene::FWort& W : calloway::szene::Worte(R->Worte))
	{
		if (W.Was == "gibt_schirm") { if (W.bLucian) bStepBrolly = true; else if (Partner) Partner->bBrolly = true; continue; }
		const bool bHas = W.Was.rfind("traegt_", 0) == 0 || W.Was.rfind("gibt_", 0) == 0; const ED What = bHas ? calloway::vorgang::Heisst(W.Was) : ED::Nichts; ACallowayFighter* Who = W.bLucian ? Boss.Get() : Partner.Get();
		if (What != ED::Nichts && !ACallowayFighter::FitsCoat(What) && Who && Who->Carried() == ED::Nichts) Who->Carry(What);
	}
}
/** Den Schirm nimmt Lucian mit aus dem Wagen und spannt ihn beim Aussteigen auf. */
void ACallowayMode::UpdateBrolly()
{
	if (!Boss) return;
	if (bStepBrolly && !bDriving && !bStay && !Boss->IsRiding() && !Boss->bBrolly) Boss->bBrolly = bOwnBrolly = true;
	if (!bStepBrolly && bOwnBrolly) Boss->bBrolly = bOwnBrolly = false;
}
void ACallowayMode::Give(ACallowayFighter& From, ACallowayFighter& To, calloway::vorgang::EDing What)
{
	using ED = calloway::vorgang::EDing; StepGift(true); const bool bShade = What == ED::Schirm; const float Now = GetWorld()->GetTimeSeconds();
	if (bShade) { From.bBrolly = true; To.bBrolly = false; } const float Delay = !bShade && ACallowayFighter::FitsCoat(What) && From.Carried() != What ? .95f : 0.f; if (!bShade) From.Carry(What); // Kleines holt er erst aus dem Mantel
	const float Grip = What == ED::Akten ? 20.f : What == ED::Paket ? 12.5f : 11.f; const FVector A = From.GetActorLocation(), B = To.GetActorLocation(), Way = (B - A).GetSafeNormal2D(); FVector At = (A + B) * .5; At.Z = FMath::Min(A.Z, B.Z) - 92. + (bShade ? 124. : 112. - 18. * FMath::Max(From.Seated(), To.Seated()));
	Gift.From = &From; Gift.To = &To; Gift.What = What; Gift.Grip = Grip; Gift.Since = Now + Delay; Gift.Stage = 0; From.Act("arme_runter"); To.Act("arme_runter"); From.HandOver(At, Way, true, bShade, Grip, Delay); To.HandOver(At, Way, false, bShade, Grip, Delay); LineLength = FMath::Max(LineLength, LineTime + Delay + 2.9f);
}
void ACallowayMode::StepGift(bool bAll)
{
	using ED = calloway::vorgang::EDing; if (Gift.Since < 0.f) return; ACallowayFighter *From = Gift.From.Get(), *To = Gift.To.Get(); const float T = bAll ? 99.f : GetWorld()->GetTimeSeconds() - Gift.Since;
	if (!From || !To) { Gift.Since = -1.f; return; }
	if (Gift.Stage == 0 && T >= static_cast<float>(calloway::griff::kWechsel))
	{	// Jetzt halten es beide. Ab hier gehoert es dem anderen.
		if (Gift.What == ED::Schirm) { From->bBrolly = false; if (From == Boss) bStepBrolly = bOwnBrolly = false; } else From->Released();
		To->Passed(Gift.What, Gift.Grip); Gift.Stage = 1; if (!bAll) UCallowayInstance::SoundAt(this, TEXT("Tuer_zu"), To->GetActorLocation(), .12f, 900.f, 1.6f);
	}
	if (T > static_cast<float>(calloway::griff::kUebergabe)) { if (bAll) { From->EndPass(); To->EndPass(); } Gift.Since = -1.f; }
}
void ACallowayMode::Focus(const FVector& Eye, const FVector& On, float Blende)
{
	FPostProcessSettings& P = Film->GetCameraComponent()->PostProcessSettings; const bool bSoft = Blende > 0.f;
	P.bOverride_DepthOfFieldFstop = P.bOverride_DepthOfFieldFocalDistance = P.bOverride_VignetteIntensity = bSoft; if (!bSoft) return;
	P.DepthOfFieldFstop = Blende; P.DepthOfFieldFocalDistance = static_cast<float>(FVector::Dist(Eye, On)); P.VignetteIntensity = .55f;
}
/** Belichtungsmesser wie am Filmset: zaehlt zusammen, was gerade auf das Gesicht faellt, und haelt die Kamera so, dass Haut wie Haut aussieht. Null: normale Belichtung. */
void ACallowayMode::Meter(const FVector* Face)
{
	FPostProcessSettings& P = Film->GetCameraComponent()->PostProcessSettings; const bool bOn = Face && City;
	P.bOverride_AutoExposureMinBrightness = P.bOverride_AutoExposureMaxBrightness = P.bOverride_AutoExposureSpeedUp = P.bOverride_AutoExposureSpeedDown = bOn; if (!bOn) return;
	for (ACallowayCar* C : Traffic) if (C) C->Shade(*Face);
	for (ACallowayCar* C : Parked) if (C) C->Shade(*Face);
	if (Car) Car->Shade(*Face);
	if (OwnCar && OwnCar != Car) OwnCar->Shade(*Face);
	float Lux = City->LuxAt(*Face);
	const auto Add = [&Lux, Face](const UPointLightComponent* L) { if (L && L->IsVisible()) Lux += ACallowayCity::LampLux(*L, *Face); };
	Add(KeyLight); Add(FillLight); for (const UPointLightComponent* L : RoomLights) Add(L);
	for (const UPointLightComponent* L : ReelLamps) Add(L);
	// Haut wirft rund 14 % als Leuchtdichte zurueck und soll im Bild bei etwa 0,3 liegen
	const FVector Usual = City->Exposure(); const float Need = FMath::Log2(FMath::Max(.01f, FMath::Pow(2.f, static_cast<float>(Usual.Z)) * Lux * .143f / (1.2f * .30f)));
	P.AutoExposureMinBrightness = FMath::Clamp(Need, static_cast<float>(Usual.X), 5.f); P.AutoExposureMaxBrightness = FMath::Max(static_cast<float>(Usual.Y), P.AutoExposureMinBrightness + .1f); P.AutoExposureSpeedUp = P.AutoExposureSpeedDown = 8.f;
}
void ACallowayMode::FilmLight(bool bOn) { for (UPointLightComponent* L : {KeyLight.Get(), RimLight.Get(), FillLight.Get()}) if (L) L->SetVisibility(bOn); }
void ACallowayMode::LightFace(const ACallowayFighter& Who, const FVector& On, const FVector& Eye)
{
	const FVector To = (Eye - On).GetSafeNormal2D(), Across = FVector::CrossProduct(FVector::UpVector, To); const auto Key = [&](float Side) { return On + To * 165.f + Across * (125.f * Side) + FVector(0, 0, 58); };
	if (LitWho != &Who || FVector::DistSquared(LitEye, Eye) > 90. * 90.)
	{	// Nur beim Schnitt neu entscheiden, sonst springt das Licht mitten im Bild
		const auto Clear = [&](const FVector& At)
		{
			FCollisionQueryParams Q; Q.AddIgnoredActor(&Who); FHitResult Hit; if (GetWorld()->LineTraceSingleByObjectType(Hit, On + (At - On).GetSafeNormal() * 24., At, FCollisionObjectQueryParams(ECC_WorldStatic), Q)) return false;
			for (TActorIterator<ACallowayFighter> It(GetWorld()); It; ++It) if (*It != &Who && !It->IsHidden())
			{
				const FVector H = It->HeadPoint(), D = At - On; const double T = FMath::Clamp(FVector::DotProduct(H - On, D) / D.SizeSquared(), 0., 1.); if (FVector::DistSquared2D(On + D * T, H) < 42. * 42.) return false;
			}
			return true;
		};
		if (!Clear(Key(LitSide)) && Clear(Key(-LitSide))) LitSide = -LitSide;
		KeyLight->SetCastShadows(Clear(Key(LitSide)));
	}
	LitWho = &Who; LitEye = Eye; for (TActorIterator<ACallowayFighter> It(GetWorld()); It; ++It) It->ClearBrolly(Eye, On);
	KeyLight->SetWorldLocation(Key(LitSide)); RimLight->SetWorldLocation(On - To * 135.f - Across * (95.f * LitSide) + FVector(0, 0, 70));
	FillLight->SetWorldLocation(On + To * 150.f - Across * (60.f * LitSide) + FVector(0, 0, 22)); // tief und schwach: hellt die Schattenseite auf und gibt den Augen einen Lichtpunkt
}
void ACallowayMode::FilmLook(bool bOn)
{
	if (bOn == bFilmLook) return;
	bFilmLook = bOn; const auto Set = [](const TCHAR* Name, float Value) { if (IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(Name)) V->Set(Value, ECVF_SetByCode); };
	Set(TEXT("r.DynamicRes.MinScreenPercentage"), bOn ? 88.f : 62.f); Set(TEXT("r.DynamicRes.FrameTimeBudget"), bOn ? 16.f : 14.5f);
	// In Szenen steht die Kamera nah dran: weichere, feinere Schatten auf Gesichtern und Stoff. Danach gilt wieder, was in den Einstellungen steht.
	static const TCHAR* const Fine[] = {TEXT("r.Shadow.Virtual.SMRT.RayCountLocal"), TEXT("r.Shadow.Virtual.SMRT.SamplesPerRayLocal"), TEXT("r.Shadow.Virtual.ResolutionLodBiasLocal")}; static const float Best[] = {16.f, 8.f, 0.f}; static float Usual[3] = {};
	for (int32 I = 0; I < 3; ++I) if (IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(Fine[I])) { if (bOn) Usual[I] = V->GetFloat(); V->Set(bOn ? Best[I] : Usual[I], ECVF_SetByCode); }
}
void ACallowayMode::FrameMenu()
{
	const FVector B = Boss->GetActorLocation(); const float T = GetWorld()->GetTimeSeconds();
	Shot(B + FVector(-300.f + 10.f * FMath::Sin(T * .11f), -78.f + 16.f * FMath::Sin(T * .17f), 38), B + FVector(0, -62, 34), 44.f, Boss);
}
void ACallowayMode::Shot(const FVector& Eye, const FVector& Target, float Fov, const AActor* About, bool bFree)
{
	APlayerController* PC = GetWorld()->GetFirstPlayerController(); if (!PC || !Film) return;
	FCollisionQueryParams Q; Q.AddIgnoredActor(About); if (Car) Q.AddIgnoredActor(Car); FHitResult Hit; const ACallowayFighter* Shown = bFree ? nullptr : Cast<const ACallowayFighter>(About); const FVector See = Shown ? ClearSight(Eye, Target, *Shown) : Eye; FVector At = See;
	if (bStay || !RoomTall.empty()) At = KeepInside(OverCounter(See, Target)); else if (!bFree && GetWorld()->LineTraceSingleByObjectType(Hit, Target, See, FCollisionObjectQueryParams(ECC_WorldStatic), Q)) At = Hit.ImpactPoint + (Target - Eye).GetSafeNormal() * 25.f;
	FVector To0 = Target; float Wide = Fov; EaseShot(At, To0, Wide);
	Focus(At, To0, 0.f); Film->SetActorLocationAndRotation(At, (To0 - At).Rotation()); Film->GetCameraComponent()->SetFieldOfView(Wide); PC->SetViewTarget(Film);
	const ACallowayFighter* Who = Cast<const ACallowayFighter>(About); FilmLight(Who && !bFree); if (!Who || !KeyLight || !RimLight) { Meter(nullptr); return; }
	const FVector On = Who->HeadPoint() - FVector(0, 0, 14); LightFace(*Who, On, At);
	if (bInRoom) { KeyLight->SetIntensity(3.6f); RimLight->SetIntensity(4.5f); RimLight->SetLightColor(FLinearColor(1.f, .74f, .50f)); }
	FillLight->SetIntensity(KeyLight->Intensity * .16f); const FVector Skin = Who->HeadPoint(); Meter(bFree ? nullptr : &Skin);
}
void ACallowayMode::Frame()
{
	if (Lines.empty() && !bChoosing) return;
	const bool bReact = !bChoosing && React.Laeuft(LineTime); ShotKey = bStay ? 10 + LineIndex + (Chosen >= 0 ? 100 : 0) + (bChoosing ? 1000 : 0) + (bReact ? 2000 : 0) : 0;
	if (bCall && Sits()) { if (bStay) FrameSeat(GetWorld()->GetDeltaSeconds()); else FrameBench(GetWorld()->GetDeltaSeconds()); return; }
	if (bCall) { if (!bCallFree) FrameCall(); return; }
	if (FrameGuest() || bLoose || !Partner) return;
	// Schuss und Gegenschuss wie im Film: Die Kamera zeigt immer, wer gerade spricht. Nahe Bilder fahren kaum heran, der ganze Kopf mit Kinn bleibt im Bild.
	namespace Sz = calloway::szene; const bool bLucian = bChoosing || (SpeakerHere() != Partner) != bReact; // auch wenn jemand spricht, der gerade nicht im Bild steht. bReact: kurz der Zuhoerer
	const FVector A = Boss->GetActorLocation(), B = Partner->GetActorLocation(); const FVector Way = (B - A).GetSafeNormal2D();
	if (bInRoom && Room && Room->Art == 3 && Boss->Seated() > .5f) { FrameRow(bChoosing || bReact ? static_cast<int32>(Sz::Nah) : Cut, bLucian, FMath::Clamp(LineTime / FMath::Max(1.f, LineLength), 0.f, 1.f)); return; }
	if (!bStay) { Boss->SetActorRotation(Way.Rotation()); Partner->SetActorRotation((-Way).Rotation()); }
	else { const float Soft = GetWorld()->GetDeltaSeconds() * 2.f; if (!bSeated || RoomSeat.Halt == calloway::raum::EHalt::Hocker) TurnTo(*Boss, static_cast<float>(Way.Rotation().Yaw), Soft); if (HostAt.Halt == calloway::raum::EHalt::Steht || HostAt.Halt == calloway::raum::EHalt::Hocker) TurnTo(*Partner, static_cast<float>((-Way).Rotation().Yaw), Soft); }
	const float T = FMath::Clamp(LineTime / FMath::Max(1.f, LineLength), 0.f, 1.f);
	const bool bBar = bStay && calloway::hausraum::AmTresen(RoomName(), RoomArt()); // am Tresen sitzen links Gaeste, dort schaut die Kamera von rechts
	const FVector Across = FVector::CrossProduct(FVector::UpVector, Way) * (bBar ? -1.f : 1.f), Low(0, 0, -30.f * FMath::Min(Boss->Seated(), Partner->Seated())), Mid = (A + B) * .5f + FVector(0, 0, 45) + Low;
	// Dir: wohin die gezeigte Figur schaut. Side: immer dieselbe Seite der Achse, sonst springen die Blicke. Kopf rund 76 ueber der Mitte.
	const FVector Me = bLucian ? A : B, Dir = bLucian ? Way : -Way, Side = Across, Head = (bLucian ? Boss : Partner)->HeadPoint(); const ACallowayFighter* Who = bLucian ? Boss : Partner; const float Ease = T * T * (3.f - 2.f * T);
	FVector Eye, On; float Fov = 34.f, Blende = 2.4f;
	// Im Zimmer steht die Kamera naeher, sonst waere sie hinter der Wand, und ueber dem Tisch statt darunter
	const bool bTable = bInRoom && Room && Room->Art < 2 && (!bStay || bSeated); const int32 Take = bChoosing || bReact ? static_cast<int32>(Sz::Nah) : Cut;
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
	case Sz::Schulter1: On = Head - FVector(0, 0, 8); Eye = Head + Dir * (268.f - 7.f * Ease) + Side * 62.f + FVector(0, 0, 9); Fov = 28.f; Blende = 2.f; break;
	case Sz::Gross: On = Head - FVector(0, 0, 4); Eye = Head + Dir * (172.f - 5.f * Ease) + Side * 48.f + FVector(0, 0, 1); Fov = 25.f; Blende = 1.8f; break;
	case Sz::Tief: On = Head - FVector(0, 0, 22.f - 8.f * Ease); Eye = Me + Dir * (152.f - 14.f * Ease) + Side * 58.f + FVector(0, 0, -42.f + 8.f * Ease); Fov = 44.f; Blende = 2.8f; break;
	case Sz::Haende:
	{	// Erst die Haende mit Hut und Waffe, dann hinauf zum Gesicht
		const float Up = FMath::Clamp((T - .45f) / .4f, 0.f, 1.f), Rise = Up * Up * (3.f - 2.f * Up); const FVector HeadB = Boss->HeadPoint() - FVector(0, 0, 3);
		On = FMath::Lerp(A + Way * 22.f + FVector(0, 0, 22), HeadB, Rise); Eye = A + Way * 140.f + Side * (72.f - 12.f * T) + FVector(0, 0, 26.f + 34.f * Rise); Fov = 36.f; Blende = 2.f; Who = Boss; break;
	}
	default: On = Head - FVector(0, 0, 9); Eye = Head + Dir * (164.f - 5.f * Ease) + Side * 52.f + FVector(0, 0, 2); Fov = 33.f; Blende = 2.2f; break;
	}
	// Die Kamera atmet ein wenig, wie von Hand gefuehrt
	const float Now = GetWorld()->GetTimeSeconds(); Eye += FVector(FMath::Sin(Now * .71f) + .4f * FMath::Sin(Now * 1.9f), FMath::Sin(Now * .53f + 2.f), .7f * FMath::Sin(Now * .97f + 1.f) + .3f * FMath::Sin(Now * 2.3f)) * (Fov < 30.f ? .45f : .9f);
	Shot(Eye, On, Fov, Who); Focus(Film->GetActorLocation(), (Take == Sz::Totale || Take == Sz::Paar1) ? Mid : On, Blende);
}
void ACallowayMode::FrameRow(int32 Take, bool bLucian, float T)
{
	namespace Sz = calloway::szene; const FVector A = Boss->HeadPoint(), B = Partner->HeadPoint(), Mid = (A + B) * .5f, Front = Boss->GetActorForwardVector(), Over = (B - A).GetSafeNormal2D(), Up = FVector::UpVector; // Over: von Lucian zum anderen
	const float Ease = T * T * (3.f - 2.f * T); const ACallowayFighter* Who = bLucian ? Boss : Partner; const FVector Head = bLucian ? A : B, Cross = bLucian ? Over : -Over; FVector Eye, On; float Fov = 40.f, Blende = 2.6f;
	// Zwischen den Reihen ist nur gut ein Meter Platz, und die Lehnen davor reichen bis zur Brust: Alle nahen Bilder kommen aus dieser Luecke und von knapp ueber den Lehnen
	const FVector NearEye = Head + Front * (90.f - 4.f * Ease) + Cross * 56.f + Up * 5.f;
	switch (Take)
	{
	case Sz::Totale: On = Mid + Front * 900.f + Up * 22.f; Eye = Mid - Front * (238.f - 34.f * Ease) - Over * (26.f - 18.f * Ease) + Up * (54.f - 6.f * Ease); Fov = 52.f; Blende = 8.f; break; // ueber beide Koepfe auf die Buehne
	case Sz::Paar1: On = Mid - Up * 17.f; Eye = Mid + Front * (192.f - 14.f * Ease) + Up * 40.f; Fov = 44.f; Blende = 4.f; break;
	case Sz::Haende:
	{	// Erst die Waffe, dann hinauf zum Gesicht
		const float Raw = FMath::Clamp((T - .5f) / .32f, 0.f, 1.f), Rise = Raw * Raw * (3.f - 2.f * Raw); Who = Boss; const FVector G = Boss->GunPoint();
		On = FMath::Lerp(G, A - Up * 7.f, Rise); Eye = FMath::Lerp(G + Front * 66.f + Over * 26.f + Up * 38.f, A + Front * 88.f + Over * 52.f + Up * 5.f, Rise); break;
	}
	case Sz::Gross: On = Head - Up * 3.f; Eye = NearEye; Fov = 32.f; Blende = 2.f; break;
	case Sz::Schulter1: On = Head - Up * 8.f + Cross * 9.f; Eye = Head + Front * (104.f - 5.f * Ease) + Cross * 72.f + Up * 9.f; Fov = 44.f; Blende = 3.f; break;
	default: On = Head - Up * 8.f; Eye = NearEye; break;
	}
	const float Now = GetWorld()->GetTimeSeconds(); Eye += FVector(FMath::Sin(Now * .71f), FMath::Sin(Now * .53f + 2.f), .7f * FMath::Sin(Now * .97f + 1.f)) * .5f;
	Shot(Eye, On, Fov, Who); Focus(Film->GetActorLocation(), Take == Sz::Totale ? Mid + Front * 500.f : On, Blende);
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
void ACallowayMode::FreeCall()
{
	if (bCallFree || !OnPhoneCall() || Sits()) return;
	bCallFree = true; FilmLight(false); Boss->Stage(false, false); if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) { PC->SetControlRotation(FRotator(-8, Boss->GetActorRotation().Yaw, 0)); PC->SetViewTargetWithBlend(View(), .45f); }
}
void ACallowayMode::NextLine()
{
	if (Reel) { SkipReel(false); return; }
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
	PlayCues(true); DropThirds(); StageScene(false); Cues.clear(); Boss->LetGo(); // was er bekommen hat, steckt er ein
	const bool bWasLoose = bLoose, bPlace = bThenPlace; bLoose = bThenPlace = bChoosing = false; Lines.clear();
	SetUi(bPlace ? ECallowayUi::Place : ECallowayUi::Play); if (!bWasLoose) Game().OnTalkDone(Chosen);
	if (bPlace && Widget.IsValid()) Widget->Refresh();
	if (bStay || Sits()) SyncStep(); // gleich weiter im Zimmer, ohne einen Schnitt auf die Strasse
}
void ACallowayMode::Speak(const std::vector<calloway::FLine>& In, bool bOnPhone)
{
	if (In.empty()) return;
	if (RingPlayer) { RingPlayer->Stop(); RingPlayer = nullptr; }
	bLoose = true; bCall = bOnPhone; bChoosing = false; Chosen = -1; LineIndex = 0; Lines = In;
	Boss->GetCharacterMovement()->StopMovementImmediately(); bCallFree = bOnPhone && bDriving; if (bDriving && !bOnPhone) Car->Drive(0, 0, true);
	SetUi(ECallowayUi::Talk); StageScene(true); BeginLine();
}
void ACallowayMode::Mutter(const calloway::FLine& L)
{
	if (Ui == ECallowayUi::Talk) return;
	Say(UStr(L.Who) + TEXT(":\n") + UStr(L.Text), 4.f);
	if (VoicePlayer) VoicePlayer->Stop();
	float Long = 1.2f + .055f * static_cast<float>(L.Text.size());
	if (USoundBase* V = UCallowayInstance::Voice(L.Voice)) { VoicePlayer = UGameplayStatics::SpawnSound2D(this, V, UCallowayInstance::Options().VoiceLevel()); Long = V->GetDuration(); }
	Voiced(L, Long);
}
FString ACallowayMode::Speaker() const { return Ui == ECallowayUi::Talk && !bChoosing && !Lines.empty() ? (Lines[static_cast<size_t>(LineIndex)].Who == "Erz\303\244hler" ? FString(TEXT("Lucian")) : UStr(Lines[static_cast<size_t>(LineIndex)].Who)) : Ui == ECallowayUi::Play && GetWorld()->GetTimeSeconds() < ChatUntil ? ChatWho : FString(); }
FString ACallowayMode::Subtitle() const { return Ui == ECallowayUi::Talk && !bChoosing && !Lines.empty() ? UStr(Lines[static_cast<size_t>(LineIndex)].Text) : Ui == ECallowayUi::Play && GetWorld()->GetTimeSeconds() < ChatUntil ? ChatText : FString(); }

// ---------------------------------------------------------------- Missionen
float ACallowayMode::TargetMeters() const { const int32 L = Game().MissionLocation(); return L < 0 || !Boss ? -1.f : FVector::Dist2D(Boss->GetActorLocation(), GoalPoint(L)) / 100.f; }
/** Wo der laufende Schritt stattfindet, zum Beispiel am Grab und nicht vorn am Friedhofstor. */
FVector ACallowayMode::GoalPoint(int32 L) const { if (FVector Bar; MaraTalks() && L == Game().MissionLocation() && MaraBar(Bar, true)) return Bar; return ACallowayCity::StepPoint(L, Game().Step().Kind); }
/** Bezirk, in dem er gerade ist, -1 draussen auf dem Land, der Autobahn oder dem Wasser. */
int32 ACallowayMode::BossDistrict() const { if (!Boss) return -1; const FVector P = View()->GetActorLocation(); return calloway::netz::Bezirk({static_cast<float>(P.X) / 100.f, static_cast<float>(P.Y) / 100.f}); }
void ACallowayMode::Say(const FString& Text, float Seconds) { ToastText = Text; ToastUntil = GetWorld()->GetTimeSeconds() + Seconds; }
AActor* ACallowayMode::View() const { return bDriving ? static_cast<AActor*>(Car.Get()) : static_cast<AActor*>(Boss.Get()); }
FString ACallowayMode::Hint() const
{
	if (Ui != ECallowayUi::Play || !Boss) return FString();
	const FCallowayOptions& O = UCallowayInstance::Options(); const auto Tag = [&O](ECallowayKey A, const TCHAR* Text) { return TEXT("[") + O.KeyName(A) + TEXT("] ") + Text; }; using EK = ECallowayKey;
	if (bTest) return FString::Printf(TEXT("Probefahrt, noch %d Sekunden.  "), FMath::CeilToInt32(TestLeft())) + Tag(EK::Car, TEXT("Beenden"));
	if (ArrestStep > 0) return TEXT("Du bist festgenommen.");
	if (Game().Held() > .05f) return TEXT("Sie nehmen dich fest! Lauf weg oder bleib stehen.");
	if (const FString Scene = SceneHint(); !Scene.IsEmpty()) return Scene;
	if (bStay) return RoomHint();
	if (bCover) return Tag(EK::Cover, TEXT("Deckung verlassen.  ")) + Tag(EK::Aim, TEXT("Hochkommen und zielen"));
	if (const FString Theft = TheftHint(); !Theft.IsEmpty()) return Theft;
	if (Dialing()) return TEXT("Es klingelt bei ") + Caller() + TEXT(".");
	if (Dials()) return Tag(EK::Interact, TEXT("")) + Caller() + TEXT(" anrufen");
	if (bSwims) return WaterHint();
	if (bDriving && Car->bAfloat) return Tag(EK::Car, TEXT("Raus hier!"));
	if (Waits()) return bWaitOut ? WaitName + TEXT(" steigt aus.") : TEXT("Warte auf ") + WaitName + TEXT(".");
	if (CanTalk()) return Tag(EK::Interact, TEXT("Mit ")) + Partner->DisplayName + TEXT(" sprechen");
	if (Ringing()) return Tag(EK::Interact, TEXT("Anruf annehmen"));
	if (bTalksBeside) return FString();
	if (Sits()) return Game().Step().Kind == calloway::EStep::Sit ? SitHint(true) : FString();
	if (CanRest()) return SitHint(false);
	if (Teller && !bDriving && FVector::Dist2D(Teller->GetActorLocation(), Boss->GetActorLocation()) < 420.0) return Tag(EK::Interact, TEXT("Mit ")) + Teller->DisplayName + TEXT(" sprechen");
	if (bHouseSeat) return HouseHint();
	if (const FString Shelf = ShopHint(); !Shelf.IsEmpty()) return Shelf;
	if (const FString Thing = HouseHint(); !Thing.IsEmpty()) return Thing;
	if (TillHere() <= 0 && CanVisit()) return Tag(EK::Interact, TEXT("Hinein in den Blauen Reiher"));
	if (const int32 Near = CarAtHand(); Near >= 0) return Tag(EK::Interact, TEXT("")) + UStr(calloway::Goods()[static_cast<size_t>(ShowGoods[Near])].Name) + TEXT(" ansehen");
	if (SpotShop >= 0) return Tag(EK::Interact, TEXT("")) + UStr(calloway::Shops()[static_cast<size_t>(SpotShop)].Name);
	if (SpotHideout >= 0) return Tag(EK::Interact, TEXT("Versteck: ")) + UStr(calloway::Hideouts()[static_cast<size_t>(SpotHideout)].Name);
	if (SpotEstate >= 0) return Tag(EK::Interact, TEXT("")) + UStr(calloway::Estates()[static_cast<size_t>(SpotEstate)].Name);
	const calloway::EStep K = Game().Step().Kind; const float D = TargetMeters(); if (const int32 Till = TillHere(); Till > 0) return Tag(EK::Interact, TEXT("Einnahmen abholen: ")) + FString::Printf(TEXT("%d Mark"), Till);
	if (const ACallowayFighter* Who = Chatter(); Who && !CanEnterCar()) return Tag(EK::Interact, TEXT("Ansprechen"));
	const FString Way = FarShown < 0 ? FString() : bDriving ? TurnText() : FarShown == 0 ? FString(TEXT("Gleich da.")) : TEXT("Noch etwa ") + FarText() + TEXT(". Die Pfeile zeigen den Weg.");
	if (bWaypoint) return Way;
	switch (K)
	{
	case calloway::EStep::Enter: if (D < 24.f) return bDriving ? Tag(EK::Car, TEXT("Aussteigen")) : TEXT("Geh durch die Tür."); break;
	case calloway::EStep::Free: if (CanStealCar()) return Tag(EK::Car, CarToSteal() ? TEXT("Wagen nehmen") : TEXT("Wagen knacken")); return Tag(EK::Phone, Game().Resting() ? TEXT("Gerade ist Ruhe. Mach, wozu du Lust hast. Am Telefon geht die Geschichte sofort weiter.") : TEXT("Telefon: Such dir einen Auftrag aus oder fahr einfach herum."));
	case calloway::EStep::Chase: return bDriving ? FString(StepActive() ? TEXT("Du bist dran. Bleib so nah!") : TEXT("Näher ran!")) : Tag(EK::Car, TEXT("Steig ein und fahr hinterher!"));
	default: break;
	}
	if (bDriving && D >= 0.f && D < 12.f && K != calloway::EStep::Goto && K != calloway::EStep::Race && K != calloway::EStep::Ride) return Tag(EK::Car, TEXT("Aussteigen"));
	if (D > 60.f) return Way + (bDriving ? FString() : TEXT("  ") + (CanStealCar() ? Tag(EK::Car, CarToSteal() ? TEXT("Wagen nehmen") : TEXT("Wagen knacken")) : CanEnterCar() ? Tag(EK::Car, TEXT("Einsteigen")) : D > 150.f ? Tag(EK::CallCar, TEXT("Wagen rufen")) : Tag(EK::Run, TEXT("Sprinten"))));
	return CanStealCar() ? Tag(EK::Car, CarToSteal() ? TEXT("Wagen nehmen") : TEXT("Wagen knacken")) : CanEnterCar() ? Tag(EK::Car, TEXT("Einsteigen")) : FString();
}

// ---------------------------------------------------------------- Wagen
ACallowayCar* ACallowayMode::CarToSteal() const
{
	if (bDriving || !Boss || Boss->bDown || bFadeOut) return nullptr;
	ACallowayCar* Best = nullptr; double Far = 430.0;
	for (const TArray<TObjectPtr<ACallowayCar>>* List : {&Traffic, &Parked}) for (ACallowayCar* C : *List) if (C && !C->IsPolice() && !C->bAfloat && FMath::Abs(C->Speed) < 160.f) { const double D = FVector::Dist2D(C->GetActorLocation(), Boss->GetActorLocation()); if (D < Far) { Far = D; Best = C; } }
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
	Traffic.Remove(&C); Parked.Remove(&C); if (OwnCar) DropStolen(); ACallowayFighter* Robbed = nullptr;
	const FVector At = C.GetActorLocation(), R = C.GetActorRightVector();
	if (ACallowayFighter* X = C.Seated().IsEmpty() ? PullOut(C) : nullptr) { X->KnockDown(-R); SendOff(*X); Robbed = X; } // steigt gerade selbst aus
	if (!C.Seated().IsEmpty())
	{
		// Die Fahrerin oder der Fahrer landet auf der Strasse, rappelt sich auf und rennt weg
		ACallowayFighter* W = PullOut(C); const bool bLimp = C.IsOut(); if (!W) W = SpawnFighter(At - R * 185.f - C.GetActorForwardVector() * 20.f);
		if (W->DisplayName.IsEmpty()) W->Setup(ECallowayRole::Civilian, {100.f, 0.f, 1.f}, FLinearColor(.03f, .03f, .035f), false, C.Seated().StartsWith(TEXT("Frau")), C.Seated()); W->bWalks = true; W->SetActorRotation((-R).Rotation()); W->KnockDown(-R); if (bLimp) W->LieFor(FMath::Max(4.f, C.OutFor())); else Shout(*W, calloway::ERuf::Klau, true); 
		AddWalker(W); Robbed = W;
		PanicUntil = FMath::Max(PanicUntil, static_cast<float>(GetWorld()->GetTimeSeconds()) + 3.f);
	}
	C.Seat(TEXT("")); C.TakeOver(); const calloway::FCarType& Mine = Game().CarType(); C.Tune(Mine.TopKmh / .036f, Mine.Accel, Mine.Turn);
	OwnCar = Car; Car = &C; if (C.Lock.Braucht()) return; // abgeschlossen: Es faellt erst auf, wenn er am Schloss arbeitet, siehe UpdateTheft
	if (!C.bReported) { C.bReported = true; Crime(calloway::ECrime::Diebstahl, At, false, Robbed); } Mund.Melde(calloway::EAnlass::Geklaut, GetWorld()->GetTimeSeconds(), 3., 9.);
}
void ACallowayMode::DropStolen()
{
	if (!OwnCar) return;
	if (bTest) { bTest = false; if (Car) Car->Destroy(); } // Probewagen gehen zurueck zum Haendler
	else if (Car) { Car->Halt(); Car->Drive(0, 0, true); Parked.Add(Car); }
	Car = OwnCar; OwnCar = nullptr;
}
/** Die feste Figur am Steuer ist nur Ersatz, solange die bewegliche fehlt. */
void ACallowayMode::SeatDriver() { if (Car) Car->Seat(bDriving && !(Boss && Boss->HasFigure() && Car->Cabin()) ? TEXT("Lucian") : TEXT("")); }
bool ACallowayMode::CanEnterCar() const { return !bDriving && Car && Boss && !CarComes() && !Car->bAfloat && !bSwims && !Boss->bDown && !Boss->IsRiding() && !Boss->IsBoarding() && FVector::Dist2D(Car->GetActorLocation(), Boss->GetActorLocation()) < 480.f; }
void ACallowayMode::ClearSlot(const FVector& At)
{
	const auto Sweep = [this, &At](TArray<TObjectPtr<ACallowayCar>>& From, double Near) { for (int32 I = From.Num() - 1; I >= 0; --I) if (!From[I] || (From[I] != Car && From[I] != OwnCar && FVector::Dist2D(From[I]->GetActorLocation(), At) < Near)) { if (From[I]) From[I]->Destroy(); From.RemoveAt(I); } };
	Sweep(Traffic, 900.0); Sweep(Parked, 560.0);
	for (int32 Try = 0; Try < 4; ++Try) { FTransform Gone; int32 Form = 0, Number = 0; FLinearColor Color; if (!City || !City->TakeParked(At, Gone, Form, Color, Number)) break; } // reicht 4 m weit
	const FVector Ahead = ACallowayCity::Parking(At).GetRotation().Rotator().Vector() * 260.0;
	for (const double Side : {-1.0, 1.0}) { FTransform Gone; int32 Form = 0, Number = 0; FLinearColor Color; if (City) City->TakeParked(At + Ahead * Side, Gone, Form, Color, Number); } // Wagen sind gut 5 m lang
}
void ACallowayMode::CallCar()
{
	if (!Car) return;
	if (bSwims) { Say(TEXT("Erst an Land."), 1.5f); return; }
	if (bDriving) { Unstick(); return; }
	EndFetch(); DropStolen(); // gerufen wird immer der eigene Wagen
	FTransform T = ACallowayCity::Parking(Boss->GetActorLocation()); ClearSlot(T.GetLocation()); T.AddToTranslation(FVector(0, 0, 75));
	Car->bAfloat = false; Car->Halt(); Car->Repair(); Car->Drive(0, 0, true); Car->SetActorTransform(T);
	if (Ui != ECallowayUi::Menu) Blip(TEXT("Wagen"));
}
/** Haengt der Wagen irgendwo fest, steht er danach wieder auf der naechsten Strasse. */
void ACallowayMode::Unstick()
{
	if (!bDriving || !Car || Car->bAfloat || FMath::Abs(Car->Speed) > 250.f) return;
	if (Car->Free()) { Say(TEXT("Wieder frei."), 1.2f); return; }
	FTransform T = ACallowayCity::Parking(Car->GetActorLocation()); ClearSlot(T.GetLocation()); T.AddToTranslation(FVector(0, 0, 75)); Car->Halt(); Car->SetActorTransform(T); Say(TEXT("Zurück auf der Straße."), 1.5f);
}
void ACallowayMode::PlaceTeam(const FVector& At, float Yaw)
{
	const FRotator R(0, Yaw, 0); Trail.Reset();
	for (int32 I = 0; I < Guards.Num(); ++I) if (Guards[I]) { Guards[I]->Ride(nullptr); Guards[I]->TeleportTo(ACallowayCity::Beside(GetWorld(), At, At - R.Vector() * (170.f + 120.f * (I / 2)) + FRotationMatrix(R).GetUnitAxis(EAxis::Y) * (I % 2 ? 150.f : -150.f)), R); }
}
/** Der Platz neben dem Fahrer ist sichtbar besetzt: erst wer mitfaehrt, sonst ein Leibwaechter. Alle anderen fahren unsichtbar mit. */
void ACallowayMode::SeatNext(ACallowayFighter& Who)
{
	bool bFree = Car->Cabin() && Who.HasFigure();
	for (ACallowayFighter* G : Guards) if (G && G != &Who && G->RideStage() == ECallowayRide::Sits) { if (&Who == Rider) G->Ride(nullptr), G->Ride(Car); else bFree = false; }
	if (Rider && Rider != &Who && Rider->RideStage() == ECallowayRide::Sits) bFree = false;
	if (FrontSeat.IsValid() && FrontSeat.Get() != &Who && FrontSeat->RideStage() != ECallowayRide::None) bFree = false; // dort steigt gerade jemand ein oder aus
	if (bFree) { FrontSeat = &Who; FrontCar = Car; Who.SitInCar(Car->Cabin(), Car->Place(false)); } else Who.Ride(Car);
}
void ACallowayMode::GetIn(bool bAtOnce)
{
	bBoards = false; bDriving = true; Car->Lock.bZu = false; if (bAtOnce || bPhotos) { Car->Lock.bAus = false; Car->Started(); } SeatDriver();
	if (Boss->RideStage() != ECallowayRide::Sits) { if (Car->Cabin()) Boss->SitInCar(Car->Cabin(), Car->Place(true)); else Boss->Ride(Car); Blip(TEXT("Wagentuer")); }
	Car->SwingDoor(0.f); DoorWas = 0.f;
	if (bAtOnce || bPhotos)
	{
		if (Rider && !bStay && !Rider->IsRiding() && FVector::Dist2D(Rider->GetActorLocation(), Car->GetActorLocation()) < 900.0) SeatNext(*Rider);
		for (ACallowayFighter* G : Guards) if (G && G != Partner && !G->IsRiding()) SeatNext(*G);
	}
	else WaitForTeam(8.f); // sie laufen zu ihren Tueren, siehe UpdateRiders
	Blip(TEXT("Wagen"));
}
/** Dort aussteigen, wo wirklich Platz ist: links, rechts, hinten, vorn. */
void ACallowayMode::StepBeside()
{
	const FVector C = Car->GetActorLocation(), F = Car->GetActorForwardVector(), R = Car->GetActorRightVector(); const FRotator Yaw(0, Car->GetActorRotation().Yaw, 0);
	bBoards = false; Boss->Ride(nullptr); Car->SwingDoor(0.f); DoorWas = 0.f;
	bool bOut = false; for (const FVector& Way : {R * -190.f, R * 190.f, F * -420.f, F * 420.f, R * -300.f, R * 300.f, F * -520.f + R * 200.f, F * 520.f - R * 200.f}) if (Boss->TeleportTo(C + FVector(0, 0, 37) + Way, Yaw)) { bOut = true; break; }
	if (!bOut) SetOnStreet(C);
}
void ACallowayMode::OutOfCar()
{
	if (bDriving) { EnterOrLeaveCar(); return; }
	if (!Boss || !Boss->IsBoarding()) return;
	bBoards = false; if (Boss->RideStage() == ECallowayRide::Walk) Boss->LeaveCar(); else StepBeside();
}
void ACallowayMode::EnterOrLeaveCar(bool bAtOnce)
{
	if (!Car || !Boss || Boss->bDown || bSwims) return;
	if (bDriving && Car->bAfloat) { BailOut(); return; }
	if (bBlacked && !bAtOnce) return;
	if (Boss->IsBoarding()) { if (Boss->RideStage() == ECallowayRide::Walk) { Boss->LeaveCar(); bBoards = false; } else if (Car->Lock.bZu && Boss->RideStage() == ECallowayRide::In) { Boss->LeaveCar(); bBoards = false; Car->Lock.Abbruch(); } return; } // noch auf dem Weg zur Tuer: doch nicht
	const float Pace = InCombat() || Game().Heat > 0.f ? 1.2f : 2.1f; // unter Druck geht es schneller
	if (bDriving)
	{
		bDriving = false; SeatDriver(); Car->Drive(0, 0, true); Car->Halt(); const FRotator Yaw(0, Car->GetActorRotation().Yaw, 0);
		if (!bAtOnce && Boss->RideStage() == ECallowayRide::Sits && Car->DoorFree()) { Boss->LeaveCar(Pace); if (!bPhotos) Trail.Reset(); else PlaceTeam(Car->GetActorLocation() + FVector(0, 0, 37) - Car->GetActorRightVector() * 200.f - Car->GetActorForwardVector() * 60.f, Yaw.Yaw); }
		else { Blip(TEXT("Wagentuer")); StepBeside(); Trail.Reset(); if (bAtOnce) { for (ACallowayFighter* X : {Rider.Get(), Goes.Get()}) if (X && X->IsRiding()) PutBeside(*X); PlaceTeam(Boss->GetActorLocation(), Yaw.Yaw); } }
	}
	else
	{
		if (CanStealCar())
		{
			ACallowayCar* Prey = CarToSteal(); FTransform T; int32 Look = 0, Plate = 0; FLinearColor Color;
			if (!Prey && City->TakeParked(Boss->GetActorLocation(), T, Look, Color, Plate)) { Prey = ACallowayCar::Make(GetWorld()); if (Prey) { Prey->Paint(Color, false, Look); Prey->Plate(Plate); Prey->SetActorTransform(T); Prey->Lock.bZu = Prey->Lock.bAus = true; } }
			if (Prey) StealCar(*Prey);
		}
		if (!CanEnterCar()) { if (FVector::Dist2D(Car->GetActorLocation(), Boss->GetActorLocation()) > 480.f || CarComes()) SendForCar(); return; }
		// Erst wenn er sitzt, wechselt die Kamera nach draussen, siehe UpdateBoarding
		if (!bAtOnce && Boss->HasFigure() && Car->Cabin() && Car->DoorFree()) { Car->Drive(0, 0, true); Car->Halt(); bBoards = true; Boss->EnterCar(Car->Cabin(), Car->Place(true), Pace); return; }
		GetIn(bAtOnce);
	}
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) { PC->SetControlRotation(FRotator(-8, Car->GetActorRotation().Yaw, 0)); if (Ui == ECallowayUi::Play || Ui == ECallowayUi::Phone) PC->SetViewTargetWithBlend(View(), .35f); }
}
/** Tuer, Geraeusche und der Moment, in dem er sitzt. */
void ACallowayMode::UpdateBoarding()
{
	if (!Car) return; UpdateTheft();
	const ECallowayRide Stage = Boss->RideStage(); const float Open = Boss->DoorOpen();
	if (Open > 0.f || DoorWas > 0.f) Car->SwingDoor(Open);
	if ((Open > .04f) != (DoorWas > .04f)) UCallowayInstance::SoundAt(this, TEXT("Wagentuer"), Boss->GetActorLocation(), Open > .04f ? .5f : .9f, 3000.f, Open > .04f ? 1.25f : 1.f);
	DoorWas = Open; if (!bBoards) return;
	if (Boss->bDown && Stage == ECallowayRide::Walk) Boss->LeaveCar();
	else if (Stage == ECallowayRide::Sits)
	{
		GetIn(false); APlayerController* PC = GetWorld()->GetFirstPlayerController(); if (!PC) return;
		PC->SetControlRotation(FRotator(-8, Car->GetActorRotation().Yaw, 0)); if (Ui == ECallowayUi::Play || Ui == ECallowayUi::Phone || bCall) PC->SetViewTargetWithBlend(View(), .7f);
	}
	else if (Stage == ECallowayRide::None) bBoards = false;
}
void ACallowayMode::SpawnRunner()
{
	// Der Fluchtwagen startet nah, aber ausser Sicht, am liebsten vor ihm.
	const bool bOwn = !Runner && EventCar; if (bOwn) { Runner = EventCar; EventCar = nullptr; } // derselbe Wagen, in den sie eben eingestiegen sind
	const FVector F = bOwn ? Runner->GetActorForwardVector() : View()->GetActorForwardVector(), Ahead = bOwn ? Runner->GetActorLocation() : Boss->GetActorLocation() + F * 2500.f; float Along = 0.f; calloway::fluss::FFahrt Where = calloway::fluss::Nahe({static_cast<float>(Ahead.X * .01), static_cast<float>(Ahead.Y * .01)}, {static_cast<float>(F.X), static_cast<float>(F.Y)}, Along, 600.f);
	if (!bOwn && !bPhotos) UnseenRoad(Where, Along); // kommt um die Ecke gerast, statt aus der Luft zu erscheinen
	if (!Where.Da()) return;
	if (!Runner)
	{
		Runner = ACallowayCar::Make(GetWorld()); if (!Runner) return;
		// Transporter fliehen im blau-weissen Geldtransporter, alle anderen in Rot.
		const auto Is = [](const std::string& T) { return T.find("ransporter") != std::string::npos || T.find("ieferwagen") != std::string::npos; }; const bool bVan = Is(Game().Mission().Title) || Is(Game().Step().Goal);
		Runner->Paint(bVan ? FLinearColor(.010f, .030f, .13f) : FLinearColor(.25f, .006f, .01f), false, bVan ? 5 : 0);
	}
	if (ACallowayFighter* Old = PullOut(*Runner)) Old->Destroy();
	Runner->WakeUp(); Runner->bSpared = true; Runner->Seat(TEXT("Mann3")); Runner->StartRoaming(Where, Along, 1350.f);
}

/** Eine Strasse in der Naehe, die er gerade nicht sieht, Fahrtrichtung zu ihm hin. Findet sich keine, bleibt alles, wie es war. */
void ACallowayMode::UnseenRoad(calloway::fluss::FFahrt& Where, float& Along) const
{
	namespace N = calloway::fluss; const FVector B = View()->GetActorLocation(), F = View()->GetActorForwardVector(); double Best = 1e9;
	for (int32 I = 0; I < 26; ++I)
	{
		const float A = FMath::FRandRange(0.f, 2.f * UE_PI), R = FMath::FRandRange(4200.f, 11000.f); const FVector P = B + FVector(FMath::Cos(A) * R, FMath::Sin(A) * R, 0.), Hin = (B - P).GetSafeNormal2D();
		float Ab = 0.f; const N::FFahrt X = N::Nahe({static_cast<float>(P.X * .01), static_cast<float>(P.Y * .01)}, {static_cast<float>(Hin.X), static_cast<float>(Hin.Y)}, Ab, 60.f); if (!X.Da() || N::Sackgasse(X)) continue;
		const std::vector<calloway::FPoint> Lane = N::Spurweg(X, Ab); if (Lane.empty()) continue;
		const FVector At(Lane[0].X * 100., Lane[0].Y * 100., 100.); const double Far = FVector::Dist2D(At, B); if (Far < 3500. || Far > 13000. || InSight(At)) continue;
		const double Score = FMath::Abs(Far - 5500.) + (FVector::DotProduct(At - B, F) < 0. ? 2500. : 0.); if (Score >= Best) continue;
		bool bClear = true; EachCar([&](const ACallowayCar& O) { if (&O != Runner && FVector::Dist2D(O.GetActorLocation(), At) < 900.) bClear = false; }); if (!bClear) continue;
		Best = Score; Where = X; Along = Ab;
	}
}
void ACallowayMode::ClearStep()
{
	LeaveScene();
	if (Partner) for (const FMourner& M : Mourners) if (M.Who.Get() == Partner) { Partner->CutScene(); Partner = nullptr; bPartnerIsGuard = false; break; } // wer zur Beerdigung gehoert, bleibt am Grab stehen
	if (Partner)
	{
		// Wer im naechsten Schritt wieder dabei ist, bleibt. Alle anderen gehen ihrer Wege, statt sich in Luft aufzuloesen.
		const calloway::FGame& G = Game(); const calloway::EStep K = G.Step().Kind; const FString& Name = Partner->DisplayName; const bool bSame = UStr(G.Step().Who) == Name;
		if (Ui != ECallowayUi::Menu && ((K == calloway::EStep::Talk && bSame && !bStay) || (G.Inside() && UStr(G.RoomPerson()) == Name) || (K == calloway::EStep::Sit && !G.Inside()))) {}
		else
		{
			if (bStay && !bVisit && Ui != ECallowayUi::Menu) HostStays();
			else if (bPartnerIsGuard) { if (bDriving) WaitForTeam(8.f); }
			else if (bStay || Ui == ECallowayUi::Menu) Partner->Destroy();
			else { ACallowayFighter* Old = Rider; Rider = Partner; Rider->CutScene(); if (K != calloway::EStep::Ride || !bSame) { DropRider(); Rider = Old; } else if (Old) Old->Destroy(); }
			Partner = nullptr; bPartnerIsGuard = false;
		}
	}
	if (Runner)
	{
		// Eingeholt: Er haelt am Rand, wenn dort noch etwas zu holen oder zu reden ist, sonst faehrt er im Verkehr davon. Weg ist er erst weit weg und ausser Sicht.
		const calloway::EStep K = Game().Step().Kind; if (Ui == ECallowayUi::Menu) Runner->Destroy(); else { Runner->Cruise = 900.f; if (K == calloway::EStep::Fight || K == calloway::EStep::Collect || K == calloway::EStep::Talk) Runner->PullOver(); Traffic.Add(Runner); }
		Runner = nullptr;
	}
	if (RingPlayer) { RingPlayer->Stop(); RingPlayer = nullptr; }
}
void ACallowayMode::SyncStep()
{
	calloway::FGame& G = Game();
	const FString Key = FString::Printf(TEXT("%d/%d/%d/%d/%d/%d/%d"), G.Active, G.MissionIndex, G.StepIndex, G.SideJobs, static_cast<int32>(G.Done.size()), G.Events, G.Resting() ? 1 : 0);
	if (LastKey == Key || CutTo() || RoomWaits(Key) || ReelWaits()) return; // spielt es draussen weiter, geht er erst hinaus
	if (G.Step().Kind != calloway::EStep::Sit && G.Step().Kind != calloway::EStep::Call) LeaveBench(); // klingelt es auf der Bank, bleibt er sitzen
	LastKey = Key; if (G.StepIndex == 0 && G.CanRestart() && !MissionFrom.Find(MissionKey())) MissionFrom.Add(MissionKey(), bStay ? BossBack.GetLocation() : View()->GetActorLocation());
	if (G.PoliceOn()) bWaypoint = bWaypoint && G.Active == -1; else bWaypoint = false;
	ClearStep(); Save(); NextSpawn = GetWorld()->GetTimeSeconds() + .6f; NextNavi = 0.f;
	if (City) City->ShowGraves(G.StoryDone() || G.MissionIndex >= 2, !G.InPast()); UpdateFuneral(0.f);
	const calloway::FStep& S = G.Step(); const int32 L = G.MissionLocation();
	const FVector P = L < 0 ? Boss->GetActorLocation() : GoalPoint(L);
	if (Beam) { Beam->SetActorHiddenInGame(L < 0 || S.Kind == calloway::EStep::Call || S.Kind == calloway::EStep::Free || S.Kind == calloway::EStep::Chase || S.Kind == calloway::EStep::Watch || InStory()); const bool bWide = S.Kind == calloway::EStep::Goto || S.Kind == calloway::EStep::Race || S.Kind == calloway::EStep::Ride; Beam->SetActorScale3D(bWide ? FVector(4.6f, 4.6f, .7f) : FVector(1.5f, 1.5f, .6f)); Beam->SetActorLocation(P + FVector(0, 0, bWide ? 36 : 31)); }
	StartBeside(); if (Rings()) Loop(RingPlayer, TEXT("Klingeln"), .8f);
	if (Waiting && S.Kind == calloway::EStep::Talk && !Partner && !bStay && Waiting->DisplayName == UStr(S.Who)) { LoseBrolly(*Waiting); Partner = Waiting; Waiting = nullptr; } // wer schnell da ist, spricht ihn an, bevor der Satz ueber den Wind faellt: Der Schirm fliegt dann jetzt
	else if (Waiting) { Waiting->WalkPace = 150.f; AddWalker(Waiting); Waiting = nullptr; }
	if (S.Kind == calloway::EStep::Talk)
	{
		if (!Partner)
		{
			if (bStay) TakeHost(UStr(S.Who)); // wer schon im Zimmer ist, bleibt einfach da
			else if (FVector Bar; MaraTalks() && MaraBar(Bar))
			{	// Mara steht hinter ihrem Tresen, man geht zu ihr hinein
				const FString Mara = UStr(S.Who); if (!Keeper || Keeper->DisplayName != Mara) for (int32 I = 0; I < Shopmen.Num(); ++I) if (Shopmen[I] && Shopmen[I]->DisplayName == Mara) { const int32 There = ShopmenAt[I]; RestKeeper(); BringKeeper(There); break; }
				if (Keeper && Keeper->DisplayName == Mara) { Partner = Keeper; Keeper = nullptr; Partner->bWalks = false; } else if (MaraWalk) { Partner = MaraWalk; MaraWalk = nullptr; Partner->bWalks = false; Partner->SetActorLocation(FVector(Bar.X, Bar.Y, Partner->GetActorLocation().Z)); } else Partner = SpawnNamed(Mara, Bar);
				bPartnerIsGuard = false; Partner->SetActorRotation((P - Bar).GetSafeNormal2D().Rotation());
			}
			else if (ACallowayFighter* There = Mourner(UStr(S.Who))) { Partner = There; bPartnerIsGuard = false; if (Beam) { const FVector Foot = There->GetActorLocation() + There->GetActorForwardVector() * 90.f; Beam->SetActorLocation(FVector(Foot.X, Foot.Y, Beam->GetActorLocation().Z)); } }
			else if (!TakeSubject(UStr(S.Who))) { Invite(UStr(S.Who), ACallowayCity::Off(P, FVector(0, 160, 0)), false); if (!Partner->IsRiding() && !Partner->IsBoarding()) Partner->SetActorRotation(ACallowayCity::Facing(P, -90.f)); }
		}
	}
	BringThings();
	if (S.Kind == calloway::EStep::Sit && !bStay && !G.Inside() && !Partner) if (const FString Friend = UStr(calloway::runde::Wartet(G)); !Friend.IsEmpty()) { Invite(Friend, ACallowayCity::Off(P, FVector(0, 160, 0))); if (Partner) Partner->SetActorRotation(ACallowayCity::Facing(P, -90.f)); } // "Setz dich zu Noor": dann ist sie auch da
	if (S.Kind == calloway::EStep::Ride) StartRide(); else if (Rider && !(S.Kind == calloway::EStep::Enter && UStr(G.RoomPerson()) == Rider->DisplayName))
	{
		// Wer ab dieser Mission zur Mannschaft gehoert oder gleich mit ihm redet, geht nicht weg
		bool bKeep = UStr(G.Mission().GuardName) == Rider->DisplayName || ((S.Kind == calloway::EStep::Call || S.Kind == calloway::EStep::Talk) && UStr(S.Who) == Rider->DisplayName) || calloway::runde::Begleitet(G, TCHAR_TO_UTF8(*Rider->DisplayName));
		for (const calloway::FGuard& X : G.Guards) bKeep = bKeep || (X.Active && UStr(X.Name) == Rider->DisplayName);
		if (!bKeep) DropRider();
	}
	SettleIn();
	if (S.Kind == calloway::EStep::Collect) LayLoot(P, S.Gang, S.Amount);
	PrepareWatch(); NewStep();
	if (S.Kind == calloway::EStep::Chase)
	{
		if (!bDriving && FVector::Dist2D(Car->GetActorLocation(), Boss->GetActorLocation()) > 2500.f) { if (InSight(ACallowayCity::Parking(Boss->GetActorLocation()).GetLocation()) && FadeAlpha < .85f) SendForCar(); else CallCar(); }
		SpawnRunner();
	}
	StartAside(); if (S.Kind == calloway::EStep::Film) { StartReel(); return; }
	if (Widget.IsValid()) Widget->Refresh();
	RoomNext();
}
ACallowayFighter* ACallowayMode::SpawnNamed(const FString& Name, const FVector& At)
{
	// Wer eben noch als Fussgaenger unterwegs war oder gerade aussteigt, soll nicht doppelt herumlaufen
	if (Goes && Goes->DisplayName == Name) { Goes->Destroy(); Goes = nullptr; }
	if (MaraWalk && MaraWalk->DisplayName == Name) { MaraWalk->Destroy(); MaraWalk = nullptr; }
	DropShopman(Name);
	for (int32 I = Walkers.Num() - 1; I >= 0; --I) if (Walkers[I] && Walkers[I]->DisplayName == Name) { Walkers[I]->Destroy(); DropWalker(I); }
	return SpawnLike(Name, At.Z > 20000.0 ? FVector(At.X, At.Y, 0) : At);
}
ACallowayFighter* ACallowayMode::SpawnLike(const FString& Name, const FVector& At)
{
	const FCallowayLook Look = CallowayLookOf(Name); ACallowayFighter* X = SpawnFighter(At); X->Setup(ECallowayRole::Civilian, {100.f, 0.f, 1.f}, Look.Suit, false, Look.bWoman, Name); return X;
}
void ACallowayMode::SyncGuards()
{
	const calloway::FGame& G = Game(); TArray<FString> Want;
	for (const calloway::FGuard& X : G.Guards) if (X.Active) Want.Add(UStr(X.Name));
	for (int32 I = Guards.Num() - 1; I >= 0; --I) if (!Guards[I] || !Want.Contains(Guards[I]->DisplayName)) { if (Guards[I] && Guards[I] == Partner) continue; ACallowayFighter* Gone = Guards[I]; Guards.RemoveAt(I); if (!Gone || IsGuest(Gone)) continue;
		if (Ui == ECallowayUi::Menu || bStay || Gone->IsRiding() || Gone->bDown || FadeAlpha > .85f) Gone->Destroy(); else WalkOff(*Gone, false); } // geht, statt sich in Luft aufzuloesen
	for (const calloway::FGuard& X : G.Guards)
	{
		if (!X.Active) continue;
		const FString Name = UStr(X.Name); ACallowayFighter* Found = nullptr;
		for (ACallowayFighter* A : Guards) if (A->DisplayName == Name) Found = A;
		if (Found) { Found->SetStats(G.GuardStats(X)); continue; }
		const FCallowayLook Look = CallowayLookOf(Name);
		if (Partner && !bPartnerIsGuard && Partner->DisplayName == Name) continue; // steht gerade schon als Gespraechspartner da
		// Ab jetzt gehoert er zur Mannschaft: derselbe Mensch, er bleibt einfach stehen
		ACallowayFighter* Same = Rider && Rider->DisplayName == Name ? Rider.Get() : nullptr;
		if (!Same) for (const FRoomGuest& Y : RoomGuests) if (Y.Who.IsValid() && Y.Who->DisplayName == Name) Same = Y.Who.Get(); // sitzt schon mit im Zimmer
		if (Same) { if (Same == Rider) Rider = nullptr; } else for (int32 I = Walkers.Num() - 1; I >= 0 && !Same; --I) if (Walkers[I] && !Walkers[I]->bDown && Walkers[I]->DisplayName == Name) { Same = Walkers[I]; DropWalker(I); }
		if (Same) { Same->Enlist(G.GuardStats(X)); Guards.Add(Same); if (bDriving && !Same->IsRiding()) WaitForTeam(8.f); continue; }
		ACallowayFighter* A = SpawnFighter((bStay ? BossBack.GetLocation() : bPhotos || FadeAlpha > .85f || Ui == ECallowayUi::Menu ? Boss->GetActorLocation() - Boss->GetActorForwardVector() * 260.f : ACallowayCity::BehindView(GetWorld(), Boss->GetActorLocation())) - FVector(0, 0, 90)); // kommt von hinten dazu
		A->Setup(ECallowayRole::Guard, G.GuardStats(X), Look.Suit, false, Look.bWoman, Name); Guards.Add(A); if (bDriving) SeatNext(*A);
	}
	Boss->SetStats(G.ShotStats()); Boss->SetGun(G.Gun().Form);
}
void ACallowayMode::SpawnEnemy(int32 Gang, const FVector& Around)
{
	// Niemand taucht vor seinen Augen auf: Sie kommen um die Ecke oder von dort, wo er gerade nicht hinsieht
	FAuftritt A; const FVector At = bPhotos ? ACallowayCity::Off(Around, FVector((FMath::RandBool() ? 1.f : -1.f) * FMath::FRandRange(1500.f, 2300.f), FMath::FRandRange(-500.f, 250.f), 0)) : HiddenEntry(Around, A.Via, A.bVia);
	ACallowayFighter* E = SpawnFighter(At);
	E->Setup(ECallowayRole::Enemy, Game().EnemyStats(), GangSuit(Gang), false, false, UStr(calloway::GangName(Gang)));
	Enemies.Add(E); if (bPhotos) return;
	A.Who = E; A.Aim = .9f; A.Until = GetWorld()->GetTimeSeconds() + (A.bVia ? 1.5f + static_cast<float>(FVector::Dist2D(At, A.Via)) / 480.f : A.Aim); Entrants.Add(A);
}
void ACallowayMode::UpdateFighters()
{
	if (bStay) { for (ACallowayFighter* G : Guards) if (G) { G->FollowTarget = G->GetActorLocation(); G->Target = nullptr; } return; } // wer nicht mit hineinkommt, wartet vor der Tuer
	const FVector B = Shore(); // schwimmt er, warten sie an der Leiter
	if (!bSwims && (Trail.Num() == 0 || FVector::Dist2D(Trail.Last(), B) > 90.f)) { Trail.Add(B); if (Trail.Num() > 24) Trail.RemoveAt(0); }
	const FVector F = Boss->GetActorForwardVector(), R = Boss->GetActorRightVector();
	for (int32 I = 0; I < Guards.Num(); ++I)
	{
		ACallowayFighter* G = Guards[I]; if (!G || G == Partner || G->IsRiding()) continue; const float Dist = FVector::Dist2D(G->GetActorLocation(), B);
		// Nah am Boss: Formation. Weiter weg: seiner Spur nachlaufen, damit Hausecken kein Problem sind.
		G->FollowTarget = InShop() ? GuardPost(I) : Trail.Num() == 0 || Dist < 700.f || Dist > 3500.f ? B - F * (150.f + 90.f * (I / 2)) + R * ((I % 2 ? 1.f : -1.f) * 150.f) - FVector(0, 0, 10) : Trail[FMath::Max(0, Trail.Num() - 3 - I)];
		ACallowayFighter* Best = nullptr; float BestD = 2400.f;
		for (ACallowayFighter* E : Enemies) if (E && !E->bDown && !Entering(E)) { const float D = FVector::Dist2D(E->GetActorLocation(), G->GetActorLocation()); if (D < BestD) { BestD = D; Best = E; } }
		G->Target = Best;
	}
	for (int32 I = Enemies.Num() - 1; I >= 0; --I)
	{
		ACallowayFighter* E = Enemies[I];
		if (!E || E->bDown) { Enemies.RemoveAt(I); if (E) { Game().OnKill(); SyncStep(); if (Enemies.Num() < I) break; } continue; }
		if (Enters(*E) || (E->Target.IsValid() && !E->Target->bDown)) continue;
		const int32 Pick = FMath::RandRange(0, Guards.Num()); ACallowayFighter* T = Pick == 0 ? Boss.Get() : Guards[Pick - 1].Get();
		E->Target = T->bDown ? Boss.Get() : T;
	}
}
void ACallowayMode::UpdateMission()
{
	if (bDriving) ShootFromCar();
	if (bFadeOut && FadeRide == FadeCut) return;
	calloway::FGame& G = Game(); const calloway::FStep& S = G.Step(); const float Now = GetWorld()->GetTimeSeconds();
	const int32 L = G.MissionLocation(); const FVector P = L < 0 ? Boss->GetActorLocation() : GoalPoint(L);
	const float Dist = FVector::Dist2D(P, Boss->GetActorLocation());
	if (bStay && !RoomStory() && S.Kind != calloway::EStep::Enter) return; // draussen geht es erst weiter, wenn er draussen ist
	switch (S.Kind)
	{
	case calloway::EStep::Enter:
		// Mit dem Wagen vorgefahren und angehalten: Er steigt von selbst aus und muss nur noch hineingehen. Einmal je Schritt, damit man sitzen bleiben darf
		if (bDriving)
		{
			if (Dist > 2000.f || FMath::Abs(Car->Speed) > 25.f || InCombat() || G.Heat > 0.f || bBlacked || Boss->IsBoarding()) StoodFor = 0.f;
			else if (const FString Key = FString::Printf(TEXT("%d/%d/%d"), G.MissionIndex, G.SideJobs, L); Key != SteppedOut && (StoodFor += GetWorld()->GetDeltaSeconds()) > .7f) { SteppedOut = Key; StoodFor = 0.f; EnterOrLeaveCar(); }
			break;
		}
		StoodFor = 0.f;
		if (bStay) { if (LastDoor == L && !bFadeOut && RoomGo == 0) { FadeRide = FadeDoor; bFadeOut = true; } break; } // dasselbe Haus: gleich die naechste Szene
		if (bFadeOut && FadeRide == FadeDoor) { Boss->AddMovementInput(ACallowayCity::Facing(P, 90.f).Vector() * .5f); break; } // geht von selbst durch die Tuer
		if (Dist < 150.f && !bFadeOut && !Boss->bDown) { FadeRide = FadeDoor; bFadeOut = true; UCallowayInstance::SoundAt(this, TEXT("Ladentuer"), P, .8f, 3000.f); }
		break;
	case calloway::EStep::Goto:
	case calloway::EStep::Ride:
	case calloway::EStep::Race: if (Dist < ArriveAt()) { Blip(TEXT("Erfolg")); G.OnArrived(L); } break;
	case calloway::EStep::Chase: if (Runner && FVector::Dist2D(Runner->GetActorLocation(), Boss->GetActorLocation()) > (bDriving ? 28000.f : 60000.f)) SpawnRunner(); break;
	case calloway::EStep::Fight:
	case calloway::EStep::Defend:
	{
		if (Sneaks()) { if (Distrust.bEntdeckt) TurnOnHim(); break; } // sie ahnen noch nichts
		Unhush();
		if (Suspects.Num() > 0) { if (Dist < 3200.f || (Dist < 6000.f && Now < PanicUntil)) TurnOnHim(); break; } // wen er belauscht hat, der greift zuerst an
		const bool bFight = S.Kind == calloway::EStep::Fight; const int32 Total = G.EnemyCount(bFight ? S.Amount : 3);
		const int32 Left = bFight ? Total - G.Progress - Enemies.Num() : Total - Enemies.Num();
		if (Dist < 3200.f && Left > 0 && Enemies.Num() < 5 + Guards.Num() && Now > NextSpawn) { NextSpawn = Now + (bFight ? 1.1f : 2.6f); SpawnEnemy(S.Gang, P); }
		break;
	}
	case calloway::EStep::Collect:
		for (int32 I = Crates.Num() - 1; I >= 0; --I)
		{
			if (!Crates[I] || FVector::Dist2D(Crates[I]->GetActorLocation(), Boss->GetActorLocation()) > (bDriving ? 260.f : 135.f)) continue;
			// Er bueckt sich danach, dann ist es weg
			BendUntil = Now + .55f; Crates[I]->SetLifeSpan(bDriving ? .05f : .38f); Crates.RemoveAt(I); Blip(TEXT("Kasse")); G.OnCollect(); break;
		}
		break;
	default: break;
	}
}
bool ACallowayMode::StepActive() const
{
	const float D = TargetMeters(); const calloway::EStep Kind0 = Game().Step().Kind; if (bStay && !RoomStory()) return Ui == ECallowayUi::Play && (Kind0 == calloway::EStep::Free || Kind0 == calloway::EStep::Call);
	switch (Kind0)
	{
	case calloway::EStep::Defend: return D < 45.f;
	case calloway::EStep::Sit: return Sits() && !LinesLeft() && Ui == ECallowayUi::Play && (!bStay || (RoomGo == 0 && (Game().Step().Gang == 1) == bUp));
	case calloway::EStep::Watch: return calloway::spaeh::Zaehlt(D, Distrust.bEntdeckt);
	case calloway::EStep::Chase: return Runner && bDriving && FVector::Dist2D(Runner->GetActorLocation(), Car->GetActorLocation()) < 3000.f;
	default: return Ui == ECallowayUi::Play; // Rennuhr haelt an, solange das Telefon offen ist
	}
}

// ---------------------------------------------------------------- Leben in der Stadt
struct FCallowayFoot { FVector At, Way; };
void ACallowayMode::LetGo(ACallowayCar* C)
{
	if (!C) return; const bool bKeep = SpareCars.Num() < 28 && C->AsNew() && !Insassen.ContainsByPredicate([C](const FInsasse& X) { return X.In.Get() == C; });
	if (bKeep) { C->Rest(); SpareCars.Add(C); } else C->Destroy();
}
void ACallowayMode::LetGo(ACallowayFighter* W)
{
	if (!W) return; if (SpareWalkers.Num() < 60 && W != Partner && W != Witness.Get() && W->AsNew()) { W->Rest(); SpareWalkers.Add(W); } else W->Destroy();
}
void ACallowayMode::EachCar(TFunctionRef<void(const ACallowayCar&)> Do) const
{
	for (const ACallowayCar* C : Traffic) if (C) Do(*C);
	for (const ACallowayCar* C : Parked) if (C) Do(*C);
	for (const ACallowayCar* C : {Car.Get(), OwnCar.Get(), Runner.Get(), EventCar.Get()}) if (C && !C->IsHidden()) Do(*C);
}
/** Ein neuer Wagen rollt in die Gegend. Im laufenden Spiel nur ausser Sicht, hinter dem schwarzen Bild auch nah. */
void ACallowayMode::NewTraffic()
{
	const FVector B = Boss->GetActorLocation(); const float Now = GetWorld()->GetTimeSeconds();
	const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0); const auto Seen = [this, Cam](const FVector& At) { return !bFills && Cam && FVector::DotProduct((At - Cam->GetCameraLocation()).GetSafeNormal(), Cam->GetCameraRotation().Vector()) > .45; }; // hinter dem schwarzen Bild sieht niemand etwas
	int32 Patrols = 0; for (ACallowayCar* C : Traffic) Patrols += C->IsPolice() && C->bCopDrives ? 1 : 0;
	const bool bPatrol = Patrols < FMath::Max(2, static_cast<int32>(Game().Wanted()));
	if (Traffic.Num() < FMath::RoundToInt32(44.f * Crowd) + (bPatrol ? 4 : 0) && (bFills || (Now > NextLife && (Traffic.Num() < 16 || GetWorld()->GetDeltaSeconds() < FrameTime * 1.4f))))
	{
		// Neue Autos nur ausser Sichtweite: hinter der Kamera ab 80 m, vor ihr erst weit hinten
		namespace N = calloway::fluss; NextLife = Now + (Traffic.Num() < 24 ? .12f : .24f); const float A = FMath::FRandRange(0.f, 2.f * UE_PI), D = FMath::FRandRange(bFills ? 2500.f : 8000.f, 23000.f), Turn = FMath::FRandRange(0.f, 2.f * UE_PI), Up = static_cast<float>(B.Z);
		const calloway::FPoint Near{static_cast<float>(B.X + FMath::Cos(A) * D) * .01f, static_cast<float>(B.Y + FMath::Sin(A) * D) * .01f}; float Along = 0.f; N::FFahrt Where; const bool bMoves = bDriving && Car && FMath::Abs(Car->Speed) > 250.f;
		// Wer faehrt, dem kommt auf der eigenen Strasse staendig jemand entgegen, ein paar fahren vor ihm her
		if (const float Luck = FMath::FRand(); bMoves && Luck < .65f) { const FVector Nose = Car->GetActorForwardVector() * (Car->Speed < 0.f ? -1. : 1.); Where = N::Voraus({static_cast<float>(B.X) * .01f, static_cast<float>(B.Y) * .01f}, {static_cast<float>(Nose.X), static_cast<float>(Nose.Y)}, FMath::FRandRange(172.f, 280.f), Luck < .5f, Along, Up > 450.f); }
		// Der Rest verteilt sich ringsum, laesst beim Fahren aber Platz fuer den Gegenverkehr
		if (!Where.Da() && bMoves && Traffic.Num() > FMath::RoundToInt32(31.f * Crowd)) return;
		if (!Where.Da() && (Up > 450.f || FMath::FRand() < .22f)) Where = N::NaheBahn(Near, Along, 90.f); // oben auf der Autobahn faehrt der Verkehr vor allem dort
		if (!Where.Da()) Where = N::Nahe(Near, {FMath::Cos(Turn), FMath::Sin(Turn)}, Along);
		if (bPatrol && !bFills && Where.Da() && !N::Bahn(Where) && Game().Wanted() > 0 && Law.Phase != calloway::polizei::EPhase::Ruhe)
		{	// Eine gerufene Streife ist schon in Richtung Tatort unterwegs, nicht davon weg
			const FVector To = LawPlace() - FVector(Near.X * 100., Near.Y * 100., 0.); const calloway::FPoint Look{static_cast<float>(To.X), static_cast<float>(To.Y)}; float Along2 = 0.f; Where = N::Nahe(Near, Look, Along); const N::FFahrt Back = N::Nahe(Near, {-Look.X, -Look.Y}, Along2);
			const auto Rest = [this](const N::FFahrt& X) { const calloway::FPoint& P = calloway::netz::Knoten()[static_cast<size_t>(N::Ziel(X))].P; return FVector::Dist2D(FVector(P.X * 100., P.Y * 100., 0.), LawPlace()); };
			if (Where.Da() && Back.Da() && Rest(Back) < Rest(Where)) { Where = Back; Along = Along2; }
		}
		if (Where.Da() && !N::Sackgasse(Where))
		{
			// Wie auf echten Strassen: meist Schwarz, Weiss, Silber und Grau, selten ein Supersportwagen
			static const FLinearColor Colors[] = {FLinearColor(.01f, .01f, .012f), FLinearColor(.52f, .52f, .50f), FLinearColor(.26f, .27f, .28f), FLinearColor(.05f, .053f, .058f), FLinearColor(.012f, .03f, .08f), FLinearColor(.19f, .012f, .014f), FLinearColor(.015f, .05f, .03f), FLinearColor(.14f, .12f, .09f)};
			static const int32 Forms[] = {0, 1, 1, 1, 3, 3, 3, 3, 4, 4, 0, 1, 3, 2};
			const std::vector<calloway::FPoint> Lane0 = N::Spurweg(Where, Along); const FVector Born(Lane0[0].X * 100., Lane0[0].Y * 100., 0.); const double Gone = FVector::Dist2D(Born, B); if (Gone < (bFills ? 2500. : 6500.) || Gone > 29000. || (Gone < 17000. && Seen(Born)) || (bDriving && Gone > 13500. && !Seen(Born))) return; // auf der Bruecke ist die Stadt weit weg
			for (const ACallowayCar* O : Traffic) if (FVector::Dist2D(O->GetActorLocation(), Born) < 1100.) return;
			if (!bPatrol && SpareCars.Num() > (Traffic.Num() < 24 ? 0 : 3)) // ein paar bleiben stehen, damit sich die Mischung aendert
			{
				const int32 Pick = FMath::RandRange(0, SpareCars.Num() - 1); ACallowayCar* Old = SpareCars[Pick]; SpareCars.RemoveAt(Pick);
				if (Old) { Old->StartRoaming(Where, Along, FMath::FRandRange(750.f, 1050.f)); Old->Wake(); Traffic.Add(Old); return; }
			}
			ACallowayCar* C = ACallowayCar::Make(GetWorld()); if (!C) return; if (bPatrol) C->Paint(FLinearColor(.008f, .008f, .01f), false, 0, true); 
			else if (FMath::FRand() < .18f) C->Paint(FLinearColor(.42f, .24f, .02f), false, -1);
			else if (FMath::FRand() < .05f) C->Paint(FLinearColor(.010f, .030f, .13f), false, 5); // Geldtransporter auf Tour
			else C->Paint(Colors[FMath::Min(FMath::RandRange(0, 7), FMath::RandRange(0, 9))], false, Forms[FMath::RandRange(0, 13)]);
			static const TCHAR* const Drivers[] = {TEXT("Mann3"), TEXT("Frau3")}; C->Seat(Drivers[bPatrol ? 0 : FMath::RandRange(0, 1)]); // nicht Mann1, so sieht nur Elias aus
			C->StartRoaming(Where, Along, FMath::FRandRange(750.f, 1050.f)); Traffic.Add(C);
		}
	}
}
void ACallowayMode::UpdateTraffic()
{
	const FCallowayTakt::FMessung Takt(FCallowayTakt::Verkehr);
	UpdateInsassen(GetWorld()->GetDeltaSeconds());
	const FVector B = Boss->GetActorLocation(); const float Now = GetWorld()->GetTimeSeconds();
	const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0); const auto Seen = [Cam](const FVector& At) { return Cam && FVector::DotProduct((At - Cam->GetCameraLocation()).GetSafeNormal(), Cam->GetCameraRotation().Vector()) > .45; };
	for (int32 I = Traffic.Num() - 1; I >= 0; --I)
	{
		ACallowayCar* C = Traffic[I]; const double Far = C ? FVector::Dist2D(C->GetActorLocation(), B) : 0.;
		if (!C || Far > 30000. || (Far > (bDriving && !(C->IsPolice() && C->OnDuty()) ? 14000. : 21000.) && !Seen(C->GetActorLocation())) || (!Seen(C->GetActorLocation()) && ((C->Damage() > .5f && Far > 12000.) || (C->StuckTime > 10.f && Far > (C->StuckTime > 16.f ? 2500. : 5000.))))) { LetGo(C); Traffic.RemoveAt(I); }
	}
	int32 Last = -1; double Farthest = 0.; // stehengelassene Wagen verschwinden nur ausser Sicht, bei zu vielen der entfernteste zuerst
	for (int32 I = Parked.Num() - 1; I >= 0; --I)
	{
		const double Far = Parked[I] ? FVector::Dist2D(Parked[I]->GetActorLocation(), B) : 1e9; const bool bSeen = Parked[I] && Seen(Parked[I]->GetActorLocation());
		if (Far > 26000. || (Far > 14000. && !bSeen)) { if (Parked[I]) Parked[I]->Destroy(); Parked.RemoveAt(I); if (Last > I) --Last; } else if (Far > Farthest && !bSeen) { Farthest = Far; Last = I; }
	}
	if (Parked.Num() > 10 && Last >= 0 && Farthest > 2500.) { Parked[Last]->Destroy(); Parked.RemoveAt(Last); }
	NewTraffic();
	// Fallen Schuesse, geben die Fahrer Gas
	const bool bFlee = Now < FleeUntil; for (ACallowayCar* C : Traffic) if (!C->IsPolice()) C->Hurry = bFlee && FVector::Dist2D(C->GetActorLocation(), B) < 7000.f ? 1.7f : 1.f;
	// Jeder Fahrer schaut nach vorn: Abstand halten, um stehende Hindernisse herum, Vorfahrt achten. Gerechnet in Core/CallowayVerkehr.h.
	namespace V = calloway::verkehr; TArray<FCallowayFoot> Feet; const auto Add = [&Feet](const ACallowayFighter* X) { if (X && !X->IsRiding() && !X->bDown) Feet.Add({X->GetActorLocation(), X->GetVelocity()}); };
	if (!Boss->IsRiding()) Add(Boss); Add(Partner); for (const TArray<TObjectPtr<ACallowayFighter>>* List : {&Guards, &Enemies, &Walkers, &Suspects, &Officers}) for (const ACallowayFighter* X : *List) Add(X);
	TArray<ACallowayCar*> All; for (ACallowayCar* C : Traffic) All.Add(C); for (ACallowayCar* C : Parked) if (C) All.Add(C); if (Car) All.Add(Car); if (OwnCar) All.Add(OwnCar);
	int32 Turn0 = 0; const int32 Beat = static_cast<int32>(GFrameCounter % 3);
	for (ACallowayCar* C : Traffic)
	{
		if (++Turn0 % 3 != Beat && FVector::DistSquared2D(C->GetActorLocation(), B) > 7000. * 7000.) continue; // weit weg denkt jeder nur in jedem dritten Bild nach
		const FVector At = C->GetActorLocation(), F = C->GetActorForwardVector(), R = C->GetActorRightVector(); const double Rest = C->ToCorner(), Sight = 900. + C->Speed * 2.8; const bool bCurve = C->InBend(); const calloway::netz::FStrasse& Here = calloway::fluss::Auf(C->On()); const double Rechts0 = calloway::fluss::Schnell(C->On()) ? 240. : FMath::Clamp((Here.Halb - calloway::fluss::Spur(Here)) * 100. - 285., 0., 240.); // Platz rechts neben ihm
		double Gap = 1e9, Lead = 0., Wish = 0.; bool bPerson = false, bQueue = false, bWay = false, bOncoming = false, bBeside = false, bYield = false, bSoft = false, bLeftShut = false, bRightShut = false; ACallowayCar* Block = nullptr;
		// Kreuzung frei halten: Nur hineinfahren, wenn dahinter Platz ist
		const bool bOver = C->bCrossing && !bCurve && Rest > 60. && Rest < 2600.; double Jam = 1e9; int32 Inside = 0;
		for (const FCallowayFoot& X : Feet)
		{
			const FVector To = X.At - At; double W = FVector::DotProduct(To, F); if (W < -400. || W > Sight || To.SizeSquared2D() > Sight * Sight) continue;
			double Lane = 0.; if (!C->OnWay(X.At, Sight, W, Lane) || W < 60.) continue; const double Side0 = Lane - C->Aside, Soon = Side0 + FVector::DotProduct(X.Way, R) * .8; if (FMath::Min(FMath::Abs(Side0), FMath::Abs(Soon)) > 165. && Side0 * Soon > 0.) continue;
			bPerson |= W < 900.; if (W - 330. < Gap) { bSoft = false; Gap = W - 330.; Lead = FMath::Max(0., FVector::DotProduct(X.Way, F)); }
		}
		for (ACallowayCar* O : All)
		{
			if (O == C) continue; const FVector To = O->GetActorLocation() - At, OF = O->GetActorForwardVector(); if (To.SizeSquared2D() > 9000. * 9000. || FMath::Abs(To.Z) > 380.) continue;
			if (bOver)
			{
				const FVector Off = O->GetActorLocation() - C->ExitAt; const double Out = FVector::DotProduct(Off, C->ExitWay), Quer = FMath::Abs(Off.X * C->ExitWay.Y - Off.Y * C->ExitWay.X); const bool bSame = O->Roams() && O->On() == C->Then();
				if (bSame && O->InBend()) ++Inside; else if (Out > -350. && Out < 4200. && Quer < 230. && O->Speed < 330.f && (bSame || !O->Roams())) Jam = FMath::Min(Jam, Out);
			}
			double W = FVector::DotProduct(To, F), Lane = FVector::DotProduct(To, R) + C->LaneOffset(); const double Side0 = Lane - C->LaneOffset(); FVector Dir = F;
			if (double Ahead, Off; W > -200. && C->OnWay(O->GetActorLocation(), 7000., Ahead, Off)) { W = Ahead; Lane = Off; if (O->Roams() && O->On() == C->On()) Dir = OF; } // seinem Weg nach, nicht nur geradeaus: Die Strassen sind krumm
			const double Same = FVector::DotProduct(OF, Dir), Pace = O->Speed * Same; if (W < -2500. || W > 9000.) continue;
			if (Same < -.6 && O->Speed > 60.f && Lane < -200. && Lane > -780. && W > -300. && W < 1800. + 7. * (O->Speed + 300.)) bOncoming = true;
			// Vorfahrt an der naechsten Kreuzung: Wer frueher oder fast gleichzeitig da ist und Vorrang hat, faehrt zuerst
			if (Rest > -60. && Rest < 1500. && !bCurve && !C->IsDazed())
			{
				if (O->Roams())
				{
					const bool bIdle = O->bAtLight || O->bYields || O->bQueued || O->bKeepsClear || O->IsDazed() || O->Stranded() || (O->Speed < 40.f && O->ToCorner() > 700.);
					if (!bIdle && !O->InBend() && O->ToCorner() < 500. + O->Speed * 2.6 && calloway::fluss::Wartet(C->On(), C->Turning(), O->On(), O->Turning())) bYield = true;
				}
				else if (O->Speed > 60.f && ((C->Turning() == V::Links && Same < -.7 && V::Gegenverkehr(W, Side0, O->Speed)) || (!calloway::fluss::Ampel(calloway::fluss::Ziel(C->On())) && FVector::DotProduct(OF, R) < -.7 && V::VonRechts(W, Side0, O->Speed)))) bYield = true;
			}
			// Faehrt oder steht jemand direkt daneben? Dann auf dieser Seite nicht hinueberziehen.
			if (const double Next0 = Lane - C->LaneOffset(); FMath::Abs(W) < C->HalfSize().X + O->HalfSize().X + 60. && FMath::Abs(Next0) < 340. && FMath::Abs(Next0) > 60.) (Next0 > 0. ? bRightShut : bLeftShut) = true;
			// Steht da etwas, das nicht mehr weiterfaehrt? Dann im Bogen daran vorbei.
			const bool bFixed = FMath::Abs(O->Speed) < 20.f && (!O->Roams() || O->IsDazed() || O->Stranded() || O->StuckTime > 7.f || O->Damage() > .25f), bAcross = FMath::Abs(Same) < .6; const double Broad = bAcross ? 365. : 215.;
			if (bFixed && (!bCurve || C->StuckTime > 2.5f) && W > -620. && FMath::Abs(Lane) < Broad - 5.) { if (W < 2400.) { const double Go = V::Vorbei(Lane, Broad, Rechts0); bBeside |= W < 1000.; if ((W + 700. < Rest || C->StuckTime > 4.f) && FMath::Abs(Go) > FMath::Abs(Wish)) { Wish = Go; bWay = true; } } }
			// Gebremst wird fuer alles, was er auf seinem Weg wirklich streifen wuerde, auch im Bogen. Wer quer kommt, wird ein Stueck vorausgedacht, aber nur von einem der beiden.
			if (To.SizeSquared2D() > (Sight + 600.) * (Sight + 600.) || (W < -300. && !bCurve)) continue;
			double Nose = C->Meets(*O, Sight); if (FMath::Abs(Same) < .9 && O->Speed > 60.f && C->GetUniqueID() > O->GetUniqueID()) Nose = FMath::Min(Nose, C->Meets(*O, Sight, .8f)); if (Nose > 1e8) continue;
			const double Space = Nose - C->HalfSize().X; if (Space < Gap) { bSoft = O->Roams() && !O->Stranded() && !O->IsDazed() && Same < .5; Block = bSoft ? O : nullptr; Gap = Space; Lead = FMath::Max(0., Pace); bQueue = O->Roams() && Same > .5 && (O->bAtLight || O->bQueued || O->bYields || O->bKeepsClear); }
		}
		// Ausscheren nur, wenn die Gegenspur frei ist. Kleine Schlenker bleiben auf der eigenen Haelfte.
		if (C->IsDazed()) C->Aside = 0.f;
		else if (bWay && FMath::Abs(Wish - C->Aside) > 60. && (Wish > -330. || !bOncoming)) C->Aside = static_cast<float>(Wish);
		else if (!bWay && !bBeside && C->Aside != 0.f) C->Aside = 0.f;
		if ((C->Aside > C->LaneOffset() + 5.f && bRightShut) || (C->Aside < C->LaneOffset() - 5.f && bLeftShut)) C->Aside = static_cast<float>(C->LaneOffset());
		C->Gap = static_cast<float>(FMath::Max(1., Gap)); C->GapPace = static_cast<float>(Lead); C->bQueued = bQueue && !bPerson; C->bYields = bYield && !(C->IsPolice() && Game().Wanted() > 0);
		C->bKeepsClear = bOver && Jam < 1e8 && !V::Ausfahrtfrei(Jam, Inside) && !(C->IsPolice() && Game().Wanted() > 0);
		// Stehen sich zwei im Weg, setzt einer zurueck: wer gerade ausschert, sonst immer derselbe. Hilft das nicht, der andere. Durchgefahren wird nie.
		const bool bTight = (bWay && Gap < 140.) || C->bShut; // zu dicht aufgefahren, um noch auszuscheren
		if (C->BacksUp()) for (const ACallowayCar* O : All) if (O != C && C->Behind(*O) < 40.) { C->StopBacking(); break; }
		if (!bPerson && C->StuckTime > 3.5f && !C->BacksUp() && (bTight || (bSoft && Block && !Block->BacksUp() && Now > Block->HoldUntil)))
		{
			const bool bOut = FMath::Abs(C->LaneOffset()) > 110., bHisOut = Block && FMath::Abs(Block->LaneOffset()) > 110., bMine = bTight || !Block || (bOut != bHisOut ? bOut : C->GetUniqueID() > Block->GetUniqueID());
			if (bMine || C->StuckTime > 11.f)
			{
				double Free = 620.; for (const ACallowayCar* O : All) if (O != C) Free = FMath::Min(Free, C->Behind(*O) - 50.);
				for (const FCallowayFoot& X : Feet) { const FVector To = X.At - At; const double Back = -FVector::DotProduct(To, F); if (Back > 0. && Back < 1000. && FMath::Abs(FVector::DotProduct(To, R)) < 190.) Free = FMath::Min(Free, Back - 380.); }
				if (Free > 130.) C->BackUp(static_cast<float>(Free));
			}
		}
	}
}
bool ACallowayMode::CanCross(const calloway::fluss::FGang& Gang) const
{
	namespace F = calloway::fluss; if (!F::Uebergang(Gang)) return true;
	const float Now = GetWorld()->GetTimeSeconds(); const F::FFahrt To0{Gang.Strasse, Gang.bVor}; const int32 K = F::Ziel(To0), Arm = F::Zielarm(To0);
	if (F::Ampel(K)) return calloway::verkehr::FussgaengerGruen(FMath::Fmod(Now + (F::Gruppe(K, Arm) ? 0. : calloway::ampel::kUmlauf * .5), calloway::ampel::kUmlauf)); // hinueber, wenn die Wagen dieser Strasse Rot haben
	const calloway::FPoint P = F::Halt(K, Arm).P; const FVector Mid(P.X * 100., P.Y * 100., 0);
	const auto Comes = [&Mid](const ACallowayCar* C) { const FVector To = Mid - C->GetActorLocation(); const double D = To.Size2D(); return C->Speed > 90.f && (D < 1500. || (D < 4200. && FVector::DotProduct(To.GetSafeNormal2D(), C->GetActorForwardVector()) > .8)); };
	for (const ACallowayCar* C : Traffic) if (C && Comes(C)) return false; return !(bDriving && Car && Comes(Car));
}
void ACallowayMode::AddWalker(ACallowayFighter* W)
{
	if (!W) return; if (W->DisplayName == TEXT("Mara Voss")) { SendMaraHome(*W); return; } const FVector P = W->GetActorLocation(); float Along = 0.f; FGehen Go; Go.Gang = calloway::fluss::NaheZuFuss({static_cast<float>(P.X * .01), static_cast<float>(P.Y * .01)}, FMath::RandBool(), Along, 1500.f);
	if (Go.Gang.Strasse >= 0) Go.Weg = calloway::fluss::Gehweg(Go.Gang, Along); W->bWalks = true; Walkers.Add(W); WalkerWays.push_back(Go);
}
void ACallowayMode::DropWalker(int32 Index) { Walkers.RemoveAt(Index); WalkerWays.erase(WalkerWays.begin() + Index); }
void ACallowayMode::NewWalkers()
{
	const FVector B = Boss->GetActorLocation(); const float Now = GetWorld()->GetTimeSeconds(), DT = GetWorld()->GetDeltaSeconds();
	const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0); const auto Seen = [this, Cam](const FVector& At) { return !bFills && Cam && FVector::DotProduct((At - Cam->GetCameraLocation()).GetSafeNormal(), Cam->GetCameraRotation().Vector()) > .4; }; // hinter dem schwarzen Bild sieht niemand etwas
	namespace F = calloway::fluss; const auto Point = [](const calloway::FPoint& P) { return FVector(P.X * 100., P.Y * 100., 0); };
	// So voll wie moeglich: rundherum bis 80 m, im Wagen vor allem voraus
	const bool bFast = bDriving && FMath::Abs(Car->Speed) > 600.f; if (Walkers.Num() >= FMath::RoundToInt32(84.f * Crowd) || (Now < NextWalker && !bFills) || (bDriving && FMath::Abs(Car->Speed) > 1700.f) || Now < PanicUntil) return;
	if (Walkers.Num() >= 20 && FadeAlpha < .9f && DT > FrameTime * 1.4f) return; // laeuft es gerade zaeh, wartet der Naechste
	NextWalker = Now + (FadeAlpha > .9f || Walkers.Num() < 20 ? .03f : .13f); const float Head = FMath::DegreesToRadians(View()->GetActorRotation().Yaw);
	const float A = bFast ? Head + FMath::FRandRange(-.9f, .9f) : FMath::FRandRange(0.f, 2.f * UE_PI), D = bFast ? FMath::FRandRange(7500.f, 12000.f) : FMath::FRandRange(bFills ? 1500.f : 2600.f, 8800.f);
	// Irgendwo entlang der Haeuserzeile, nah nur hinter der Kamera, damit niemand vor den Augen auftaucht. Vor Laeden und Orten der Geschichte ist am meisten los
	calloway::FPoint Around{static_cast<float>(B.X + FMath::Cos(A) * D) * .01f, static_cast<float>(B.Y + FMath::Sin(A) * D) * .01f}; int32 Meet = -1;
	if (const std::vector<F::FTreff>& Spots0 = F::Treffs(); !bFast && !Spots0.empty() && FMath::FRand() < .6f)
	{
		// Reihum irgendwo anfangen und den ersten nehmen, der passt
		const int32 From = FMath::RandRange(0, static_cast<int32>(Spots0.size()) - 1); for (int32 K = 0; K < static_cast<int32>(Spots0.size()); ++K) { const int32 S = (From + K) % static_cast<int32>(Spots0.size()); if (const double Far = FVector::Dist2D(Point(Spots0[static_cast<size_t>(S)].P), B); Far > 2600. && Far < 9000.) { Meet = S; break; } }
		if (Meet >= 0) { Around = Spots0[static_cast<size_t>(Meet)].P; Around.X += FMath::FRandRange(-22.f, 22.f); Around.Y += FMath::FRandRange(-22.f, 22.f); }
	}
	const int32 Room0 = FMath::RoundToInt32(84.f * Crowd) - Walkers.Num(); int32 Stand0 = 0; bool bGather = Meet >= 0 && Room0 >= 2 && FMath::FRand() < .5f;
	if (bGather) { const FVector Mid = Point(F::Treffs()[static_cast<size_t>(Meet)].P); for (const FGehen& G : WalkerWays) if (G.bSteht) { ++Stand0; bGather &= FVector::Dist2D(G.Mitte, Mid) > 100.; } bGather &= Stand0 < FMath::RoundToInt32(36.f * Crowd) && (FadeAlpha > .9f || SpareWalkers.Num() >= 9); /* vier neue Leute in einem Bild gaeben einen Ruck */ }
	float Along = 0.f; F::FGang Gang = F::NaheZuFuss(Around, FMath::RandBool(), Along, 90.f); if (Gang.Strasse < 0) return;
	Gang.Breite = FMath::FRandRange(.1f, .9f); const std::vector<calloway::FPoint> Line0 = F::Gehweg(Gang, Along); const FVector At = bGather ? Point(F::Treffs()[static_cast<size_t>(Meet)].P) : Point(Line0[0]);
	if (FVector::Dist2D(At, B) < (bFills ? 1500.f : 2400.f) || FVector::Dist2D(At, B) > 15000.f || (FVector::Dist2D(At, B) < 7200.f && Seen(At))) return;
	static const FLinearColor Cloth[] = {FLinearColor(.035f, .033f, .032f), FLinearColor(.05f, .032f, .018f), FLinearColor(.022f, .03f, .055f), FLinearColor(.075f, .068f, .055f), FLinearColor(.03f, .042f, .03f), FLinearColor(.055f, .014f, .018f), FLinearColor(.095f, .08f, .055f), FLinearColor(.045f, .045f, .052f)};
	const auto Dress = [&](const FVector& Where, float Pace, bool bWoman)
	{
		const std::vector<std::string> Faces = ACallowayFighter::FacesNear(GetWorld(), Where); const int32 Rested = SpareWalkers.Num() > (Walkers.Num() < 40 ? 0 : 5) ? SpareWalkers.IndexOfByPredicate([bWoman, &Faces](const TObjectPtr<ACallowayFighter>& X) { return X && X->IsWoman() == bWoman && !X->LooksLike(Faces); }) : INDEX_NONE;
		if (Rested != INDEX_NONE) { ACallowayFighter* Old = SpareWalkers[Rested]; SpareWalkers.RemoveAt(Rested); Old->Again(FVector(Where.X, Where.Y, ACallowayCity::GroundAt(GetWorld(), Where))); Old->WalkPace = Pace; return Old; }
		ACallowayFighter* W = SpawnFighter(Where);
		W->Setup(ECallowayRole::Civilian, {100.f, 0.f, 1.f}, FLinearColor::MakeFromHSV8(static_cast<uint8>(FMath::RandRange(0, 255)), 90, static_cast<uint8>(FMath::RandRange(25, 95))), FMath::FRand() < .08f, bWoman, FString::Printf(TEXT("Passant %d"), FMath::RandRange(1, 8)));
		W->Dye(Cloth[FMath::RandRange(0, 7)], FMath::FRandRange(.55f, .95f)); W->WalkPace = Pace; W->Frail = .51f; const float Tall = FMath::FRandRange(.96f, 1.035f); W->SetActorScale3D(FVector(Tall, Tall, Tall)); W->bWalks = true; return W;
	};
	if (bGather)
	{
		// Zwei bis vier stehen im Kreis und reden
		const FVector Mid = Point(F::Treffs()[static_cast<size_t>(Meet)].P); const int32 N = FMath::Min(FMath::RandRange(2, 4), Room0); const float First = FMath::FRandRange(0.f, 360.f); static const float Apart[] = {0.f, 0.f, 180.f, 120.f, 90.f};
		for (int32 I = 0; I < N; ++I)
		{
			const FVector Out = FRotator(0, First + Apart[N] * I + FMath::FRandRange(-9.f, 9.f), 0).Vector(); ACallowayFighter* W = Dress(Mid + Out * (F::kTreffRund * 100.f), FMath::FRandRange(118.f, 170.f), FMath::RandBool());
			FGehen Go; Go.bSteht = true; Go.Mitte = Mid; W->bGroup = true; W->SetActorRotation((-Out).Rotation()); W->FollowTarget = W->GetActorLocation(); Walkers.Add(W); WalkerWays.push_back(Go);
		}
		return;
	}
	const auto Person = [&](const F::FGang& Where, float Pace, bool bWoman)
	{
		const std::vector<calloway::FPoint> Line = F::Gehweg(Where, Along); ACallowayFighter* W = Dress(Point(Line[0]), Pace, bWoman); FGehen Go; Go.Gang = Where; Go.Weg = Line; Go.An = Line.size() > 1 ? 1 : 0; W->FollowTarget = Point(Line[Go.An]); Walkers.Add(W); WalkerWays.push_back(Go); return W;
	};
	// Einzelne, Paare und Gruppen nebeneinander, Eilige und Jogger
	const float Luck = FMath::FRand(), Pace = Luck > .94f ? 330.f : FMath::FRandRange(118.f, 190.f); const bool bWoman = FMath::RandBool(); ACallowayFighter* One = Person(Gang, Pace, bWoman);
	const int32 More = Luck < .22f ? 1 : Luck < .29f ? 2 : 0;
	const float Wide0 = FMath::Max(60.f, (F::Gehquer(calloway::netz::Strassen()[Gang.Strasse], 1.f) - F::Gehquer(calloway::netz::Strassen()[Gang.Strasse], 0.f)) * 100.f), Step0 = (Gang.Breite > .5f ? -78.f : 78.f) / Wide0;
	for (int32 I = 1; I <= More; ++I) { F::FGang Beside = Gang; Beside.Breite = Gang.Breite + Step0 * I; if (Beside.Breite < -.1f || Beside.Breite > 1.1f) break; Person(Beside, Pace, I == 1 ? !bWoman : FMath::RandBool())->bGroup = true; One->bGroup = true; }
	if (More == 0 && Luck < .42f) { One->bTalksWalking = true; One->Phone = ECallowayPhone::Ear; }
}
void ACallowayMode::UpdateWalkers()
{
	const FCallowayTakt::FMessung Takt(FCallowayTakt::Fussgaenger);
	const FVector B = Boss->GetActorLocation(); const float Now = GetWorld()->GetTimeSeconds();
	const APlayerCameraManager* Cam = UGameplayStatics::GetPlayerCameraManager(this, 0); const auto Seen = [Cam](const FVector& At) { return Cam && FVector::DotProduct((At - Cam->GetCameraLocation()).GetSafeNormal(), Cam->GetCameraRotation().Vector()) > .4; };
	const FVector Run = Boss->GetVelocity(); const double RunPace = Run.Size2D(); const float DT = GetWorld()->GetDeltaSeconds(); const bool bOnFoot = !bDriving && !Boss->bDown && !Boss->IsRiding() && !Sits() && Ui == ECallowayUi::Play;
	if (Enemies.Num() > 0) PanicUntil = Now + 6.f;
	namespace F = calloway::fluss; const auto Point = [](const calloway::FPoint& P) { return FVector(P.X * 100., P.Y * 100., 0); };
	// Kommt jemand aus der Geschichte dazu, gehen Fremde mit demselben Gesicht, sobald niemand hinsieht
	const bool bFaces = GFrameCounter % 30 == 0; const std::vector<std::string> Faces = bFaces ? ACallowayFighter::FacesNear(GetWorld(), B) : std::vector<std::string>();
	for (int32 I = Walkers.Num() - 1; I >= 0; --I)
	{
		ACallowayFighter* W = Walkers[I];
		if (!Faces.empty() && W && !W->bDown && W != Partner && W != Witness.Get() && W->DisplayName.StartsWith(TEXT("Passant")) && W->LooksLike(Faces) && !Seen(W->GetActorLocation()) && FVector::Dist2D(W->GetActorLocation(), B) > 1500.) { LetGo(W); DropWalker(I); continue; }
		if (W && W->bDown) { DropWalker(I); continue; } // liegt da, bis er von selbst verschwindet
		if (!W || FVector::Dist2D(W->GetActorLocation(), B) > 13500.f || (FVector::Dist2D(W->GetActorLocation(), B) > 9500.f && !Seen(W->GetActorLocation()))) { LetGo(W); DropWalker(I); continue; }
		FGehen& G = WalkerWays[I]; const FVector Me0 = W->GetActorLocation();
		if (G.bSteht)
		{
			// Wer in einer Gruppe steht, bleibt da: reden, rauchen, aufs Telefon schauen. Erschrocken oder weggeschoben geht er danach normal weiter
			if (W->bPanic || W->IsKnockedDown() || FVector::Dist2D(Me0, G.Mitte) > 220.f)
			{
				float Ab = 0.f; FGehen Go; Go.Gang = F::NaheZuFuss({static_cast<float>(Me0.X * .01), static_cast<float>(Me0.Y * .01)}, FMath::RandBool(), Ab, 1500.f); if (Go.Gang.Strasse < 0) { if (InSight(Me0)) continue; W->Destroy(); DropWalker(I); continue; }
				Go.Weg = F::Gehweg(Go.Gang, Ab); G = Go; W->EndWait();
			}
			else if (!W->IsWaiting() && Now > W->FearUntil)
			{
				W->Greet(G.Mitte, FMath::FRandRange(5.f, 11.f), false); const float Mood0 = FMath::FRand(); W->Phone = Mood0 < .10f ? ECallowayPhone::Look : ECallowayPhone::Away;
				if (Mood0 > .45f && FVector::Dist2D(Me0, B) < 4500.f) W->Act(Mood0 > .75f ? "beide" : "kinn");
			}
		}
		// Angst vorbei: von hier aus auf dem naechsten Gehsteig weiter statt quer zurueck
		if (W->bWasPanic && !W->bPanic && !G.bSteht)
		{
			float Ab = 0.f; const F::FGang Neu = F::NaheZuFuss({static_cast<float>(Me0.X * .01), static_cast<float>(Me0.Y * .01)}, FMath::RandBool(), Ab, 1500.f); if (Neu.Strasse >= 0) { G.Gang = Neu; G.Weg = F::Gehweg(Neu, Ab); G.An = 0; W->Crosses = 0; W->Rush = 1.f; }
		}
		// Wer auf der Fahrbahn landet, ohne gerade hinueberzugehen, geht auf dem kuerzesten Weg herunter
		if ((GFrameCounter + static_cast<uint64>(I)) % 12 == 0)
		{
			calloway::FPoint Edge; G.bRunter = W->Crosses != 3 && Me0.Z < 400. && F::AufFahrbahn({static_cast<float>(Me0.X * .01), static_cast<float>(Me0.Y * .01)}, Edge); if (G.bRunter) { G.Rand = Point(Edge); if (W->IsWaiting()) W->EndWait(); }
		}
		while (G.An < G.Weg.size() && FVector::Dist2D(Me0, Point(G.Weg[G.An])) < 150.f) ++G.An;
		if (G.An + 1 < G.Weg.size() && FVector::DotProduct(Point(G.Weg[G.An + 1]) - Point(G.Weg[G.An]), Me0 - Point(G.Weg[G.An])) > 0. && FVector::Dist2D(Me0, Point(G.Weg[G.An])) < 420.f) ++G.An; // schon daran vorbei
		if (G.An >= G.Weg.size() && !G.bSteht && !W->IsKnockedDown())
		{
			// Am Ende der Strasse: um die Ecke weiter oder hinueber. An Ampeln warten alle auf Gruen, sonst auf eine Luecke.
			if (W->Crosses == 3) { W->Crosses = 4; W->Rush = 1.f; Stroll(I); }
			if (W->Crosses == 0 && !W->bGroup && !W->bPanic && F::Uebergang(G.Gang) && FMath::FRand() < .45f) W->Crosses = 1;
			if (W->Crosses == 1)
			{
				calloway::FPoint Over; const F::FGang To = F::Hinueber(G.Gang, Over); if (W->bPanic) W->Crosses = 0;
				else if (CanCross(G.Gang)) { G.Gang = To; G.Weg = {Over}; G.An = 0; W->Crosses = 3; W->Rush = FMath::Max(1.f, 235.f / W->WalkPace); W->EndWait(); }
				else { W->Greet(Point(Over), .5f, false); if (W->Phone == ECallowayPhone::Away && FMath::FRand() < .002f) W->Phone = ECallowayPhone::Look; }
			}
			if (W->Crosses == 0 || W->Crosses == 4)
			{
				std::vector<calloway::FPoint> Round0; if (W->Crosses == 0) Stroll(I); W->Crosses = 0; G.Gang = F::Umecke(G.Gang, Round0); const std::vector<calloway::FPoint> Next0 = F::Gehweg(G.Gang); G.Weg = Round0; G.Weg.insert(G.Weg.end(), Next0.begin(), Next0.end()); G.An = 0;
			}
		}
		if (!W->IsWaiting() && !W->bTalksWalking) W->Phone = ECallowayPhone::Away;
		const float Near = FVector::Dist2D(W->GetActorLocation(), B); W->bPanic = W != Witness.Get() && ((Now < PanicUntil && Near < 4500.f) || Now < W->FearUntil);
		// Wer ihm begegnet, bleibt kurz stehen, viele heben die Hand. Seinen Namen kennen sie erst spaeter, siehe Hello
		if (!W->bPanic && !W->bGreeted && !bDriving && Near < 520.f && W->Crosses == 0 && !W->IsKnockedDown()) { W->bGreeted = true; if (FMath::FRand() < .55f) { W->Greet(B, FMath::FRandRange(1.8f, 2.8f), FMath::FRand() < .75f); if (bOnFoot && Now > NextHello && FMath::FRand() < .4f && Hello(*W, FMath::FRand() < .75f ? 0 : 2)) NextHello = Now + 14.f; } }
		// Anrempeln und nachlaufen laesst sich keiner gefallen
		if (bOnFoot && Near < 700.f && !W->bPanic && !W->IsKnockedDown() && W != Partner)
		{
			const FVector To = (W->GetActorLocation() - B).GetSafeNormal2D(), Me = W->GetActorForwardVector(); const double Into = FVector::DotProduct(Run, To);
			if (calloway::passant::Rempler(Near, Into) && Now > W->NextWord) { W->Flinch(Into > 380. ? 1.f : .55f, FVector::DotProduct(FVector::CrossProduct(Me, -To), FVector::UpVector) > 0. ? 1.f : -1.f); W->bGreeted = true; W->bTalksWalking = false; W->Phone = ECallowayPhone::Away; W->Greet(B, 2.6f, false); Shout(*W, calloway::ERuf::Rempler, true); }
			const int32 Stage = W->Patience.Schritt(DT, calloway::passant::Folgt(Near, -FVector::DotProduct(To, Me), FVector::DotProduct(Run.GetSafeNormal2D(), Me), RunPace, W->GetVelocity().Size2D()));
			if (Stage > 0) { W->bGreeted = true; W->bTalksWalking = false; W->Phone = ECallowayPhone::Away; if (Stage < 3) W->Greet(B, Stage == 1 ? 1.7f : 2.4f, false); else W->FearUntil = Now + 9.f; Shout(*W, Stage == 1 ? calloway::ERuf::Folgt1 : Stage == 2 ? calloway::ERuf::Folgt2 : calloway::ERuf::Folgt3, true); }
		}
		else if (W->Patience.Folgt > 0.) W->Patience.Schritt(DT, false);
		// Wer Angst hat oder den Wagen kommen sieht, laeuft weg, sonst weiter um den Block.
		const bool bCarComes = bDriving && FMath::Abs(Car->Speed) > 300.f && FVector::Dist2D(W->GetActorLocation(), Car->GetActorLocation() + Car->GetActorForwardVector() * 500.f) < 700.f;
		if (bCarComes) { W->bPanic = true; if (Near < 1500.f && FMath::FRand() < .03f) Shout(*W, calloway::ERuf::Hupe); }
		// Gehupt: Wer dicht vor dem Kuehler geht, springt zur Seite
		else if (bDriving && Car->Honks() && !W->IsKnockedDown()) { const FVector To = W->GetActorLocation() - Car->GetActorLocation(); if (To.Size2D() < 1500.0 && FVector::DotProduct(To.GetSafeNormal2D(), Car->GetActorForwardVector()) > .8) { W->FearUntil = Now + 1.4f; if (To.Size2D() < 1000. && FMath::FRand() < .05f) Shout(*W, calloway::ERuf::Hupe); } }
		if (W->bPanic && !W->bWasPanic && !bCarComes && Near < 2500.f && FMath::FRand() < .4f) Shout(*W, calloway::ERuf::Angst);
		W->bWasPanic = W->bPanic;
		if (W->bPanic)
		{	// weg, aber den Gehsteig entlang und nie vor die Wagen
			if ((GFrameCounter + static_cast<uint64>(I)) % 8 == 0 || !G.bFlieht) { const FVector Off = (Me0 - (bCarComes ? Car->GetActorLocation() : B)).GetSafeNormal2D(); G.Flucht = Point(F::Flucht({static_cast<float>(Me0.X * .01), static_cast<float>(Me0.Y * .01)}, {static_cast<float>(Off.X), static_cast<float>(Off.Y)})); }
		}
		G.bFlieht = W->bPanic; W->FollowTarget = W->bPanic ? G.Flucht : G.bRunter ? G.Rand : G.An < G.Weg.size() ? Point(G.Weg[G.An]) : Me0;
	}
	NewWalkers();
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
	const FCallowayTakt::FMessung Takt(FCallowayTakt::Navi);
	Road.clear(); ExitName.Reset(); ExitAt = 0.f; TArray<FVector> Points; const calloway::EStep K = Game().Step().Kind; const int32 L = Game().MissionLocation();
	if (bWaypoint && FVector::Dist2D(Boss->GetActorLocation(), Waypoint) < 1500.f) bWaypoint = false;
	if (bWaypoint || (L >= 0 && K != calloway::EStep::Chase && K != calloway::EStep::Call && TargetMeters() > 45.f))
	{
		// Route rechnet auf den echten Strassen. Die Pfeile liegen auf der Fahrbahn, auch auf Rampen und Bruecken.
		const FVector B = Boss->GetActorLocation(), T = bWaypoint ? Waypoint : GoalPoint(L); const calloway::FPoint From{static_cast<float>(B.X) / 100.f, static_cast<float>(B.Y) / 100.f};
		// Im Wagen auch ueber Autobahn und Landstrassen, zu Fuss nur, wo man laufen kann
		const calloway::FPoint To{static_cast<float>(T.X) / 100.f, static_cast<float>(T.Y) / 100.f}; float Tall = 0.f; if (!calloway::land::Boden(To, Tall) || calloway::netz::AufPlatte(To)) Tall = 0.f;
		calloway::weiser::FWeg Best = calloway::weiser::Weg(From, FMath::Max(static_cast<float>(B.Z) / 100.f - .9f, 0.f), To, Tall, bDriving); Road = std::move(Best.P); ExitName = UStr(Best.Ausfahrt); ExitAt = Best.Bis;
		const bool bNear = !Road.empty() && FVector::Dist2D(B, FVector(Road[0].X * 100.f, Road[0].Y * 100.f, 0)) < 6000.0; double High = B.Z;
		// In Kurven folgen die Pfeile dem Bogen und drehen sich mit, siehe weiser::Pfeile
		if (bNear) for (const calloway::weiser::FPfeil& X : calloway::weiser::Pfeile(Road, ACallowayCity::NaviSize / 2))
		{
			FVector At(X.P.X * 100.0, X.P.Y * 100.0, High); High = At.Z = ACallowayCity::GroundAt(GetWorld(), At, View()); Points.Add(At);
			FVector Ahead = At + FVector(X.V.X, X.V.Y, 0) * 100.0; Ahead.Z = ACallowayCity::GroundAt(GetWorld(), Ahead, View()); Points.Add(Ahead);
		}
	}
	if (City) City->ShowRoute(Points);
}
void ACallowayMode::Ride(int32 Location)
{
	if (bStay) { Say(TEXT("Erst hinaus auf die Straße.")); return; }
	if (InCombat() || bFadeOut) { Say(TEXT("Erst, wenn die Straße frei ist.")); return; }
	if (Game().Wanted() > 0) { Say(TEXT("Erst die Polizei abhängen.")); return; }
	if (!Game().Businesses.count(Location)) return;
	FadeRide = Location; bFadeOut = true; Blip(TEXT("Wagen")); SetUi(ECallowayUi::Play);
}
void ACallowayMode::UpdateFade(float DeltaSeconds)
{
	if (Reel) return; // die Filmszene blendet selbst
	if (GetWorld()->GetTimeSeconds() < CardUntil) { FadeAlpha = 1.f; return; }
	// Erst aufblenden, wenn rundum alles steht: Haeuser, Bilder, Autos und Leute, siehe CallowayVorladen.cpp
	if (bFadeOut || FadeAlpha < 1.f) { BlackTime = 0.f; FillTries = 0; }
	else { BlackTime += DeltaSeconds; FillTown(); if (BlackTime < .45f || (!Prepared(true) && BlackTime < Patience())) return; bOpened = true; }
	FadeAlpha = FMath::Clamp(FadeAlpha + (bFadeOut ? 1.8f : -1.1f) * DeltaSeconds, 0.f, 1.f);
	if (!bFadeOut || FadeAlpha < 1.f) return;
	bFadeOut = false; FCallowayTakt::Schwarz();
	if (FadeRide == FadeDoor) { FadeRide = FadeRevive; WalkIn(); }
	else if (FadeRide == FadeBoat) { FadeRide = FadeRevive; BoatHome(); }
	else if (FadeRide == FadeHouse) { FadeRide = FadeRevive; HouseCut(); }
	else if (FadeRide == FadeTest) { FadeRide = FadeRevive; EndTest(); }
	else if (FadeRide == FadeCut) { FadeRide = FadeRevive; FinishCut(); }
	else if (FadeRide == FadeReel) FadeRide = FadeRevive; // schwarz, gleich faengt der Film an
	else if (FadeRide >= 0)
	{
		// Eine kurze Strecke vor dem Ziel aussteigen, der Auftritt gehoert dazu.
		OutOfCar();
		const FVector Door = ACallowayCity::LocationPoint(FadeRide), P = ACallowayCity::Clearing(ACallowayCity::Off(Door, FVector(-1500, 0, 110))); const FRotator Look = ACallowayCity::Facing(Door, 0.f);
		Boss->TeleportTo(P, Look); PlaceTeam(P, Look.Yaw); CallCar();
		if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) PC->SetControlRotation(FRotator(-6, Look.Yaw, 0));
		FadeRide = -1;
	}
	else if (FadeRide == FadeArrest || FadeRide == FadeSleep)
	{
		const bool bSleep = FadeRide == FadeSleep; FadeRide = FadeRevive; if (Boss->bDown) { Game().OnBossDown(); LastKey.Reset(); DownSince = -1.f; } Boss->Revive();
		ArrestStep = 0; Boss->bCuffed = false; AngryUntil = -9.f; for (ACallowayFighter* O : Officers) if (O) O->Destroy(); Officers.Reset();
		if (!bSleep) { CardTitle = TEXT("Fünf Stunden später"); CardText = TEXT("Eine Zelle, ein kalter Kaffee und eine Geldbuße."); CardUntil = GetWorld()->GetTimeSeconds() + 3.6f; FadeAlpha = 1.f; }
		OutOfCar();
		Hours = bSleep ? calloway::UhrBis(Hours, 8.0) : Hours + 5.0; UpdateWorld(0.f, true); // ausgeschlafen ist es Morgen, auf der Wache vergeht die halbe Nacht
		const int32 Flat = calloway::FindEstate(Game().Home);
		const FVector Door = Flat >= 0 ? ACallowayCity::EstatePoint(Flat) : ACallowayCity::HideoutPoint(FMath::Max(0, static_cast<int32>(calloway::FindHideout(Game().Home)))), P = ACallowayCity::Off(Door, FVector(0, -150, 110)); const FRotator Look = ACallowayCity::Facing(Door, -90.f);
		Boss->TeleportTo(P, Look); PlaceTeam(P, Look.Yaw); CallCar(); Save();
		const calloway::FPoliceTalk& T = calloway::PoliceTalk();
		if (!bSleep) Speak(Game().KnownToPolice() ? T.Arrest : T.ArrestStranger, false); else if (!T.Home.empty()) Mutter(T.Home[static_cast<size_t>(Shouts++) % T.Home.size()]);
	}
	else
	{
		// Er steht ein Stueck weiter hinten wieder auf, auf seinem eigenen Weg, nie an einem anderen Ort
		const FVector Fell = Boss->GetActorLocation(); Game().OnBossDown(); LastKey.Reset(); Boss->Revive(true); DownSince = -1.f; bool bBack = false;
		for (int32 I = 0; I < Trail.Num() && !bBack; ++I) if (FVector::Dist2D(Trail[I], Fell) < 6000.0) bBack = Boss->TeleportTo(FVector(Trail[I].X, Trail[I].Y, FMath::Max(112.0, Trail[I].Z + 16.0)), FRotator(0, (Fell - Trail[I]).Rotation().Yaw, 0));
		if (!bBack) SetOnStreet(Fell);
		Trail.Reset(); PlaceTeam(Boss->GetActorLocation(), Boss->GetActorRotation().Yaw);
	}
}

// ---------------------------------------------------------------- Offene Stadt

/** Baut den gewaehlten Wagen neu, wenn sich Wagen oder Lack geaendert haben. Er steht danach genau dort, wo der alte stand. */
void ACallowayMode::SyncCar()
{
	const FString Key = FString::Printf(TEXT("%s/%d"), *UStr(Game().Car), Game().CarColor());
	if ((Car && Key == CarKey) || Boss->bDown) return;
	const bool bWas = bDriving, bCame = CarComes(); if (bCame) EndFetch();
	OutOfCar(); DropStolen();
	const bool bHad = Car != nullptr; const FTransform T = bHad ? Car->GetActorTransform() : FTransform(FRotator::ZeroRotator, FVector::ZeroVector);
	if (Car) Car->Destroy();
	const calloway::FCarType& C = Game().CarType(); CarKey = Key;
	Car = ACallowayCar::Make(GetWorld()); if (!Car) return; Car->Paint(CallowayRgb(Game().CarColor()), true, C.Form); Car->Plate(ACallowayCar::PlateOwn + calloway::FindCar(C.Id)); Car->Tune(C.TopKmh / .036f, C.Accel, C.Turn);
	if (bHad) Car->SetActorTransform(T);
	if (bWas) EnterOrLeaveCar(); else if (bCame) bAskedFor = true; // war er gerade unterwegs, wird auch der neue gebracht, sobald keiner hinsieht
}
void ACallowayMode::SyncOutfit()
{
	const calloway::FGame& G = Game(); const FString Key = UStr(G.Worn[0] + "/" + G.Worn[1] + "/" + G.Worn[2]) + (G.InPast() ? TEXT("/jung") : TEXT("")) + (NoHatYet() ? TEXT("/ohne") : TEXT(""));
	if (Key == OutfitKey) return;
	OutfitKey = Key; WearOutfit(*Boss); Boss->Shave(G.InPast() && !bPhotos); if (NoHatYet()) Boss->Headwear(false); // der junge Lucian ist glatt rasiert, der Bart kommt erst nach den zwoelf Jahren
}
bool ACallowayMode::NoHatYet() const
{
	const calloway::FGame& G = Game(); if (bPhotos || G.Active != -1 || !G.InPast()) return false; // der Fotolauf zeigt ihn mit Hut
	const std::vector<calloway::FStep>& All = G.Mission().Steps; for (size_t I = static_cast<size_t>(G.StepIndex); I < All.size(); ++I) if (All[I].Kind == calloway::EStep::Film && All[I].Who == "hut") return true;
	return false;
}
void ACallowayMode::WearOutfit(ACallowayFighter& Who) const
{
	const calloway::FGame& G = Game(); const auto Tone = [&G](int32 Slot, const FLinearColor& Start) { const int32 I = calloway::FindGood(G.Worn[Slot]); return I < 0 ? Start : CallowayRgb(calloway::Goods()[static_cast<size_t>(I)].Color); };
	const std::string& Hat = G.Worn[1];
	Who.SetOutfit(Tone(0, FLinearColor(.012f, .015f, .03f)), Tone(1, FLinearColor(.012f, .012f, .016f)), Hat == "melone" ? 1 : Hat == "zylinder" ? 2 : Hat == "strohhut" ? 3 : 0, !G.Worn[2].empty(), Tone(2, FLinearColor(.01f, .01f, .01f)));
}
void ACallowayMode::Tune(const std::string& Station) { if (Game().SetRadio(Station)) { SyncRadio(); Save(); } }
/** Startet den gewaehlten Sender. Im Gespraech wird er leiser, im Wagen lauter. */
void ACallowayMode::SyncRadio()
{
	// In der Vorgeschichte gibt es die Radio-App noch nicht. Im Wagen laeuft trotzdem leise Musik, damit es auf der Fahrt nicht still ist.
	const float Now = GetWorld()->GetTimeSeconds(); const bool bCarRadio = Ui != ECallowayUi::Menu && Boss && Game().Radio.empty() && Game().InPast() && !Reel && (bDriving || bCarTune); if (bDriving) CarTuneAt = Now; bCarTune = bCarRadio && Now - CarTuneAt < 1.f;
	FString Name; if (bCarRadio && bCarTune) Name = TEXT("Radio_Samt"); for (const calloway::FStation& S : calloway::Stations()) if (S.Id == Game().Radio) Name = UStr(S.Sound);
	if (Name != RadioKey) { RadioKey = Name; if (MusicPlayer) { MusicPlayer->Stop(); MusicPlayer = nullptr; } if (!Name.IsEmpty()) Loop(MusicPlayer, *Name, 1.f); }
	const float Loud = Ui == ECallowayUi::Talk ? .1f : bDriving ? (Now < ChatUntil + .3f ? .2f : .55f) : Name == TEXT("Musik") ? .35f : bCarTune ? .05f : .22f; MusicNow = FMath::FInterpTo(MusicNow, Loud, GetWorld()->GetDeltaSeconds(), 3.f); // redet jemand im Wagen, wird die Musik leiser
	if (MusicPlayer) MusicPlayer->SetVolumeMultiplier(MusicNow * FMath::Max(.001f, UCallowayInstance::Options().MusicLevel()));
}
void ACallowayMode::RestoreSave() { if (Ui == ECallowayUi::Menu) Instance().SwapOldSave(); }
void ACallowayMode::SoundCheck() { SyncRadio(); if (Boss) UpdateAmbience(0.f); }
/** Was die Stadt gerade von sich gibt: Verkehr ueberall, dazu Hafen, Bahnhof, Menschen, Fabrik und die Baesse vor den Clubs. */
void ACallowayMode::UpdateAmbience(float DeltaSeconds)
{
	enum { Stadt, Hafen, Bahnhof, Menge, Club, Traufe, Industrie, Anzahl };
	static const TCHAR* Names[Anzahl] = {TEXT("Amb_Stadt"), TEXT("Amb_Hafen"), TEXT("Amb_Bahnhof"), TEXT("Amb_Menge"), TEXT("Amb_Club"), TEXT("Amb_Traufe"), TEXT("Amb_Industrie")};
	if (Beds.Num() != Anzahl) { Beds.SetNum(Anzahl); BedLevel.SetNum(Anzahl); }
	const FVector B = View()->GetActorLocation(); const int32 Part = BossDistrict();
	static const std::string Land; const std::string& D = Part < 0 ? Land : calloway::Districts()[static_cast<size_t>(Part)].Id;
	const bool bWater = D == "hafen" || D == "kanal" || D == "speicher", bQuiet = Part < 0 || D == "villen";
	float Want[Anzahl] = {bQuiet ? .25f : .6f, D == "hafen" ? .8f : bWater ? .4f : 0.f, D == "bahnhof" ? .5f : 0.f, D == "theater" || D == "galerie" || D == "casino" || D == "oper" || D == "altstadt" ? .3f : 0.f, 0.f, (bQuiet ? .5f : .28f) * FMath::Max(Heaven.Regen, Heaven.Nass * .45f), D == "kessel" ? .7f : D == "speicher" ? .35f : 0.f};
	for (int32 I = 0; I < static_cast<int32>(calloway::Estates().size()); ++I) if (calloway::Estates()[static_cast<size_t>(I)].Club) Want[Club] = FMath::Max(Want[Club], 1.f - static_cast<float>(FVector::Dist2D(ACallowayCity::EstatePoint(I), B)) / 4500.f);
	const float Level = UCallowayInstance::Options().WorldLevel(); const bool bTalk = Ui == ECallowayUi::Talk; const float Duck = (bDriving ? .3f : 1.f) * (bInRoom || (Reel && !Reel->Raum.empty() && Reel->Raum != "Friedhof" && Reel->Raum != "Kai" && Reel->Raum != "Deck") ? .16f : bTalk ? .45f : bShopIn || bHouseIn ? .4f : 1.f);   // im Wagen gedaempft, unter Gespraechen leiser
	for (int32 I = 0; I < Anzahl; ++I)
	{
		BedLevel[I] = FMath::FInterpTo(BedLevel[I], Want[I] * Duck, DeltaSeconds, .9f);
		if (BedLevel[I] < .01f) { if (Beds[I]) { Beds[I]->Stop(); Beds[I] = nullptr; } continue; }
		if (!Beds[I]) Loop(Beds[I], Names[I], 1.f);
		if (Beds[I]) Beds[I]->SetVolumeMultiplier(FMath::Max(.001f, BedLevel[I] * Level));
	}
	if (RainPlayer) RainPlayer->SetVolumeMultiplier(FMath::Max(.001f, (bDriving ? .5f : bInRoom ? .14f : bShopIn || bHouseIn ? .22f : bTalk ? .6f : 1.f) * FMath::Sqrt(Heaven.Regen) * Level));
	const float Now = GetWorld()->GetTimeSeconds(); const auto Around = [&B](float Far) { const float A = FMath::FRandRange(0.f, 6.283f); return B + FVector(FMath::Cos(A) * Far, FMath::Sin(A) * Far, 150.f); };
	if (bDriving && Car) Car->DrivenAt = Now; // solange er drin sitzt, laeuft der Motor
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
	const int32 L = Game().MissionLocation(); Out.Bezirk = BossDistrict();
	if (!bWaypoint && L < 0) return;
	const FVector T = bWaypoint ? Waypoint : GoalPoint(L); Out.bZiel = true; Out.Ziel = {static_cast<float>(T.X) / 100.f, static_cast<float>(T.Y) / 100.f};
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
	const FVector B = Boss->GetActorLocation(); SpotShop = SpotHideout = SpotEstate = -1; if (bStay) return; if (Game().InPast() && !bPhotos) { SyncShow(-1); RestKeeper(); for (ACallowayFighter* X : Shopmen) if (X) X->Destroy(); Shopmen.Reset(); ShopmenAt.Reset(); KeeperShop = -1; return; } // in der Vorgeschichte kennt ihn hier noch keiner
	int32 Close = -1; double Far = 6000.0;
	for (int32 I = 0; I < static_cast<int32>(calloway::Shops().size()); ++I) { const double D = FVector::Dist2D(ACallowayCity::ShopPoint(I), B); if (D < Far) { Far = D; Close = I; } }
	if (bShopIn && ShopNow >= 0) Close = ShopNow; // tief in einem grossen Haus liegt sonst die Tuer des Nachbarn naeher
	const bool bWalkIn = Close >= 0 && City && City->WalkIn(Close); if (!bDriving && Close >= 0 && Far < 330.0 && !bWalkIn) SpotShop = Close; // in echte Laeden geht man hinein
	if (!bDriving && SpotShop < 0) for (int32 I = 0; I < static_cast<int32>(calloway::Hideouts().size()); ++I) if (FVector::Dist2D(ACallowayCity::HideoutPoint(I), B) < 330.0) SpotHideout = I;
	if (!bDriving && SpotShop < 0 && SpotHideout < 0) for (int32 I = 0; I < static_cast<int32>(calloway::Estates().size()); ++I) if (FVector::Dist2D(ACallowayCity::EstatePoint(I), B) < 330.0) SpotEstate = I;
	// Die Wagen vor dem Autohaus stehen schon da, wenn er noch weit weg ist, und gehen erst, wenn er weiter weg ist
	int32 Dealer = -1; double DealerFar = 15000.0; for (int32 I = 0; I < static_cast<int32>(calloway::Shops().size()); ++I) if (calloway::Shops()[static_cast<size_t>(I)].Kind == calloway::EShop::Auto) { const double D = FVector::Dist2D(ACallowayCity::ShopPoint(I), B) - (I == ShowShop ? 3000.0 : 0.0); if (D < DealerFar) { DealerFar = D; Dealer = I; } }
	SyncShow(Dealer);
	// Weit weg oder ausser Sicht: der geht. Sonst bleibt jeder in seinem Laden, auch wenn ein anderer gerade naeher ist
	for (int32 I = Shopmen.Num() - 1; I >= 0; --I)
	{
		ACallowayFighter* X = Shopmen[I]; const double D = FVector::Dist2D(ACallowayCity::ShopPoint(ShopmenAt[I]), B);
		if (!X || D > 14000. || (D > (X->bDown ? 3500. : 10000.) && !InSight(X->GetActorLocation()))) { if (X) X->Destroy(); Shopmen.RemoveAt(I); ShopmenAt.RemoveAt(I); }
	}
	if (Close != KeeperShop) { RestKeeper(); BringKeeper(Close); if (!Keeper && Close >= 0) Keeper = NewKeeper(Close); return; }
	// Je Aufruf hoechstens einer, der naechste zuerst und nie vor den Augen
	int32 Next = -1; double Near = 9000.; if (Shopmen.Num() < 5) for (int32 I = 0; I < static_cast<int32>(calloway::Shops().size()); ++I)
	{
		const FVector P = ACallowayCity::ShopPoint(I); const double D = FVector::Dist2D(P, B); if (D < Near && I != Close && !ShopmenAt.Contains(I) && (D > 6000. || !InSight(P)) && KeeperFree(I)) { Near = D; Next = I; }
	}
	if (Next >= 0) if (ACallowayFighter* X = NewKeeper(Next)) { Shopmen.Add(X); ShopmenAt.Add(Next); }
}
void ACallowayMode::RestKeeper() { if (Keeper && KeeperShop >= 0) { Shopmen.Add(Keeper); ShopmenAt.Add(KeeperShop); } else if (Keeper) Keeper->Destroy(); Keeper = nullptr; }
void ACallowayMode::BringKeeper(int32 Shop) { KeeperShop = Shop; if (const int32 I = ShopmenAt.IndexOfByKey(Shop); I != INDEX_NONE) { Keeper = Shopmen[I]; Shopmen.RemoveAt(I); ShopmenAt.RemoveAt(I); } }
void ACallowayMode::DropShopman(const FString& Name) { for (int32 I = Shopmen.Num() - 1; I >= 0; --I) if (Shopmen[I] && Shopmen[I]->DisplayName == Name) { Shopmen[I]->Destroy(); Shopmen.RemoveAt(I); ShopmenAt.RemoveAt(I); } }
/** Es gibt jeden nur einmal: Wer gerade anderswo unterwegs ist, steht nicht auch noch im Laden. */
bool ACallowayMode::KeeperFree(int32 Shop) const
{
	const FString Name = UStr(calloway::Shops()[static_cast<size_t>(Shop)].Keeper);
	for (const ACallowayFighter* X : {Partner.Get(), Rider.Get(), Goes.Get(), MaraWalk.Get(), Waiting.Get(), Keeper.Get()}) if (X && X->DisplayName == Name) return false;
	for (const ACallowayFighter* X : Shopmen) if (X && X->DisplayName == Name) return false;
	return true;
}
ACallowayFighter* ACallowayMode::NewKeeper(int32 Close)
{
	const FString Name = UStr(calloway::Shops()[static_cast<size_t>(Close)].Keeper); const FCallowayLook Look = CallowayLookOf(Name);
	if (!KeeperFree(Close)) return nullptr;
	ACallowayFighter* Man = SpawnFighter(KeeperPoint(Close)); if (!Man) return nullptr;
	Man->Setup(ECallowayRole::Civilian, {100.f, 0.f, 1.f}, FLinearColor::MakeFromHSV8(static_cast<uint8>(Close * 61 % 256), 90, 70), false, Look.bWoman || Name.Contains(TEXT("in ")), Name); Man->SetActorRotation(ACallowayCity::Facing(ACallowayCity::ShopPoint(Close), City && City->WalkIn(Close) ? -90.f : -120.f)); Man->VoicePitch = 1.f; return Man;
}
void ACallowayMode::OpenPlace(int32 Shop, int32 Hideout, int32 Estate)
{
	if (InCombat() || (Shop >= 0 && !Game().ShopOpen(Shop))) { Say(Game().Wanted() >= 2 ? TEXT("Die Tür bleibt zu, solange die Polizei dich jagt.") : TEXT("Nicht jetzt.")); return; }
	PlaceShop = Shop; PlaceHideout = Shop >= 0 ? -1 : Hideout; PlaceEstate = Shop >= 0 || Hideout >= 0 ? -1 : Estate; bThanked = false; Blip(Shop >= 0 ? TEXT("Ladentuer") : TEXT("Tippen"));
	if (Shop >= 0 && Game().VisitShop(Shop)) { bThenPlace = true; Speak(calloway::Shops()[static_cast<size_t>(Shop)].Hello, false); return; }
	SetUi(ECallowayUi::Place); if (Widget.IsValid()) Widget->Refresh();
}
void ACallowayMode::BuyHere(int32 Good) { if (OpenShop() >= 0) BuyGood(PlaceShop, Good); }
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
void ACallowayMode::PlayerShot() { if (Game().OnShot(bPoliceNear, bPoliceNear)) { if (bPoliceNear) Law.Meldung({View()->GetActorLocation().X * .01, View()->GetActorLocation().Y * .01}); else Crime(calloway::ECrime::Schuss, View()->GetActorLocation(), true); } PanicUntil = GetWorld()->GetTimeSeconds() + 6.f; FleeUntil = PanicUntil + 2.f; }
void ACallowayMode::Reload() { Game().Reload(); }
void ACallowayMode::NextGun() { if (Game().NextGun()) { Blip(TEXT("Tippen")); Say(UStr(Game().Gun().Name), 1.2f); } }
void ACallowayMode::UpdatePolice(float DeltaSeconds)
{
	calloway::FGame& G = Game(); if (Boss->bDown || bFadeOut) return;
	if (bStay) { for (ACallowayCar* C : Traffic) if (C && C->IsPolice()) C->Hunt(nullptr); bPoliceNear = bPoliceSees = false; Law.Weiter(DeltaSeconds, G.Wanted() > 0, false, Law.Ort, false); G.OnPolice(DeltaSeconds, false, false); return; } // hier sucht ihn keiner
	const float Now = GetWorld()->GetTimeSeconds(); const FVector B = View()->GetActorLocation();
	const double Pace = bDriving ? FMath::Abs(Car->Speed) : Boss->GetVelocity().Size2D();
	if (ACallowayCar* Hit = Car->Rammed.Get()) { Car->Rammed = nullptr; if (Hit->IsPolice() && Now > NextRam) { NextRam = Now + 3.f; KnownCar = Car; Report(calloway::ECrime::StreifeGerammt, B); } }
	// Die naechsten Streifen fahren hin, so viele wie die Stufe sagt. Sie schiessen nie, sie nehmen nur fest. Wo er ist, wissen sie nur, solange ihn einer sieht.
	namespace Po = calloway::polizei; const bool bJagd = Law.Phase == Po::EPhase::Jagd; const FVector Scene = bJagd ? B : LawPlace();
	TArray<ACallowayCar*> Patrols; for (ACallowayCar* C : Traffic) if (C && C->IsPolice()) Patrols.Add(C);
	const FVector Aim = G.Wanted() > 0 ? Scene : B;
	// Wer am schnellsten da ist, faehrt hin: gerechnet ab der naechsten Kreuzung, nicht Luftlinie. Wer schon unterwegs ist, bleibt dran.
	const auto Cost = [&Aim, bJagd](const ACallowayCar& X)
	{
		double D = FVector::Dist2D(X.GetActorLocation(), Aim); if (!bJagd && X.On().Da()) { const calloway::FPoint& P = calloway::netz::Knoten()[static_cast<size_t>(calloway::fluss::Ziel(X.On()))].P; D = FMath::Min(D * 3., X.ToCorner() + FVector::Dist2D(FVector(P.X * 100., P.Y * 100., 0.), Aim)); }
		return D - (X.OnDuty() ? bJagd ? 5000. : 20000. : 0.);
	};
	Patrols.Sort([&Cost](const ACallowayCar& X, const ACallowayCar& Y) { if (X.bCopDrives != Y.bCopDrives) return X.bCopDrives; return Cost(X) < Cost(Y); });
	bPoliceNear = false; bool bThere = false; for (const ACallowayCar* C : Patrols) { bPoliceNear |= FVector::Dist2D(C->GetActorLocation(), B) < 8000.0; bThere |= FVector::Dist2D(C->GetActorLocation(), LawPlace()) < Po::kAngekommen * 100.0; }
	const int32 Hunters = ArrestStep > 0 ? 2 : G.PoliceOn() ? static_cast<int32>(G.Wanted()) : 0;
	for (int32 I = 0; I < Patrols.Num(); ++I)
	{
		ACallowayCar& C = *Patrols[I]; const auto Stop = [&C]() { C.Gap = 1.f; C.GapPace = 0.f; C.Aside = 0.f; };
		if (!C.bCopDrives || !C.bCopRides) Stop(); // sie warten auf ihre Leute
		if (I >= Hunters || (Law.Phase == Po::EPhase::Ruhe && ArrestStep == 0)) { C.Hunt(nullptr); continue; }
		if (bJagd || ArrestStep > 0) { C.Hunt(View()); if (Pace < 500.0 && FVector::Dist2D(C.GetActorLocation(), B) < 1300.0) Stop(); continue; }
		const Po::V2 To = Law.Ziel(I, Law.Ort); C.SendTo(FVector(To.X * 100.0, To.Y * 100.0, 0.0), Law.Unterwegs());
		if (I == 0 && FVector::Dist2D(C.GetActorLocation(), Scene) < 2400.0) Stop(); // die erste haelt am Tatort, ihre Leute steigen aus
	}
	if (ArrestStep > 0) return;
	const bool bHeld = UpdateOfficers(Patrols, Hunters) && Now >= AngryUntil; ArmOfficers(); Roadblock(); for (const ACallowayFighter* O : Officers) bPoliceNear |= O && !O->IsKnockedDown() && FVector::Dist2D(O->GetActorLocation(), B) < 4500.0;
	const bool bWasSeen = G.Seen();
	if (Now > NextCopLook) { NextCopLook = Now + .15f; bPoliceSees = Hunters > 0 && CopSees(); if (bPoliceSees && bDriving) KnownCar = Car; }
	bPoliceSees &= Hunters > 0; Law.Weiter(DeltaSeconds, Hunters > 0, bPoliceSees, {B.X * .01, B.Y * .01}, bThere); if (Law.Haelt()) G.StillLooking();
	if (G.OnPolice(DeltaSeconds, bPoliceSees, bHeld)) { BeginArrest(); return; }
	const auto& Cries = calloway::PoliceTalk().Shouts;
	if (G.Seen() && !bWasSeen && Now > NextShout && !Cries.empty()) { NextShout = Now + 14.f; Blip(TEXT("Tippen")); PoliceSay(Cries); }
}

/** Klingelt es, schaut Lucian kurz aufs Telefon. Offen haelt er es vor sich, im Gespraech am Ohr. */
void ACallowayMode::UpdatePhone()
{
	const float Now = GetWorld()->GetTimeSeconds(); const bool bRings = Ringing(); if (bRings && !bRang) RingSince = Now; bRang = bRings;
	if (Dialing()) { Boss->Phone = DialUntil - Now > 2.3f ? ECallowayPhone::Look : ECallowayPhone::Ear; return; } // tippen, dann ans Ohr
	if (AsideCall()) { Boss->Phone = AsideRings() ? ECallowayPhone::Look : ECallowayPhone::Ear; return; }
	Boss->Phone = OnPhoneCall() || (bPhotos && PhotoStep == 46) ? ECallowayPhone::Ear : Ui == ECallowayUi::Phone || (bRings && Now - RingSince < 5.f) ? ECallowayPhone::Look : ECallowayPhone::Away;
}
/** Wer als Naechstes im Weg der Faust steht: Gegner zuerst, dann Passanten. */
ACallowayFighter* ACallowayMode::InReach(float Reach, float Cone) const
{
	const FVector B = Boss->GetActorLocation(), F = Boss->GetActorForwardVector(); ACallowayFighter* Best = nullptr; double Far = Reach; const TArray<TObjectPtr<ACallowayFighter>> None; const bool bSneaks = Sneaks();
	for (const TArray<TObjectPtr<ACallowayFighter>>* List : {bSneaks ? &Suspects : &None, &Enemies, &Officers, &Walkers, &ShopGuests})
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
	if (Suspects.Contains(X)) { if (TakeDown(*X)) return; }
	// Vier Schlaege je Gegner, damit ist die Faust nie besser als eine Waffe
	X->Flinch(1.f, Boss->PunchedRight() ? 1.f : -1.f);
	if (Enemies.Contains(X)) { X->Hurt(X->Stats.Health * .26f); return; }
	if (Officers.Contains(X)) Resist();
	X->KnockDown(Way); if (Walkers.Contains(X)) Shout(*X, calloway::ERuf::Schlag, true); PanicUntil = FMath::Max(PanicUntil, static_cast<float>(GetWorld()->GetTimeSeconds()) + 4.f); Crime(calloway::ECrime::Schlag, X->GetActorLocation(), false, X);
}
void ACallowayMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	FCallowayTakt::Bild(DeltaSeconds, Boss && Ui != ECallowayUi::Menu && FadeAlpha < .05f && !bPhotos && !bWarm, Boss ? Boss->GetActorLocation() : FVector::ZeroVector, Traffic.Num(), Walkers.Num()); const FCallowayTakt::FMessung Takt(FCallowayTakt::Rest);
	// Unreal setzt sein eigenes Zeichen beim Start und beim Wechsel des Fensters noch einmal, darum mehrmals
	if (static int32 Named = 0; Named < 6) { static float NameAt = 0.f; static constexpr float Waits[] = {1.f, 2.f, 5.f, 12.f, 40.f, 0.f}; if (const float Real = GetWorld()->GetRealTimeSeconds(); Real >= NameAt || Real < NameAt - 60.f) { NameAt = Real + (UCallowayInstance::OwnWindow(GetWorld()) ? Waits[Named++] : .2f); } }
	if (bPhotos) TakePhotos(DeltaSeconds); if (bWarm) WarmUp(DeltaSeconds);
	UpdateWorld(DeltaSeconds);
	// Unter 56 Bildern je Sekunde werden es langsam weniger Leute und Wagen, darueber wieder mehr
	FrameTime = FMath::Lerp(FrameTime, FMath::Min(DeltaSeconds, .05f), 1.f - FMath::Exp(-1.2f * DeltaSeconds)); /* gleich schnell bei jeder Bildrate */ Crowd = FMath::Clamp(Crowd + (FrameTime > 1.f / 56.f ? -.05f : FrameTime < 1.f / 59.4f ? .015f : 0.f) * DeltaSeconds, .45f, 1.f);
	if (Ui == ECallowayUi::Menu && Boss) FrameMenu();
	if (Ui == ECallowayUi::Menu || !Boss) return;
	const float Now = GetWorld()->GetTimeSeconds(); calloway::FGame& G = Game();
	if (G.InPast()) G.Heat = 0.f; // in der Vorgeschichte sucht ihn noch keiner
	FilmBars = FMath::FInterpConstantTo(FilmBars, Ui == ECallowayUi::Talk && !bCall && !bLoose && Partner ? 1.f : 0.f, DeltaSeconds, 2.2f); if (Reel || Now < CardUntil) FilmBars = 1.f;
	UpdateFade(DeltaSeconds); SyncRadio(); UpdateAmbience(DeltaSeconds); UpdatePhone(); UpdateFists(); UpdateBoarding(); UpdateFetch(); UpdateRiders(); UpdateHouse(DeltaSeconds); UpdateMara(); UpdateShop(DeltaSeconds); UpdateCover(); UpdateWitness(); UpdateArrest(DeltaSeconds); UpdateRoom(DeltaSeconds);
	FilmLook(Reel || (Ui == ECallowayUi::Talk && !bCall && !bLoose));
	if (!Reel && (Ui == ECallowayUi::Play || Ui == ECallowayUi::Phone) && Now > ShotAt + .15f) FilmLight(false); // das Filmlicht gehoert nur zur Filmkamera, sonst leuchtet das Gesicht beim Herumlaufen grell
	if (Reel) TickReel(DeltaSeconds);
	else if (Ui == ECallowayUi::Talk)
	{
		LineTime += DeltaSeconds; PlayCues(false); StepThirds(DeltaSeconds); Frame();
		if (bCall) { UpdateTraffic(); UpdateWalkers(); UpdateStruck(); UpdateWater(DeltaSeconds); UpdateStuck(DeltaSeconds); if (Now > NextNavi) { NextNavi = Now + .3f; UpdateNavi(); UpdateNaviText(); } } // am Telefon laeuft die Stadt weiter
		if (!bChoosing && LineTime > LineLength) NextLine();
	}
	else
	{
		// Wo die Stadt gedehnt ist, sind die Strassen laenger. Dort laeuft die Rennuhr langsamer, damit nichts schwerer wird.
		G.OnTick(G.Step().Kind == calloway::EStep::Race ? (Boss->IsBoarding() ? 0.f : DeltaSeconds) / FMath::Max(1.f, ACallowayCity::Stretch(Boss->GetActorLocation())) : DeltaSeconds, StepActive());
		if (Thirds.Num()) StepThirds(DeltaSeconds); // wer im Raum noch auf dem Weg ist, kommt an
		SyncStep(); SyncGuards(); UpdateFighters(); SyncStep(); UpdateMission(); SyncStep(); UpdateWatch(DeltaSeconds);
		UpdateFuneral(DeltaSeconds); UpdateBrolly(); UpdateTraffic(); UpdateWalkers(); UpdateStruck(); UpdateWater(DeltaSeconds); UpdateStuck(DeltaSeconds); UpdatePolice(DeltaSeconds); UpdateTest(); FrameShow(DeltaSeconds); UpdateRide(); UpdateVisit(); UpdateBeside(); UpdateCompany(); UpdatePlan(); UpdateQuips(DeltaSeconds); if (!bStay) UpdateStreetStory(); if (bStay && bSeated && RoomGo == 0) FrameSeat(DeltaSeconds); else if (bBench) FrameBench(DeltaSeconds); SyncCar(); SyncOutfit();
		if (G.OnRoam(DeltaSeconds, bDriving && FMath::Abs(Car->Speed) > 500.f, NearestLocation())) Loop(RingPlayer, TEXT("Klingeln"), .8f);
		if (RingPlayer && !G.Offered() && (bTalksBeside || G.Step().Kind != calloway::EStep::Call)) { RingPlayer->Stop(); RingPlayer = nullptr; }
		if (Now > NextSpot) { NextSpot = Now + .2f; const FCallowayTakt::FMessung Laden(FCallowayTakt::Laeden); UpdateSpots(); }
		const bool bNowReloads = G.ReloadLeft() > 0.f; if (bNowReloads && !bReloads) { Blip(TEXT("Nachladen")); Boss->PlayReload(G.ReloadLeft()); } bReloads = bNowReloads;
		if (Ui == ECallowayUi::Place && (Boss->bDown || InCombat() || (PlaceShop >= 0 && !G.ShopOpen(PlaceShop)))) SetUi(ECallowayUi::Play);
		if (Now > NextNavi) { NextNavi = Now + .3f; UpdateNavi(); UpdateNaviText(); }
		if (Now > NextPages) { NextPages = Now + .2f; if (!bStay) UpdatePages(); }
		if (Boss->bDown && DownSince < 0.f) { DownSince = Now; bFadeOut = true; const bool bPolice = Now < AngryUntil && Enemies.Num() == 0; if (bPolice) G.Arrest(); FadeRide = bPolice ? FadeArrest : FadeRevive; Say(bPolice ? TEXT("Die Polizei hat dich erwischt.") : Guards.Num() == 0 ? TEXT("Kurz durchatmen.") : TEXT("Deine Leute ziehen dich raus."), 4.f); }
	}
	if (Now > ToastUntil)
	{
		ToastText.Reset();
		if (!G.Notices.empty() && ArrestStep == 0 && !Reel) { const bool bApp = G.Notices.front().Title.rfind("Neue App", 0) == 0; ToastText = UStr(G.Notices.front().Title + "\n" + G.Notices.front().Text); G.Notices.erase(G.Notices.begin()); ToastUntil = Now + (bApp ? 5.f : 3.6f); Blip(bApp ? TEXT("Tippen") : TEXT("Erfolg")); }
	}
}

// ---------------------------------------------------------------- Steuerung
void ACallowayPlayer::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	ACallowayMode* Mode = GetWorld()->GetAuthGameMode<ACallowayMode>();
	ACallowayFighter* Boss = Cast<ACallowayFighter>(GetPawn());
	if (!Mode || !Boss || Mode->TakesPhotos()) return;
	if (Mode->Ui == ECallowayUi::Menu || Mode->Paused()) { Mode->MenuKeys(*this); return; }
	const FCallowayOptions& O = UCallowayInstance::Options(); const auto Hit = [this, &O](ECallowayKey A) { return WasInputKeyJustPressed(O.Key(A)); };
	if (WasInputKeyJustPressed(EKeys::Escape) || WasInputKeyJustPressed(EKeys::Gamepad_Special_Right)) { Mode->PauseGame(); return; }
	if (Hit(ECallowayKey::Save)) Mode->Say(Mode->Save() ? TEXT("Gespeichert") : TEXT("Speichern hat nicht geklappt"), 1.6f);
	const bool bAct = Hit(ECallowayKey::Interact) || WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Left);
	if (Mode->InReel())
	{
		if (WasInputKeyJustPressed(EKeys::Enter) || WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Right)) Mode->SkipReel(true);
		else if (bAct || WasInputKeyJustPressed(EKeys::SpaceBar) || WasInputKeyJustPressed(EKeys::LeftMouseButton) || WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom)) Mode->SkipReel(false);
		return;
	}
	if (Mode->Ui == ECallowayUi::Talk)
	{
		// Am Telefon geht das Leben weiter: fahren oder herumlaufen
		const bool bRolls = Mode->OnPhoneCall() && Mode->Driving(); if (bRolls) Drive(*Mode->GetCar(), DeltaTime); else if (Mode->OnPhoneCall() && !Mode->Sits()) { if (Mode->Indoors()) Roam(*Mode, *Boss, DeltaTime); else Wander(*Mode, *Boss, DeltaTime); }
		if (Mode->ShowsChoices())
		{
			const FKey Keys[] = {EKeys::One, EKeys::Two, EKeys::Three};
			const FKey Pads[] = {EKeys::Gamepad_FaceButton_Bottom, EKeys::Gamepad_FaceButton_Right, EKeys::Gamepad_FaceButton_Top};
			for (int32 I = 0; I < 3; ++I) if (WasInputKeyJustPressed(Keys[I]) || WasInputKeyJustPressed(Pads[I])) { Mode->Choose(I); break; }
		}
		else if (bAct || (!bRolls && (WasInputKeyJustPressed(EKeys::SpaceBar) || WasInputKeyJustPressed(EKeys::LeftMouseButton) || WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom)))) Mode->NextLine();
		return;
	}
	if (Boss->IsBoarding())
	{
		// Beim Einsteigen und Aussteigen nur umsehen. Dieselbe Taste noch einmal: doch nicht.
		float DX = 0.f, DY = 0.f; MouseMove(DX, DY); FRotator Look = GetControlRotation(); Look.Yaw += DX * 1.3f; Look.Pitch = FMath::ClampAngle(Look.Pitch + DY * 1.3f, -55.f, 50.f); SetControlRotation(Look);
		if (Mode->Ui == ECallowayUi::Play && (Hit(ECallowayKey::Car) || WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Right))) Mode->EnterOrLeaveCar(false); return;
	}
	if (Mode->Arrested()) { float DX = 0.f, DY = 0.f; MouseMove(DX, DY); FRotator Look = GetControlRotation(); Look.Yaw += DX * 1.3f; Look.Pitch = FMath::ClampAngle(Look.Pitch + DY * 1.3f, -55.f, 50.f); SetControlRotation(Look); return; }
	if (Mode->Swims())
	{	// Im Wasser nur schwimmen und heraus: kein Telefon, keine Waffe
		if (bAct || Hit(ECallowayKey::Brake) || WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom)) Mode->ClimbOut();
		if (Mode->Ui == ECallowayUi::Play && Mode->Card(true).IsEmpty()) Walk(*Boss, DeltaTime);
		return;
	}
	if (bAct) { Mode->Interact(); if (Mode->Ui == ECallowayUi::Talk) return; } // sonst spraenge dieselbe Taste gleich ueber den ersten Satz
	if (Hit(ECallowayKey::Phone) || WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Top)) Mode->TogglePhone();
	if (!Mode->Card(true).IsEmpty()) return; // waehrend des Titels steht alles still
	if (Mode->Sits()) { float DX = 0.f, DY = 0.f; MouseMove(DX, DY); if (Mode->Ui == ECallowayUi::Play) Mode->LookAround(DX * 1.2f + GetInputAnalogKeyState(EKeys::Gamepad_RightX) * 60.f * DeltaTime); return; }
	if (const bool bOpen = Mode->Ui == ECallowayUi::Phone && !Mode->Driving(); bOpen || bPhoneLook || !Mode->Indoors()) PhoneLook(*Boss, bOpen, DeltaTime); // im Zimmer fuehrt nur RoomCamera die Kamera, zwei zugleich lassen das ganze Bild zittern
	if (Mode->Ui == ECallowayUi::Phone && Mode->Driving()) Drive(*Mode->GetCar(), DeltaTime);
	if (Mode->Ui != ECallowayUi::Play || Boss->bDown) return;
	if (Mode->Indoors()) { Roam(*Mode, *Boss, DeltaTime); return; }
	if (Hit(ECallowayKey::Car) || WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Right)) { Mode->EnterOrLeaveCar(false); return; }
	if (Hit(ECallowayKey::CallCar) || WasInputKeyJustPressed(EKeys::Gamepad_DPad_Down)) Mode->SendForCar();
	if (Hit(ECallowayKey::NextGun) || WasInputKeyJustPressed(EKeys::MouseScrollDown) || WasInputKeyJustPressed(EKeys::MouseScrollUp) || (!Mode->Driving() && WasInputKeyJustPressed(EKeys::Gamepad_LeftShoulder))) Mode->NextGun();
	if (Hit(ECallowayKey::Reload) || WasInputKeyJustPressed(EKeys::Gamepad_DPad_Right)) Mode->Reload();
	if (Mode->Driving()) Drive(*Mode->GetCar(), DeltaTime); else Walk(*Boss, DeltaTime);
}
/** Mit dem Telefon am Ohr spazieren gehen. Sobald man losgeht, endet die Filmkamera. */
void ACallowayPlayer::Wander(ACallowayMode& Mode, ACallowayFighter& Boss, float DeltaTime)
{
	const FCallowayOptions& O = UCallowayInstance::Options(); const auto Down = [this, &O](ECallowayKey A) { return IsInputKeyDown(O.Key(A)) ? 1.f : 0.f; }; const auto Pad = [this](const FKey& K) { const float V = GetInputAnalogKeyState(K); return FMath::Abs(V) < .25f ? 0.f : V; };
	const FVector Wish(Down(ECallowayKey::Forward) - Down(ECallowayKey::Back) + Pad(EKeys::Gamepad_LeftY), Down(ECallowayKey::Right) - Down(ECallowayKey::Left) + Pad(EKeys::Gamepad_LeftX), 0);
	if (!Mode.CallIsFree()) { if (Wish.Size() < .3) return; Mode.FreeCall(); }
	if (Mode.ShowsChoices()) return;
	float DX = 0.f, DY = 0.f; MouseMove(DX, DY); FRotator Look = GetControlRotation(); Look.Yaw += DX * 1.3f + Pad(EKeys::Gamepad_RightX) * 150.f * DeltaTime; Look.Pitch = FMath::ClampAngle(Look.Pitch + DY * 1.3f + Pad(EKeys::Gamepad_RightY) * 100.f * DeltaTime, -55.f, 50.f); SetControlRotation(Look);
	Boss.GetCharacterMovement()->MaxWalkSpeed = 210.f; Boss.GetCharacterMovement()->bOrientRotationToMovement = true; Boss.AddMovementInput(FRotator(0, Look.Yaw, 0).RotateVector(Wish.GetClampedToMaxSize(1.f)));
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
	Boss.Arm->SocketOffset = FMath::VInterpTo(Boss.Arm->SocketOffset, FVector(0, 62, 46.f - 34.f * Boss.Ducked()), DeltaTime, 8.f);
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
	// Die Pfeile lenken immer mit, solange sie nicht mit etwas anderem belegt sind
	const FCallowayOptions& O = UCallowayInstance::Options(); const auto Down = [this, &O](ECallowayKey A, const FKey& Arrow) { return IsInputKeyDown(O.Key(A)) || (!O.Uses(Arrow) && IsInputKeyDown(Arrow)) ? 1.f : 0.f; };
	if (const ACallowayMode* M = GetWorld()->GetAuthGameMode<ACallowayMode>(); M && M->Blacked()) { Car.Drive(0.f, 0.f, false); return; } // bewusstlos: keiner lenkt
	const ACallowayMode* Holds = GetWorld()->GetAuthGameMode<ACallowayMode>(); const bool bHolds = Holds && Holds->Waits(); // einer fehlt noch: der Fuss bleibt auf der Bremse
	const float Gas = Down(ECallowayKey::Forward, EKeys::Up) - Down(ECallowayKey::Back, EKeys::Down) + Pad(EKeys::Gamepad_RightTriggerAxis) - Pad(EKeys::Gamepad_LeftTriggerAxis), Turn = Down(ECallowayKey::Right, EKeys::Right) - Down(ECallowayKey::Left, EKeys::Left) + Pad(EKeys::Gamepad_LeftX);
	if (bHolds) Car.Drive(0.f, 0.f, true); else Car.Drive(FMath::Clamp(Gas, -1.f, 1.f), FMath::Clamp(Turn, -1.f, 1.f), IsInputKeyDown(O.Key(ECallowayKey::Brake)) || IsInputKeyDown(EKeys::Gamepad_RightShoulder));
	if (IsInputKeyDown(O.Key(ECallowayKey::Horn)) || IsInputKeyDown(EKeys::Gamepad_LeftThumbstick)) Car.PressHorn();
	// Kamera: frei mit der Maus, nach kurzer Pause schwenkt sie wieder hinter den Wagen.
	float DX = 0.f, DY = 0.f; MouseMove(DX, DY); DX += Pad(EKeys::Gamepad_RightX) * 110.f * DeltaTime; DY += Pad(EKeys::Gamepad_RightY) * 80.f * DeltaTime;
	FRotator Look = GetControlRotation(); LookIdle = FMath::Abs(DX) + FMath::Abs(DY) > .01f ? 0.f : LookIdle + DeltaTime;
	Look.Yaw += DX * 1.3f; Look.Pitch = FMath::ClampAngle(Look.Pitch + DY * 1.3f, -45.f, 12.f); Look.Roll = 0.f;
	// Aus dem Wagen schiessen: rechts zielen, links abdruecken, wie zu Fuss. Beim Telefonieren nicht. Am Controller zielt der linke Knopf oben, R3 schiesst.
	ACallowayMode* Mode = GetWorld()->GetAuthGameMode<ACallowayMode>(); ACallowayFighter* Boss = Mode ? Mode->GetBoss() : nullptr;
	const bool bFree = Boss && Mode->Ui == ECallowayUi::Play && !Boss->bDown, bAim = bFree && (IsInputKeyDown(O.Key(ECallowayKey::Aim)) || IsInputKeyDown(EKeys::Gamepad_LeftShoulder)), bFire = bFree && (IsInputKeyDown(O.Key(ECallowayKey::Fire)) || (bAim && IsInputKeyDown(EKeys::Gamepad_RightThumbstick)));
	if (bAim || bFire) LookIdle = 0.f;
	Zoom = FMath::FInterpTo(Zoom, bAim ? 1.f : 0.f, DeltaTime, 8.f); const float Calm = 1.f - Zoom; // Die Kamera faellt beim Gasgeben etwas zurueck, schiebt sich beim Bremsen heran und wandert in Kurven leicht nach aussen
	Car.Arm->TargetArmLength = FMath::Lerp(720.f, 430.f, Zoom) + Calm * FMath::Clamp(Car.PullAhead() * .035f, -58.f, 38.f); Car.Arm->SocketOffset = FVector(0, 70.f * Zoom - Calm * FMath::Clamp(Car.PullSide() * .016f, -26.f, 26.f), FMath::Lerp(130.f, 95.f, Zoom));
	{	// Steht eine Wand oder ein Mast zwischen Kamera und Wagen, rueckt die Kamera weich heran und hoeher, aber nie bis in den Wagen
		const FVector Roof = Car.GetActorLocation() + FVector(0, 0, 150), Back = Car.GetActorLocation() - Look.Vector() * Car.Arm->TargetArmLength + Look.RotateVector(Car.Arm->SocketOffset);
		FCollisionQueryParams Skip; Skip.AddIgnoredActor(&Car); if (Boss) Skip.AddIgnoredActor(Boss); FHitResult Hit; const bool bHit = GetWorld()->SweepSingleByChannel(Hit, Roof, Back, FQuat::Identity, ECC_Camera, FCollisionShape::MakeSphere(16.f), Skip);
		const float Room = FMath::Max(bHit && !Hit.bStartPenetrating ? Hit.Time : 1.f, .62f); CarRoom = FMath::FInterpTo(CarRoom, Room, DeltaTime, Room < CarRoom ? 12.f : 2.5f);
		Car.Arm->bDoCollisionTest = false; Car.Arm->TargetArmLength *= CarRoom; Car.Arm->SocketOffset.Z += (1.f - CarRoom) * 190.f;
	}
	if (LookIdle > .9f && FMath::Abs(Car.Speed) > 150.f) Look = FMath::RInterpTo(Look, FRotator(-8, Car.GetActorRotation().Yaw + (Car.Speed < -150.f ? 180.f : FMath::Clamp(Car.SlideAngle() * .4f, -16.f, 16.f)), 0), DeltaTime, 3.2f);
	SetControlRotation(Look); Car.Arm->SetWorldRotation(FRotator(Look.Pitch, Look.Yaw, Calm * FMath::Clamp(Car.PullSide() * .0008f, -1.3f, 1.3f))); Car.Camera->SetFieldOfView(FMath::Lerp(80.f + 14.f * FMath::Abs(Car.Speed) / ACallowayCar::MaxSpeed, 62.f, Zoom));
	if (Boss) Boss->Steer(FMath::Clamp(Turn, -1.f, 1.f));
	if (bAim || bFire) { FVector From; FRotator Along; GetPlayerViewPoint(From, Along); Boss->AimFromCar(From + Along.Vector() * 4000.f, true); }
	if (bFire && Fire(*Mode, *Boss, bAim ? 6.f : 4.f)) SetControlRotation(Look + FRotator(.2f, FMath::FRandRange(-.15f, .15f), 0));
}
void ACallowayPlayer::Walk(ACallowayFighter& Boss, float DeltaTime)
{
	ACallowayMode* Mode = GetWorld()->GetAuthGameMode<ACallowayMode>();
	const auto Pad = [this](const FKey& K) { const float V = GetInputAnalogKeyState(K); return FMath::Abs(V) < .2f ? 0.f : V; };
	const FCallowayOptions& O = UCallowayInstance::Options(); const auto Hit = [this, &O](ECallowayKey A) { return WasInputKeyJustPressed(O.Key(A)); }; const auto Down = [this, &O](ECallowayKey A) { return IsInputKeyDown(O.Key(A)) ? 1.f : 0.f; };
	const bool bAim = IsInputKeyDown(O.Key(ECallowayKey::Aim)) || Pad(EKeys::Gamepad_LeftTriggerAxis) > .3f, bFire = IsInputKeyDown(O.Key(ECallowayKey::Fire)) || Pad(EKeys::Gamepad_RightTriggerAxis) > .3f;
	float DX = 0.f, DY = 0.f; MouseMove(DX, DY);
	const float Speed = bAim ? .7f : 1.3f;
	FRotator Look = GetControlRotation();
	Look.Yaw += DX * Speed + Pad(EKeys::Gamepad_RightX) * 150.f * DeltaTime; Look.Pitch = FMath::ClampAngle(Look.Pitch + DY * Speed + Pad(EKeys::Gamepad_RightY) * 100.f * DeltaTime, -55.f, 50.f);
	if (Mode->Swims()) Look.Pitch = FMath::Min(Look.Pitch, -5.0); // die Kamera bleibt ueber dem Wasser
	SetControlRotation(Look);
	const FRotator Yaw(0, Look.Yaw, 0);
	if (Hit(ECallowayKey::Duck) || WasInputKeyJustPressed(EKeys::Gamepad_RightThumbstick)) Mode->ToggleDuck();
	if (Hit(ECallowayKey::Cover) || WasInputKeyJustPressed(EKeys::Gamepad_DPad_Left)) Mode->ToggleCover();
	FVector Wish = Yaw.RotateVector(FVector(Down(ECallowayKey::Forward) - Down(ECallowayKey::Back) + Pad(EKeys::Gamepad_LeftY), Down(ECallowayKey::Right) - Down(ECallowayKey::Left) + Pad(EKeys::Gamepad_LeftX), 0)).GetClampedToMaxSize(1.f);
	const bool bRunKey = IsInputKeyDown(O.Key(ECallowayKey::Run)); if (Mode->InCover()) Wish = Mode->CoverWalk(Wish, bRunKey, bAim || bFire, DeltaTime); else if (Mode->Ducks() && bRunKey && Wish.Size() > .3) Mode->LeaveCover();
	Boss.AddMovementInput(Wish);
	if (Mode->Swims()) { Mode->Swim(Wish, IsInputKeyDown(O.Key(ECallowayKey::Run)) || IsInputKeyDown(EKeys::Gamepad_LeftThumbstick), DeltaTime); return; }
	UCharacterMovementComponent* Move = Boss.GetCharacterMovement();
	// Sprinten: Taste halten. Am Controller reicht ein Druck auf den linken Stick, bis man stehen bleibt.
	if (WasInputKeyJustPressed(EKeys::Gamepad_LeftThumbstick)) bPadRun = !bPadRun; if (Wish.Size() < .2) bPadRun = false;
	const bool bSprint = !bAim && (bPadRun || IsInputKeyDown(O.Key(ECallowayKey::Run))) && Wish.Size() > .2;
	Haste = FMath::FInterpTo(Haste, bSprint ? 1.f : 0.f, DeltaTime, 5.f);
	if (Hit(ECallowayKey::Brake) || WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom)) { if (Mode->Ducks()) Mode->LeaveCover(); else Boss.Leap(); }
	Move->MaxWalkSpeed = bAim ? 230.f : bSprint ? 800.f : Mode->Ducks() ? 205.f : 400.f;
	if (Mode->GetWorld()->GetTimeSeconds() - Boss.DoorPaceAt < .1f && !Mode->InCombat()) Move->MaxWalkSpeed = FMath::Min(Move->MaxWalkSpeed, bSprint ? FMath::Max(330.f, Boss.DoorPace) : Boss.DoorPace); // durch eine Tuer rennt man nicht
	Move->bOrientRotationToMovement = !(bAim || bFire || Mode->InCover());
	if (bAim || bFire) Boss.SetActorRotation(FMath::RInterpTo(Boss.GetActorRotation(), Yaw, DeltaTime, 18.f));
	Zoom = FMath::FInterpTo(Zoom, bAim ? 1.f : 0.f, DeltaTime, 10.f);
	const ACallowayMode* Here = GetWorld()->GetAuthGameMode<ACallowayMode>(); const bool bIndoor = Here && (Here->InShop() || Here->InHouse()); // im Laden rueckt die Kamera naeher heran
	Boss.Arm->TargetArmLength = FMath::FInterpTo(Boss.Arm->TargetArmLength, FMath::Lerp(bIndoor ? 205.f : 330.f + 45.f * Haste, bIndoor ? 150.f : 190.f, Zoom), DeltaTime, 9.f); Boss.Camera->SetFieldOfView(FMath::Lerp(78.f + 9.f * Haste, 58.f, Zoom));
	if (Hit(ECallowayKey::Strike) || WasInputKeyJustPressed(EKeys::Gamepad_RightShoulder)) { Mode->Strike(); return; }
	if (bAim && !bFire) { FVector From; FRotator Along; GetPlayerViewPoint(From, Along); Boss.AimAt(From + Along.Vector() * 4000.f); }
	if (!bFire) return;
	if (Fire(*Mode, Boss, bAim ? 5.f : 3.5f)) SetControlRotation(Look + FRotator(.25f, FMath::FRandRange(-.12f, .12f), 0));
}
bool ACallowayMode::Aims() const { const ACallowayPlayer* P = Cast<ACallowayPlayer>(GetWorld()->GetFirstPlayerController()); return P && P->Aims(); }
bool ACallowayPlayer::Fire(ACallowayMode& Mode, ACallowayFighter& Boss, float Cone)
{
	FVector Eye; FRotator View; GetPlayerViewPoint(Eye, View); const FVector Dir = View.Vector(); if (Mode.Sneaks()) Mode.TurnOnHim(); // einen Schuss hoert jeder
	// Zielhilfe: Der naechste Gegner im Kegel um das Fadenkreuz wird getroffen.
	ACallowayFighter* Victim = nullptr; float Best = FMath::Cos(FMath::DegreesToRadians(Cone));
	FCollisionQueryParams Q; Q.AddIgnoredActor(&Boss); FHitResult Trace;
	for (ACallowayFighter* E : Mode.GetEnemies())
	{
		if (!E || E->bDown) continue;
		const FVector To = E->GetActorLocation() + FVector(0, 0, 25) - Eye; const float Dot = FVector::DotProduct(To.GetSafeNormal(), Dir);
		if (Dot < Best || To.Size() > 4000.f || GetWorld()->LineTraceSingleByObjectType(Trace, Eye, Eye + To, FCollisionObjectQueryParams(ECC_WorldStatic), Q)) continue;
		Best = Dot; Victim = E;
	}
	FVector Aim = Eye + Dir * 4000.f;
	// Sonst wer genau im Weg steht, ohne Zielhilfe
	ACallowayFighter* Person = nullptr; if (!Victim) { double Far = 4000.; if (GetWorld()->LineTraceSingleByObjectType(Trace, Eye, Aim, FCollisionObjectQueryParams(ECC_WorldStatic), Q)) Far = FVector::Dist(Eye, Trace.ImpactPoint); Person = Mode.PersonInLine(Eye, Dir, Far); if (Person) { Victim = Person; Aim = Eye + Dir * FVector::DotProduct(Person->GetActorLocation() - Eye, Dir); } }
	if (Person) {}
	else if (Victim) Aim = Victim->GetActorLocation() + FVector(0, 0, 25);
	else if (GetWorld()->LineTraceSingleByObjectType(Trace, Eye, Aim, FCollisionObjectQueryParams(ECC_WorldStatic), Q)) Aim = Trace.ImpactPoint;
	if (!Mode.Game().CanShoot() || !Boss.Shoot(Aim, Victim)) return false;
	Mode.Peek(.7f); if (Person) Mode.PersonShot(*Person);
	if (Mode.Driving()) Mode.SmashOut(Aim);
	Mode.PlayerShot(); return true;
}
