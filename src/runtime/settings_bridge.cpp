#include "settings_bridge.h"

#include <algorithm>
#include <cstdlib>

#include "../ui/frontend.h"

const float BLOOM_STRENGTH[4] = {0.0f, 0.6f, 1.0f, 1.6f};
const float ASPECT_RATIOS[4] = {4.0f / 3.0f, 16.0f / 9.0f, 2.4f, 32.0f / 9.0f};

int aspect_setting(float max_aspect) {
    return max_aspect < 1.5f ? 0 : max_aspect < 2.1f ? 1 : max_aspect < 2.9f ? 2 : 3;
}

void options_from_settings(Options& o, const FrontendSettings& ini) {
    o.volume = float(ini.volume);
    o.music = float(ini.music);
    o.speakers = ini.speakers;
    o.cubic_samples = ini.cubic_samples;
    o.rear_boost = ini.rear_boost;
    o.dlaa = ini.aa == 1 || ini.aa == 3;
    o.dlss = ini.aa == 3;
    if (ini.aa == 2) o.msaa = 1;
    o.haze = ini.haze ? 1.0f : 0.0f;
    o.bloom = BLOOM_STRENGTH[ini.bloom];
    o.ao = ini.ao ? 1.0f : 0.0f;
    o.sun = ini.sun;
    o.shadows = ini.shadows;
    o.ray_tracing = ini.ray_tracing;
    o.soft = ini.soft;
    o.hdr = ini.hdr;
    o.reflections = ini.reflections;
    o.gi = ini.gi;
    o.dust = ini.dust;
    o.sharpen = ini.sharpen;
    o.classic_hud = !ini.hd_hud;
    o.classic_liveries = !ini.hd_liveries;
    o.difficulty = ini.difficulty;
    o.interp = ini.smooth;
    o.saturation = ini.saturation / 100.0f;
    o.gamma = ini.gamma / 100.0f;
    o.max_aspect = ASPECT_RATIOS[std::clamp(ini.aspect, 0, 3)];
    o.link = ini.link_text();   // (--link and --link-port, parsed after, win)
    o.link_port = ini.link_port;
}

void settings_from_options(FrontendSettings& s, const Options& o) {
    s.volume = std::clamp(int(o.volume + 0.5f), 0, 10);
    s.music = std::clamp(int(o.music + 0.5f), 0, 10);
    s.speakers = std::clamp(o.speakers, 0, 2);
    s.cubic_samples = o.cubic_samples;
    s.rear_boost = std::clamp(o.rear_boost / 3 * 3, 0, 12);
    s.aa = o.dlss ? 3 : o.dlaa ? 1 : o.msaa <= 1 ? 2 : 0;
    s.haze = o.haze > 0;
    s.bloom = o.bloom <= 0 ? 0 : o.bloom < 0.8f ? 1 : o.bloom < 1.3f ? 2 : 3;
    s.ao = o.ao > 0;
    s.sun = o.sun;
    s.shadows = o.shadows;
    s.ray_tracing = o.ray_tracing;
    s.soft = o.soft;
    s.hdr = o.hdr;
    s.reflections = o.reflections;
    s.gi = o.gi;
    s.dust = o.dust;
    s.sharpen = o.sharpen;
    s.hd_hud = !o.classic_hud;
    s.hd_liveries = !o.classic_liveries;
    if (o.difficulty >= 0) s.difficulty = o.difficulty;
    s.smooth = o.interp;
    s.saturation = std::clamp(int(o.saturation * 100 + 0.5f), 0, 200);
    s.gamma = std::clamp(int(o.gamma * 100 + 0.5f), 50, 150);
    s.aspect = aspect_setting(o.max_aspect);
    // the link as it started (from settings.ini, or --link over it)
    s.link_port = o.link_port;
    if (o.link.empty()) s.link = 0;
    else if (o.link.rfind("host", 0) == 0) {
        s.link = 1;
        if (o.link.size() > 5 && o.link[4] == ':') s.link_players = std::clamp(atoi(o.link.c_str() + 5), 2, 8);
    } else {
        s.link = 2;
        s.link_find = o.link == "auto";
        if (!s.link_find) s.link_address = o.link;
    }
}
