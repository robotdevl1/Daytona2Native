#include "menu_logo.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <unordered_map>
#include <vector>

#include "../video/flat_upscale.h"
#include "../video/image_io.h"
#include "../video/r3d_scene.h"
#include "../video/texture_pack.h"
#include "runtime.h"

// The flags (256 x 128), POWER EDITION (256 x 64) and the 2 (256 x 256), as
// the texture pack names them (FNV-1a of the decoded texture and its size)
const TitleTexture TITLE_TEXTURES[3] = {
    {0x1eed10a954df42aaull, 256, 128}, {0xfa09599757905536ull, 256, 64}, {0x76b640f76df11e19ull, 256, 256}};

namespace {

// Drawn at SCALE times the arcade's pixels with 2 x 2 samples each: the
// logo comes out about 1500 x 1200, enough for a 4K menu
constexpr int SCALE = 3, SAMPLES = 2, K = SCALE * SAMPLES;
constexpr int TEX_UPSCALE = 8;   // the textures' own upscale (each is 256 wide, drawn about 250 pixels wide)
// The area drawn, in the arcade's pixels: the screen and a margin (the 2
// reaches below the screen's bottom edge)
constexpr float AREA_X0 = -16, AREA_Y0 = -24, AREA_W = 528, AREA_H = 432;

struct Texture {
    int w = 0, h = 0;
    std::vector<uint8_t> rgba;
};

const Texture& texture(uint32_t tex, std::unordered_map<uint32_t, Texture>& cache) {
    auto it = cache.find(tex);
    if (it != cache.end()) return it->second;
    int x = int(tex & 2047), y = int((tex >> 11) & 2047);
    int w = 32 << ((tex >> 22) & 7), h = 32 << ((tex >> 25) & 7);
    std::vector<uint16_t> texels;
    g_texture_ram.read_texture(x, y, w, h, texels);
    std::vector<uint8_t> rgba(texels.size() * 4);
    for (size_t i = 0; i < texels.size(); i++) decode_texel(texels[i], tex >> 28, &rgba[i * 4]);
    Texture& t = cache[tex];
    upscale_flat_art(rgba.data(), w, h, TEX_UPSCALE, t.rgba);
    t.w = w * TEX_UPSCALE;
    t.h = h * TEX_UPSCALE;
    return t;
}

// Bilinear, straight alpha, u and v over the whole texture (0..1), clamped
void sample(const Texture& t, float u, float v, float out[4]) {
    float fx = std::clamp(u, 0.0f, 1.0f) * t.w - 0.5f, fy = std::clamp(v, 0.0f, 1.0f) * t.h - 0.5f;
    int x0 = int(std::floor(fx)), y0 = int(std::floor(fy));
    float ax = fx - x0, ay = fy - y0;
    float acc[4] = {0, 0, 0, 0};
    for (int j = 0; j < 2; j++)
        for (int i = 0; i < 2; i++) {
            int x = std::clamp(x0 + i, 0, t.w - 1), y = std::clamp(y0 + j, 0, t.h - 1);
            float k = (i ? ax : 1 - ax) * (j ? ay : 1 - ay);
            const uint8_t* p = &t.rgba[(size_t(y) * t.w + x) * 4];
            float a = p[3] / 255.0f;
            for (int c = 0; c < 3; c++) acc[c] += p[c] / 255.0f * a * k;
            acc[3] += a * k;
        }
    for (int c = 0; c < 3; c++) out[c] = acc[3] > 0 ? acc[c] / acc[3] : 0;
    out[3] = acc[3];
}

}  // namespace

