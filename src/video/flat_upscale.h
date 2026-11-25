// Upscaling of flat-colour art with hard edges (the title logo's flags, its
// red 2 and POWER EDITION: 15-bit colour, transparency on or off): sharp at
// any size, without the blur of a plain stretch or the stair steps of the
// texels. The picture is enlarged smoothly, then every pixel is snapped to
// the nearest of the colours around it in the original, so the contours come
// out as smooth curves between the art's own colours; drawn at twice the
// size and halved, for antialiased edges.
#pragma once
#include <cstdint>
#include <vector>

// rgba: w x h, straight alpha. out: (w * factor) x (h * factor), straight alpha
void upscale_flat_art(const uint8_t* rgba, int w, int h, int factor, std::vector<uint8_t>& out);
