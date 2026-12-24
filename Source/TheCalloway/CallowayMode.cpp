#include "CallowayMode.h"
#include "CallowayCar.h"
#include "CallowayCity.h"
#include "CallowayFighter.h"
#include "CallowayInstance.h"
#include "CallowayUi.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMeshActor.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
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
void ACallowayMode::Save() const { Instance().SaveGame(); }
void ACallowayMode::Blip(const TCHAR* Name) const { if (USoundBase* S = UCallowayInstance::Sound(Name)) UGameplayStatics::PlaySound2D(this, S, .7f); }

void ACallowayMode::Loop(TObjectPtr<UAudioComponent>& Slot, const TCHAR* Name, float Volume)
{
	if (USoundBase* S = UCallowayInstance::Sound(Name)) Slot = UGameplayStatics::SpawnSound2D(this, S, Volume, 1.f, 0.f, nullptr, false, false);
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
	Car = GetWorld()->SpawnActor<ACallowayCar>(); Car->Paint(FLinearColor(.006f, .006f, .009f), true); Car->SetActorTransform(ACallowayCity::Parking(Start + FVector(900, 0, 0))); Car->AddActorWorldOffset(FVector(0, 0, 75));
	Film = GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), Start + FVector(-1500, -260, 170), FRotator(7, 8, 0));
	Film->GetCameraComponent()->bConstrainAspectRatio = false; Film->GetCameraComponent()->SetFieldOfView(62.f);
	Beam = SpawnProp(TEXT("Cylinder"), TEXT("M_Lichtstrahl"), Start, FVector(1.1f, 1.1f, 60.f));
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) { PC->Possess(Boss); PC->SetViewTarget(Film); }
	Widget = SNew(SCallowayUi).Mode(this);
	if (UGameViewportClient* V = GetWorld()->GetGameViewport()) V->AddViewportWidgetContent(Widget.ToSharedRef(), 10);
	Loop(RainPlayer, TEXT("Regen"), .5f); Loop(MusicPlayer, TEXT("Musik"), .35f);
	SetUi(ECallowayUi::Menu);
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
	Ui = In;
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC) return;
	const bool bMouse = Ui == ECallowayUi::Menu || Ui == ECallowayUi::Phone || ShowsChoices();
	PC->SetShowMouseCursor(bMouse);
	if (bMouse) { FInputModeGameAndUI Mode; Mode.SetHideCursorDuringCapture(false); PC->SetInputMode(Mode); }
	else PC->SetInputMode(FInputModeGameOnly());
	if (Ui == ECallowayUi::Play || Ui == ECallowayUi::Phone) PC->SetViewTargetWithBlend(View(), .35f);
}

void ACallowayMode::StartGame(bool bNew)
{
	if (bNew || !Instance().LoadGame()) Instance().NewGame();
	LastKey.Reset(); if (bDriving) EnterOrLeaveCar();
	const int32 Loc = Game().MissionLocation();
	Boss->TeleportTo(ACallowayCity::LocationPoint(Loc < 0 ? 0 : Loc) + FVector(-1500, 0, 110), FRotator::ZeroRotator); CallCar();
	Boss->Revive(); Trail.Reset(); FadeAlpha = 1.f; bFadeOut = false; FadeRide = -1;
	SetUi(ECallowayUi::Play);
}
void ACallowayMode::Quit() { if (Ui != ECallowayUi::Menu) Save(); UKismetSystemLibrary::QuitGame(this, GetWorld()->GetFirstPlayerController(), EQuitPreference::Quit, false); }
void ACallowayMode::TogglePhone()
{
	if (Ui == ECallowayUi::Play) { Blip(TEXT("Tippen")); SetUi(ECallowayUi::Phone); }
	else if (Ui == ECallowayUi::Phone) SetUi(ECallowayUi::Play);
	if (Widget.IsValid()) Widget->Refresh();
}
bool ACallowayMode::Ringing() const { return (Ui == ECallowayUi::Play || Ui == ECallowayUi::Phone) && Game().Step().Kind == calloway::EStep::Call; }
bool ACallowayMode::CanTalk() const { return Ui == ECallowayUi::Play && !bDriving && Partner && Game().Step().Kind == calloway::EStep::Talk && FVector::Dist2D(Partner->GetActorLocation(), Boss->GetActorLocation()) < 420.f; }
void ACallowayMode::Interact()
{
	if (Ui == ECallowayUi::Talk) NextLine();
	else if (Ringing()) BeginTalk(true);
	else if (CanTalk()) BeginTalk(false);
}

