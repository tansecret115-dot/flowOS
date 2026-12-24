#pragma once
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include "holo/types.h"

namespace holo {

class Canvas {
public:
    Canvas() = default;
    Canvas(int width, int height);
    void resize(int width, int height);
    int width() const { return width_; }
    int height() const { return height_; }
    uint32_t* pixels() { return pixels_.data(); }
    const uint32_t* pixels() const { return pixels_.data(); }
    size_t stride() const { return (size_t)width_ * 4; }
    size_t byteSize() const { return pixels_.size() * 4; }

    void clear(Color c);
    void blendPixel(int x, int y, Color c);
    void fillRect(const Rect& r, Color c);
    void fillRectBlend(const Rect& r, Color c);
    void strokeRect(const Rect& r, Color c, float width = 2);
    void fillRoundRect(const Rect& r, float radius, Color c);
    void strokeRoundRect(const Rect& r, float radius, Color c, float width = 2);
    void gradientV(const Rect& r, Color top, Color bottom);
    void gradientVStops(const Rect& r, const std::vector<std::pair<float, Color>>& stops);
    void line(float x1, float y1, float x2, float y2, Color c, float width = 2);
    void fillCircle(float cx, float cy, float radius, Color c);
    void fillTriangle(float x1, float y1, float x2, float y2, float x3, float y3, Color c);
    void strokeCircle(float cx, float cy, float radius, Color c, float width = 2);
    void arc(float cx, float cy, float radius, float startRad, float endRad, Color c, float width = 2);
    void shadowDown(const Rect& r, float height, uint8_t alpha = 120);
    void shadowAround(const Rect& r, float radius, uint8_t alpha = 180);
    void dim(Color overlay) { fillRect(Rect(0, 0, (float)width_, (float)height_), overlay); }

    // Alpha-aware copy of a tightly packed ARGB image.
    void blit(const uint32_t* src, int sw, int sh, const Rect& dst);
    void blitScaled(const uint32_t* src, int sw, int sh, const Rect& dst, bool smooth = true);
    void blitTinted(const uint32_t* src, int sw, int sh, const Rect& dst, Color tint);
    void blitScaledTinted(const uint32_t* src, int sw, int sh, const Rect& dst, Color tint,
                          bool smooth = true);

    void pushClip(const Rect& r);
    void popClip();
    Rect clip() const { return clip_.empty() ? Rect(0, 0, (float)width_, (float)height_) : clip_; }

    // Copies and scales this framebuffer (used to make recent-app thumbnails).
    bool scaledSnapshot(int outW, int outH, std::vector<uint32_t>& out) const;

private:
    void pushClipInternal(const Rect& r);
    int width_ = 0, height_ = 0;
    std::vector<uint32_t> pixels_;
    std::vector<Rect> clips_;
    Rect clip_;
    friend class Font;
};

}  // namespace holo
