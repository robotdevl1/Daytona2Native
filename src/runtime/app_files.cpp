// ROM loading, debug snapshots (F9, --replay) and captures (moved from app.cpp)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <filesystem>
#include <future>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
#include <dwmapi.h>     // DwmGetCompositionTimingInfo
#include <mmsystem.h>   // timeBeginPeriod
#include <windowsx.h>   // GET_X_LPARAM
#endif

#include "gamepad.h"
#include "../common/rom_map.h"
#include "inputs.h"
#include "options.h"
#include "ppc_rt.h"
#include "rom_zip.h"
#include "runtime.h"
#include "stats.h"
#include "../audio/sound_board.h"
#include "../ui/achievement_toast.h"
#include "../ui/frontend.h"
#include "../ui/menu_music.h"
#include "../video/pack2d.h"
#include "../video/r3d_renderer.h"
#include "../video/r3d_scene.h"
#include "../video/r3d_screen.h"
#include "../video/r3d_state.h"
#include "../video/sky_pack.h"
#include "../video/text_hd.h"
#include "../video/texture_pack.h"
#include "../video/tilegen.h"
#include "../video/ui_overlay.h"
#include "../video/vk_presenter.h"


#include "app_internal.h"

// Debugging aid for --shot: every triangle with its screen bounding box
// (native pixels), plus the 2D layers' alpha along two columns
void dump_scene(const R3DScene& scene, const uint32_t* back, const uint32_t* front, const char* path) {
    FILE* f = fopen(path, "w");
    if (!f) return;
    for (size_t vi = 0; vi < scene.viewports.size(); vi++) {
        const R3DViewport& v = scene.viewports[vi];
        fprintf(f, "viewport %zu prio %d rect %.0f %.0f %.0f %.0f opaque %u trans %u\n", vi, v.priority, v.x, v.y,
                v.w, v.h, v.opaque_count / 3, v.trans_count / 3);
        fprintf(f, "  fog density %.5f start %.3f colour %.3f %.3f %.3f ambient %.3f scroll %.3f far %.1f world %d sun %.2f %.2f %.2f x %.2f\n",
                v.fog_density, v.fog_start, v.fog_color[0], v.fog_color[1], v.fog_color[2], v.fog_ambient,
                v.scroll_fog, v.scenery_far, int(v.world), v.sun[0], v.sun[1],
                v.sun[2], v.sun_intensity);
        fprintf(f, "  spot colour %.0f%.0f%.0f fog colour %.0f%.0f%.0f centre %.3f %.3f radius %.3f %.3f start %.3f extent %.3f\n",
                v.spot_color[0], v.spot_color[1], v.spot_color[2], v.spot_fog_color[0], v.spot_fog_color[1], v.spot_fog_color[2],
                v.spot_center[0], v.spot_center[1], v.spot_radius[0], v.spot_radius[1], v.spot_start, v.spot_extent);
        fprintf(f, "  node %08X words 08-13", v.node);
        for (uint32_t w : v.frustum) {
            float x;
            memcpy(&x, &w, 4);
            fprintf(f, " %08X(%g)", w, x);
        }
        fprintf(f, "\n");
        // O opaque, T translucent, B left out by the back-face test (not drawn)
        for (int pass = 0; pass < 3; pass++) {
            uint32_t first = pass == 2 ? v.back_first : pass ? v.trans_first : v.opaque_first;
            uint32_t count = pass == 2 ? v.back_count : pass ? v.trans_count : v.opaque_count;
            const std::vector<R3DVertex>& list = pass == 2 ? scene.backs : scene.vertices;
            for (uint32_t t = 0; t + 2 < count && first + t + 2 < list.size(); t += 3) {
                float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f, zmin = 1e9f;
                const R3DVertex* tri = &list[first + t];
                for (int k = 0; k < 3; k++) {
                    const float* p = tri[k].pos;
                    float cx = v.proj[0] * p[0] + v.proj[4] * p[1] + v.proj[8] * p[2] + v.proj[12];
                    float cy = v.proj[1] * p[0] + v.proj[5] * p[1] + v.proj[9] * p[2] + v.proj[13];
                    float cw = v.proj[3] * p[0] + v.proj[7] * p[1] + v.proj[11] * p[2] + v.proj[15];
                    if (cw <= 1e-6f) cw = 1e-6f;
                    float sx = v.x + (cx / cw + 1) / 2 * v.w, sy = v.y + (cy / cw + 1) / 2 * v.h;
                    x0 = std::min(x0, sx), x1 = std::max(x1, sx), y0 = std::min(y0, sy), y1 = std::max(y1, sy);
                    zmin = std::min(zmin, -p[2]);
                }
                size_t ti = (first + t) / 3;
                uint32_t model = pass < 2 && ti < scene.tri_model.size() ? scene.tri_model[ti] : 0;
                fprintf(f, "  tri v%zu %s bbox %.1f %.1f %.1f %.1f z %.3f color %08x flags %x tex %08x model %06X\n", vi,
                        pass == 2 ? "B" : pass ? "T" : "O", x0, y0, x1, y1, zmin, tri[0].color, tri[0].flags, tri[0].tex,
                        model & 0xFFFFFF);
                if (zmin < 20)   // near the camera: each corner, now and in the previous frame
                    for (int k = 0; k < 3; k++)
                        fprintf(f, "    v %.4f %.4f %.4f prev %.4f %.4f %.4f flags %x\n", tri[k].pos[0], tri[k].pos[1],
                                tri[k].pos[2], tri[k].prev[0], tri[k].prev[1], tri[k].prev[2], tri[k].flags);
            }
        }
    }
    for (int y = 0; y < SCREEN_H; y += 4)
        fprintf(f, "2d row %d: back[0] %08x back[248] %08x front[0] %08x front[248] %08x\n", y,
                back[y * BACK_W + BACK_MARGIN], back[y * BACK_W + BACK_MARGIN + 248], front[y * SCREEN_W],
                front[y * SCREEN_W + 248]);
    fclose(f);
}


