#include "flat_upscale.h"

#include <algorithm>
#include <cmath>

namespace {

// Mitchell-Netravali (B = C = 1/3): smooth contours without ringing
float mitchell(float x) {
    x = std::fabs(x);
    const float B = 1.0f / 3, C = 1.0f / 3;
    if (x < 1) return ((12 - 9 * B - 6 * C) * x * x * x + (-18 + 12 * B + 6 * C) * x * x + (6 - 2 * B)) / 6;
    if (x < 2) return ((-B - 6 * C) * x * x * x + (6 * B + 30 * C) * x * x + (-12 * B - 48 * C) * x + (8 * B + 24 * C)) / 6;
    return 0;
}

}  // namespace

void upscale_flat_art(const uint8_t* rgba, int w, int h, int factor, std::vector<uint8_t>& out) {
    // The original premultiplied, as floats (a transparent texel is 0, 0, 0, 0
    // whatever colour it holds)
    std::vector<float> src(size_t(w) * h * 4);
    for (size_t i = 0; i < size_t(w) * h; i++) {
        float a = rgba[i * 4 + 3] / 255.0f;
        for (int c = 0; c < 3; c++) src[i * 4 + c] = rgba[i * 4 + c] / 255.0f * a;
        src[i * 4 + 3] = a;
    }
    auto texel = [&](int x, int y) { return &src[(size_t(std::clamp(y, 0, h - 1)) * w + std::clamp(x, 0, w - 1)) * 4]; };

    const int fine = factor * 2;   // drawn at twice the size, then halved
    const int fw = w * fine, fh = h * fine;
    // The filter's weights depend only on the position inside a texel
    std::vector<float> weights(size_t(fine) * 4);
    for (int s = 0; s < fine; s++) {
        float f = (s + 0.5f) / fine - 0.5f;   // offset from the texel's centre, -0.5..0.5
        float base = std::floor(f);
        float sum = 0;
        for (int k = 0; k < 4; k++) sum += weights[size_t(s) * 4 + k] = mitchell(f - (base - 1 + k));
        for (int k = 0; k < 4; k++) weights[size_t(s) * 4 + k] /= sum;
    }
    std::vector<float> big(size_t(fw) * fh * 4);
    for (int y = 0; y < fh; y++) {
        int ty = y / fine, sy = y % fine;
        int by = ty + int(std::floor((sy + 0.5f) / fine - 0.5f)) - 1;   // first of the 4 rows
        const float* wy = &weights[size_t(sy) * 4];
        for (int x = 0; x < fw; x++) {
            int tx = x / fine, sx = x % fine;
            int bx = tx + int(std::floor((sx + 0.5f) / fine - 0.5f)) - 1;
            const float* wx = &weights[size_t(sx) * 4];
            float v[4] = {0, 0, 0, 0};
            for (int j = 0; j < 4; j++)
                for (int i = 0; i < 4; i++) {
                    const float* t = texel(bx + i, by + j);
                    float k = wx[i] * wy[j];
                    for (int c = 0; c < 4; c++) v[c] += t[c] * k;
                }
            // Snapped to the nearest colour of the 4 x 4 texels around it
            const float* best = texel(bx + 1, by + 1);
            float best_d = 1e30f;
            for (int j = 0; j < 4; j++)
                for (int i = 0; i < 4; i++) {
                    const float* t = texel(bx + i, by + j);
                    float d = 0;
                    for (int c = 0; c < 4; c++) d += (t[c] - v[c]) * (t[c] - v[c]);
                    if (d < best_d) best_d = d, best = t;
                }
            std::copy(best, best + 4, &big[(size_t(y) * fw + x) * 4]);
        }
    }
    // Halved: 2 x 2 averages (premultiplied), back to straight alpha
    const int ow = w * factor, oh = h * factor;
    out.assign(size_t(ow) * oh * 4, 0);
    for (int y = 0; y < oh; y++)
        for (int x = 0; x < ow; x++) {
            float v[4] = {0, 0, 0, 0};
            for (int j = 0; j < 2; j++)
                for (int i = 0; i < 2; i++) {
                    const float* p = &big[(size_t(y * 2 + j) * fw + x * 2 + i) * 4];
                    for (int c = 0; c < 4; c++) v[c] += p[c] * 0.25f;
                }
            uint8_t* o = &out[(size_t(y) * ow + x) * 4];
            float a = v[3];
            for (int c = 0; c < 3; c++) o[c] = uint8_t(std::clamp(a > 0 ? v[c] / a : 0.0f, 0.0f, 1.0f) * 255 + 0.5f);
            o[3] = uint8_t(std::clamp(a, 0.0f, 1.0f) * 255 + 0.5f);
        }
    // The clear pixels take the colour of the drawn ones next to them (a few
    // pixels out): the GPU's filtering blends a clear pixel's colour into the
    // edge, and black there left a dark line around the art
    std::vector<uint8_t> known(size_t(ow) * oh);
    for (size_t i = 0; i < known.size(); i++) known[i] = out[i * 4 + 3] > 0;
    for (int pass = 0; pass < 4; pass++) {
        std::vector<uint8_t> next = known;
        for (int y = 0; y < oh; y++)
            for (int x = 0; x < ow; x++) {
                size_t i = size_t(y) * ow + x;
                if (known[i]) continue;
                int sum[3] = {0, 0, 0}, n = 0;
                for (int dy = -1; dy <= 1; dy++)
                    for (int dx = -1; dx <= 1; dx++) {
                        int nx = x + dx, ny = y + dy;
                        if (nx < 0 || ny < 0 || nx >= ow || ny >= oh || !known[size_t(ny) * ow + nx]) continue;
                        const uint8_t* p = &out[(size_t(ny) * ow + nx) * 4];
                        for (int c = 0; c < 3; c++) sum[c] += p[c];
                        n++;
                    }
                if (!n) continue;
                for (int c = 0; c < 3; c++) out[i * 4 + c] = uint8_t(sum[c] / n);
                next[i] = 1;
            }
        known.swap(next);
    }
}
