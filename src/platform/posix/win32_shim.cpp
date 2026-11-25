// The Win32 calls of windows.h (this folder) on POSIX and SDL3
#include "windows.h"

#include <SDL3/SDL.h>

#include <dirent.h>
#include <fnmatch.h>
#include <pthread.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include <cerrno>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "sdl_keys.h"

// ---- Time ----

BOOL QueryPerformanceCounter(LARGE_INTEGER* t) {
    timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    t->QuadPart = int64_t(ts.tv_sec) * 1000000000 + ts.tv_nsec;
    return TRUE;
}

BOOL QueryPerformanceFrequency(LARGE_INTEGER* f) {
    f->QuadPart = 1000000000;
    return TRUE;
}

ULONGLONG GetTickCount64() {
    timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ULONGLONG(ts.tv_sec) * 1000 + ULONGLONG(ts.tv_nsec) / 1000000;
}

void Sleep(DWORD ms) {
    if (ms == INFINITE) {
        for (;;) pause();
    }
    timespec ts{time_t(ms / 1000), long(ms % 1000) * 1000000};
    while (nanosleep(&ts, &ts) == -1 && errno == EINTR) {}
}

// ---- Threads ----

namespace {
struct Thread {
    pthread_t id;
    LPTHREAD_START_ROUTINE fn;
    LPVOID arg;
};
void* thread_main(void* p) {
    auto* t = static_cast<Thread*>(p);
    t->fn(t->arg);
    return nullptr;
}
}  // namespace

HANDLE CreateThread(void*, size_t stack, LPTHREAD_START_ROUTINE fn, LPVOID arg, DWORD, DWORD*) {
    auto* t = new Thread{{}, fn, arg};
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    if (stack) pthread_attr_setstacksize(&attr, stack);   // reserved, only touched pages are used
    int r = pthread_create(&t->id, &attr, thread_main, t);
    pthread_attr_destroy(&attr);
    if (r != 0) {
        fprintf(stderr, "[thread] could not start a thread (%s)\n", strerror(r));
        delete t;
        return nullptr;
    }
    return t;
}

DWORD WaitForSingleObject(HANDLE h, DWORD) {
    if (!h) return 0;
    pthread_join(static_cast<Thread*>(h)->id, nullptr);
    return 0;
}

BOOL CloseHandle(HANDLE) { return TRUE; }

void ExitProcess(UINT code) {
    fflush(nullptr);
    _exit(int(code));   // as on Windows: no static destructors while other threads still run
}

// ---- Files ----

BOOL CreateDirectoryA(const char* path, void*) { return mkdir(path, 0755) == 0; }

