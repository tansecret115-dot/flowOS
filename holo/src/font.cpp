#include "holo/font.h"

#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>

#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"

namespace holo {

Font::~Font() {
    delete reinterpret_cast<stbtt_fontinfo*>(info_);
}

std::vector<uint32_t> utf8Decode(const std::string& s) {
    std::vector<uint32_t> out;
    size_t i = 0;
    while (i < s.size()) {
        unsigned char c = s[i++];
        uint32_t cp = '?';
        int more = 0;
        if (c < 0x80) cp = c;
        else if ((c & 0xe0) == 0xc0) { cp = c & 0x1f; more = 1; }
        else if ((c & 0xf0) == 0xe0) { cp = c & 0x0f; more = 2; }
        else if ((c & 0xf8) == 0xf0) { cp = c & 0x07; more = 3; }
        for (int k = 0; k < more && i < s.size(); k++) {
            unsigned char cc = s[i++];
            if ((cc & 0xc0) != 0x80) { cp = '?'; break; }
            cp = (cp << 6) | (cc & 0x3f);
        }
        out.push_back(cp);
    }
    return out;
}

bool Font::load(const std::string& path, Face face, int pixelSize) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return false;
    data_.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
    if (data_.empty()) return false;
    size_ = pixelSize;
    face_ = face;
    auto* info = new stbtt_fontinfo();
    if (!stbtt_InitFont(info, data_.data(), stbtt_GetFontOffsetForIndex(data_.data(), 0))) {
        delete info;
        return false;
    }
    info_ = info;
    scale_ = stbtt_ScaleForPixelHeight(info, (float)pixelSize);
    int ascent, descent, lineGap;
    stbtt_GetFontVMetrics(info, &ascent, &descent, &lineGap);
    ascent_ = ascent * scale_;
    descent_ = descent * scale_;
    lineHeight_ = (ascent - descent + lineGap) * scale_;
    initialized_ = true;
    return true;
}

const Font::Glyph& Font::glyph(uint32_t cp) const {
    auto it = glyphs_.find(cp);
    if (it != glyphs_.end()) return it->second;
    auto& g = glyphs_[cp];
    auto* info = reinterpret_cast<stbtt_fontinfo*>(info_);
    if (cp == '\n' || cp == '\r') return g;
    int gi = stbtt_FindGlyphIndex(info, (int)cp);
    if (!gi && cp != ' ') {
        // Missing glyph: render a simple hollow box so unsupported characters are visible.
        g.advance = size_ * 0.5f;
        g.w = g.h = (int)(size_ * 0.4f);
        g.xoff = 0;
        g.yoff = -(int)(size_ * 0.6f);
        g.bitmap.assign((size_t)g.w * g.h, 0);
        for (int x = 0; x < g.w; x++) {
            g.bitmap[x] = 180; g.bitmap[(size_t)(g.h - 1) * g.w + x] = 180;
        }
        for (int y = 0; y < g.h; y++) {
            g.bitmap[(size_t)y * g.w] = 180; g.bitmap[(size_t)y * g.w + g.w - 1] = 180;
        }
        return g;
    }
    int adv = 0, lsb = 0;
    stbtt_GetGlyphHMetrics(info, gi, &adv, &lsb);
    g.advance = adv * scale_;
    int x0, y0, x1, y1;
    stbtt_GetGlyphBitmapBoxSubpixel(info, gi, scale_, scale_, 0, 0, &x0, &y0, &x1, &y1);
    g.w = std::max(0, x1 - x0);
    g.h = std::max(0, y1 - y0);
    g.xoff = x0;
    g.yoff = y0;
    if (g.w > 0 && g.h > 0) {
        g.bitmap.resize((size_t)g.w * g.h);
        stbtt_MakeGlyphBitmapSubpixel(info, g.bitmap.data(), g.w, g.h, g.w, scale_, scale_, 0, 0, gi);
    }
    return g;
}

float Font::measure(const std::string& utf8) const { return measure(utf8, 0); }

float Font::measure(const std::string& utf8, float letterSpacing) const {
    auto cps = utf8Decode(utf8);
    float x = 0;
    int prev = 0;
    auto* info = reinterpret_cast<stbtt_fontinfo*>(info_);
    for (uint32_t cp : cps) {
        int gi = stbtt_FindGlyphIndex(info, (int)cp);
        if (prev && gi && cp != ' ') x += stbtt_GetGlyphKernAdvance(info, prev, gi) * scale_;
        const Glyph& g = glyph(cp);
        x += g.advance + letterSpacing;
        prev = gi;
    }
    if (!cps.empty()) x -= letterSpacing;
    return x;
}

std::string Font::ellipsize(const std::string& text, float maxWidth) const {
    return ellipsize(text, maxWidth, 0);
}

std::string Font::ellipsize(const std::string& text, float maxWidth, float letterSpacing) const {
    if (measure(text, letterSpacing) <= maxWidth) return text;
    std::string ell = "...";
    if (measure(ell, letterSpacing) > maxWidth) return "";
    // Work on UTF-8 boundaries from the end.
    std::vector<size_t> cuts;
    for (size_t i = 0; i < text.size(); i++) if (((unsigned char)text[i] & 0xc0) != 0x80) cuts.push_back(i);
    for (auto it = cuts.rbegin(); it != cuts.rend(); ++it) {
        std::string cand = text.substr(0, *it) + ell;
        if (measure(cand, letterSpacing) <= maxWidth) return cand;
    }
    return ell;
}

