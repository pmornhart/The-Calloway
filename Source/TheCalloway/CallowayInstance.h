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

/** Was der Spieler einstellt. Liegt neben dem Spielstand und bleibt bei Updates erhalten. Werte in Prozent. */
struct FCallowayOptions
{
	int32 Master = 100, Voices = 100, Music = 100, World = 100, Mouse = 100;
	bool bInvert = false;
	/** Spieluhr in Minuten seit Mitternacht des ersten Tages. Steht hier und nicht im Spielstand, damit alte Staende gueltig bleiben. */
	int32 Clock = 1305;
	float VoiceLevel() const { return Master * Voices * .0001f; }
	float MusicLevel() const { return Master * Music * .0001f; }
	float WorldLevel() const { return Master * World * .0001f; }
};

UCLASS()
class UCallowayInstance : public UGameInstance
{
	GENERATED_BODY()
public:
	calloway::FGame Game;
	bool HasSave() const;
	/** Der Stand, der beim letzten neuen Spiel zur Seite gelegt wurde. */
	bool HasOldSave() const;
	void KeepOldSave() const;
	/** Tauscht den alten Stand mit dem jetzigen. Es geht nie einer verloren. */
	bool SwapOldSave() const;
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
	static FCallowayOptions& Options();
	static void SaveOptions();
private:
	static FString SavePath(const TCHAR* Name = TEXT("Calloway"));
};
