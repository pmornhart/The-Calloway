// Vorladen: Alles liegt bereit, bevor das Bild aufgeht. Im Menue laedt der Rest des Spiels im Hintergrund, hinter dem schwarzen Bild fuellt sich die Strasse.
#include "CallowayMode.h"
#include "CallowayCar.h"
#include "CallowayCity.h"
#include "CallowayFighter.h"
#include "CallowayInstance.h"
#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "ContentStreaming.h"
#include "Modules/ModuleManager.h"
#include "ShaderPipelineCache.h"
#include "UObject/Package.h"
#include "UObject/UObjectGlobals.h"

void UCallowayInstance::Preload()
{
	if (bPreloads) return;
	bPreloads = true; IAssetRegistry& Shelf = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(FName(TEXT("AssetRegistry"))).Get(); TArray<FAssetData> All;
	const TArray<FString> Folders = {TEXT("/Game/Modelle"), TEXT("/Game/Calloway"), TEXT("/Game/Bilder"), TEXT("/Game/Sounds")}; Shelf.ScanPathsSynchronous(Folders);
	for (const FString& F : Folders) Shelf.GetAssetsByPath(FName(*F), All, true);
	LoadMany = All.Num(); LoadDone = 0; Preloaded.Reserve(LoadMany);
	for (const FAssetData& A : All) LoadPackageAsync(A.PackageName.ToString(), FLoadPackageAsyncDelegate::CreateWeakLambda(this, [this, A](const FName&, UPackage*, EAsyncLoadingResult::Type) { ++LoadDone; if (UObject* O = A.FastGetAsset(false)) Preloaded.Add(O); }));
}

bool ACallowayMode::Prepared(bool bTown) const
{
	const UCallowayInstance* I = Cast<UCallowayInstance>(GetGameInstance()); if (I && I->Loaded() < 1.f) return false;
	if (FShaderPipelineCache::NumPrecompilesRemaining() > 0) return false; // sonst fehlen Dinge kurz im ersten Bild
	if (!bTown || bStay) return true;
	return City && City->IsBuilt() && (FillTries >= 480 || (Traffic.Num() >= FMath::RoundToInt32(34.f * Crowd) && Walkers.Num() >= FMath::RoundToInt32(60.f * Crowd)));
}
void ACallowayMode::FillTown()
{
	IStreamingManager::Get().StreamAllResources(.02f); // Bilder sofort in voller Schaerfe
	if (bStay || !City || !City->IsBuilt() || FillTries >= 480) return;
	bFills = true; for (int32 I = 0; I < 12; ++I) { ++FillTries; NewTraffic(); NewWalkers(); } bFills = false;
}
FString ACallowayMode::LoadText() const
{
	const float Waits0 = Reel ? static_cast<float>(GetWorld()->GetTimeSeconds()) - ReelFrom : BlackTime; if (Ui == ECallowayUi::Menu || FadeAlpha < 1.f || Waits0 < 1.2f || (Reel && (ReelPic != 0 || ReelSec > 0.f)) || Prepared(!Reel)) return FString();
	const UCallowayInstance* I = Cast<UCallowayInstance>(GetGameInstance()); const int32 Part = I ? FMath::FloorToInt32(100.f * I->Loaded()) : 100; return Part < 100 ? FString::Printf(TEXT("Lädt … %d %%"), Part) : FString(TEXT("Gleich geht es los …"));
}