void Font::draw(Canvas& c, const std::string& text, float x, float baselineY, Color color,
                float letterSpacing, bool boldFake) const {
    if (!initialized_) return;
    auto cps = utf8Decode(text);
    float pen = x;
    int prev = 0;
    auto* info = reinterpret_cast<stbtt_fontinfo*>(info_);
    Rect clip = c.clip_;
    for (uint32_t cp : cps) {
        if (cp == '\n') continue;
        int gi = stbtt_FindGlyphIndex(info, (int)cp);
        if (prev && gi && cp != ' ') pen += stbtt_GetGlyphKernAdvance(info, prev, gi) * scale_;
        const Glyph& g = glyph(cp);
        int gx = (int)std::round(pen) + g.xoff;
        int gy = (int)std::round(baselineY) + g.yoff;
        for (int yy = 0; yy < g.h; yy++) {
            int py = gy + yy;
            if (py < clip.y || py >= clip.bottom() || py < 0 || py >= c.height_) continue;
            uint32_t* row = c.pixels_.data() + (size_t)py * c.width_;
            for (int xx = 0; xx < g.w; xx++) {
                int px = gx + xx;
                if (px < clip.x || px >= clip.right() || px < 0 || px >= c.width_) continue;
                uint8_t cov = g.bitmap[(size_t)yy * g.w + xx];
                if (!cov) continue;
                int a = cov * color.a / 255;
                uint32_t& dst = row[px];
                int ia = 255 - a;
                int dr = (dst >> 16) & 255, dg = (dst >> 8) & 255, db = dst & 255;
                dst = 0xff000000u | ((uint32_t)((color.r * a + dr * ia) / 255) << 16) |
                      ((uint32_t)((color.g * a + dg * ia) / 255) << 8) |
                      (uint32_t)((color.b * a + db * ia) / 255);
                if (boldFake && px + 1 < c.width_ && px + 1 < clip.right()) {
                    uint32_t& d2 = row[px + 1];
                    int dr2 = (d2 >> 16) & 255, dg2 = (d2 >> 8) & 255, db2 = d2 & 255;
                    int a2 = a / 2;
                    int ia2 = 255 - a2;
                    d2 = 0xff000000u | ((uint32_t)((color.r * a2 + dr2 * ia2) / 255) << 16) |
                         ((uint32_t)((color.g * a2 + dg2 * ia2) / 255) << 8) |
                         (uint32_t)((color.b * a2 + db2 * ia2) / 255);
                }
            }
        }
        pen += g.advance + letterSpacing;
        prev = gi;
    }
}

void Font::drawCenter(Canvas& c, const std::string& text, const Rect& r, Color color) const {
    float w = measure(text);
    float baseline = r.y + (r.h + ascent_ - descent_) * 0.5f;
    draw(c, text, r.x + (r.w - w) * 0.5f, baseline, color);
}

void Font::drawLeftCenter(Canvas& c, const std::string& text, float x, const Rect& r, Color color,
                          float letterSpacing) const {
    float baseline = r.y + (r.h + ascent_ - descent_) * 0.5f;
    draw(c, text, x, baseline, color, letterSpacing);
}

void Font::drawRightCenter(Canvas& c, const std::string& text, float right, const Rect& r,
                           Color color) const {
    float w = measure(text);
    float baseline = r.y + (r.h + ascent_ - descent_) * 0.5f;
    draw(c, text, right - w, baseline, color);
}

bool Fonts::loadAll(const std::string& dir) {
    dir_ = dir;
    Font probe;
    struct { Face f; const char* name; } faces[] = {
        {Face::Regular, "Roboto-Regular.ttf"},
        {Face::Medium, "Roboto-Medium.ttf"},
        {Face::Bold, "Roboto-Bold.ttf"},
        {Face::Light, "Roboto-Light.ttf"},
        {Face::Thin, "Roboto-Thin.ttf"},
    };
    for (auto& fc : faces) {
        if (!probe.load(dir + "/" + fc.name, fc.f, 28)) {
            ok_ = false;
            error_ = std::string("cannot load font ") + dir + "/" + fc.name;
            return false;
        }
    }
    ok_ = true;
    return true;
}

Font* Fonts::get(Face face, int px) const {
    for (auto& e : cache_) if (e.face == face && e.px == px) return e.font;
    const char* name = "Roboto-Regular.ttf";
    switch (face) {
        case Face::Medium: name = "Roboto-Medium.ttf"; break;
        case Face::Bold: name = "Roboto-Bold.ttf"; break;
        case Face::Light: name = "Roboto-Light.ttf"; break;
        case Face::Thin: name = "Roboto-Thin.ttf"; break;
        default: name = "Roboto-Regular.ttf"; break;
    }
    auto* f = new Font();
    if (!f->load(dir_ + "/" + name, face, px)) {
        delete f;
        f = nullptr;
    }
    cache_.push_back({face, px, f});
    return f;
}

}  // namespace holo
