#pragma once
// flowOS core visual types. All screen geometry is in physical pixels for the
// Galaxy Nexus xhdpi profile (1dp = 2px).
#include <algorithm>
#include <cstdint>
#include <cmath>
#include <string>

namespace holo {

struct Color {
    uint8_t r = 0, g = 0, b = 0, a = 255;
    Color() = default;
    constexpr Color(uint8_t r_, uint8_t g_, uint8_t b_, uint8_t a_ = 255)
        : r(r_), g(g_), b(b_), a(a_) {}
    static constexpr Color hex(uint32_t v, uint8_t alpha = 255) {
        return Color((v >> 16) & 255, (v >> 8) & 255, v & 255, alpha);
    }
    Color withAlpha(uint8_t alpha) const { return Color(r, g, b, alpha); }
    static Color lerp(const Color& a, const Color& b, float t) {
        t = std::clamp(t, 0.0f, 1.0f);
        return Color((uint8_t)(a.r + (b.r - a.r) * t),
                     (uint8_t)(a.g + (b.g - a.g) * t),
                     (uint8_t)(a.b + (b.b - a.b) * t),
                     (uint8_t)(a.a + (b.a - a.a) * t));
    }
};

struct Rect {
    float x = 0, y = 0, w = 0, h = 0;
    constexpr Rect() = default;
    constexpr Rect(float x_, float y_, float w_, float h_) : x(x_), y(y_), w(w_), h(h_) {}
    float right() const { return x + w; }
    float bottom() const { return y + h; }
    float cx() const { return x + w * 0.5f; }
    float cy() const { return y + h * 0.5f; }
    bool contains(float px, float py) const {
        return px >= x && py >= y && px < x + w && py < y + h;
    }
    Rect inset(float d) const { return Rect(x + d, y + d, std::max(0.f, w - 2*d), std::max(0.f, h - 2*d)); }
    Rect offset(float dx, float dy) const { return Rect(x + dx, y + dy, w, h); }
    Rect intersect(const Rect& o) const {
        float nx = std::max(x, o.x), ny = std::max(y, o.y);
        float nr = std::min(right(), o.right()), nb = std::min(bottom(), o.bottom());
        return Rect(nx, ny, std::max(0.f, nr - nx), std::max(0.f, nb - ny));
    }
    bool empty() const { return w <= 0 || h <= 0; }
};

constexpr float dp(float v) { return v * 2.0f; }  // Galaxy Nexus xhdpi

}  // namespace holo
