// Fotolauf: Das Spiel stellt feste Szenen nach und fotografiert sie nach Saved/Fotos. So sieht man nach jeder Aenderung, wie es wirklich aussieht.
#include "CallowayMode.h"
#include "CallowayCar.h"
#include "CallowayCity.h"
#include "CallowayFighter.h"
#include "CallowayInstance.h"
#include "Camera/CameraActor.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif

struct FCallowayPhoto { const TCHAR* Name; float Seconds; bool bUi; };
static const FCallowayPhoto GPhotos[] = {
	{TEXT("01_menue"), 6.f, true}, {TEXT("02_strasse"), 9.f, true}, {TEXT("03_stadt_von_oben"), 5.f, false}, {TEXT("04_lucian"), 5.f, false}, {TEXT("05_wagen"), 5.f, false},
	{TEXT("06_im_wagen"), 6.f, true}, {TEXT("07_handy"), 4.f, true}, {TEXT("08_telefonat"), 3.f, true}, {TEXT("09_laden"), 6.f, false}, {TEXT("10_kampf"), 1.6f, true}, {TEXT("11_schaufenster"), 5.f, false}, {TEXT("12_regen"), 5.f, false}};
static constexpr int32 GPhotoCount = 12;

static bool CallowayStillCompiling()
{
#if WITH_EDITOR
	return GShaderCompilingManager && GShaderCompilingManager->IsCompiling();
#else
	return false;
#endif
}

/** Einmal je Bild: die Szene herstellen. */
void ACallowayMode::PreparePhoto()
{
	switch (PhotoStep)
	{
	case 1: StartGame(true); break;
	case 5: CallCar(); Boss->TeleportTo(Car->GetActorLocation() - Car->GetActorRightVector() * 250.f + FVector(0, 0, 40), Car->GetActorRotation()); EnterOrLeaveCar(); break;
	case 6: if (bDriving) EnterOrLeaveCar(); TogglePhone(); break;
	case 7: SetUi(ECallowayUi::Play); if (!calloway::PoliceTalk().Bribe.empty()) Speak(calloway::PoliceTalk().Bribe.front(), true); break;
	case 8: if (Ui == ECallowayUi::Talk) EndTalk(); Boss->TeleportTo(ACallowayCity::ShopPoint(0) + FVector(-60, -120, 110), FRotator(0, 45, 0)); break;
	case 9:
		SetUi(ECallowayUi::Play); Boss->TeleportTo(ACallowayCity::ShopPoint(0) + FVector(-700, -420, 110), FRotator::ZeroRotator);
		if (APlayerController* PC = GetWorld()->GetFirstPlayerController()) PC->SetControlRotation(FRotator(-6, 0, 0));
		for (int32 I = 0; I < 3; ++I) SpawnEnemy(I, Boss->GetActorLocation() + FVector(0, 0, -90));
		for (int32 I = 0; I < Enemies.Num(); ++I) Enemies[I]->TeleportTo(Boss->GetActorLocation() + FVector(620.f + I * 130.f, (I - 1) * 230.f, 0), FRotator(0, 180, 0)); // ins Bild stellen
		break;
	case 10: for (ACallowayFighter* E : Enemies) if (E) E->Destroy(); Enemies.Reset(); Boss->SetActorHiddenInGame(true); break;
	default: break;
	}
}
/** Jedes Bild: Kamera fuer die gestellten Aufnahmen. Die uebrigen zeigen genau das, was der Spieler sieht. */
void ACallowayMode::AimPhoto()
{
	const FVector B = Boss->GetActorLocation(), F = Boss->GetActorForwardVector(), R = Boss->GetActorRightVector();
	switch (PhotoStep)
	{
	case 2: Shot(B + FVector(-9000, 0, 5200), B + FVector(9000, 0, 800), 62.f, Boss, true); break;
	case 3: Shot(B + F * 165.f + R * 60.f + FVector(0, 0, 66), B + FVector(0, 0, 58), 40.f, Boss); break;
	case 4: Shot(Car->GetActorLocation() + Car->GetActorForwardVector() * 640.f - Car->GetActorRightVector() * 430.f + FVector(0, 0, 90), Car->GetActorLocation(), 48.f, Car); break;
	case 8: Shot(B + FVector(-520, -420, 120), ACallowayCity::ShopPoint(0) + FVector(150, 40, 130), 60.f, Boss); break;
	case 10: Shot(ACallowayCity::ShopPoint(2) + FVector(-190, -560, 150), ACallowayCity::ShopPoint(2) + FVector(20, 200, 165), 62.f, nullptr, true); break;
	case 11: Shot(ACallowayCity::ShopPoint(0) + FVector(-900, -420, 48), ACallowayCity::ShopPoint(0) + FVector(900, -260, 70), 58.f, nullptr); break;
	default: break;
	}
}
void ACallowayMode::TakePhotos(float DeltaSeconds)
{
	if (!Boss || PhotoStep > GPhotoCount) return;
	const FString Folder = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()) / TEXT("Fotos");
	if (PhotoStep == GPhotoCount)
	{
		// Das letzte Bild braucht noch einen Moment, bis es geschrieben ist
		PhotoClock += DeltaSeconds; if (PhotoClock < 3.f) return;
		FFileHelper::SaveStringToFile(PhotoReport, *(Folder / TEXT("bericht.txt")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
		++PhotoStep; Quit(); return;
	}
	if (!bPhotoReady) { bPhotoReady = true; PhotoClock = PhotoSeconds = PhotoWait = 0.f; PhotoFrames = 0; PreparePhoto(); }
	AimPhoto();
	// Solange Unreal noch Shader baut, waeren Flaechen grau: warten, hoechstens 15 Minuten.
	if (CallowayStillCompiling() && PhotoWait < 900.f) { PhotoWait += DeltaSeconds; PhotoClock = FMath::Min(PhotoClock, 1.f); return; }
	const FCallowayPhoto& P = GPhotos[PhotoStep]; PhotoClock += DeltaSeconds;
	if (PhotoClock > P.Seconds * .5f) { PhotoSeconds += DeltaSeconds; ++PhotoFrames; }
	if (PhotoClock < P.Seconds) return;
	FScreenshotRequest::RequestScreenshot(Folder / P.Name + TEXT(".png"), P.bUi, false);
	PhotoReport = PhotoReport + FString::Printf(TEXT("%s: %d Bilder pro Sekunde, %d s auf Shader gewartet\n"), P.Name, FMath::RoundToInt32(PhotoFrames / FMath::Max(PhotoSeconds, .001f)), FMath::RoundToInt32(PhotoWait));
	++PhotoStep; bPhotoReady = false; PhotoClock = 0.f;
}
