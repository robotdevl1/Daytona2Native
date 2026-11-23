// Battle on the Edge's BEGINNER course, the dome, inside Power Edition
// (docs/DOME_PLAN.md; the findings in docs/DAYTONA2_TECH.md, The dome in
// Power Edition). The dome is the same track as PE's BEGINNER with other
// scenery, so it is raced as PE's BEGINNER (course 1) with Battle on the
// Edge's scenery: while it is the course, the pages of BOTE's ROMs listed in
// res/dome/pages.txt are served at their own addresses in place of PE's (the
// CPU's CROM reads, the texture port, the scene builder's model reads), and
// course 1's descriptor points at BOTE's course directory.
#pragma once
#include <atomic>
#include <cstddef>
#include <cstdint>

namespace dome {

// At start-up (Power Edition only): BOTE's ROMs from data/daytona2/ and the
// page list. False (and the dome not offered) when either is missing
bool load();
bool available();

// BEGINNER COURSE: DOME, from the menu's setting, LW_DOME=1, or VIEW on the
// course select with BEGINNER highlighted (the game thread flips it)
extern std::atomic<bool> g_wanted;
// The overlay is on: set at the course's load (course 1 and the dome wanted),
// off at the load of anything else
extern std::atomic<bool> g_active;
// For the window: 1 the dome / 2 the outdoor course was just shown or chosen
// on the course select (a notice); the window takes it and, when g_wanted
// changed, saves the setting
extern std::atomic<int> g_notice;

// The overlay's pages, or nullptr when it is off or the page is PE's
const uint8_t* crom(size_t offset);                  // the fixed CROM, file offset
const uint8_t* banked(uint32_t bank, uint32_t off);  // the banked CROM: hardware bank (0-15), offset in it
const uint8_t* vrom(size_t offset);                  // the VROM, byte offset (the texture port)

// The scene builder's own lookup (it runs a frame behind, so the frame
// carries whether the overlay was on: R3DFrameState::dome)
const uint8_t* vrom_data();
const uint8_t* vrom_pages();   // one byte per 4 KB page: 1 = BOTE's
size_t vrom_size();

// The game thread: the course's load (games.py hook at the start of
// fn_0001ACC4) and each frame (the course select's VIEW toggle)
void course_load();
void frame();

}  // namespace dome
