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

FString UCallowayInstance::SavePath() { return FPaths::ProjectSavedDir() / TEXT("SaveGames") / TEXT("Calloway.sav"); }
bool UCallowayInstance::HasSave() const { return IFileManager::Get().FileExists(*SavePath()); }

bool UCallowayInstance::LoadGame()
{
	FString Data;
	if (!FFileHelper::LoadFileToString(Data, *SavePath())) return false;
	return Game.Load(std::string(TCHAR_TO_UTF8(*Data)));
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
	C->RegisterComponent(); C->SetWorldLocation(At); C->SetVolumeMultiplier(Volume); C->SetPitchMultiplier(Pitch); C->Play();
}
UTexture2D* UCallowayInstance::Photo(const FString& Name) { return CallowayLoad<UTexture2D>(TEXT("/Game/Bilder/"), Name); }
USoundBase* UCallowayInstance::Voice(const std::string& Id) { return Id.empty() ? nullptr : CallowayLoad<USoundBase>(TEXT("/Game/Stimmen/"), UStr(Id)); }
