// Das Fenster des Spiels: eigenes Zeichen und eigener Name statt derer von Unreal. Gespielt wird ohne fertiges Paket, darum gehoert das Fenster sonst sichtbar dem Editor.
#include "CallowayInstance.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "GenericPlatform/GenericWindow.h"
#include "HAL/PlatformProcess.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UObject/UObjectGlobals.h"
#include "Widgets/SWindow.h"

#if PLATFORM_WINDOWS
namespace
{
/** Eigener Name fuer die Taskleiste. Ohne ihn legt Windows das Spiel mit dem Unreal-Editor zusammen und zeigt dessen Zeichen. */
const TCHAR* const TaskName = TEXT("Calloway.Spiel");
struct FKennung { uint32 A; uint16 B, C; uint8 D[8]; };
/** Derselbe Name noch einmal am Fenster selbst, er gilt vor dem des Programms. Der Eigenschaftsspeicher von Windows ist eine Tabelle von Funktionen: 2 Release, 6 SetValue, 7 Commit. */
void NameWindow(void* Handle)
{
	struct FFeld { FKennung Art; uint32 Nr = 0; }; struct FWert { uint16 Typ = 31; uint16 Leer[3] = {0, 0, 0}; const TCHAR* Text = nullptr; void* Rest = nullptr; };
	static const FKennung Speicher = {0x886d8eeb, 0x8cf2, 0x4446, {0x8d, 0x02, 0xcd, 0xba, 0x1d, 0xbd, 0xcf, 0x99}}; static const FKennung Aufgabe = {0x9f4c2855, 0x9f79, 0x4b39, {0xa8, 0xd0, 0xe1, 0xd4, 0x2d, 0xe1, 0xd5, 0xf3}};
	void* Lib = FPlatformProcess::GetDllHandle(TEXT("shell32.dll")); using FHole = int32 (*)(void*, const FKennung&, void**); const FHole Hole = Lib ? reinterpret_cast<FHole>(FPlatformProcess::GetDllExport(Lib, TEXT("SHGetPropertyStoreForWindow"))) : nullptr;
	void** Store = nullptr; if (!Hole || Hole(Handle, Speicher, reinterpret_cast<void**>(&Store)) < 0 || !Store) return;
	void** Table = static_cast<void**>(*Store);
	using FSetze = int32 (*)(void*, const FFeld&, const FWert&); using FEinfach = uint32 (*)(void*);
	// Auch das Zeichen fuer die Taskleiste gehoert an das Fenster: 2 Befehl zum Neustart, 4 Name, 3 Zeichen, und erst zuletzt 5 die Kennung, denn mit ihr liest Windows die anderen drei
	const FString Program = FPlatformProcess::ExecutablePath(), Start = FString(TEXT("\"")) + Program + TEXT("\" ") + FCommandLine::GetOriginal();
	FString Sign = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Build/Windows/Application.ico")) + TEXT(",0"); Sign.ReplaceInline(TEXT("/"), TEXT("\\")); int32 Bad = 0;
	const auto Setze = [&](uint32 Nr, const TCHAR* Text) { FFeld Feld; Feld.Art = Aufgabe; Feld.Nr = Nr; FWert Wert; Wert.Text = Text; if (reinterpret_cast<FSetze>(Table[6])(Store, Feld, Wert) < 0) Bad = static_cast<int32>(Nr); };
	Setze(2, *Start); Setze(4, TEXT("The Calloway")); Setze(3, *Sign); Setze(5, TaskName); reinterpret_cast<FEinfach>(Table[7])(Store);
	static bool bTold = false; if (!bTold) { bTold = true; UE_LOG(LogTemp, Display, TEXT("Calloway: Zeichen in der Taskleiste gesetzt, abgelehnt: %d (0 = nichts), %s"), Bad, *Sign); }
	reinterpret_cast<FEinfach>(Table[2])(Store);
}
}
#endif

