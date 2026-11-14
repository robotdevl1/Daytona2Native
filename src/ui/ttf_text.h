// The menus' text off Windows: what they used GDI for (CreateFont with a
// negative height, GetTextMetrics, GetTextExtentPoint32, TextOut in white on
// black), done with stb_truetype on the same .ttf files and measured the way
// GDI measures: the size is the em, the ascent and descent are the font's
// Windows ones (OS/2 usWinAscent / usWinDescent), each letter advances by
// whole pixels and there is no kerning.
#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

class TtfText {
public:
    TtfText();
    ~TtfText();
    TtfText(TtfText&&) noexcept;
    TtfText& operator=(TtfText&&) noexcept;

    bool load(std::vector<char> data);   // a .ttf file's bytes; false if it is not one
    bool loaded() const;

    struct Metrics {
        int ascent = 0, descent = 0, height = 0, internal_leading = 0;   // TEXTMETRIC's tmAscent...
    };
    Metrics metrics(int px) const;
    int width(const std::wstring& s, int px) const;   // GetTextExtentPoint32's cx
    // TextOut: the letters' coverage (0..255) into an 8-bit picture, the text's
    // top left corner at (x, y); what is already there is kept where it is stronger
    void draw(const std::wstring& s, int px, uint8_t* dst, int dst_w, int dst_h, int x, int y) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
