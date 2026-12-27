// Das Fenster des Spiels: eigenes Zeichen und eigener Name statt derer von Unreal. Gespielt wird ohne fertiges Paket, darum gehoert das Fenster sonst sichtbar dem Editor.
#include "CallowayInstance.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "GenericPlatform/GenericWindow.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/Paths.h"
#include "Widgets/SWindow.h"
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#endif

bool UCallowayInstance::OwnWindow(UWorld* World)
{
	UGameViewportClient* View = World ? World->GetGameViewport() : nullptr; const TSharedPtr<SWindow> Frame = View ? View->GetWindow() : nullptr; if (!Frame.IsValid()) return false;
	// Gelbe Hinweise von Unreal selbst gehoeren nicht ins Spiel, sie stehen weiter im Protokoll
	UKismetSystemLibrary::ExecuteConsoleCommand(World, TEXT("DisableAllScreenMessages"));
	Frame->SetTitle(FText::FromString(TEXT("The Calloway")));
#if PLATFORM_WINDOWS
	const TSharedPtr<FGenericWindow> Native = Frame->GetNativeWindow(); if (!Native.IsValid()) return false;
	HWND Handle = static_cast<HWND>(Native->GetOSWindowHandle()); if (!Handle) return false;
	const FString File = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / TEXT("Build/Windows/Application.ico"));
	constexpr int WideBig = 11, HighBig = 12, WideSmall = 49, HighSmall = 50; constexpr UINT SetIcon = 0x0080, IsIcon = 1, FromFile = 0x0010; // Zahlen statt Namen: Unreal blendet einen Teil der Windows-Namen aus
	const auto Load = [&File](int Wide, int High) { return ::LoadImageW(nullptr, *File, IsIcon, ::GetSystemMetrics(Wide), ::GetSystemMetrics(High), FromFile); };
	if (HANDLE Big = Load(WideBig, HighBig)) ::SendMessageW(Handle, SetIcon, 1, reinterpret_cast<LPARAM>(Big));
	if (HANDLE Small = Load(WideSmall, HighSmall)) ::SendMessageW(Handle, SetIcon, 0, reinterpret_cast<LPARAM>(Small));
#endif
	return true;
}
