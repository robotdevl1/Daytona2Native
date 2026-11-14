#include "ttf_text.h"

#include <algorithm>
#include <cmath>

#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "stb_truetype.h"

struct TtfText::Impl {
    std::vector<char> data;
    stbtt_fontinfo info{};
    int win_ascent = 0, win_descent = 0, units_per_em = 2048;
};

TtfText::TtfText() = default;
TtfText::~TtfText() = default;
TtfText::TtfText(TtfText&&) noexcept = default;
TtfText& TtfText::operator=(TtfText&&) noexcept = default;

bool TtfText::load(std::vector<char> data) {
    auto impl = std::make_unique<Impl>();
    impl->data = std::move(data);
    if (impl->data.empty()) return false;
    auto* bytes = reinterpret_cast<unsigned char*>(impl->data.data());
    int offset = stbtt_GetFontOffsetForIndex(bytes, 0);
    if (offset < 0 || !stbtt_InitFont(&impl->info, bytes, offset)) return false;
    impl->units_per_em = ttUSHORT(bytes + impl->info.head + 18);
    // GDI's ascent and descent: the OS/2 table's Windows ones, else hhea's
    if (stbtt_uint32 os2 = stbtt__find_table(bytes, uint32_t(offset), "OS/2")) {
        impl->win_ascent = ttUSHORT(bytes + os2 + 74);
        impl->win_descent = ttUSHORT(bytes + os2 + 76);
    } else {
        int ascent = 0, descent = 0, gap = 0;
        stbtt_GetFontVMetrics(&impl->info, &ascent, &descent, &gap);
        impl->win_ascent = ascent;
        impl->win_descent = -descent;
    }
    impl_ = std::move(impl);
    return true;
}

bool TtfText::loaded() const { return impl_ != nullptr; }

TtfText::Metrics TtfText::metrics(int px) const {
    Metrics m;
    if (!impl_) return m;
    float scale = float(px) / float(impl_->units_per_em);
    m.ascent = int(std::lround(float(impl_->win_ascent) * scale));
    m.descent = int(std::lround(float(impl_->win_descent) * scale));
    m.height = m.ascent + m.descent;
    m.internal_leading = std::max(0, m.height - px);
    return m;
}

int TtfText::width(const std::wstring& s, int px) const {
    if (!impl_) return 0;
    float scale = stbtt_ScaleForMappingEmToPixels(&impl_->info, float(px));
    int w = 0;
    for (wchar_t c : s) {
        int advance = 0, lsb = 0;
        stbtt_GetCodepointHMetrics(&impl_->info, int(c), &advance, &lsb);
        w += int(std::lround(float(advance) * scale));
    }
    return w;
}

void TtfText::draw(const std::wstring& s, int px, uint8_t* dst, int dst_w, int dst_h, int x, int y) const {
    if (!impl_) return;
    const stbtt_fontinfo* info = &impl_->info;
    float scale = stbtt_ScaleForMappingEmToPixels(info, float(px));
    int baseline = y + metrics(px).ascent;
    int pen = x;
    std::vector<uint8_t> glyph;
    for (wchar_t c : s) {
        int advance = 0, lsb = 0;
        stbtt_GetCodepointHMetrics(info, int(c), &advance, &lsb);
        int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
        stbtt_GetCodepointBitmapBox(info, int(c), scale, scale, &x0, &y0, &x1, &y1);
        int gw = x1 - x0, gh = y1 - y0;
        if (gw > 0 && gh > 0) {
            glyph.assign(size_t(gw) * gh, 0);
            stbtt_MakeCodepointBitmap(info, glyph.data(), gw, gh, gw, scale, scale, int(c));
            for (int gy = 0; gy < gh; gy++) {
                int ty = baseline + y0 + gy;
                if (ty < 0 || ty >= dst_h) continue;
                for (int gx = 0; gx < gw; gx++) {
                    int tx = pen + x0 + gx;
                    if (tx < 0 || tx >= dst_w) continue;
                    uint8_t& d = dst[size_t(ty) * dst_w + tx];
                    d = std::max(d, glyph[size_t(gy) * gw + gx]);
                }
            }
        }
        pen += int(std::lround(float(advance) * scale));
    }
}
