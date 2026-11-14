// Windows virtual-key codes <-> SDL keys (win32_shim.cpp), for the window's
// key messages (vk_presenter.cpp) and GetAsyncKeyState
#pragma once
#include <SDL3/SDL_keyboard.h>

SDL_Scancode sdl_scancode_from_vk(int vk);
int vk_from_sdl(SDL_Scancode sc, SDL_Keycode key);   // 0: a key the game has no code for
