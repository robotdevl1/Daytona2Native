#include "dome.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <string>
#include <vector>

#ifndef _WIN32
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

#include "ppc_rt.h"
#include "runtime.h"
#include "inputs.h"
#include "../video/r3d_state.h"

namespace dome {

std::atomic<bool> g_default{false}, g_wanted{false}, g_active{false};
std::atomic<bool> g_marker_blue{false};

namespace {

// One of BOTE's ROMs: mapped read-only (only the pages served are ever read
// from it), and which of its 4 KB pages the overlay serves
struct Rom {
    const uint8_t* data = nullptr;
    size_t size = 0;
    std::vector<uint8_t> pages;
#ifdef _WIN32
    std::vector<uint8_t> copy;
#endif
    bool open(const std::string& path) {
#ifdef _WIN32
        FILE* f = fopen(path.c_str(), "rb");
        if (!f) return false;
        fseek(f, 0, SEEK_END);
        copy.resize(size_t(ftell(f)));
        fseek(f, 0, SEEK_SET);
        bool ok = fread(copy.data(), 1, copy.size(), f) == copy.size();
        fclose(f);
        if (!ok) return false;
        data = copy.data(), size = copy.size();
#else
        int fd = ::open(path.c_str(), O_RDONLY);
        if (fd < 0) return false;
        struct stat st;
        if (fstat(fd, &st) != 0 || st.st_size <= 0) { close(fd); return false; }
        void* p = mmap(nullptr, size_t(st.st_size), PROT_READ, MAP_PRIVATE, fd, 0);
        close(fd);
        if (p == MAP_FAILED) return false;
        data = static_cast<const uint8_t*>(p), size = size_t(st.st_size);
#endif
        pages.assign((size + 0xFFF) >> 12, 0);
        return true;
    }
    const uint8_t* at(size_t off) const {
        size_t p = off >> 12;
        return p < pages.size() && pages[p] ? data + off : nullptr;
    }
};

Rom g_crom, g_banked, g_vrom;
bool g_loaded = false;

// Course 1's descriptor in PE's program (fn_0001ACC4: 0x80 bytes per course
// from 0xDA11C); its words 5-19 point at the course's 15 directory entries
constexpr uint32_t kDescriptor = 0xDA11C + 0x80 * 1;
constexpr uint32_t kPeDirectory = 0xFF800040;     // PE's entry for course 1 (CROM offset 0x40)
constexpr uint32_t kBoteDirectory = 0xFF900040;   // BOTE's (CROM offset 0x100040)

// The course select (found by comparing RAM dumps of two runs whose selects
// came at different times, tech doc): the selects' task's step, 0xADDD4 (PE's
// code) on the course select (0xAF218 the car select, 0xAF310 AT/MT), and the
// highlighted course (1 BEGINNER; it stays after the choice). Not the step:
// 0x73797A (a frame counter) and 0x731271 (0x34 for only part of the select)
constexpr uint32_t kSelectStep = 0x500338, kCursor = 0x500340;
constexpr uint32_t kCourseSelect = 0x000ADDD4;
// A game is in progress (a player has started: 1 from the entry to the name
// entry, 0 in the attract, before and after a game; found by comparing RAM
// dumps, one of several such flags at 0x737B64-0x737B9C)
constexpr uint32_t kGame = 0x737B9C;
// The game's scene (found by comparing RAM dumps): 0x05 the attract, 0x11 the
// race, 0x17 RESULTS, 0x19 the name entry, which loads PE's own scene from
// the ROM (its textures and models read through the overlay came out BOTE's)
constexpr uint32_t kScene = 0x105005;
constexpr uint8_t kNameEntry = 0x19;

// The dome's node tree. The Real3D draws the scenery from node trees in its
// culling RAM, and a list in RAM turns node numbers into culling addresses
// (fn_0000F330: list[n]; at 0x711278 in PE, 0x7203F0 in BOTE). Each course's
// scenery stream (bank 5 in PE, bank 0 in BOTE) gives, for each section of
// the track, groups of node numbers relative to the course's base
// [0x105038], from a table by course (PE's RAM 0x72E068). PE loads every
// course's nodes and list at boot: its common part (cars and other shared
// models) is list entries 0-5327, then each course's (BEGINNER's base 5514).
// BOTE loads its common part at boot and the course's at its load: three
// parts, each a list part followed by a block of culling words, all in its
// banked CROM bank 0 (the list's words little-endian, the last flagged
// 0x02000000; the blocks byte for byte), BEGINNER's base 5080.
struct TreePart { size_t list_from; uint32_t entries; size_t block_from; uint32_t cull_at, cull_words; };
constexpr TreePart kTree[] = {
    {0x400230, 4597, 0x409468, 0x80000, 0xB7D5E - 0x80000},   // (BOTE's common part, at its boot)
    {0x4E8C00, 483, 0x4E9DA8, 0xB7D5E, 0x29F70 / 4},          // (the course's, at its load)
    {0x607D40, 817, 0x608A0C, 0xC8000, 0x226A0 / 4},
};
constexpr uint32_t kBoteBase = 5080;
// While the dome is on, BOTE's whole list stands in PE's list from entry
// 5328 (PE's per-course sections, not drawn in a dome race; its common part
// stays) and its blocks in culling words 0x80000-0xD09A8 (PE's other
// courses' and BEGINNER's own nodes: PE draws nothing else from there), with
// course 1's base, its number of groups (PE's table at 0xCBFF8: 2, BOTE's 6)
// and BOTE's sixth group's set-up (0xCBFD4[5]: 3, as BOTE's 0xBA6A0) set to
// BOTE's. PE's own words are kept aside and put back after
constexpr uint32_t kPeList = 0x711278, kListAt = 5328;
constexpr uint32_t kListEntries = 4597 + 483 + 817;
constexpr uint32_t kCullFrom = 0x80000, kCullTo = 0xD09A8;
struct Word { uint32_t addr, dome; };
constexpr Word kWords[] = {
    {0x72E068 + 4 * 1, kListAt + kBoteBase},   // course 1's base in the list
    {0xCBFF8 + 4 * 1, 6},                      // course 1's groups a section
    {0xCBFD4 + 4 * 5, 3},                      // the sixth group's set-up
    // The course's animated objects (descriptor word 4, fn_000546B0: records
    // of 0x20 bytes with a function and data in the program): none (PE's own
    // list's end record, 0xEA4A0), unless the dome's are there (tree_in)
    {kDescriptor + 4 * 4, 0xEA4A0},
    // BOTE never draws the stream's first group on BEGINNER (its group-mask
    // list by course, 0xBA700: 999, 0x80000000); PE's list for course 1
    // (0xCC018, shared with course 0) has mask 0
    {0xCC018 + 4, 0x80000000},
};
std::vector<uint8_t> g_cull_saved;
std::vector<uint32_t> g_list_saved;
// The texture-animation table (lists of [VROM source, header, size], then
// the animated textures' frames): copied to RAM at boot from the banked
// file, PE's at 0x55F000 (from 0x17FF000), BOTE's at 0x63F000 (from
// 0x1FFF000). PE's own code reads PE's: while the dome is on it holds BOTE's
constexpr uint32_t kTexTableAt = 0x55F000;
constexpr size_t kTexTableFrom = 0x1FFF000, kTexTableBytes = 0x600;
std::vector<uint8_t> g_textable_saved;
uint32_t g_words_saved[std::size(kWords)];
// Experiments (not needed so far): BOTE's culling-hi words from its boot
// (LW_DOME_HI=1) and its polygon RAM (LW_DOME_POLY=1: its fixed CROM's first
// 0xFC840 bytes, each word reversed, as its boot's DMA copies them)
struct HiBlock { uint32_t at; size_t from, bytes; };
constexpr HiBlock kHi[] = {{0x8E000400, 0x4000E8, 0x140}, {0x8E001400, 0x400230, 0x5340}, {0x8E008000, 0x404A0C, 0x30}};
std::vector<uint8_t> g_hi_saved[3];
constexpr size_t kPolyBytes = 0xFC840;
std::vector<uint8_t> g_poly_saved;

// The dome's objects (tools/transplant.py): BOTE's object code and data moved
// into PE's free RAM, the same bytes the translation saw, and the dome's
// object list in them; data/dayto2pe/dome_transplant.bin
struct Transplant { uint32_t at = 0; std::vector<uint8_t> bytes; uint32_t list = 0; } g_transplant;

bool transplant_load(const std::string& path) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return false;
    std::vector<uint8_t> d;
    uint8_t buf[65536];
    for (size_t n; (n = fread(buf, 1, sizeof buf, f)) > 0;) d.insert(d.end(), buf, buf + n);
    fclose(f);
    auto be = [&](size_t o) { return uint32_t(d[o]) << 24 | d[o + 1] << 16 | d[o + 2] << 8 | d[o + 3]; };
    if (d.size() < 20 || memcmp(d.data(), "DOMT", 4) != 0) return false;
    uint32_t at = be(8), n = be(12);
    if (d.size() < 16 + size_t(n) + 4) return false;
    size_t k = 16 + n, count = be(k);
    if (d.size() < k + 4 + count * 4 + 4) return false;
    g_transplant.at = at;
    g_transplant.bytes.assign(d.begin() + 16, d.begin() + 16 + n);
    g_transplant.list = be(k + 4 + count * 4);
    return true;
}

void tree_in() {
    const uint32_t at = 0x8C000000 + kCullFrom * 4;
    const size_t bytes = size_t(kCullTo - kCullFrom) * 4;
    g_cull_saved.resize(bytes);
    r3d_copy_out(at, g_cull_saved.data(), bytes);
    g_list_saved.resize(kListEntries);
    for (uint32_t i = 0; i < kListEntries; i++) g_list_saved[i] = rd32(kPeList + 4 * (kListAt + i));
    for (size_t k = 0; k < std::size(kWords); k++) g_words_saved[k] = rd32(kWords[k].addr), wr32(kWords[k].addr, kWords[k].dome);
    if (!g_transplant.bytes.empty() && !getenv("LW_DOME_NO_OBJECTS")) {   // the dome's objects
        for (size_t i = 0; i < g_transplant.bytes.size(); i++) wr8(g_transplant.at + uint32_t(i), g_transplant.bytes[i]);
        wr32(kDescriptor + 4 * 4, g_transplant.list);
    }
    if (getenv("LW_DOME_HI"))
        for (int k = 0; k < 3; k++) {
            g_hi_saved[k].resize(kHi[k].bytes);
            r3d_copy_out(kHi[k].at, g_hi_saved[k].data(), kHi[k].bytes);
            r3d_copy_in(kHi[k].at, g_banked.data + kHi[k].from, kHi[k].bytes);
        }
    if (getenv("LW_DOME_POLY")) {
        g_poly_saved.resize(kPolyBytes);
        r3d_copy_out(0x98000000, g_poly_saved.data(), kPolyBytes);
        std::vector<uint8_t> swapped(kPolyBytes);
        for (size_t i = 0; i < kPolyBytes; i += 4)
            for (int b = 0; b < 4; b++) swapped[i + b] = g_crom.data[i + 3 - b];
        r3d_copy_in(0x98000000, swapped.data(), kPolyBytes);
    }
    g_textable_saved.resize(kTexTableBytes);
    for (size_t i = 0; i < kTexTableBytes; i++) {
        g_textable_saved[i] = rd8(kTexTableAt + uint32_t(i));
        wr8(kTexTableAt + uint32_t(i), g_banked.data[kTexTableFrom + i]);
    }
    uint32_t entry = kListAt;
    for (const TreePart& t : kTree) {
        r3d_copy_in(0x8C000000 + t.cull_at * 4, g_banked.data + t.block_from, size_t(t.cull_words) * 4);
        for (uint32_t i = 0; i < t.entries; i++) {
            const uint8_t* w = g_banked.data + t.list_from + 4 * i;
            uint32_t v = uint32_t(w[0]) | uint32_t(w[1]) << 8 | uint32_t(w[2]) << 16 | uint32_t(w[3]) << 24;
            wr32(kPeList + 4 * entry++, v & 0xFFFFFF);
        }
    }
}

// The course's textures: BOTE's course load sends them through the
// texture FIFO, 25 DMAs of 0x2AAB0 bytes straight from its banked file at
// 0x1055560 (frames 3090-3114; LW_DMA_LOG): texture page 0 whole and page 1
// at 0,0 (the water's frames, animated). PE keeps its course textures in
// page 0 from the entry screens on (sent at about frame 1130, nothing at its
// course load: LW_TEXLOG), and sends page 0 again only when it changes scene
// (the name entry sends two pieces and draws the rest from what it left
// there, the attract all of it)
constexpr size_t kTexFrom = 0x1055560, kTexBytes = 25 * 0x2AAB0;
// (each a texture entry [size][header][texels]; the DMA reverses each word's bytes)
constexpr size_t kPage0 = 2048 * 1024;   // texels
std::vector<uint16_t> g_page0_saved;      // PE's page 0 while the dome's is in

void textures_in() {
    std::vector<uint16_t> all;
    g_texture_ram.copy_all(all);
    g_page0_saved.assign(all.begin(), all.begin() + kPage0);
    // straight into texture RAM (not queued behind what the game has sent):
    // in place for the first frame of the rolling start
    std::vector<uint32_t> words(kTexBytes / 4);
    const uint8_t* src = g_banked.data + kTexFrom;
    for (size_t i = 0; i < kTexBytes; i += 4)
        words[i / 4] = uint32_t(src[i]) << 24 | uint32_t(src[i + 1]) << 16 | uint32_t(src[i + 2]) << 8 | src[i + 3];
    g_texture_ram.upload_fifo(words);
    printf("[dome] textures in at frame %llu\n", (unsigned long long)g_video_frame);
}

// PE's page 0 back (the dome's off, or PE's scene has changed)
void page0_back(const char* why) {
    if (g_page0_saved.empty()) return;
    std::vector<uint16_t> all;
    g_texture_ram.copy_all(all);
    std::copy(g_page0_saved.begin(), g_page0_saved.end(), all.begin());
    g_texture_ram.load_all(all);
    g_page0_saved.clear();
    printf("[dome] PE's textures back at frame %llu (%s)\n", (unsigned long long)g_video_frame, why);
}

// The course's data pointers (fn_0001ACC4, the course's load: through the
// descriptor's directory entries) as PE's own BEGINNER sets them. The dome's
// load leaves them on BOTE's data, which only the overlay serves; after the
// name entry the CONGRATULATIONS screen still reads the course's grid
// through 0x105F90/0x105F98 (fn_00034BDC) and, with PE's bytes there, cleared
// a stack buffer past the end of RAM: the game hung (2026-11-23). Checked
// against an outdoor race's RAM (0x105F88, a stream position the race keeps
// moving, left out)
void course_pointers_back() {
    const uint32_t d = kDescriptor;
    auto at = [&](uint32_t off) { return rd32(rd32(d + off)); };
    wr32(0x105FC0, rd32(d + 0x10));
    uint32_t p14 = at(0x14), p18 = at(0x18);
    wr32(0x105FB4, rd32(p14));
    wr32(0x105FB0, p14 + 8);
    wr32(0x105FAC, p18);
    wr32(0x10657C, rd32(p18));
    wr32(0x105F80, rd32(at(0x20)));
    static constexpr uint32_t kFrom24[] = {0x105F84, 0x105F90, 0x105F94, 0x105F98, 0x105F9C, 0x105FA4, 0x105FA8};
    for (uint32_t i = 0; i < std::size(kFrom24); i++) wr32(kFrom24[i], at(0x24 + 4 * i));
    static constexpr uint32_t kFrom40[] = {0x105F8C, 0x105FE0, 0x105FE4, 0x105FE8};
    for (uint32_t i = 0; i < std::size(kFrom40); i++) wr32(kFrom40[i], at(0x40 + 4 * i));
}

void tree_out() {
    if (g_cull_saved.empty()) return;
    r3d_copy_in(0x8C000000 + kCullFrom * 4, g_cull_saved.data(), g_cull_saved.size());
    for (uint32_t i = 0; i < g_list_saved.size(); i++) wr32(kPeList + 4 * (kListAt + i), g_list_saved[i]);
    for (size_t k = 0; k < std::size(kWords); k++) wr32(kWords[k].addr, g_words_saved[k]);
    for (size_t i = 0; i < g_textable_saved.size(); i++) wr8(kTexTableAt + uint32_t(i), g_textable_saved[i]);
    for (int k = 0; k < 3; k++)
        if (!g_hi_saved[k].empty()) r3d_copy_in(kHi[k].at, g_hi_saved[k].data(), g_hi_saved[k].size()), g_hi_saved[k].clear();
    if (!g_poly_saved.empty()) r3d_copy_in(0x98000000, g_poly_saved.data(), g_poly_saved.size()), g_poly_saved.clear();
}

}  // namespace

