// The game: Daytona USA 2 Power Edition (the MAME set dayto2pe). It reads its
// ROM from data/dayto2pe/ and keeps its EEPROM in save/eeprom_dayto2pe.bin.
// Battle on the Edge's ROM (data/daytona2/) is read only for its dome course
// (dome.h): its own program is no longer built
#pragma once

#define D2_SET "dayto2pe"   // (in paths: data/, save/, out/)

struct GameSet {
    const char* set;          // the MAME set name, data/<set>/
    const char* program;      // the program's name (.exe on Windows)
    const char* title;
};

inline constexpr GameSet GAME = {"dayto2pe", "Daytona2PE", "Daytona USA 2 Power Edition"};