// Debugging aid (LW_NEARLOG=path): each triangle within 20 units of the
// camera in a frame drawn, with its corners, to compare a frame live with
// its replay
void log_near(const R3DScene& scene, FILE* f, const char* source) {
    fprintf(f, "frame %llu %s vertices %zu\n", (unsigned long long)scene.frame, source, scene.vertices.size());
    for (size_t vi = 0; vi < scene.viewports.size(); vi++) {
        const R3DViewport& v = scene.viewports[vi];
        for (int pass = 0; pass < 2; pass++) {
            uint32_t first = pass ? v.trans_first : v.opaque_first, count = pass ? v.trans_count : v.opaque_count;
            for (uint32_t t = 0; t + 2 < count && first + t + 2 < scene.vertices.size(); t += 3) {
                const R3DVertex* tri = &scene.vertices[first + t];
                float zmin = std::min({-tri[0].pos[2], -tri[1].pos[2], -tri[2].pos[2]});
                if (zmin >= 20) continue;
                size_t ti = (first + t) / 3;
                fprintf(f, " v%zu %c %u model %06X tex %08x", vi, pass ? 'T' : 'O', first + t,
                        ti < scene.tri_model.size() ? scene.tri_model[ti] & 0xFFFFFF : 0, tri[0].tex);
                for (int k = 0; k < 3; k++) fprintf(f, " (%.3f %.3f %.3f)", tri[k].pos[0], tri[k].pos[1], tri[k].pos[2]);
                fprintf(f, "\n");
            }
        }
    }
}

// Debug snapshot (F9): the Real3D memory of the frame on screen, texture RAM
// and 2D layer memory in one file, to look at a scene again with --replay
static const uint32_t SNAPSHOT_MAGIC = 0x3153574C;   // "LWS1"

void save_snapshot(const char* path, const R3DFrameState& state, const std::vector<uint8_t>& vram) {
    FILE* f = fopen(path, "wb");
    if (!f) return;
    uint32_t count = uint32_t(state.pages.size());
    fwrite(&SNAPSHOT_MAGIC, 4, 1, f);
    fwrite(&state.frame, 8, 1, f);
    fwrite(&count, 4, 1, f);
    for (auto& [key, page] : state.pages) {
        fwrite(&key, 4, 1, f);
        fwrite(page->data(), 1, page->size(), f);
    }
    std::vector<uint16_t> texels;
    g_texture_ram.copy_all(texels);
    fwrite(texels.data(), 2, texels.size(), f);
    fwrite(vram.data(), 1, vram.size(), f);
    uint8_t dome = state.dome;   // (added 2026-11-24: older snapshots end before it)
    fwrite(&dome, 1, 1, f);
    fclose(f);
}