bool load() {
    // LW_DOME=0: not offered (LW_DOME=1: the dome by default, over the setting)
    if (const char* e = getenv("LW_DOME"); e && atoi(e) == 0) return false;
    // data/dayto2pe -> data/daytona2
    std::string dir = g_data_dir;
    while (!dir.empty() && (dir.back() == '/' || dir.back() == '\\')) dir.pop_back();
    size_t slash = dir.find_last_of("/\\");
    std::string bote = (slash == std::string::npos ? std::string() : dir.substr(0, slash + 1)) + "daytona2/";
    FILE* list = fopen("res/dome/pages.txt", "r");
    if (!list) {
        printf("[dome] res/dome/pages.txt not found: no dome\n");
        return false;
    }
    if (!g_crom.open(bote + "crom.bin") || !g_banked.open(bote + "banked_crom.bin") || !g_vrom.open(bote + "vrom.bin")) {
        printf("[dome] Battle on the Edge's ROM not in %s (./build.sh with roms/daytona2.zip): no dome\n", bote.c_str());
        fclose(list);
        return false;
    }
    char line[128];
    size_t counts[3] = {};
    while (fgets(line, sizeof line, list)) {
        char rom[16];
        unsigned long off;
        if (line[0] == '#' || sscanf(line, "%15s %lx", rom, &off) != 2) continue;
        int r = !strcmp(rom, "crom") ? 0 : !strcmp(rom, "banked") ? 1 : !strcmp(rom, "vrom") ? 2 : -1;
        Rom* roms[3] = {&g_crom, &g_banked, &g_vrom};
        if (r < 0 || (off >> 12) >= roms[r]->pages.size()) continue;
        roms[r]->pages[off >> 12] = 1;
        counts[r]++;
    }
    fclose(list);
    g_loaded = true;
    if (transplant_load(dir.substr(0, dir.size()) + "/dome_transplant.bin"))
        printf("[dome] its objects: %zu bytes at %06X, the list at %06X\n", g_transplant.bytes.size(), g_transplant.at, g_transplant.list);
    else
        printf("[dome] data/dayto2pe/dome_transplant.bin missing (tools/transplant.py build): no objects\n");
    printf("[dome] Battle on the Edge's dome: %zu KB of CROM, %zu KB of banked CROM, %zu KB of VROM\n",
           counts[0] * 4, counts[1] * 4, counts[2] * 4);
    if (const char* e = getenv("LW_DOME")) g_default = g_wanted = atoi(e) != 0;
    return true;
}

