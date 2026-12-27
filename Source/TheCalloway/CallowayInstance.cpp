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
#include "Sound/SoundWave.h"
#include "Core/CallowaySzene.h"
#include "Sound/SoundBase.h"
#include "GameFramework/Actor.h"
#include <sstream>

FString UCallowayInstance::SavePath(const TCHAR* Name) { return FPaths::ProjectSavedDir() / TEXT("SaveGames") / (FString(Name) + TEXT(".sav")); }
bool UCallowayInstance::HasSave() const { return IFileManager::Get().FileExists(*SavePath()); }

bool UCallowayInstance::LoadGame()
{
	const auto Read = [this](const FString& Path)
	{
		FString Data, Start; if (!FFileHelper::LoadFileToString(Data, *Path) || !Game.Load(std::string(TCHAR_TO_UTF8(*Data)))) return false;
		if (FFileHelper::LoadFileToString(Start, *SavePath(TEXT("Calloway_mission")))) Game.LoadStart(std::string(TCHAR_TO_UTF8(*Start))); // Merkzettel fuer „Mission neu starten“, passt nur zum selben Stand
		return true;
	};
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
const TArray<FCallowayAction>& CallowayActions()
{
	static const TArray<FCallowayAction> A = {
		{TEXT("vor"), TEXT("Vorwärts, Gas"), EKeys::W}, {TEXT("zurueck"), TEXT("Rückwärts"), EKeys::S}, {TEXT("links"), TEXT("Links"), EKeys::A}, {TEXT("rechts"), TEXT("Rechts"), EKeys::D},
		{TEXT("rennen"), TEXT("Sprinten"), EKeys::LeftShift}, {TEXT("zielen"), TEXT("Zielen"), EKeys::RightMouseButton}, {TEXT("schiessen"), TEXT("Schießen"), EKeys::LeftMouseButton}, {TEXT("schlagen"), TEXT("Zuschlagen"), EKeys::V},
		{TEXT("nachladen"), TEXT("Nachladen"), EKeys::R}, {TEXT("waffe"), TEXT("Nächste Waffe, auch mit dem Mausrad"), EKeys::X}, {TEXT("sprechen"), TEXT("Ansprechen, abheben, betreten"), EKeys::E}, {TEXT("wagen"), TEXT("Ein- und aussteigen"), EKeys::F},
		{TEXT("rufen"), TEXT("Wagen rufen, im Wagen: freisetzen"), EKeys::C}, {TEXT("bremse"), TEXT("Springen, im Wagen Handbremse"), EKeys::SpaceBar}, {TEXT("telefon"), TEXT("Telefon"), EKeys::Tab}, {TEXT("speichern"), TEXT("Speichern"), EKeys::F5}, {TEXT("hupe"), TEXT("Hupe"), EKeys::H}, {TEXT("ducken"), TEXT("Ducken"), EKeys::LeftControl}, {TEXT("deckung"), TEXT("In Deckung gehen"), EKeys::Q}};
	return A;
}
FString CallowayKeyName(const FKey& Key)
{
	static const TArray<TPair<FKey, const TCHAR*>> Names = {
		{EKeys::SpaceBar, TEXT("Leertaste")}, {EKeys::LeftShift, TEXT("Umschalt links")}, {EKeys::RightShift, TEXT("Umschalt rechts")}, {EKeys::LeftControl, TEXT("Strg links")}, {EKeys::RightControl, TEXT("Strg rechts")}, {EKeys::LeftAlt, TEXT("Alt")}, {EKeys::RightAlt, TEXT("Alt Gr")},
		{EKeys::Tab, TEXT("Tab")}, {EKeys::Enter, TEXT("Eingabe")}, {EKeys::BackSpace, TEXT("Rücktaste")}, {EKeys::CapsLock, TEXT("Feststelltaste")}, {EKeys::Up, TEXT("Pfeil hoch")}, {EKeys::Down, TEXT("Pfeil runter")}, {EKeys::Left, TEXT("Pfeil links")}, {EKeys::Right, TEXT("Pfeil rechts")},
		{EKeys::Insert, TEXT("Einfg")}, {EKeys::Delete, TEXT("Entf")}, {EKeys::Home, TEXT("Pos1")}, {EKeys::End, TEXT("Ende")}, {EKeys::PageUp, TEXT("Bild hoch")}, {EKeys::PageDown, TEXT("Bild runter")},
		{EKeys::LeftMouseButton, TEXT("Linke Maustaste")}, {EKeys::RightMouseButton, TEXT("Rechte Maustaste")}, {EKeys::MiddleMouseButton, TEXT("Mausrad drücken")}, {EKeys::ThumbMouseButton, TEXT("Maustaste 4")}, {EKeys::ThumbMouseButton2, TEXT("Maustaste 5")}};
	for (const TPair<FKey, const TCHAR*>& N : Names) if (N.Key == Key) return N.Value;
	return Key.GetDisplayName().ToString();
}
bool FCallowayOptions::Uses(const FKey& K) const { for (const FKey& X : Keys) if (X == K) return true; return false; }
FString FCallowayOptions::Bind(ECallowayKey A, const FKey& K)
{
	FKey& Mine = Keys[static_cast<int32>(A)]; FString Other;
	for (int32 I = 0; I < CallowayActions().Num(); ++I) if (I != static_cast<int32>(A) && Keys[I] == K) { Keys[I] = Mine; Other = CallowayActions()[I].Name; }
	Mine = K; return Other;
}
void FCallowayOptions::ResetKeys() { for (int32 I = 0; I < CallowayActions().Num(); ++I) Keys[I] = CallowayActions()[I].Start; }

FCallowayOptions& UCallowayInstance::Options()
{
	static FCallowayOptions O; static bool bRead = false; if (bRead) return O;
	bRead = true; O.ResetKeys(); FString Data; if (!FFileHelper::LoadFileToString(Data, *CallowayOptionsPath())) return O;
	std::istringstream In{std::string(TCHAR_TO_UTF8(*Data))}; std::string Row;
	while (std::getline(In, Row))
	{
		// Je Zeile ein Wort und ein Wert. Unbekanntes wird uebergangen, damit alte und neue Dateien passen.
		if (!Row.empty() && Row.back() == '\r') Row.pop_back();
		const size_t Gap = Row.find(' '); if (Gap == std::string::npos) continue;
		const std::string Key = Row.substr(0, Gap), Word = Row.substr(Gap + 1); const int32 Value = FCString::Atoi(*UStr(Word));
		if (Key == "ausgabe") { O.Output = UStr(Word); continue; }
		if (Key.rfind("taste_", 0) == 0)
		{
			const FString Id = UStr(Key.substr(6)); const FKey K{FName(*UStr(Word))};
			if (K.IsValid()) for (int32 I = 0; I < CallowayActions().Num(); ++I) if (Id == CallowayActions()[I].Id) O.Bind(static_cast<ECallowayKey>(I), K);
			continue;
		}
		if (Key == "untertitel") O.bSubtitles = Value != 0; else if (Key == "helligkeit") O.Bright = FMath::Clamp(Value, 70, 140); else
		if (Key == "gesamt") O.Master = FMath::Clamp(Value, 0, 100); else if (Key == "stimmen") O.Voices = FMath::Clamp(Value, 0, 100); else if (Key == "musik") O.Music = FMath::Clamp(Value, 0, 100);
		else if (Key == "stadt") O.World = FMath::Clamp(Value, 0, 100); else if (Key == "maus") O.Mouse = FMath::Clamp(Value, 20, 300); else if (Key == "umkehren") O.bInvert = Value != 0; else if (Key == "uhr") O.Clock = FMath::Clamp(Value, 1305, 500000000);
		else if (Key == "insel_x") { O.PlaceX = Value; O.bPlace = true; } else if (Key == "insel_y") O.PlaceY = Value; else if (Key == "insel_z") O.PlaceZ = Value; else if (Key == "insel_blick") O.PlaceYaw = Value;
	}
	return O;
}
void UCallowayInstance::SaveOptions()
{
	const FCallowayOptions& O = Options();
	FString Out = FString::Printf(TEXT("gesamt %d\nstimmen %d\nmusik %d\nstadt %d\nmaus %d\numkehren %d\nuhr %d\nuntertitel %d\nhelligkeit %d\n"), O.Master, O.Voices, O.Music, O.World, O.Mouse, O.bInvert ? 1 : 0, O.Clock, O.bSubtitles ? 1 : 0, O.Bright);
	if (O.bPlace) Out = Out + FString::Printf(TEXT("insel_x %d\ninsel_y %d\ninsel_z %d\ninsel_blick %d\n"), O.PlaceX, O.PlaceY, O.PlaceZ, O.PlaceYaw); // "ort_x" stammt aus der alten Stadt und gilt auf der Insel nicht mehr
	if (!O.Output.IsEmpty()) Out = Out + TEXT("ausgabe ") + O.Output + TEXT("\n");
	for (int32 I = 0; I < CallowayActions().Num(); ++I) if (O.Keys[I] != CallowayActions()[I].Start) Out = Out + TEXT("taste_") + CallowayActions()[I].Id + TEXT(" ") + O.Keys[I].GetFName().ToString() + TEXT("\n");
	FFileHelper::SaveStringToFile(Out, *CallowayOptionsPath(), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}

bool UCallowayInstance::SaveGame() const
{
	// Erst daneben schreiben, dann tauschen: Ein Absturz beim Speichern zerstoert so nie den alten Stand.
	const FString Tmp = SavePath() + TEXT(".neu");
	if (!FFileHelper::SaveStringToFile(UStr(Game.Save()), *Tmp, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM) || !IFileManager::Get().Move(*SavePath(), *Tmp, true, true)) return false;
	const FString Start = SavePath(TEXT("Calloway_mission")), New = Start + TEXT(".neu"); if (FFileHelper::SaveStringToFile(UStr(Game.SaveStart()), *New, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)) IFileManager::Get().Move(*Start, *New, true, true);
	return true;
}

template <class T> static T* CallowayLoad(const FString& Folder, const FString& Name)
{
	// Einmal geladen bleibt es da. Sonst fragt jeder Aufruf die Festplatte, und nach jedem Aufraeumen von Unreal stockt das Bild beim Nachladen.
	static TMap<FString, UObject*> Known; const FString Package = Folder + Name; const bool bKeep = Folder != TEXT("/Game/Stimmen/");
	if (bKeep) if (UObject* const* Old = Known.Find(Package)) return Cast<T>(*Old);
	T* New = FPackageName::DoesPackageExist(Package) ? LoadObject<T>(nullptr, *(Package + TEXT(".") + Name)) : nullptr;
	if (bKeep) { if (New) New->AddToRoot(); Known.Add(Package, New); }
	return New;
}

UMaterialInterface* UCallowayInstance::Material(const TCHAR* Name)
{
	if (UMaterialInterface* M = CallowayLoad<UMaterialInterface>(TEXT("/Game/Calloway/"), Name)) return M;
	return LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
}
UStaticMesh* UCallowayInstance::Shape(const TCHAR* Name) { return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), Name, Name)); }
UStaticMesh* UCallowayInstance::Model(const FString& Name) { return CallowayLoad<UStaticMesh>(TEXT("/Game/Modelle/"), Name); }
USkeletalMesh* UCallowayInstance::Figure(const FString& Name) { return CallowayLoad<USkeletalMesh>(TEXT("/Game/Modelle/"), Name); }
UMaterialInterface* UCallowayInstance::FigureSkin(const FString& Name) { return CallowayLoad<UMaterialInterface>(TEXT("/Game/Modelle/"), Name); }
USoundBase* UCallowayInstance::Sound(const FString& Name) { return CallowayLoad<USoundBase>(TEXT("/Game/Sounds/"), Name); }
void UCallowayInstance::SoundAt(AActor* Owner, const FString& Name, const FVector& At, float Volume, float Reach, float Pitch)
{
	USoundBase* S = Owner ? Sound(Name) : nullptr; if (!S) return;
	UAudioComponent* C = NewObject<UAudioComponent>(Owner); C->bAutoActivate = false; C->bAutoDestroy = true; C->SetSound(S);
	C->bOverrideAttenuation = true; C->AttenuationOverrides.bAttenuate = true; C->AttenuationOverrides.bSpatialize = true; C->AttenuationOverrides.FalloffDistance = Reach;
	C->RegisterComponent(); C->SetWorldLocation(At); C->SetVolumeMultiplier(Volume * Options().WorldLevel()); C->SetPitchMultiplier(Pitch); C->Play();
}
float UCallowayInstance::VoiceAt(AActor* Owner, const std::string& Id, float Reach, float Pitch)
{
	USoundBase* V = Owner ? Voice(Id) : nullptr; if (!V) return 0.f;
	UAudioComponent* C = NewObject<UAudioComponent>(Owner); C->SetupAttachment(Owner->GetRootComponent()); C->bAutoActivate = false; C->bAutoDestroy = true; C->SetSound(V);
	C->bOverrideAttenuation = true; C->AttenuationOverrides.bAttenuate = true; C->AttenuationOverrides.bSpatialize = true; C->AttenuationOverrides.FalloffDistance = Reach;
	C->RegisterComponent(); C->SetRelativeLocation(FVector(0, 0, 70)); C->SetVolumeMultiplier(Options().VoiceLevel()); C->SetPitchMultiplier(Pitch); C->Play(); return V->GetDuration() / FMath::Max(.5f, Pitch);
}
UTexture2D* UCallowayInstance::Photo(const FString& Name) { return CallowayLoad<UTexture2D>(TEXT("/Game/Bilder/"), Name); }
void UCallowayInstance::Fetch(const std::string& Id)
{
	const FString Package = TEXT("/Game/Stimmen/") + UStr(Id); if (!Id.empty() && FPackageName::DoesPackageExist(Package)) LoadPackageAsync(Package);
}
USoundBase* UCallowayInstance::Voice(const std::string& Id)
{
	USoundBase* S = Id.empty() ? nullptr : CallowayLoad<USoundBase>(TEXT("/Game/Stimmen/"), UStr(Id));
	if (USoundWave* W = Cast<USoundWave>(S)) W->Volume = calloway::szene::Tonfaktor(Id); // alle sprechen etwa gleich laut, die Aufnahme selbst bleibt unveraendert
	return S;
}