bool load_snapshot(const char* path) {
    FILE* f = fopen(path, "rb");
    if (!f) return false;
    uint32_t magic = 0, count = 0;
    auto state = std::make_shared<R3DFrameState>();
    bool ok = fread(&magic, 4, 1, f) == 1 && magic == SNAPSHOT_MAGIC && fread(&state->frame, 8, 1, f) == 1 &&
              fread(&count, 4, 1, f) == 1;
    for (uint32_t i = 0; ok && i < count; i++) {
        uint32_t key;
        auto page = std::make_shared<R3DPage>();
        ok = fread(&key, 4, 1, f) == 1 && fread(page->data(), 1, page->size(), f) == page->size();
        state->pages[key] = page;
    }
    std::vector<uint16_t> texels(2048 * 2048);
    ok = ok && fread(texels.data(), 2, texels.size(), f) == texels.size();
    std::vector<uint8_t> vram(TILEGEN_SIZE);
    ok = ok && fread(vram.data(), 1, vram.size(), f) == vram.size();
    // Whether the frame drew the dome (its models from Battle on the Edge's
    // VROM): a byte at the end since 2026-11-24; for older snapshots of the
    // dome, LW_REPLAY_DOME=1
    uint8_t dome = 0;
    if (fread(&dome, 1, 1, f) == 1) state->dome = dome != 0;
    else state->dome = getenv("LW_REPLAY_DOME") != nullptr;
    fclose(f);
    if (!ok) return false;
    g_texture_ram.load_all(texels);
    {
        std::lock_guard<std::mutex> lock(g_video_mutex);
        g_video_vram = vram;
        g_video_frame = state->frame;
    }
    std::lock_guard<std::mutex> lock(g_r3d_mutex);
    g_r3d_latest = std::move(state);
    return true;
}

void save_bmp(const char* path, const uint32_t* px, int w, int h) {
    FILE* f = fopen(path, "wb");
    if (!f) return;
    BITMAPFILEHEADER fh{};
    BITMAPINFOHEADER ih{};
    fh.bfType = 0x4D42;
    fh.bfOffBits = sizeof(fh) + sizeof(ih);
    fh.bfSize = fh.bfOffBits + DWORD(w) * h * 4;
    ih.biSize = sizeof(ih);
    ih.biWidth = w;
    ih.biHeight = -h;   // top-down
    ih.biPlanes = 1;
    ih.biBitCount = 32;
    fwrite(&fh, sizeof(fh), 1, f);
    fwrite(&ih, sizeof(ih), 1, f);
    fwrite(px, 4, size_t(w) * h, f);
    fclose(f);
}

// The folder of the program, with its trailing slash
static std::string exe_folder() {
    char path[MAX_PATH];
    DWORD n = GetModuleFileNameA(nullptr, path, MAX_PATH);
    std::string s(path, n);
    return s.substr(0, s.find_last_of("\\/") + 1);
}
static bool file_exists(const std::string& path) { return GetFileAttributesA(path.c_str()) != INVALID_FILE_ATTRIBUTES; }
static std::string full_path(const std::string& path) {
    char full[MAX_PATH];
    DWORD n = GetFullPathNameA(path.c_str(), MAX_PATH, full, nullptr);
    return n && n < MAX_PATH ? std::string(full, n) : path;
}


// Started from another folder (a desktop launcher): everything the game
// reads and writes (data/<set>/, save/, out/, res/, third_party/fonts,
// textures/) is relative to the project's folder, where build.sh puts both
// programs. So with this set's data/ next to the program, the program's
// folder becomes the current one
void enter_game_folder(int argc, char** argv) {
    for (int i = 1; i < argc; i++)
        if (strcmp(argv[i], "--data") == 0 || strcmp(argv[i], "--rom") == 0) return;   // paths given: as they are
    std::string exe = exe_folder();
    if (exe.empty() || !file_exists(exe + Options{}.data_dir + "/crom.bin")) return;
    std::error_code ec;
    if (std::filesystem::equivalent(exe, ".", ec)) return;
    std::filesystem::current_path(exe, ec);
    if (!ec) printf("Folder: %s\n", exe.c_str());
}

