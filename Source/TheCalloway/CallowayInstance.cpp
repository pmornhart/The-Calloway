#include "CallowayInstance.h"
#include "Components/AudioComponent.h"
#include "Engine/Texture2D.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "HAL/FileManager.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Sound/SoundBase.h"
#include <sstream>

FString UCallowayInstance::SavePath(const TCHAR* Name) { return FPaths::ProjectSavedDir() / TEXT("SaveGames") / (FString(Name) + TEXT(".sav")); }
bool UCallowayInstance::HasSave() const { return IFileManager::Get().FileExists(*SavePath()); }

bool UCallowayInstance::LoadGame()
{
	const auto Read = [this](const FString& Path) { FString Data; return FFileHelper::LoadFileToString(Data, *Path) && Game.Load(std::string(TCHAR_TO_UTF8(*Data))); };
	IFileManager& Files = IFileManager::Get(); const FString Last = SavePath(TEXT("Calloway_vorher"));
	// Ein Stand, der sich laden laesst, wird gleich gesichert. Laesst er sich nicht laden, bleibt er liegen, und die letzte Sicherung springt ein.
	if (Read(SavePath())) { Files.Copy(*Last, *SavePath(), true, true); return true; }
	if (HasSave()) Files.Copy(*SavePath(TEXT("Calloway_defekt")), *SavePath(), true, true);
	if (!Read(Last)) return false;
	Game.Notices.push_back({"Spielstand war beschädigt", "Weiter geht es mit der letzten Sicherung."}); return true;
}
bool UCallowayInstance::HasOldSave() const { return IFileManager::Get().FileExists(*SavePath(TEXT("Calloway_alt"))); }
void UCallowayInstance::KeepOldSave() const { if (HasSave()) IFileManager::Get().Copy(*SavePath(TEXT("Calloway_alt")), *SavePath(), true, true); }
bool UCallowayInstance::SwapOldSave() const
{
	IFileManager& Files = IFileManager::Get(); const FString Now = SavePath(), Old = SavePath(TEXT("Calloway_alt")), Aside = SavePath(TEXT("Calloway_tausch"));
	if (!HasOldSave()) return false;
	if (!HasSave()) return Files.Move(*Now, *Old, true, true);
	return Files.Move(*Aside, *Now, true, true) && Files.Move(*Now, *Old, true, true) && Files.Move(*Old, *Aside, true, true);
}

// ---------------------------------------------------------------- Einstellungen
static FString CallowayOptionsPath() { return FPaths::ProjectSavedDir() / TEXT("SaveGames") / TEXT("Einstellungen.txt"); }
FCallowayOptions& UCallowayInstance::Options()
{
	static FCallowayOptions O; static bool bRead = false; if (bRead) return O;
	bRead = true; FString Data; if (!FFileHelper::LoadFileToString(Data, *CallowayOptionsPath())) return O;
	std::istringstream In{std::string(TCHAR_TO_UTF8(*Data))}; std::string Key; int32 Value = 0;
	while (In >> Key >> Value)
	{
		if (Key == "gesamt") O.Master = FMath::Clamp(Value, 0, 100); else if (Key == "stimmen") O.Voices = FMath::Clamp(Value, 0, 100); else if (Key == "musik") O.Music = FMath::Clamp(Value, 0, 100);
		else if (Key == "stadt") O.World = FMath::Clamp(Value, 0, 100); else if (Key == "maus") O.Mouse = FMath::Clamp(Value, 20, 300); else if (Key == "umkehren") O.bInvert = Value != 0; else if (Key == "uhr") O.Clock = FMath::Clamp(Value, 1305, 500000000);
	}
	return O;
}
void UCallowayInstance::SaveOptions()
{
	const FCallowayOptions& O = Options();
	FFileHelper::SaveStringToFile(FString::Printf(TEXT("gesamt %d\nstimmen %d\nmusik %d\nstadt %d\nmaus %d\numkehren %d\nuhr %d\n"), O.Master, O.Voices, O.Music, O.World, O.Mouse, O.bInvert ? 1 : 0, O.Clock), *CallowayOptionsPath(), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}

void UCallowayInstance::SaveGame() const
{
	// Erst daneben schreiben, dann tauschen: Ein Absturz beim Speichern zerstoert so nie den alten Stand.
	const FString Tmp = SavePath() + TEXT(".neu");
	if (FFileHelper::SaveStringToFile(UStr(Game.Save()), *Tmp, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
	{
		IFileManager::Get().Move(*SavePath(), *Tmp, true, true);
	}
}

template <class T> static T* CallowayLoad(const FString& Folder, const FString& Name)
{
	const FString Package = Folder + Name;
	if (!FPackageName::DoesPackageExist(Package)) return nullptr;
	return LoadObject<T>(nullptr, *(Package + TEXT(".") + Name));
}

UMaterialInterface* UCallowayInstance::Material(const TCHAR* Name)
{
	if (UMaterialInterface* M = CallowayLoad<UMaterialInterface>(TEXT("/Game/Calloway/"), Name)) return M;
	return LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
}
UStaticMesh* UCallowayInstance::Shape(const TCHAR* Name) { return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), Name, Name)); }
UStaticMesh* UCallowayInstance::Model(const FString& Name) { return CallowayLoad<UStaticMesh>(TEXT("/Game/Modelle/"), Name); }
USkeletalMesh* UCallowayInstance::Figure(const FString& Name) { return CallowayLoad<USkeletalMesh>(TEXT("/Game/Modelle/"), Name); }
USoundBase* UCallowayInstance::Sound(const FString& Name) { return CallowayLoad<USoundBase>(TEXT("/Game/Sounds/"), Name); }
void UCallowayInstance::SoundAt(AActor* Owner, const FString& Name, const FVector& At, float Volume, float Reach, float Pitch)
{
	USoundBase* S = Owner ? Sound(Name) : nullptr; if (!S) return;
	UAudioComponent* C = NewObject<UAudioComponent>(Owner); C->bAutoActivate = false; C->bAutoDestroy = true; C->SetSound(S);
	C->bOverrideAttenuation = true; C->AttenuationOverrides.bAttenuate = true; C->AttenuationOverrides.bSpatialize = true; C->AttenuationOverrides.FalloffDistance = Reach;
	C->RegisterComponent(); C->SetWorldLocation(At); C->SetVolumeMultiplier(Volume * Options().WorldLevel()); C->SetPitchMultiplier(Pitch); C->Play();
}
UTexture2D* UCallowayInstance::Photo(const FString& Name) { return CallowayLoad<UTexture2D>(TEXT("/Game/Bilder/"), Name); }
USoundBase* UCallowayInstance::Voice(const std::string& Id) { return Id.empty() ? nullptr : CallowayLoad<USoundBase>(TEXT("/Game/Stimmen/"), UStr(Id)); }