void UCallowayInstance::Init()
{
	Super::Init(); // Vor dem Laden der Stadt steht das Fenster schon: Dann gleich das eigene Zeichen, nicht erst nach dem Laden
	FCoreUObjectDelegates::PreLoadMap.AddLambda([](const FString&) { OwnWindow(nullptr); });
}
void UCallowayInstance::OwnTask()
{
#if PLATFORM_WINDOWS
	void* Lib = FPlatformProcess::GetDllHandle(TEXT("shell32.dll")); using FNenne = int32 (*)(const TCHAR*);
	if (const FNenne Nenne = Lib ? reinterpret_cast<FNenne>(FPlatformProcess::GetDllExport(Lib, TEXT("SetCurrentProcessExplicitAppUserModelID"))) : nullptr) Nenne(TaskName);
#endif
}
bool UCallowayInstance::OwnWindow(UWorld* World)
{
	UGameViewportClient* View = World ? World->GetGameViewport() : GEngine ? GEngine->GameViewport.Get() : nullptr; const TSharedPtr<SWindow> Frame = View ? View->GetWindow() : nullptr; if (!Frame.IsValid()) return false;
	// Gelbe Hinweise von Unreal selbst gehoeren nicht ins Spiel, sie stehen weiter im Protokoll
	if (World) UKismetSystemLibrary::ExecuteConsoleCommand(World, TEXT("DisableAllScreenMessages"));
	Frame->SetTitle(FText::FromString(TEXT("The Calloway")));
#if PLATFORM_WINDOWS
	const TSharedPtr<FGenericWindow> Native = Frame->GetNativeWindow(); if (!Native.IsValid()) return false;
	void* Handle = Native->GetOSWindowHandle(); if (!Handle) return false;
	NameWindow(Handle);
	// Die drei Befehle direkt aus Windows geholt, ohne dessen Kopfdateien: Die bringen Tausende Namen mit und je nach Fassung von Unreal fehlt ein Teil davon
	void* Lib = FPlatformProcess::GetDllHandle(TEXT("user32.dll")); if (!Lib) return true;
	using FLoadImage = void* (*)(void*, const TCHAR*, uint32, int32, int32, uint32); using FMetrics = int32 (*)(int32); using FSend = int64 (*)(void*, uint32, uint64, int64);
	const FLoadImage LoadPic = reinterpret_cast<FLoadImage>(FPlatformProcess::GetDllExport(Lib, TEXT("LoadImageW"))); const FMetrics Metrics = reinterpret_cast<FMetrics>(FPlatformProcess::GetDllExport(Lib, TEXT("GetSystemMetrics"))); const FSend Send = reinterpret_cast<FSend>(FPlatformProcess::GetDllExport(Lib, TEXT("SendMessageW")));
	if (!LoadPic || !Metrics || !Send) return true;
	const FString File = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Build/Windows/Application.ico"));
	constexpr int32 WideBig = 11, HighBig = 12, WideSmall = 49, HighSmall = 50; constexpr uint32 SetIcon = 0x0080, IsIcon = 1, FromFile = 0x0010; // SM_CXICON, SM_CYICON, SM_CXSMICON, SM_CYSMICON, WM_SETICON, IMAGE_ICON, LR_LOADFROMFILE
	if (!FPaths::FileExists(File)) UE_LOG(LogTemp, Warning, TEXT("Calloway: Zeichen fuer das Fenster fehlt: %s"), *File);
	static void* const Big = LoadPic(nullptr, *File, IsIcon, Metrics(WideBig), Metrics(HighBig), FromFile); static void* const Little = LoadPic(nullptr, *File, IsIcon, Metrics(WideSmall), Metrics(HighSmall), FromFile);
	// Am Fenster und an seiner Klasse: Fragt Windows das Fenster nicht, nimmt es das Zeichen der Klasse, und das ist sonst das von Unreal
	using FKlasse = uint64 (*)(void*, int32, int64); const FKlasse Klasse = reinterpret_cast<FKlasse>(FPlatformProcess::GetDllExport(Lib, TEXT("SetClassLongPtrW")));
	if (Big) { Send(Handle, SetIcon, 1, reinterpret_cast<int64>(Big)); if (Klasse) Klasse(Handle, -14, reinterpret_cast<int64>(Big)); }
	if (Little) { Send(Handle, SetIcon, 0, reinterpret_cast<int64>(Little)); if (Klasse) Klasse(Handle, -34, reinterpret_cast<int64>(Little)); }
#endif
	return true;
}