DWORD GetFileAttributesA(const char* path) {
    struct stat st;
    if (stat(path, &st) != 0) return INVALID_FILE_ATTRIBUTES;
    return S_ISDIR(st.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
}

BOOL MoveFileExA(const char* from, const char* to, DWORD) { return rename(from, to) == 0; }

DWORD GetModuleFileNameA(void*, char* out, DWORD size) {
    ssize_t n = readlink("/proc/self/exe", out, size ? size - 1 : 0);
    if (n < 0) n = 0;
    if (size) out[n] = 0;
    return DWORD(n);
}

DWORD GetFullPathNameA(const char* path, DWORD size, char* out, char** file_part) {
    if (file_part) *file_part = nullptr;
    std::string full;
    if (char* r = realpath(path, nullptr)) {
        full = r;
        free(r);
    } else if (path[0] == '/') {
        full = path;
    } else {
        char cwd[PATH_MAX];
        full = std::string(getcwd(cwd, sizeof cwd) ? cwd : ".") + "/" + path;
    }
    if (full.size() + 1 > size) return DWORD(full.size() + 1);
    memcpy(out, full.c_str(), full.size() + 1);
    return DWORD(full.size());
}

namespace {
struct Find {
    std::vector<std::string> names;
    std::vector<bool> dirs;
    size_t next = 0;
};
bool find_next(Find* f, WIN32_FIND_DATAA* fd) {
    if (f->next >= f->names.size()) return false;
    snprintf(fd->cFileName, sizeof fd->cFileName, "%s", f->names[f->next].c_str());
    fd->dwFileAttributes = f->dirs[f->next] ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
    f->next++;
    return true;
}
}  // namespace

HANDLE FindFirstFileA(const char* pattern, WIN32_FIND_DATAA* fd) {
    std::string p = pattern;
    size_t slash = p.find_last_of('/');
    std::string dir = slash == std::string::npos ? "." : p.substr(0, slash);
    std::string mask = slash == std::string::npos ? p : p.substr(slash + 1);
    DIR* d = opendir(dir.c_str());
    if (!d) return INVALID_HANDLE_VALUE;
    auto* f = new Find;
    while (dirent* e = readdir(d)) {
        if (fnmatch(mask.c_str(), e->d_name, 0) != 0) continue;
        f->names.push_back(e->d_name);
        f->dirs.push_back(GetFileAttributesA((dir + "/" + e->d_name).c_str()) == FILE_ATTRIBUTE_DIRECTORY);
    }
    closedir(d);
    if (!find_next(f, fd)) {
        delete f;
        return INVALID_HANDLE_VALUE;
    }
    return f;
}

BOOL FindNextFileA(HANDLE h, WIN32_FIND_DATAA* fd) { return find_next(static_cast<Find*>(h), fd); }

BOOL FindClose(HANDLE h) {
    delete static_cast<Find*>(h);
    return TRUE;
}

int _putenv(const char* assignment) {
    std::string s = assignment;
    size_t eq = s.find('=');
    if (eq == std::string::npos) return -1;
    std::string key = s.substr(0, eq), value = s.substr(eq + 1);
    return value.empty() ? unsetenv(key.c_str()) : setenv(key.c_str(), value.c_str(), 1);
}

// ---- Text ----

int MultiByteToWideChar(UINT, DWORD, const char* s, int n, wchar_t* out, int out_n) {
    if (n < 0) n = int(strlen(s)) + 1;
    int count = 0;
    for (int i = 0; i < n;) {
        uint32_t c = uint8_t(s[i]);
        int extra = c < 0x80 ? 0 : c < 0xE0 ? 1 : c < 0xF0 ? 2 : 3;
        if (c >= 0x80) c &= 0x3Fu >> extra;
        i++;
        for (int k = 0; k < extra && i < n; k++, i++) c = (c << 6) | (uint8_t(s[i]) & 0x3F);
        if (out && count < out_n) out[count] = wchar_t(c);
        count++;
    }
    return count;
}

int WideCharToMultiByte(UINT, DWORD, const wchar_t* s, int n, char* out, int out_n, const char*, BOOL*) {
    if (n < 0) n = int(wcslen(s)) + 1;
    int count = 0;
    auto put = [&](uint8_t b) {
        if (out && count < out_n) out[count] = char(b);
        count++;
    };
    for (int i = 0; i < n; i++) {
        uint32_t c = uint32_t(s[i]);
        if (c < 0x80) put(uint8_t(c));
        else if (c < 0x800) put(uint8_t(0xC0 | (c >> 6))), put(uint8_t(0x80 | (c & 0x3F)));
        else if (c < 0x10000)
            put(uint8_t(0xE0 | (c >> 12))), put(uint8_t(0x80 | ((c >> 6) & 0x3F))), put(uint8_t(0x80 | (c & 0x3F)));
        else
            put(uint8_t(0xF0 | (c >> 18))), put(uint8_t(0x80 | ((c >> 12) & 0x3F))),
                put(uint8_t(0x80 | ((c >> 6) & 0x3F))), put(uint8_t(0x80 | (c & 0x3F)));
    }
    return count;
}

// ---- The window ----

HWND GetForegroundWindow() { return SDL_GetKeyboardFocus(); }

BOOL GetClientRect(HWND hwnd, RECT* r) {
    int w = 0, h = 0;
    if (hwnd) SDL_GetWindowSizeInPixels(hwnd, &w, &h);
    *r = {0, 0, w, h};
    return hwnd != nullptr;
}

BOOL SetWindowTextA(HWND hwnd, const char* text) { return hwnd && SDL_SetWindowTitle(hwnd, text); }

short GetAsyncKeyState(int vk) {
    int count = 0;
    const bool* keys = SDL_GetKeyboardState(&count);
    SDL_Scancode sc = sdl_scancode_from_vk(vk);
    if (vk == VK_SHIFT) return (keys[SDL_SCANCODE_LSHIFT] || keys[SDL_SCANCODE_RSHIFT]) ? short(0x8000) : 0;
    if (vk == VK_CONTROL) return (keys[SDL_SCANCODE_LCTRL] || keys[SDL_SCANCODE_RCTRL]) ? short(0x8000) : 0;
    if (vk == VK_MENU) return (keys[SDL_SCANCODE_LALT] || keys[SDL_SCANCODE_RALT]) ? short(0x8000) : 0;
    return sc != SDL_SCANCODE_UNKNOWN && int(sc) < count && keys[sc] ? short(0x8000) : 0;
}

short GetKeyState(int vk) { return GetAsyncKeyState(vk); }

int MessageBoxA(HWND hwnd, const char* text, const char* caption, UINT) {
    fprintf(stderr, "%s: %s\n", caption, text);
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, caption, text, hwnd);
    return 1;
}

