// The two Daytona USA 2 ROM sets. Each one's PowerPC code is recompiled into
// a program of its own (CMake's D2_SET, build.sh), and both programs live in
// the project's folder: Daytona2PE and Daytona2BOTE. Each reads its ROM from
// data/<set>/ and keeps its EEPROM in save/eeprom_<set>.bin; the rest of
// save/ (the menu's settings, the wheel) is shared.
#pragma once
#include <cstring>

#ifndef D2_SET
#define D2_SET "dayto2pe"   // (the tests, which do not depend on the set)
#endif

struct GameSet {
    const char* set;          // the MAME set name, data/<set>/
    const char* program;      // the program's name (.exe on Windows)
    const char* title;
    const wchar_t* menu_name; // the main menu's GAME choice
};

inline constexpr GameSet GAME_SETS[2] = {
    {"dayto2pe", "Daytona2PE", "Daytona USA 2 Power Edition", L"POWER EDITION"},
    {"daytona2", "Daytona2BOTE", "Daytona USA 2 Battle on the Edge", L"BATTLE ON THE EDGE"},
};

// This program's game: its index in GAME_SETS
inline int this_game() { return strcmp(D2_SET, GAME_SETS[1].set) == 0 ? 1 : 0; }
