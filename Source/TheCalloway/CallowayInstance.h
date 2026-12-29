// Haelt den Spielstand ueber alles hinweg und kennt alle Assets, die das Einrichten erzeugt.
#pragma once
#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "InputCoreTypes.h"
#include "Core/CallowayCore.h"
#include "CallowayInstance.generated.h"

class UMaterialInterface;
class USoundBase;
class UTexture2D;
class USkeletalMesh;
class UStaticMesh;

inline FString UStr(const std::string& S) { return FString(UTF8_TO_TCHAR(S.c_str())); }

/** Alles, was sich auf eine andere Taste legen laesst. Reihenfolge wie in CallowayActions(). */
enum class ECallowayKey : uint8 { Forward, Back, Left, Right, Run, Aim, Fire, Strike, Reload, NextGun, Interact, Car, CallCar, Brake, Phone, Save, Horn, Duck, Cover, Count };
/** Kennung in Einstellungen.txt, Name im Menue, Taste am Anfang. */
struct FCallowayAction { const TCHAR* Id; const TCHAR* Name; FKey Start; };
const TArray<FCallowayAction>& CallowayActions();
/** Deutscher Name einer Taste. */
FString CallowayKeyName(const FKey& Key);

/** Was der Spieler einstellt. Liegt neben dem Spielstand und bleibt bei Updates erhalten. Werte in Prozent. */
struct FCallowayOptions
{
	int32 Master = 100, Voices = 100, Music = 100, World = 100, Mouse = 100;
	bool bInvert = false, bSubtitles = true;
	/** Helligkeit des Bildes in Prozent. */
	int32 Bright = 100;
	/** Kennung des Geraets, aus dem der Ton kommt. Leer: was in Windows eingestellt ist. */
	FString Output;
	FKey Keys[static_cast<int32>(ECallowayKey::Count)];
	const FKey& Key(ECallowayKey A) const { return Keys[static_cast<int32>(A)]; }
	FString KeyName(ECallowayKey A) const { return CallowayKeyName(Key(A)); }
	bool Uses(const FKey& K) const;
	/** Legt eine Taste fest. Gehoert sie schon zu etwas anderem, tauschen die beiden, so bleibt nie etwas ohne Taste. Liefert den Namen des anderen. */
	FString Bind(ECallowayKey A, const FKey& K);
	void ResetKeys();
	/** Spieluhr in Minuten seit Mitternacht des ersten Tages. Steht hier und nicht im Spielstand, damit alte Staende gueltig bleiben. */
	int32 Clock = 1305;
	/** Wo Lucian beim Speichern stand (Zentimeter). Beim Fortsetzen steht er wieder dort. */
	int32 PlaceX = 0, PlaceY = 0, PlaceZ = 0, PlaceYaw = 0;
	bool bPlace = false;
	/** Ein Regler auf halb soll halb so laut klingen. Dafuer muss der Pegel im Quadrat fallen. */
	static float Loud(int32 Percent) { return Percent * Percent * .0001f; }
	float VoiceLevel() const { return Loud(Master) * Loud(Voices); }
	float MusicLevel() const { return Loud(Master) * Loud(Music); }
	float WorldLevel() const { return Loud(Master) * Loud(World); }
};

/** Farbe aus einer Zahl der Form 0xRRGGBB. */
inline FLinearColor CallowayRgb(int32 C) { return FLinearColor(FColor(static_cast<uint8>((C >> 16) & 255), static_cast<uint8>((C >> 8) & 255), static_cast<uint8>(C & 255))); }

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
	/** false, wenn die Datei nicht geschrieben werden konnte. */
	bool SaveGame() const;
	void NewGame() { Game = calloway::FGame(); }

	/** Material aus /Game/Calloway; fehlt es, das graue Grundmaterial der Engine. */
	static UMaterialInterface* Material(const TCHAR* Name);
	/** Eigenes Zeichen und eigener Name fuer das Fenster, keine Hinweise von Unreal im Bild. true: erledigt. */
	static bool OwnWindow(class UWorld* World);
	/** Eigener Platz in der Taskleiste, getrennt vom Unreal-Editor. Muss vor dem ersten Fenster passieren. */
	static void OwnTask();
	virtual void Init() override;
	static UStaticMesh* Shape(const TCHAR* Name);
	/** Eigene Modelle aus /Game/Modelle. nullptr, solange Einrichten.bat sie nicht geholt hat, dann nimmt das Spiel die einfachen Formen. */
	static UStaticMesh* Model(const FString& Name);
	static USkeletalMesh* Figure(const FString& Name);
	/** Darf nullptr liefern: Ohne Sounds oder Stimmen laeuft das Spiel stumm weiter. */
	static USoundBase* Sound(const FString& Name);
	/** Haut einer Figur aus /Game/Modelle, nullptr: gibt es nicht. */
	static UMaterialInterface* FigureSkin(const FString& Name);
	/** Klang an einem Ort in der Stadt: kommt aus seiner Richtung und wird bis Reach (cm) leiser. */
	static void SoundAt(AActor* Owner, const FString& Name, const FVector& At, float Volume = 1.f, float Reach = 4000.f, float Pitch = 1.f);
	/** Bild fuer den Hafenblick, nullptr wenn es keins gibt. */
	static UTexture2D* Photo(const FString& Name);
	static USoundBase* Voice(const std::string& Id);
	/** Holt eine Aufnahme schon im Hintergrund, damit das Bild beim naechsten Satz nicht stockt. */
	static void Fetch(const std::string& Id);
	/** Laedt alles, was das Spiel spaeter zeigt, schon waehrend des Menues im Hintergrund: Modelle, Materialien, Bilder, Geraeusche. Nur die Stimmen kommen einzeln, siehe Fetch. */
	void Preload();
	/** Anteil, der schon da ist. 1: alles. */
	float Loaded() const { return LoadMany > 0 ? static_cast<float>(LoadDone) / static_cast<float>(LoadMany) : 1.f; }
	UPROPERTY() TArray<TObjectPtr<UObject>> Preloaded;
	int32 LoadMany = 0, LoadDone = 0; bool bPreloads = false;
	/** Jemand sagt etwas: die Stimme kommt aus seinem Mund und geht mit ihm mit. Liefert die Laenge in Sekunden, 0 = keine Aufnahme da. */
	static float VoiceAt(AActor* Owner, const std::string& Id, float Reach = 1800.f, float Pitch = 1.f);
	static FCallowayOptions& Options();
	static void SaveOptions();
private:
	static FString SavePath(const TCHAR* Name = TEXT("Calloway"));
};