// ---- Keys: Windows virtual-key codes <-> SDL ----

namespace {
struct KeyPair {
    int vk;
    SDL_Scancode sc;
};
const KeyPair KEYS[] = {
    {VK_BACK, SDL_SCANCODE_BACKSPACE}, {VK_TAB, SDL_SCANCODE_TAB},     {VK_RETURN, SDL_SCANCODE_RETURN},
    {VK_ESCAPE, SDL_SCANCODE_ESCAPE},  {VK_SPACE, SDL_SCANCODE_SPACE}, {VK_PRIOR, SDL_SCANCODE_PAGEUP},
    {VK_NEXT, SDL_SCANCODE_PAGEDOWN},  {VK_END, SDL_SCANCODE_END},     {VK_HOME, SDL_SCANCODE_HOME},
    {VK_LEFT, SDL_SCANCODE_LEFT},      {VK_UP, SDL_SCANCODE_UP},       {VK_RIGHT, SDL_SCANCODE_RIGHT},
    {VK_DOWN, SDL_SCANCODE_DOWN},      {VK_DELETE, SDL_SCANCODE_DELETE},
    {VK_SHIFT, SDL_SCANCODE_LSHIFT},   {VK_CONTROL, SDL_SCANCODE_LCTRL}, {VK_MENU, SDL_SCANCODE_LALT},
    {VK_F1, SDL_SCANCODE_F1},   {VK_F2, SDL_SCANCODE_F2},   {VK_F3, SDL_SCANCODE_F3},   {VK_F4, SDL_SCANCODE_F4},
    {VK_F5, SDL_SCANCODE_F5},   {VK_F6, SDL_SCANCODE_F6},   {VK_F7, SDL_SCANCODE_F7},   {VK_F8, SDL_SCANCODE_F8},
    {VK_F9, SDL_SCANCODE_F9},   {VK_F10, SDL_SCANCODE_F10}, {VK_F11, SDL_SCANCODE_F11}, {VK_F12, SDL_SCANCODE_F12},
    {0x0D, SDL_SCANCODE_KP_ENTER},
    // (typing an address: NETWORK's HOST ADDRESS)
    {VK_NUMPAD0, SDL_SCANCODE_KP_0}, {VK_NUMPAD0 + 1, SDL_SCANCODE_KP_1}, {VK_NUMPAD0 + 2, SDL_SCANCODE_KP_2},
    {VK_NUMPAD0 + 3, SDL_SCANCODE_KP_3}, {VK_NUMPAD0 + 4, SDL_SCANCODE_KP_4}, {VK_NUMPAD0 + 5, SDL_SCANCODE_KP_5},
    {VK_NUMPAD0 + 6, SDL_SCANCODE_KP_6}, {VK_NUMPAD0 + 7, SDL_SCANCODE_KP_7}, {VK_NUMPAD0 + 8, SDL_SCANCODE_KP_8},
    {VK_NUMPAD0 + 9, SDL_SCANCODE_KP_9}, {VK_DECIMAL, SDL_SCANCODE_KP_PERIOD}, {VK_OEM_PERIOD, SDL_SCANCODE_PERIOD},
};
}  // namespace

SDL_Scancode sdl_scancode_from_vk(int vk) {
    // Letters follow the keyboard layout, as Windows' virtual keys do
    if (vk >= 'A' && vk <= 'Z') return SDL_GetScancodeFromKey(SDL_Keycode('a' + (vk - 'A')), nullptr);
    if (vk >= '0' && vk <= '9') return SDL_GetScancodeFromKey(SDL_Keycode(vk), nullptr);
    for (const KeyPair& k : KEYS)
        if (k.vk == vk) return k.sc;
    return SDL_SCANCODE_UNKNOWN;
}

int vk_from_sdl(SDL_Scancode sc, SDL_Keycode key) {
    if (key >= 'a' && key <= 'z') return int('A' + (key - 'a'));
    if (key >= '0' && key <= '9') return int(key);
    for (const KeyPair& k : KEYS)
        if (k.sc == sc) return k.vk;
    if (sc == SDL_SCANCODE_RSHIFT) return VK_SHIFT;
    if (sc == SDL_SCANCODE_RCTRL) return VK_CONTROL;
    if (sc == SDL_SCANCODE_RALT) return VK_MENU;
    return 0;
}