// ---------------------------------------------------------------- Gespraeche
void ACallowayMode::BeginTalk(bool bOnPhone)
{
	bCall = bOnPhone; bChoosing = false; Chosen = -1; LineIndex = 0; Lines = Game().VisibleLines(Game().Step().Lines);
	if (RingPlayer) { RingPlayer->Stop(); RingPlayer = nullptr; }
	Boss->GetCharacterMovement()->StopMovementImmediately(); if (bDriving) Car->Drive(0, 0, true);
	SetUi(ECallowayUi::Talk);
	if (Lines.empty()) EndTalk(); else BeginLine();
}
void ACallowayMode::BeginLine()
{
	const calloway::FLine& L = Lines[static_cast<size_t>(LineIndex)];
	LineTime = 0.f; LineLength = 1.4f + .055f * UStr(L.Text).Len();
	if (VoicePlayer) VoicePlayer->Stop();
	if (USoundBase* V = UCallowayInstance::Voice(L.Voice)) { VoicePlayer = UGameplayStatics::SpawnSound2D(this, V, 1.f); LineLength = V->GetDuration() + .35f; }
	Frame();
}
void ACallowayMode::Frame()
{
	// Schuss und Gegenschuss wie im Film: Die Kamera zeigt immer, wer gerade spricht.
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (bCall || !Partner || !PC) return;
	const bool bLucian = bChoosing || Lines[static_cast<size_t>(LineIndex)].Who == "Lucian";
	const FVector A = Boss->GetActorLocation(), B = Partner->GetActorLocation(); const FVector Way = (B - A).GetSafeNormal2D();
	Boss->SetActorRotation(Way.Rotation()); Partner->SetActorRotation((-Way).Rotation());
	const FVector On = (bLucian ? A : B) + FVector(0, 0, 66), Dir = bLucian ? Way : -Way, Side = FVector::CrossProduct(FVector::UpVector, Dir);
	const FVector Eye = On + Dir * 165.f + Side * (bLucian ? -62.f : 62.f) + FVector(0, 0, 6);
	Film->SetActorLocationAndRotation(Eye, (On + Side * (bLucian ? 14.f : -14.f) - Eye).Rotation()); Film->GetCameraComponent()->SetFieldOfView(42.f);
	PC->SetViewTarget(Film);
}
void ACallowayMode::NextLine()
{
	if (Ui != ECallowayUi::Talk || bChoosing) return;
	if (LineIndex + 1 < static_cast<int32>(Lines.size())) { ++LineIndex; BeginLine(); return; }
	if (Chosen < 0 && !Game().Step().Choices.empty()) { bChoosing = true; Frame(); SetUi(ECallowayUi::Talk); if (Widget.IsValid()) Widget->Refresh(); return; }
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
	bChoosing = false; Lines.clear(); SetUi(ECallowayUi::Play); Game().OnTalkDone(Chosen);
}
FString ACallowayMode::Speaker() const { return Ui == ECallowayUi::Talk && !bChoosing && !Lines.empty() ? UStr(Lines[static_cast<size_t>(LineIndex)].Who) : FString(); }
FString ACallowayMode::Subtitle() const { return Ui == ECallowayUi::Talk && !bChoosing && !Lines.empty() ? UStr(Lines[static_cast<size_t>(LineIndex)].Text).Left(FMath::FloorToInt32(LineTime * 55.f) + 1) : FString(); }

