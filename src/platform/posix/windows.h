// Linux (and other POSIX) builds: the small part of the Win32 API the game
// uses, on POSIX and SDL3. CMakeLists.txt puts this folder on the include
// path only off Windows, so the game's #include <windows.h> lands here.
// What has no meaning here (GDI, WIC, WinHTTP, WASAPI, Media Foundation) is
// not in it: those files have their own #ifdef _WIN32 branches.
#pragma once

#include <climits>   // (INT_MIN... <windows.h> brings them along)
#include <cstddef>
#include <cstdint>
#include <ctime>
#include <cwchar>

#include <unistd.h>

struct SDL_Window;

typedef uint32_t DWORD;
typedef uint16_t WORD;
typedef uint8_t BYTE;
typedef int32_t LONG;
typedef int BOOL;
typedef unsigned int UINT;
typedef uint64_t ULONGLONG;
typedef int64_t LONGLONG;
typedef uintptr_t WPARAM;
typedef intptr_t LPARAM;
typedef intptr_t LRESULT;
typedef intptr_t INT_PTR;
typedef intptr_t LONG_PTR;
typedef void* LPVOID;
typedef void* HANDLE;
typedef void* HFONT;   // (unused off Windows: the menus' text goes through stb_truetype)
typedef void* HDC;
typedef SDL_Window* HWND;   // VkPresenter's window

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif
#define WINAPI
#define CALLBACK
#define MAX_PATH 4096
#define INFINITE 0xFFFFFFFFu
#define INVALID_HANDLE_VALUE (reinterpret_cast<HANDLE>(intptr_t(-1)))
#define INVALID_FILE_ATTRIBUTES 0xFFFFFFFFu
#define FILE_ATTRIBUTE_DIRECTORY 0x10u
#define FILE_ATTRIBUTE_NORMAL 0x80u
#define STACK_SIZE_PARAM_IS_A_RESERVATION 0x10000u
#define MOVEFILE_REPLACE_EXISTING 1u
#define MB_OK 0u
#define MB_ICONERROR 0x10u
#define CP_UTF8 65001u

union LARGE_INTEGER {
    struct { DWORD LowPart; LONG HighPart; };
    int64_t QuadPart;
};
struct POINT { LONG x, y; };
struct RECT { LONG left, top, right, bottom; };
struct SIZE { LONG cx, cy; };

// BMP headers (screenshots and captures): packed as on Windows
#pragma pack(push, 2)
struct BITMAPFILEHEADER {
    WORD bfType;
    DWORD bfSize;
    WORD bfReserved1, bfReserved2;
    DWORD bfOffBits;
};
#pragma pack(pop)
struct BITMAPINFOHEADER {
    DWORD biSize;
    LONG biWidth, biHeight;
    WORD biPlanes, biBitCount;
    DWORD biCompression, biSizeImage;
    LONG biXPelsPerMeter, biYPelsPerMeter;
    DWORD biClrUsed, biClrImportant;
};

struct WIN32_FIND_DATAA {
    DWORD dwFileAttributes;
    char cFileName[MAX_PATH];
};

// Window messages VkPresenter hands to its input_hook (made from SDL events)
#define WM_KEYDOWN 0x0100
#define WM_MOUSEMOVE 0x0200
#define WM_LBUTTONDOWN 0x0201
#define WM_RBUTTONDOWN 0x0204
#define WM_MOUSEWHEEL 0x020A
#define WHEEL_DELTA 120

#define LOWORD(l) (WORD(uintptr_t(l) & 0xFFFF))
#define HIWORD(l) (WORD((uintptr_t(l) >> 16) & 0xFFFF))
#define MAKELPARAM(lo, hi) (LPARAM(int32_t(uint32_t(WORD(lo)) | (uint32_t(WORD(hi)) << 16))))
#define MAKEWPARAM(lo, hi) (WPARAM(uint32_t(WORD(lo)) | (uint32_t(WORD(hi)) << 16)))
#define GET_X_LPARAM(lp) (int(short(LOWORD(lp))))
#define GET_Y_LPARAM(lp) (int(short(HIWORD(lp))))
#define GET_WHEEL_DELTA_WPARAM(wp) (short(HIWORD(wp)))