int make_menu_logo(const R3DFrameState& state, const std::string& path) {
    R3DSceneBuilder builder;
    builder.set_sr2_tweaks(false);
    builder.set_sun_clamp(false);
    builder.set_vrom(g_vrom.data(), g_vrom.size());
    R3DScene scene;
    builder.build(state, scene);
    // Settled: the three textured pieces in place (they fly in, from the
    // camera's own depth) and fully faded in (POWER EDITION fades)
    int pieces = 0;
    for (const R3DViewport& vp : scene.viewports)
        for (int pass = 0; pass < 2; pass++) {
            uint32_t first = pass ? vp.trans_first : vp.opaque_first, count = pass ? vp.trans_count : vp.opaque_count;
            for (uint32_t t = 0; t + 2 < count; t += 3) {
                const R3DVertex* tri = &scene.vertices[first + t];
                if (!(tri[0].flags & R3D_TEXTURED)) continue;
                if ((tri[0].color >> 24) < 255 || tri[0].pos[2] > -0.5f) return 0;
                pieces++;
            }
        }
    if (pieces < 6) return 0;

    const int cw = int(AREA_W) * K, ch = int(AREA_H) * K;
    std::vector<float> color(size_t(cw) * ch * 3, 0.0f), depth(size_t(cw) * ch, 1e30f);
    std::vector<uint8_t> covered(size_t(cw) * ch, 0);   // 1 drawn, 2 drawn by the lettering (untextured)
    std::unordered_map<uint32_t, Texture> textures;
    size_t drawn = 0;
    for (const R3DViewport& vp : scene.viewports)
        for (int pass = 0; pass < 2; pass++) {
            uint32_t first = pass ? vp.trans_first : vp.opaque_first, count = pass ? vp.trans_count : vp.opaque_count;
            for (uint32_t t = 0; t + 2 < count; t += 3) {
                const R3DVertex* tri = &scene.vertices[first + t];
                // To the canvas: x, y in samples, 1/w for perspective-correct texturing, depth
                float sx[3], sy[3], iw[3], z[3];
                bool behind = false;
                for (int k = 0; k < 3; k++) {
                    const float* p = tri[k].pos;
                    const float* m = vp.proj;
                    float cx = m[0] * p[0] + m[4] * p[1] + m[8] * p[2] + m[12];
                    float cy = m[1] * p[0] + m[5] * p[1] + m[9] * p[2] + m[13];
                    float cwv = m[3] * p[0] + m[7] * p[1] + m[11] * p[2] + m[15];
                    if (cwv <= 1e-6f) behind = true;
                    cwv = std::max(cwv, 1e-6f);
                    sx[k] = (vp.x + (cx / cwv + 1) / 2 * vp.w - AREA_X0) * K;
                    sy[k] = (vp.y + (cy / cwv + 1) / 2 * vp.h - AREA_Y0) * K;
                    iw[k] = 1 / cwv;
                    z[k] = -p[2];
                }
                if (behind) continue;
                float area = (sx[1] - sx[0]) * (sy[2] - sy[0]) - (sx[2] - sx[0]) * (sy[1] - sy[0]);
                if (std::fabs(area) < 1e-6f) continue;
                bool textured = tri[0].flags & R3D_TEXTURED;
                const Texture* tex = textured ? &texture(tri[0].tex, textures) : nullptr;
                // (the UVs carry a whole number, as the GPU wraps them: 16 to 17 across a texture)
                float ub = std::floor(std::min({tri[0].uv[0], tri[1].uv[0], tri[2].uv[0]}));
                float vb = std::floor(std::min({tri[0].uv[1], tri[1].uv[1], tri[2].uv[1]}));
                uint32_t rgba = tri[0].color;
                float vc[4] = {(rgba & 255) / 255.0f, ((rgba >> 8) & 255) / 255.0f, ((rgba >> 16) & 255) / 255.0f,
                               (rgba >> 24) / 255.0f};
                if (vc[3] < 0.5f) continue;   // (none in the logo: nearly clear polygons left out)
                int x0 = std::max(0, int(std::floor(std::min({sx[0], sx[1], sx[2]}))));
                int x1 = std::min(cw - 1, int(std::ceil(std::max({sx[0], sx[1], sx[2]}))));
                int y0 = std::max(0, int(std::floor(std::min({sy[0], sy[1], sy[2]}))));
                int y1 = std::min(ch - 1, int(std::ceil(std::max({sy[0], sy[1], sy[2]}))));
                drawn++;
                for (int y = y0; y <= y1; y++)
                    for (int x = x0; x <= x1; x++) {
                        float px = x + 0.5f, py = y + 0.5f;
                        float b[3];
                        for (int k = 0; k < 3; k++) {
                            int a1 = (k + 1) % 3, a2 = (k + 2) % 3;
                            b[k] = ((sx[a2] - sx[a1]) * (py - sy[a1]) - (sy[a2] - sy[a1]) * (px - sx[a1])) / area;
                        }
                        if (b[0] < 0 || b[1] < 0 || b[2] < 0) continue;
                        float d = b[0] * z[0] + b[1] * z[1] + b[2] * z[2];
                        size_t i = size_t(y) * cw + x;
                        if (d >= depth[i]) continue;
                        float c[4] = {vc[0], vc[1], vc[2], 1};
                        if (tex) {
                            float q = b[0] * iw[0] + b[1] * iw[1] + b[2] * iw[2];
                            float u = (b[0] * tri[0].uv[0] * iw[0] + b[1] * tri[1].uv[0] * iw[1] + b[2] * tri[2].uv[0] * iw[2]) / q - ub;
                            float v = (b[0] * tri[0].uv[1] * iw[0] + b[1] * tri[1].uv[1] * iw[1] + b[2] * tri[2].uv[1] * iw[2]) / q - vb;
                            float s[4];
                            sample(*tex, u, v, s);
                            if (s[3] < 0.5f) continue;   // the texture's clear parts (alpha test)
                            for (int k = 0; k < 3; k++) c[k] *= s[k];
                        }
                        depth[i] = d;
                        covered[i] = tex ? 1 : 2;
                        for (int k = 0; k < 3; k++) color[i * 3 + k] = c[k];
                    }
            }
        }
    // Each pixel the average of its samples, the covered ones' share its alpha
    const int ow = cw / SAMPLES, oh = ch / SAMPLES;
    std::vector<float> rgba(size_t(ow) * oh * 4, 0.0f), letters(size_t(ow) * oh, 0.0f);
    for (int y = 0; y < oh; y++)
        for (int x = 0; x < ow; x++) {
            float c[3] = {0, 0, 0};
            int n = 0, nl = 0;
            for (int j = 0; j < SAMPLES; j++)
                for (int i = 0; i < SAMPLES; i++) {
                    size_t s = size_t(y * SAMPLES + j) * cw + x * SAMPLES + i;
                    if (!covered[s]) continue;
                    n++;
                    nl += covered[s] == 2;
                    for (int k = 0; k < 3; k++) c[k] += color[s * 3 + k];
                }
            if (!n) continue;
            float* o = &rgba[(size_t(y) * ow + x) * 4];
            for (int k = 0; k < 3; k++) o[k] = std::clamp(c[k] / n, 0.0f, 1.0f);
            o[3] = float(n) / (SAMPLES * SAMPLES);
            letters[size_t(y) * ow + x] = float(nl) / (SAMPLES * SAMPLES);
        }
    // A thin white outline round the black lettering (DAYTONA, USA, the R
    // mark), so it stands out on a dark backdrop: the lettering's coverage
    // grown by OUTLINE pixels (2 of the arcade's; the edge antialiased),
    // under the logo, so it only shows where the logo is clear
    constexpr int OUTLINE = 2 * SCALE;
    std::vector<float> ring(size_t(ow) * oh, 0.0f);
    for (int y = 0; y < oh; y++)
        for (int x = 0; x < ow; x++) {
            float best = 0;
            for (int dy = -OUTLINE - 1; dy <= OUTLINE + 1 && best < 1; dy++) {
                int yy = y + dy;
                if (yy < 0 || yy >= oh) continue;
                for (int dx = -OUTLINE - 1; dx <= OUTLINE + 1; dx++) {
                    int xx = x + dx;
                    if (xx < 0 || xx >= ow) continue;
                    float l = letters[size_t(yy) * ow + xx];
                    if (l <= 0) continue;
                    float reach = std::clamp(OUTLINE + 0.5f - std::sqrt(float(dx * dx + dy * dy)), 0.0f, 1.0f);
                    best = std::max(best, l * reach);
                }
            }
            ring[size_t(y) * ow + x] = best;
        }
    // The logo over the outline, to 8 bits; cropped to what was drawn
    std::vector<uint8_t> out(size_t(ow) * oh * 4, 0);
    int bx0 = ow, by0 = oh, bx1 = -1, by1 = -1;
    for (int y = 0; y < oh; y++)
        for (int x = 0; x < ow; x++) {
            const float* c = &rgba[(size_t(y) * ow + x) * 4];
            float a = c[3], w = ring[size_t(y) * ow + x] * (1 - a), sum = a + w;
            if (sum <= 0) continue;
            uint8_t* o = &out[(size_t(y) * ow + x) * 4];
            for (int k = 0; k < 3; k++) o[k] = uint8_t(std::clamp((c[k] * a + w) / sum, 0.0f, 1.0f) * 255 + 0.5f);
            o[3] = uint8_t(std::clamp(sum, 0.0f, 1.0f) * 255 + 0.5f);
            if (!o[3]) continue;
            bx0 = std::min(bx0, x), by0 = std::min(by0, y), bx1 = std::max(bx1, x), by1 = std::max(by1, y);
        }
    if (bx1 < 0) {
        fprintf(stderr, "[logo] nothing drawn on the title screen\n");
        return -1;
    }
    const int pad = 4;
    bx0 = std::max(0, bx0 - pad), by0 = std::max(0, by0 - pad);
    bx1 = std::min(ow - 1, bx1 + pad), by1 = std::min(oh - 1, by1 + pad);
    int w = bx1 - bx0 + 1, h = by1 - by0 + 1;
    std::vector<uint8_t> crop(size_t(w) * h * 4);
    for (int y = 0; y < h; y++)
        std::copy_n(&out[(size_t(by0 + y) * ow + bx0) * 4], size_t(w) * 4, &crop[size_t(y) * w * 4]);
    if (!png_save(path, w, h, crop.data())) {
        fprintf(stderr, "[logo] could not write %s\n", path.c_str());
        return -1;
    }
    printf("[logo] %s: %d x %d, %zu triangles, %zu textures (frame %llu)\n", path.c_str(), w, h, drawn,
           textures.size(), (unsigned long long)state.frame);
    return 1;
}