bool available() { return g_loaded; }

// The overlay serves BOTE's ROM while the dome is the course, until the
// name entry (checked at each read: its load starts within a frame)
bool serving() { return g_active.load(std::memory_order_relaxed) && rd8(kScene) != kNameEntry; }

// The courses' section visibility at 0xFFFD0000 (CROM 0x7D0000): per course a
// list by track section of bitsets, the camera's sections that see it
// (BOTE's fn_00052D38 / fn_00052D60, moved: which per-section pieces the
// roof object fn_00055F0C draws, the wall's fence among them). It lies in
// the program image's part of the CROM, which stays PE's, so the page list
// leaves it out; these pages hold only that table in both games (BOTE's to
// 0xFFFDCA54, PE's to 0xFFFD96B0; LW_ROMMAP: PE reads nothing else there).
// With PE's, the dome's pieces were tested against the outdoor course's
// sections and most of the fence went missing away from the car
constexpr size_t kVisFrom = 0x7D0000, kVisTo = 0x7DD000;

const uint8_t* crom(size_t offset) {
    if (offset >= kVisFrom && offset < kVisTo) return serving() ? g_crom.data + offset : nullptr;
    return offset < 0x600000 && serving() ? g_crom.at(offset) : nullptr;
}

const uint8_t* banked(uint32_t bank, uint32_t off) {
    if (!serving()) return nullptr;
    // The course's scenery is streamed from the banked CROM as the car goes
    // round, through a directory of one pointer per course at the start of a
    // bank: bank 0 in BOTE, bank 5 in PE (program bank 5, fn_00052C40),
    // which holds nothing else. So PE's bank 5 shows all of BOTE's bank 0
    // (its pointers are offsets in the window, whatever the bank)
    if (bank == 5) return g_banked.data + off;
    // Elsewhere, BOTE's file is laid out as the board decodes it: bank b at b * 8 MB
    return g_banked.at(size_t(bank) * 0x800000 + off);
}

