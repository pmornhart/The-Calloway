#define _WIN32_WINNT 0x0A00
#define NTDDI_VERSION 0x0A000000
#include <windows.h>
#include <shellapi.h>
#include <shobjidl.h>
#include <string>
#include <cstdio>
typedef unsigned int uint32; typedef unsigned short uint16; typedef unsigned char uint8;
struct FKennung { uint32 A; uint16 B, C; uint8 D[8]; };
struct FFeld { FKennung Art; uint32 Nr; }; struct FWert { uint16 Typ = 31; uint16 Leer[3] = {0,0,0}; const wchar_t* Text = nullptr; void* Rest = nullptr; };
static const FKennung Speicher = {0x886d8eeb,0x8cf2,0x4446,{0x8d,0x02,0xcd,0xba,0x1d,0xbd,0xcf,0x99}}, Art = {0x9f4c2855,0x9f79,0x4b39,{0xa8,0xd0,0xe1,0xd4,0x2d,0xe1,0xd5,0xf3}};
static std::wstring Ico, Me;
void Name(HWND H, const wchar_t* Id, bool bVoll)
{
	auto Hole = (int(*)(void*, const FKennung&, void**))GetProcAddress(LoadLibraryW(L"shell32.dll"), "SHGetPropertyStoreForWindow"); void** St = nullptr; int R = Hole(H, Speicher, (void**)&St); wprintf(L"store %x\n", R); if (R < 0) return;
	void** T = (void**)*St; auto Set = [&](uint32 Nr, const wchar_t* X) { FFeld F{Art, Nr}; FWert W; W.Text = X; wprintf(L"set %u %x\n", Nr, ((int(*)(void*, const FFeld&, const FWert&))T[6])(St, F, W)); };
	static std::wstring Res = Ico + L",0"; if (bVoll) { Set(2, Me.c_str()); Set(4, L"The Calloway"); Set(3, Res.c_str()); } Set(5, Id);
	((uint32(*)(void*))T[7])(St); ((uint32(*)(void*))T[2])(St);
}
LRESULT CALLBACK P(HWND H, UINT M, WPARAM W, LPARAM L) { return DefWindowProcW(H, M, W, L); }
void Pump(DWORD Ms) { DWORD E = GetTickCount() + Ms; MSG M; while (GetTickCount() < E) { while (PeekMessageW(&M, 0, 0, 0, PM_REMOVE)) DispatchMessageW(&M); Sleep(10); } }
int main()
{
	int N; wchar_t** A = CommandLineToArgvW(GetCommandLineW(), &N); int V = _wtoi(A[1]); wchar_t B[600]; GetFullPathNameW(L"gut.ico", 600, B, 0); Ico = B; GetModuleFileNameW(0, B, 600); Me = B;
	std::wstring Id = L"Calloway.Probe" + std::to_wstring(V);
	if (V >= 1) SetCurrentProcessExplicitAppUserModelID(Id.c_str());
	WNDCLASSW C{}; C.lpfnWndProc = P; C.hInstance = GetModuleHandle(0); C.lpszClassName = L"probe"; C.hIcon = LoadIconW(C.hInstance, MAKEINTRESOURCEW(1)); RegisterClassW(&C);
	HWND H = CreateWindowExW(WS_EX_APPWINDOW, L"probe", (L"V" + std::to_wstring(V)).c_str(), WS_POPUP | WS_CAPTION | WS_SYSMENU, 30 + V * 150, 60, 140, 90, 0, 0, C.hInstance, 0); ShowWindow(H, SW_SHOW); Pump(4000);
	if (V >= 1) Name(H, Id.c_str(), V >= 2);
	if (V >= 1) { void* I = LoadImageW(0, Ico.c_str(), IMAGE_ICON, 32, 32, LR_LOADFROMFILE); wprintf(L"icon %p\n", I); SendMessageW(H, WM_SETICON, 1, (LPARAM)I); I = LoadImageW(0, Ico.c_str(), IMAGE_ICON, 16, 16, LR_LOADFROMFILE); SendMessageW(H, WM_SETICON, 0, (LPARAM)I);
		if (V >= 3) { SetClassLongPtrW(H, GCLP_HICON, (LONG_PTR)SendMessageW(H, WM_GETICON, 1, 0)); SetClassLongPtrW(H, GCLP_HICONSM, (LONG_PTR)I); }
		if (V >= 4) { ShowWindow(H, SW_HIDE); ShowWindow(H, SW_SHOW); } }
	fflush(stdout); Pump(25000); return 0;
}