// Virtual-key codes (the Windows values; letters and digits are their ASCII capitals)
#define VK_BACK 0x08
#define VK_TAB 0x09
#define VK_RETURN 0x0D
#define VK_SHIFT 0x10
#define VK_CONTROL 0x11
#define VK_MENU 0x12
#define VK_ESCAPE 0x1B
#define VK_SPACE 0x20
#define VK_PRIOR 0x21
#define VK_NEXT 0x22
#define VK_END 0x23
#define VK_HOME 0x24
#define VK_LEFT 0x25
#define VK_UP 0x26
#define VK_RIGHT 0x27
#define VK_DOWN 0x28
#define VK_DELETE 0x2E
#define VK_NUMPAD0 0x60
#define VK_NUMPAD9 0x69
#define VK_DECIMAL 0x6E
#define VK_OEM_PERIOD 0xBE
#define VK_F1 0x70
#define VK_F2 0x71
#define VK_F3 0x72
#define VK_F4 0x73
#define VK_F5 0x74
#define VK_F6 0x75
#define VK_F7 0x76
#define VK_F8 0x77
#define VK_F9 0x78
#define VK_F10 0x79
#define VK_F11 0x7A
#define VK_F12 0x7B

inline BOOL PtInRect(const RECT* r, POINT p) { return p.x >= r->left && p.x < r->right && p.y >= r->top && p.y < r->bottom; }

// The C runtime's Microsoft names
#define _environ environ
inline int localtime_s(struct tm* out, const time_t* t) { return localtime_r(t, out) ? 0 : 1; }

// Time
BOOL QueryPerformanceCounter(LARGE_INTEGER* t);
BOOL QueryPerformanceFrequency(LARGE_INTEGER* f);
ULONGLONG GetTickCount64();
void Sleep(DWORD ms);
inline UINT timeBeginPeriod(UINT) { return 0; }
inline UINT timeEndPeriod(UINT) { return 0; }

// Threads: CreateThread with its stack size (the game thread needs 512 MB)
typedef DWORD(WINAPI* LPTHREAD_START_ROUTINE)(LPVOID);
HANDLE CreateThread(void* attributes, size_t stack, LPTHREAD_START_ROUTINE fn, LPVOID arg, DWORD flags, DWORD* id);
DWORD WaitForSingleObject(HANDLE h, DWORD ms);
BOOL CloseHandle(HANDLE h);
[[noreturn]] void ExitProcess(UINT code);

// Files
BOOL CreateDirectoryA(const char* path, void* attributes);
DWORD GetFileAttributesA(const char* path);
BOOL MoveFileExA(const char* from, const char* to, DWORD flags);
DWORD GetModuleFileNameA(void* module, char* out, DWORD size);
DWORD GetFullPathNameA(const char* path, DWORD size, char* out, char** file_part);
HANDLE FindFirstFileA(const char* pattern, WIN32_FIND_DATAA* fd);
BOOL FindNextFileA(HANDLE h, WIN32_FIND_DATAA* fd);
BOOL FindClose(HANDLE h);
int _putenv(const char* assignment);

// Text: UTF-8 <-> wchar_t (UTF-32 here)
int MultiByteToWideChar(UINT cp, DWORD flags, const char* s, int n, wchar_t* out, int out_n);
int WideCharToMultiByte(UINT cp, DWORD flags, const wchar_t* s, int n, char* out, int out_n, const char*, BOOL*);

// The window (SDL): focus, size, title, keys held, message boxes
HWND GetForegroundWindow();
BOOL GetClientRect(HWND hwnd, RECT* r);
inline BOOL ScreenToClient(HWND, POINT*) { return TRUE; }   // VkPresenter already sends window coordinates
BOOL SetWindowTextA(HWND hwnd, const char* text);
short GetAsyncKeyState(int vk);
short GetKeyState(int vk);
int MessageBoxA(HWND hwnd, const char* text, const char* caption, UINT type);
