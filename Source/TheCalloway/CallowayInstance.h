// Haelt den Spielstand ueber alles hinweg und kennt alle Assets, die das Einrichten erzeugt.
#pragma once
#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Core/CallowayCore.h"
#include "CallowayInstance.generated.h"

class UMaterialInterface;
class USoundBase;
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
	/** Darf nullptr liefern: Ohne Sounds oder Stimmen laeuft das Spiel stumm weiter. */
	static USoundBase* Sound(const FString& Name);
	static USoundBase* Voice(const std::string& Id);
private:
	static FString SavePath();
};