const uint8_t* vrom(size_t offset) { return serving() ? g_vrom.at(offset) : nullptr; }

const uint8_t* vrom_data() { return g_loaded ? g_vrom.data : nullptr; }
const uint8_t* vrom_pages() { return g_loaded ? g_vrom.pages.data() : nullptr; }
size_t vrom_size() { return g_loaded ? g_vrom.size : 0; }

void course_load() {
    uint8_t course = rd8(0x105FC4);
    // Only for a player's race: the attract's demo loads BEGINNER too (frame
    // 582), and its other scenes would run with the overlay on. kGame tells
    // a player's load from the attract's
    bool on = g_loaded && g_wanted && course == 1 && rd8(kGame) != 0;
    if (on != g_active) printf("[dome] %s at frame %llu\n", on ? "on" : "off", (unsigned long long)g_video_frame);
    if (on && !g_active) tree_in(), textures_in();   // the dome's node tree and textures in, PE's kept
    else if (!on && g_active) tree_out(), page0_back("another course");
    g_active = on;
    if (!g_loaded) return;
    for (uint32_t i = 0; i < 15; i++) wr32(kDescriptor + 4 * (5 + i), (on ? kBoteDirectory : kPeDirectory) + 4 * i);
}

void frame() {
    if (!g_loaded) return;
    {   // the scene in the log, to place what follows
        static int was = -1;
        static uint32_t step_was = ~0u;
        int st = rd8(kScene);
        uint32_t step = st == 0x0D ? rd32(kSelectStep) : 0;   // the selects' step, on the selects
        if (st != was || step != step_was)
            printf("[dome] scene %02X select step %06X game %d at frame %llu\n", st, step, rd8(kGame),
                   (unsigned long long)g_video_frame), was = st, step_was = step; }
    // The name entry or the game over (no name entry): PE's own again
    if (g_active && (rd8(kGame) == 0 || rd8(kScene) == kNameEntry)) {
        bool over = rd8(kGame) == 0;
        tree_out();
        page0_back(over ? "the game is over" : "the name entry");
        for (uint32_t i = 0; i < 15; i++) wr32(kDescriptor + 4 * (5 + i), kPeDirectory + 4 * i);
        g_active = false;   // (first: the pointers are read from PE's ROM)
        course_pointers_back();
        printf("[dome] off at frame %llu (%s)\n", (unsigned long long)g_video_frame, over ? "the game is over" : "the name entry");
    }
    // The course select: BEGINNER chosen with VIEW held is the other scenery
    // than the setting's (by default the dome). The choice is made when the
    // select's step moves on (0xADED0 as it closes: the course confirmed, by
    // the player or the countdown), with the course still highlighted
    static bool on_select_was = false, view_held = false;
    static uint8_t cursor_was = 0xFF;
    bool view = g_inputs.view;
    bool on_select = rd8(kScene) == 0x0D && rd32(kSelectStep) == kCourseSelect;   // 0x0D: the selects
    if (on_select) {
        uint8_t cursor = rd8(kCursor);
        cursor_was = cursor;
        view_held = view;
        g_marker_blue = cursor == 1 && view;
    } else if (on_select_was) {
        bool beginner = cursor_was == 1, held = view_held || view;
        g_wanted = g_default != (beginner && held);
        g_marker_blue = beginner && held;   // blue through the select's close (0xADED0, 0xADF98)
        printf("[dome] course select: course %d chosen, VIEW %s: %s at frame %llu\n", cursor_was, held ? "held" : "not held",
               g_wanted ? "DOME" : "OUTDOOR", (unsigned long long)g_video_frame);
        cursor_was = 0xFF;
    }
    else if (g_marker_blue && !(rd8(kScene) == 0x0D && (rd32(kSelectStep) == 0xADED0 || rd32(kSelectStep) == 0xADF98)))
        g_marker_blue = false;   // the car select or another scene
    {   static bool was = false;
        if (g_marker_blue != was) printf("[dome] course select brackets %s at frame %llu\n", g_marker_blue ? "blue" : "red",
                                         (unsigned long long)g_video_frame), was = g_marker_blue; }
    on_select_was = on_select;
}

}  // namespace dome

void rt_dome_course_load() { dome::course_load(); }
// The game's texture FIFO, before it goes in: PE sending page 0 while the
// dome is on has changed scene (the name entry), so its own page 0 back first
void rt_dome_texture_fifo(const std::vector<uint32_t>& fifo) {
    if (!dome::g_active.load(std::memory_order_relaxed)) return;
    for (size_t i = 0; i + 2 < fifo.size();) {
        size_t size_words = (2 + fifo[i] / 2) / 4;
        if (size_words == 0) break;
        uint32_t h = fifo[i + 1];
        if ((h >> 24) <= 2 && !((h >> 20) & 1)) return dome::page0_back("PE's scene");
        i += size_words;
    }
}
bool rt_dome_on() { return dome::g_active.load(std::memory_order_relaxed); }
