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

// BEGINNER COURSE: the menu's setting (LW_DOME=1 over it): the scenery
// BEGINNER has unless VIEW is held as it is chosen on the course select
extern std::atomic<bool> g_default;
// This game's: the setting, or the other scenery when BEGINNER was chosen
// with VIEW held (the game thread, at the course select)
extern std::atomic<bool> g_wanted;
// The overlay is on: set at the course's load (course 1 and the dome wanted),
// off at the load of anything else
extern std::atomic<bool> g_active;
// The course select's corner brackets in blue instead of red: BEGINNER
// highlighted with VIEW held (the other scenery), and kept through the
// select's close when it was chosen so (the scene builder: R3DFrameState)
extern std::atomic<bool> g_marker_blue;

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
// fn_0001ACC4) and each frame (the course select's VIEW held)
void course_load();
void frame();

}  // namespace dome
