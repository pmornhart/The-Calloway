#include "CallowayInstance.h"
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
USoundBase* UCallowayInstance::Sound(const FString& Name) { return CallowayLoad<USoundBase>(TEXT("/Game/Sounds/"), Name); }
USoundBase* UCallowayInstance::Voice(const std::string& Id) { return Id.empty() ? nullptr : CallowayLoad<USoundBase>(TEXT("/Game/Stimmen/"), UStr(Id)); }