// Loads the ROM from the first of: --rom or SR2_ROM_ZIP (a zip read
// directly; Sega Rally 2's layout only), --data, data/<set>/ in the current
// folder or next to the program (what build.sh extracts). If none is there, says
// where it looked and how to build it
bool load_game_rom(std::vector<uint8_t>& sound_program, std::vector<uint8_t>& sound_samples,
                          std::vector<uint8_t>& dsb_program, std::vector<uint8_t>& dsb_mpeg) {
    std::string zip = g_opt.rom_zip;
    if (zip.empty() && getenv("SR2_ROM_ZIP")) zip = getenv("SR2_ROM_ZIP");
    std::vector<std::string> looked;   // full paths, for the error
    auto missing = [&](const std::string& path) {
        std::string f = full_path(path);
        if (std::find(looked.begin(), looked.end(), f) == looked.end()) looked.push_back(f);
    };
    if (zip.empty()) {
        std::vector<std::string> dirs = {g_opt.data_dir};
        if (g_opt.data_dir == Options{}.data_dir) dirs.push_back(exe_folder() + g_opt.data_dir);   // --data not given
        for (const std::string& d : dirs) {
            if (file_exists(d + "/crom.bin")) {
                g_data_dir = d;
                if (!load_rom("crom.bin", g_crom, true)) return false;
                load_rom("banked_crom.bin", g_banked, false);
                load_rom("vrom.bin", g_vrom, false);
                rom_map::init(rom_map::CROM, g_crom.size());
                rom_map::init(rom_map::BANKED, g_banked.size());
                rom_map::init(rom_map::VROM, g_vrom.size());
                load_rom("drive_program.bin", g_drive_rom, false);
                load_rom("sound_program.bin", sound_program, false);
                load_rom("sound_samples.bin", sound_samples, false);
                load_rom("dsb_program.bin", dsb_program, false);
                load_rom("dsb_mpeg.bin", dsb_mpeg, false);
                if (g_drive_rom.empty()) {
                    // An older romtool.py extracted the rest of a set without
                    // epr-21119: say so here, not with the game's own
                    // FAILED FEEDBACK LEVER INITIALIZE
                    std::string msg =
                        "The ROM in " + full_path(d) + " has no drive_program.bin (the drive board's\n"
                        "program, for the wheel's force feedback).\n\n"
                        "Extract it again from a complete " D2_SET ".zip: delete data/" D2_SET "/ and run\n"
                        "  ./build.sh path/to/" D2_SET ".zip";
                    fprintf(stderr, "%s\n", msg.c_str());
                    if (!g_opt.headless) MessageBoxA(nullptr, msg.c_str(), "Daytona USA 2 Native", MB_OK | MB_ICONERROR);
                    return false;
                }
                printf("ROM: %s\n", d.c_str());
                return true;
            }
            missing(d + "/crom.bin");
        }
    }
    std::string error;
    if (!zip.empty()) {
        RomSet rom;
        if (load_rom_zip(zip, rom, error)) {
            g_crom = std::move(rom.crom);
            g_drive_rom = std::move(rom.drive_program);
            g_banked = std::move(rom.banked_crom);
            g_vrom = std::move(rom.vrom);
            sound_program = std::move(rom.sound_program);
            sound_samples = std::move(rom.sound_samples);
            dsb_program = std::move(rom.dsb_program);
            dsb_mpeg = std::move(rom.dsb_mpeg);
            printf("ROM: %s\n", zip.c_str());
            return true;
        }
        error = "Cannot load the ROM: " + error + ".\n";
    } else {
        error = "Cannot find the extracted ROM (data/" D2_SET "/crom.bin). Looked in:\n";
        for (const std::string& l : looked) error += "  " + l + "\n";
    }
    error += "\nBuild the game from your " D2_SET ".zip first:\n"
             "  ./build.sh path/to/" D2_SET ".zip\n"
             "or give the folder of an extracted ROM with --data DIR.";
    fprintf(stderr, "%s\n", error.c_str());
    if (!g_opt.headless) MessageBoxA(nullptr, error.c_str(), "Daytona USA 2 Native", MB_OK | MB_ICONERROR);
    return false;
}