// ---------------------------------------------------------------- Missionen
float ACallowayMode::TargetMeters() const { const int32 L = Game().MissionLocation(); return L < 0 || !Boss ? -1.f : FVector::Dist2D(Boss->GetActorLocation(), ACallowayCity::LocationPoint(L)) / 100.f; }
int32 ACallowayMode::BossCell() const
{
	if (!Boss) return -1;
	const FVector P = Boss->GetActorLocation() / ACallowayCity::CellSize;
	const int32 X = FMath::Clamp(FMath::FloorToInt32(P.X + ACallowayCity::CellsX * .5f), 0, ACallowayCity::CellsX - 1), Y = FMath::Clamp(FMath::FloorToInt32(P.Y + ACallowayCity::CellsY * .5f), 0, ACallowayCity::CellsY - 1);
	return Y * ACallowayCity::CellsX + X;
}
void ACallowayMode::Say(const FString& Text, float Seconds) { ToastText = Text; ToastUntil = GetWorld()->GetTimeSeconds() + Seconds; }
AActor* ACallowayMode::View() const { return bDriving ? static_cast<AActor*>(Car.Get()) : static_cast<AActor*>(Boss.Get()); }
FString ACallowayMode::Hint() const
{
	if (Ui != ECallowayUi::Play || !Boss) return FString();
	if (Ringing()) return TEXT("[E] Anruf annehmen");
	const calloway::EStep K = Game().Step().Kind; const float D = TargetMeters();
	switch (K)
	{
	case calloway::EStep::Free: return TEXT("[Tab] Telefon: Such dir einen Auftrag aus oder fahr einfach herum.");
	case calloway::EStep::Watch: return D < 10.f ? TEXT("Zu nah dran. Geh ein Stück weg.") : D > 60.f ? TEXT("Zu weit weg. Geh näher heran.") : TEXT("Gut so. Bleib in dieser Entfernung.");
	case calloway::EStep::Chase: return bDriving ? FString::Printf(TEXT("Bleib dran: %d m Abstand, höchstens 30 m zählen."), Runner ? FMath::RoundToInt32(FVector::Dist2D(Runner->GetActorLocation(), Boss->GetActorLocation()) / 100.f) : 0) : FString(TEXT("[F] Steig ein und fahr hinterher!"));
	default: break;
	}
	if (bDriving && D >= 0.f && D < 12.f && K != calloway::EStep::Goto && K != calloway::EStep::Race) return TEXT("[F] Aussteigen");
	if (D > 60.f) return FString::Printf(TEXT("%d m, folge den blauen Pfeilen.%s"), FMath::RoundToInt32(D), bDriving ? TEXT("") : CanEnterCar() ? TEXT("  [F] Einsteigen") : TEXT("  [C] Wagen rufen"));
	return CanEnterCar() ? TEXT("[F] Einsteigen") : FString();
}

