#pragma once
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

#include "holo/canvas.h"

namespace holo {

enum class Face { Regular, Medium, Bold, Light, Thin };

class Font {
public:
    Font() = default;
    ~Font();
    bool load(const std::string& path, Face face, int pixelSize);
    bool loaded() const { return initialized_; }

    int size() const { return size_; }
    float ascent() const { return ascent_; }
    float descent() const { return descent_; }
    float lineHeight() const { return lineHeight_; }
    float measure(const std::string& utf8) const;
    float measure(const std::string& utf8, float letterSpacing) const;
    std::string ellipsize(const std::string& text, float maxWidth) const;
    std::string ellipsize(const std::string& text, float maxWidth, float letterSpacing) const;

    void draw(Canvas& c, const std::string& text, float x, float baselineY, Color color,
              float letterSpacing = 0, bool boldFake = false) const;
    void drawCenter(Canvas& c, const std::string& text, const Rect& r, Color color) const;
    void drawLeftCenter(Canvas& c, const std::string& text, float x, const Rect& r, Color color,
                        float letterSpacing = 0) const;
    void drawRightCenter(Canvas& c, const std::string& text, float right, const Rect& r, Color color) const;

    struct Glyph {
        int w = 0, h = 0, xoff = 0, yoff = 0;
        float advance = 0;
        std::vector<uint8_t> bitmap;
    };

private:
    const Glyph& glyph(uint32_t cp) const;
    std::vector<uint8_t> data_;
    float scale_ = 1;
    int size_ = 0;
    float ascent_ = 0, descent_ = 0, lineHeight_ = 0;
    void* info_ = nullptr;  // stbtt_fontinfo
    mutable std::unordered_map<uint32_t, Glyph> glyphs_;
    bool initialized_ = false;
    Face face_ = Face::Regular;
};

class Fonts {
public:
    bool loadAll(const std::string& dir);
    Font* get(Face face, int px) const;
    Font* regular(int px) const { return get(Face::Regular, px); }
    Font* medium(int px) const { return get(Face::Medium, px); }
    Font* bold(int px) const { return get(Face::Bold, px); }
    Font* light(int px) const { return get(Face::Light, px); }
    Font* thin(int px) const { return get(Face::Thin, px); }
    bool ok() const { return ok_; }
    const std::string& error() const { return error_; }

private:
    struct Entry { Face face; int px; Font* font; };
    mutable std::vector<Entry> cache_;
    bool ok_ = false;
    std::string error_;
    std::string dir_;
};

std::vector<uint32_t> utf8Decode(const std::string& s);

}  // namespace holo
