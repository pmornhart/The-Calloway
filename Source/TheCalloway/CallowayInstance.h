// Haelt den Spielstand ueber alles hinweg und kennt alle Assets, die das Einrichten erzeugt.
#pragma once
#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Core/CallowayCore.h"
#include "CallowayInstance.generated.h"

class UMaterialInterface;
class USoundBase;
class UTexture2D;
class USkeletalMesh;
class UStaticMesh;

inline FString UStr(const std::string& S) { return FString(UTF8_TO_TCHAR(S.c_str())); }

UCLASS()
class UCallowayInstance : public UGameInstance
{
	GENERATED_BODY()
public:
	calloway::FGame Game;
	bool HasSave() const;
	bool LoadGame();
	void SaveGame() const;
	void NewGame() { Game = calloway::FGame(); }

	/** Material aus /Game/Calloway; fehlt es, das graue Grundmaterial der Engine. */
	static UMaterialInterface* Material(const TCHAR* Name);
	static UStaticMesh* Shape(const TCHAR* Name);
	/** Eigene Modelle aus /Game/Modelle. nullptr, solange Einrichten.bat sie nicht geholt hat, dann nimmt das Spiel die einfachen Formen. */
	static UStaticMesh* Model(const FString& Name);
	static USkeletalMesh* Figure(const FString& Name);
	/** Darf nullptr liefern: Ohne Sounds oder Stimmen laeuft das Spiel stumm weiter. */
	static USoundBase* Sound(const FString& Name);
	/** Klang an einem Ort in der Stadt: kommt aus seiner Richtung und wird bis Reach (cm) leiser. */
	static void SoundAt(AActor* Owner, const FString& Name, const FVector& At, float Volume = 1.f, float Reach = 4000.f, float Pitch = 1.f);
	/** Bild fuer den Hafenblick, nullptr wenn es keins gibt. */
	static UTexture2D* Photo(const FString& Name);
	static USoundBase* Voice(const std::string& Id);
private:
	static FString SavePath();
};
