// Das Fenster des Spiels: eigenes Zeichen und eigener Name statt derer von Unreal. Gespielt wird ohne fertiges Paket, darum gehoert das Fenster sonst sichtbar dem Editor.
#include "CallowayInstance.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "GenericPlatform/GenericWindow.h"
#include "HAL/PlatformProcess.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/Paths.h"
#include "Widgets/SWindow.h"

bool UCallowayInstance::OwnWindow(UWorld* World)
{
	UGameViewportClient* View = World ? World->GetGameViewport() : nullptr; const TSharedPtr<SWindow> Frame = View ? View->GetWindow() : nullptr; if (!Frame.IsValid()) return false;
	// Gelbe Hinweise von Unreal selbst gehoeren nicht ins Spiel, sie stehen weiter im Protokoll
	UKismetSystemLibrary::ExecuteConsoleCommand(World, TEXT("DisableAllScreenMessages"));
	Frame->SetTitle(FText::FromString(TEXT("The Calloway")));
#if PLATFORM_WINDOWS
	const TSharedPtr<FGenericWindow> Native = Frame->GetNativeWindow(); if (!Native.IsValid()) return false;
	void* Handle = Native->GetOSWindowHandle(); if (!Handle) return false;
	// Die drei Befehle direkt aus Windows geholt, ohne dessen Kopfdateien: Die bringen Tausende Namen mit und je nach Fassung von Unreal fehlt ein Teil davon
	void* Lib = FPlatformProcess::GetDllHandle(TEXT("user32.dll")); if (!Lib) return true;
	using FLoadImage = void* (*)(void*, const TCHAR*, uint32, int32, int32, uint32); using FMetrics = int32 (*)(int32); using FSend = int64 (*)(void*, uint32, uint64, int64);
	const FLoadImage LoadPic = reinterpret_cast<FLoadImage>(FPlatformProcess::GetDllExport(Lib, TEXT("LoadImageW"))); const FMetrics Metrics = reinterpret_cast<FMetrics>(FPlatformProcess::GetDllExport(Lib, TEXT("GetSystemMetrics"))); const FSend Send = reinterpret_cast<FSend>(FPlatformProcess::GetDllExport(Lib, TEXT("SendMessageW")));
	if (!LoadPic || !Metrics || !Send) return true;
	const FString File = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Build/Windows/Application.ico"));
	constexpr int32 WideBig = 11, HighBig = 12, WideSmall = 49, HighSmall = 50; constexpr uint32 SetIcon = 0x0080, IsIcon = 1, FromFile = 0x0010; // SM_CXICON, SM_CYICON, SM_CXSMICON, SM_CYSMICON, WM_SETICON, IMAGE_ICON, LR_LOADFROMFILE
	if (void* Big = LoadPic(nullptr, *File, IsIcon, Metrics(WideBig), Metrics(HighBig), FromFile)) Send(Handle, SetIcon, 1, reinterpret_cast<int64>(Big));
	if (void* Little = LoadPic(nullptr, *File, IsIcon, Metrics(WideSmall), Metrics(HighSmall), FromFile)) Send(Handle, SetIcon, 0, reinterpret_cast<int64>(Little));
#endif
	return true;
}
