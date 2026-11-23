#pragma once
// LW_ROMMAP=file (a debugging aid): for every 4 KB page of the fixed CROM,
// the banked CROM and the VROM, the first game frame that read it. The CPU's
// reads of the CROM windows (runtime.cpp, rom_ptr), the texture port's
// uploads from the VROM and the scene builder's model reads (r3d_scene.cpp)
// mark their page; rom_map_dump() writes one line per page touched,
// "<rom> <offset> <first frame>", at the exit. What a course's load reads is
// then the pages first touched between the course select and the race.
// LW_ROMMAP_FROM=N: only reads from game frame N on are recorded (the boot's
// hardware tests read most of the VROM).
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <memory>

namespace rom_map {

enum Rom { CROM, BANKED, VROM, COUNT };
inline const char* const kNames[COUNT] = {"crom", "banked", "vrom"};

struct Map {
    size_t pages = 0;
    std::unique_ptr<std::atomic<uint32_t>[]> first;   // frame + 1; 0 = never
};
inline Map g_maps[COUNT];
inline bool g_on = false;
inline std::atomic<uint64_t> g_frame_now{0};
inline uint64_t g_from = 0;

inline void init(Rom r, size_t bytes) {
    if (!getenv("LW_ROMMAP")) return;
    g_on = true;
    if (const char* f = getenv("LW_ROMMAP_FROM")) g_from = strtoull(f, nullptr, 10);
    g_maps[r].pages = (bytes + 0xFFF) >> 12;
    g_maps[r].first.reset(new std::atomic<uint32_t>[g_maps[r].pages]());
}

inline void touch(Rom r, size_t offset, size_t bytes = 1) {
    Map& m = g_maps[r];
    uint64_t now = g_frame_now.load(std::memory_order_relaxed);
    if (!m.pages || now < g_from) return;
    uint32_t f = uint32_t(now) + 1;
    for (size_t p = offset >> 12, e = (offset + (bytes ? bytes : 1) - 1) >> 12; p <= e && p < m.pages; p++) {
        uint32_t zero = 0;
        if (m.first[p].load(std::memory_order_relaxed) == 0)
            m.first[p].compare_exchange_strong(zero, f, std::memory_order_relaxed);
    }
}

inline void dump() {
    const char* path = getenv("LW_ROMMAP");
    if (!g_on || !path) return;
    FILE* f = fopen(path, "w");
    if (!f) return;
    for (int r = 0; r < COUNT; r++)
        for (size_t p = 0; p < g_maps[r].pages; p++)
            if (uint32_t v = g_maps[r].first[p].load()) fprintf(f, "%s %08zX %u\n", kNames[r], p << 12, v - 1);
    fclose(f);
    printf("[rommap] written to %s\n", path);
}

}  // namespace rom_map