// ---------------------------------------------------------------- Wagen
bool ACallowayMode::CanEnterCar() const { return !bDriving && Car && Boss && !Boss->bDown && FVector::Dist2D(Car->GetActorLocation(), Boss->GetActorLocation()) < 480.f; }
void ACallowayMode::CallCar()
{
	if (bDriving || !Car) return;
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
		const FVector C = Car->GetActorLocation(), F = Car->GetActorForwardVector(), R = Car->GetActorRightVector(); bDriving = false; Car->Drive(0, 0, true); Car->Speed = 0.f;
		Boss->Ride(nullptr); const FRotator Yaw(0, Car->GetActorRotation().Yaw, 0);
		for (const FVector& Way : {R * -190.f, R * 190.f, F * -420.f, F * 420.f}) if (Boss->TeleportTo(FVector(C.X, C.Y, 112) + Way, Yaw)) break;
		PlaceTeam(Boss->GetActorLocation(), Yaw.Yaw);
	}
	else
	{
		if (!CanEnterCar()) { if (FVector::Dist2D(Car->GetActorLocation(), Boss->GetActorLocation()) > 480.f) CallCar(); return; }
		bDriving = true; Boss->Ride(Car);
		for (ACallowayFighter* G : Guards) if (G && G != Partner) G->Ride(Car);
		Blip(TEXT("Wagen"));
	}
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) { PC->SetControlRotation(FRotator(-8, Car->GetActorRotation().Yaw, 0)); if (Ui == ECallowayUi::Play || Ui == ECallowayUi::Phone) PC->SetViewTargetWithBlend(View(), .35f); }
}
void ACallowayMode::SpawnRunner()
{
	// Der Fluchtwagen startet an der naechsten Kreuzung in Blickrichtung, damit man ihn sofort sieht.
	const FVector P = Boss->GetActorLocation(), F = View()->GetActorForwardVector(); const float S = ACallowayCity::CellSize;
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
	const FString Key = FString::Printf(TEXT("%d/%d/%d/%d/%d"), G.Active, G.MissionIndex, G.StepIndex, G.SideJobs, static_cast<int32>(G.Done.size()));
	if (LastKey == Key) return;
	LastKey = Key;
	ClearStep(); Save(); NextSpawn = GetWorld()->GetTimeSeconds() + .6f; NextNavi = 0.f;
	const calloway::FStep& S = G.Step(); const int32 L = G.MissionLocation();
	const FVector P = L < 0 ? Boss->GetActorLocation() : ACallowayCity::LocationPoint(L);
	if (Beam) { Beam->SetActorHiddenInGame(L < 0 || S.Kind == calloway::EStep::Call || S.Kind == calloway::EStep::Free || S.Kind == calloway::EStep::Chase); Beam->SetActorLocation(P + FVector(0, 0, 3000)); }
	if (S.Kind == calloway::EStep::Call) Loop(RingPlayer, TEXT("Klingeln"), .8f);
	if (S.Kind == calloway::EStep::Talk)
	{
		const FString Name = UStr(S.Who); const FCallowayLook Look = CallowayLookOf(Name);
		for (ACallowayFighter* X : Guards) if (X && X->DisplayName == Name) { Partner = X; bPartnerIsGuard = true; }
		if (bPartnerIsGuard) { Partner->Ride(nullptr); Partner->TeleportTo(P + FVector(0, 160, 110), FRotator(0, -90, 0)); Partner->FollowTarget = P + FVector(0, 160, 0); }
		else { Partner = SpawnFighter(P + FVector(0, 160, 0)); Partner->Setup(ECallowayRole::Civilian, {100.f, 0.f, 1.f}, Look.Suit, false, Look.bWoman, Name); Partner->SetActorRotation(FRotator(0, -90, 0)); }
	}
	if (S.Kind == calloway::EStep::Collect) for (int32 I = 0; I < S.Amount; ++I) Crates.Add(SpawnProp(TEXT("Cube"), TEXT("M_Kiste"), P + FVector((I - (S.Amount - 1) * .5f) * 650.f, I % 2 ? 230.f : -230.f, 45), FVector(.9f, .7f, .7f)));
	if (S.Kind == calloway::EStep::Watch) for (int32 I = 0; I < 3; ++I)
	{
		ACallowayFighter* X = SpawnFighter(P + FVector(I * 110.f - 110.f, I == 1 ? 210.f : 90.f, 0));
		X->Setup(ECallowayRole::Civilian, {100.f, 0.f, 1.f}, FLinearColor(.05f, .05f, .06f), I == 1, false, TEXT("Zielperson")); X->SetActorRotation(FRotator(0, I == 0 ? 0.f : I == 1 ? -90.f : 180.f, 0)); Suspects.Add(X);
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
	Boss->SetStats(G.BossStats());
}
void ACallowayMode::SpawnEnemy(int32 Gang, const FVector& Around)
{
	static const FLinearColor Suits[] = {FLinearColor(.035f, .02f, .06f), FLinearColor(.07f, .075f, .08f), FLinearColor(.1f, .008f, .012f)};
	// Jede Bezirksbande traegt ihre eigene, gedeckte Farbe.
	const FLinearColor Suit = Gang >= 0 && Gang < 3 ? Suits[Gang] : FLinearColor::MakeFromHSV8(static_cast<uint8>(Gang * 47 % 256), 150, 60);
	const FVector At = Around + FVector((FMath::RandBool() ? 1.f : -1.f) * FMath::FRandRange(1500.f, 2300.f), FMath::FRandRange(-500.f, 250.f), 0);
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
	if (Traffic.Num() < 16 && Now > NextLife)
	{
		// Neue Autos nur ausser Sichtweite, 140 bis 260 m entfernt
		NextLife = Now + .25f; const float A = FMath::FRandRange(0.f, 2.f * PI), D = FMath::FRandRange(14000.f, 26000.f);
		const int32 X = FMath::RoundToInt32((B.X + FMath::Cos(A) * D) / S + ACallowayCity::CellsX * .5f), Y = FMath::RoundToInt32((B.Y + FMath::Sin(A) * D) / S + ACallowayCity::CellsY * .5f), Way = FMath::RandRange(0, 3);
		static const FIntPoint Dirs[4] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}}; const int32 TX = X + Dirs[Way].X, TY = Y + Dirs[Way].Y;
		if (FMath::Min(FMath::Min(X, TX), FMath::Min(Y, TY)) >= 0 && FMath::Max(X, TX) <= ACallowayCity::CellsX && FMath::Max(Y, TY) <= ACallowayCity::CellsY)
		{
			static const FLinearColor Colors[] = {FLinearColor(.01f, .01f, .012f), FLinearColor(.09f, .012f, .012f), FLinearColor(.012f, .03f, .07f), FLinearColor(.14f, .13f, .11f), FLinearColor(.015f, .045f, .025f), FLinearColor(.3f, .2f, .03f)};
			ACallowayCar* C = GetWorld()->SpawnActor<ACallowayCar>(); C->Paint(Colors[FMath::RandRange(0, 5)], false); C->StartRoaming(X, Y, Way, FMath::FRandRange(750.f, 1050.f)); Traffic.Add(C);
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
		C->bBlocked = bPerson || bCarAhead;
		if (!bPerson && C->StuckTime > 4.f) C->PatienceUntil = Now + 2.f;
		if (bPerson) C->PatienceUntil = 0.f;
	}
}
void ACallowayMode::UpdateWalkers()
{
	const FVector B = Boss->GetActorLocation(); const float Now = GetWorld()->GetTimeSeconds(), S = ACallowayCity::CellSize;
	if (Enemies.Num() > 0) PanicUntil = Now + 6.f;
	const auto Corner = [](const FIntVector& G) { const float E = (ACallowayCity::CellSize - ACallowayCity::Street) * .5f - 150.f; return ACallowayCity::CellCenter(G.X, G.Y) + FVector(G.Z == 0 || G.Z == 3 ? -E : E, G.Z < 2 ? -E : E, 0); };
	for (int32 I = Walkers.Num() - 1; I >= 0; --I)
	{
		ACallowayFighter* W = Walkers[I];
		if (!W || FVector::Dist2D(W->GetActorLocation(), B) > 13000.f) { if (W) W->Destroy(); Walkers.RemoveAt(I); WalkerGoals.RemoveAt(I); continue; }
		if (FVector::Dist2D(W->GetActorLocation(), Corner(WalkerGoals[I])) < 160.f) WalkerGoals[I].Z = (WalkerGoals[I].Z + 1) & 3;
		const float Near = FVector::Dist2D(W->GetActorLocation(), B); W->bPanic = Now < PanicUntil && Near < 4500.f;
		// Wer Angst hat oder den Wagen kommen sieht, laeuft weg, sonst weiter um den Block.
		const bool bCarComes = bDriving && FMath::Abs(Car->Speed) > 300.f && FVector::Dist2D(W->GetActorLocation(), Car->GetActorLocation() + Car->GetActorForwardVector() * 500.f) < 700.f;
		if (bCarComes) W->bPanic = true;
		W->FollowTarget = W->bPanic ? W->GetActorLocation() + (W->GetActorLocation() - (bCarComes ? Car->GetActorLocation() : B)).GetSafeNormal2D() * 800.f : Corner(WalkerGoals[I]);
	}
	if (Walkers.Num() >= 12 || (bDriving && FMath::Abs(Car->Speed) > 1200.f) || Now < PanicUntil) return;
	const float A = FMath::FRandRange(0.f, 2.f * PI), D = FMath::FRandRange(5000.f, 10000.f);
	const FIntVector Goal(FMath::FloorToInt32((B.X + FMath::Cos(A) * D) / S + ACallowayCity::CellsX * .5f), FMath::FloorToInt32((B.Y + FMath::Sin(A) * D) / S + ACallowayCity::CellsY * .5f), FMath::RandRange(0, 3));
	if (Goal.X < 0 || Goal.Y < 0 || Goal.X >= ACallowayCity::CellsX || Goal.Y >= ACallowayCity::CellsY) return;
	ACallowayFighter* W = SpawnFighter(Corner(FIntVector(Goal.X, Goal.Y, (Goal.Z + 3) & 3)));
	W->Setup(ECallowayRole::Civilian, {100.f, 0.f, 1.f}, FLinearColor::MakeFromHSV8(static_cast<uint8>(FMath::RandRange(0, 255)), 90, static_cast<uint8>(FMath::RandRange(25, 95))), FMath::FRand() < .4f, FMath::RandBool(), FString::Printf(TEXT("Passant %d"), FMath::RandRange(1, 8)));
	W->bWalks = true; W->FollowTarget = Corner(Goal); Walkers.Add(W); WalkerGoals.Add(Goal);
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
	TArray<FVector> Points; const calloway::EStep K = Game().Step().Kind; const int32 L = Game().MissionLocation();
	if (L >= 0 && K != calloway::EStep::Chase && K != calloway::EStep::Call && TargetMeters() > 45.f)
	{
		const FVector B = Boss->GetActorLocation(), T = ACallowayCity::LocationPoint(L);
		const std::vector<calloway::FPoint> Way = calloway::Route({static_cast<float>(B.X) / 100.f, static_cast<float>(B.Y) / 100.f}, {static_cast<float>(T.X) / 100.f, static_cast<float>(T.Y) / 100.f});
		float Rest = 600.f;
		for (size_t I = 1; I < Way.size() && Points.Num() < 27; ++I)
		{
			const FVector P(Way[I - 1].X * 100.f, Way[I - 1].Y * 100.f, 0), Q(Way[I].X * 100.f, Way[I].Y * 100.f, 0); const float Len = FVector::Dist2D(P, Q);
			while (Rest < Len && Points.Num() < 27) { Points.Add(P + (Q - P) * (Rest / Len)); Rest += 900.f; }
			Rest -= Len;
		}
	}
	if (City) City->ShowRoute(Points);
}
void ACallowayMode::Ride(int32 Location)
{
	if (InCombat() || bFadeOut) { Say(TEXT("Erst, wenn die Straße frei ist.")); return; }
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
		const FVector P = ACallowayCity::LocationPoint(FadeRide) + FVector(-1500, 0, 110);
		Boss->TeleportTo(P, FRotator::ZeroRotator); PlaceTeam(P, 0.f); CallCar();
		if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) PC->SetControlRotation(FRotator(-6, 0, 0));
		FadeRide = -1;
	}
	else { Game().OnBossDown(); LastKey.Reset(); Boss->Revive(); DownSince = -1.f; const int32 L = Game().MissionLocation(); if (L >= 0) Boss->TeleportTo(ACallowayCity::LocationPoint(L) + FVector(-900, 0, 110), FRotator::ZeroRotator); }
}

void ACallowayMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Ui == ECallowayUi::Menu || !Boss) return;
	const float Now = GetWorld()->GetTimeSeconds(); calloway::FGame& G = Game();
	UpdateFade(DeltaSeconds);
	if (Ui == ECallowayUi::Talk)
	{
		LineTime += DeltaSeconds;
		if (!bChoosing && LineTime > LineLength) NextLine();
	}
	else
	{
		G.OnTick(DeltaSeconds, StepActive());
		SyncStep(); SyncGuards(); UpdateFighters(); SyncStep(); UpdateMission(); SyncStep();
		UpdateTraffic(); UpdateWalkers();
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
	if (!Mode || !Boss || Mode->Ui == ECallowayUi::Menu) return;
	if (WasInputKeyJustPressed(EKeys::E) || WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Left)) Mode->Interact();
	if (WasInputKeyJustPressed(EKeys::Tab) || WasInputKeyJustPressed(EKeys::Escape) || WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Top)) Mode->TogglePhone();
	if (WasInputKeyJustPressed(EKeys::F5)) Mode->Save();
	if (Mode->Ui == ECallowayUi::Talk)
	{
		if (Mode->ShowsChoices())
		{
			const FKey Keys[] = {EKeys::One, EKeys::Two, EKeys::Three};
			for (int32 I = 0; I < 3; ++I) if (WasInputKeyJustPressed(Keys[I])) { Mode->Choose(I); break; }
		}
		else if (WasInputKeyJustPressed(EKeys::SpaceBar) || WasInputKeyJustPressed(EKeys::LeftMouseButton)) Mode->NextLine();
		return;
	}
	if (Mode->Ui != ECallowayUi::Play || Boss->bDown) return;
	if (WasInputKeyJustPressed(EKeys::F) || WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Right)) { Mode->EnterOrLeaveCar(); return; }
	if (WasInputKeyJustPressed(EKeys::C) || WasInputKeyJustPressed(EKeys::Gamepad_DPad_Down)) Mode->CallCar();
	if (Mode->Driving()) Drive(*Mode->GetCar(), DeltaTime); else Walk(*Boss, DeltaTime);
}
void ACallowayPlayer::Drive(ACallowayCar& Car, float DeltaTime)
{
	const auto Pad = [this](const FKey& K) { const float V = GetInputAnalogKeyState(K); return FMath::Abs(V) < .15f ? 0.f : V; };
	const auto Down = [this](const FKey& A, const FKey& B) { return IsInputKeyDown(A) || IsInputKeyDown(B) ? 1.f : 0.f; };
	const float Gas = Down(EKeys::W, EKeys::Up) - Down(EKeys::S, EKeys::Down) + Pad(EKeys::Gamepad_RightTriggerAxis) - Pad(EKeys::Gamepad_LeftTriggerAxis), Turn = Down(EKeys::D, EKeys::Right) - Down(EKeys::A, EKeys::Left) + Pad(EKeys::Gamepad_LeftX);
	Car.Drive(FMath::Clamp(Gas, -1.f, 1.f), FMath::Clamp(Turn, -1.f, 1.f), IsInputKeyDown(EKeys::SpaceBar) || IsInputKeyDown(EKeys::Gamepad_RightShoulder));
	// Kamera: frei mit der Maus, nach kurzer Pause schwenkt sie wieder hinter den Wagen.
	float DX = 0.f, DY = 0.f; GetInputMouseDelta(DX, DY); DX += Pad(EKeys::Gamepad_RightX) * 110.f * DeltaTime; DY += Pad(EKeys::Gamepad_RightY) * 80.f * DeltaTime;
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
	float DX = 0.f, DY = 0.f; GetInputMouseDelta(DX, DY);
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
	Boss.Arm->TargetArmLength = FMath::Lerp(330.f, 190.f, Zoom); Boss.Camera->SetFieldOfView(FMath::Lerp(78.f, 58.f, Zoom));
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
	if (Boss.Shoot(Aim, Victim)) SetControlRotation(Look + FRotator(.25f, FMath::FRandRange(-.12f, .12f), 0));
}
