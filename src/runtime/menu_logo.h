// The menu's logo made from the player's own ROM (--make-logo, run by the
// build): the attract's title screen (scene 0x07) is reached without a
// window, its 3D frame built and drawn here at a high resolution, the polygon
// lettering (DAYTONA, USA, the R mark) sharp at any size and the three
// textures (the flags, the red 2, POWER EDITION) upscaled (flat_upscale.h),
// on a transparent background, cropped. Written to data/dayto2pe/logo.png:
// made from the ROM, so never shared (docs/SHARING.md); a logo.png of the
// player's own in third_party/menu/dayto2pe/ comes first.
#pragma once
#include <string>

struct R3DFrameState;

// The game thread calls it on the title screen: 1 written, 0 not yet (the
// logo's pieces still flying or fading in), -1 failed
int make_menu_logo(const R3DFrameState& state, const std::string& path);

// The title's three textures by their texture pack hash (texture_pack.h) and
// size, replaced in the game by themselves upscaled
struct TitleTexture {
    unsigned long long hash;
    int w, h;
};
extern const TitleTexture TITLE_TEXTURES[3];
