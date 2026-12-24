#include "holo/canvas.h"

#include <cstdlib>

namespace holo {
namespace {
inline uint8_t clamp8(int v) { return (uint8_t)(v < 0 ? 0 : (v > 255 ? 255 : v)); }
inline void blendPixelRaw(uint32_t& dst, int r, int g, int b, int a) {
    if (a <= 0) return;
    if (a >= 255) { dst = 0xff000000u | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b; return; }
    int ia = 255 - a;
    int dr = (dst >> 16) & 255, dg = (dst >> 8) & 255, db = dst & 255;
    dst = 0xff000000u | ((uint32_t)((r * a + dr * ia) / 255) << 16) |
          ((uint32_t)((g * a + dg * ia) / 255) << 8) |
          (uint32_t)((b * a + db * ia) / 255);
}
inline float segmentDist(float px, float py, float x1, float y1, float x2, float y2) {
    float vx = x2 - x1, vy = y2 - y1;
    float wx = px - x1, wy = py - y1;
    float len2 = vx * vx + vy * vy;
    float t = len2 > 0.00001f ? (wx * vx + wy * vy) / len2 : 0;
    t = t < 0 ? 0 : (t > 1 ? 1 : t);
    float dx = px - (x1 + t * vx), dy = py - (y1 + t * vy);
    return std::sqrt(dx * dx + dy * dy);
}
}  // namespace

Canvas::Canvas(int width, int height) { resize(width, height); }

void Canvas::resize(int width, int height) {
    width_ = width;
    height_ = height;
    pixels_.assign((size_t)width * height, 0xff000000u);
    clips_.clear();
    clip_ = Rect(0, 0, (float)width, (float)height);
}

void Canvas::clear(Color c) {
    uint32_t v = 0xff000000u | ((uint32_t)c.r << 16) | ((uint32_t)c.g << 8) | c.b;
    std::fill(pixels_.begin(), pixels_.end(), v);
}

void Canvas::blendPixel(int x, int y, Color c) {
    if (x < 0 || y < 0 || x >= width_ || y >= height_ || c.a == 0) return;
    if (!clip_.contains((float)x + 0.5f, (float)y + 0.5f)) return;
    blendPixelRaw(pixels_[(size_t)y * width_ + x], c.r, c.g, c.b, c.a);
}

void Canvas::fillRect(const Rect& r, Color c) {
    if (c.a == 0) return;
    Rect q = r.intersect(clip_);
    if (q.empty()) return;
    int x0 = std::max(0, (int)std::floor(q.x));
    int y0 = std::max(0, (int)std::floor(q.y));
    int x1 = std::min(width_, (int)std::ceil(q.right()));
    int y1 = std::min(height_, (int)std::ceil(q.bottom()));
    if (c.a == 255) {
        uint32_t v = 0xff000000u | ((uint32_t)c.r << 16) | ((uint32_t)c.g << 8) | c.b;
        for (int y = y0; y < y1; y++) {
            uint32_t* row = pixels_.data() + (size_t)y * width_;
            std::fill(row + x0, row + x1, v);
        }
    } else {
        for (int y = y0; y < y1; y++) {
            uint32_t* row = pixels_.data() + (size_t)y * width_;
            for (int x = x0; x < x1; x++) blendPixelRaw(row[x], c.r, c.g, c.b, c.a);
        }
    }
}

void Canvas::fillRectBlend(const Rect& r, Color c) { fillRect(r, c); }

void Canvas::strokeRect(const Rect& r, Color c, float width) {
    float w = std::max(1.f, width);
    fillRect(Rect(r.x, r.y, r.w, w), c);
    fillRect(Rect(r.x, r.bottom() - w, r.w, w), c);
    fillRect(Rect(r.x, r.y + w, w, r.h - 2 * w), c);
    fillRect(Rect(r.right() - w, r.y + w, w, r.h - 2 * w), c);
}

void Canvas::fillRoundRect(const Rect& r, float radius, Color c) {
    radius = std::max(0.f, std::min(radius, std::min(r.w, r.h) * 0.5f));
    if (radius < 0.5f) { fillRect(r, c); return; }
    // Center and edge spans.
    fillRect(Rect(r.x + radius, r.y, r.w - 2 * radius, r.h), c);
    fillRect(Rect(r.x, r.y + radius, radius, r.h - 2 * radius), c);
    fillRect(Rect(r.right() - radius, r.y + radius, radius, r.h - 2 * radius), c);
    // Antialiased corner discs.
    float centers[4][2] = {{r.x + radius, r.y + radius},
                           {r.right() - radius, r.y + radius},
                           {r.x + radius, r.bottom() - radius},
                           {r.right() - radius, r.bottom() - radius}};
    for (int k = 0; k < 4; k++) {
        int cx = (int)centers[k][0], cy = (int)centers[k][1];
        int ix0 = std::max(0, int(cx - radius - 1)), ix1 = std::min(width_, int(cx + radius + 2));
        int iy0 = std::max(0, int(cy - radius - 1)), iy1 = std::min(height_, int(cy + radius + 2));
        for (int y = iy0; y < iy1; y++) {
            for (int x = ix0; x < ix1; x++) {
                if (!clip_.contains(x + 0.5f, y + 0.5f)) continue;
                float dx = x + 0.5f - centers[k][0], dy = y + 0.5f - centers[k][1];
                if (dx * dx + dy * dy > (radius + 1) * (radius + 1)) continue;
                float dist = std::sqrt(dx * dx + dy * dy);
                float cov = std::clamp(radius + 0.5f - dist, 0.f, 1.f);
                if (cov > 0) blendPixelRaw(pixels_[(size_t)y * width_ + x], c.r, c.g, c.b, (int)(cov * c.a));
            }
        }
    }
}

void Canvas::strokeRoundRect(const Rect& r, float radius, Color c, float width) {
    radius = std::max(0.f, std::min(radius, std::min(r.w, r.h) * 0.5f));
    if (radius < 0.5f) { strokeRect(r, c, width); return; }
    float w = std::max(1.f, width);
    fillRect(Rect(r.x + radius, r.y, r.w - 2 * radius, w), c);
    fillRect(Rect(r.x + radius, r.bottom() - w, r.w - 2 * radius, w), c);
    fillRect(Rect(r.x, r.y + radius, w, r.h - 2 * radius), c);
    fillRect(Rect(r.right() - w, r.y + radius, w, r.h - 2 * radius), c);
    const float centers[4][2] = {{r.x + radius, r.y + radius},
                                 {r.right() - radius, r.y + radius},
                                 {r.x + radius, r.bottom() - radius},
                                 {r.right() - radius, r.bottom() - radius}};
    const float startAngles[4] = {3.14159265f, 4.71238898f, 1.57079633f, 0.f};
    for (int k = 0; k < 4; k++) arc(centers[k][0], centers[k][1], radius, startAngles[k],
                                    startAngles[k] + 1.57079633f, c, w);
}

void Canvas::gradientV(const Rect& r, Color top, Color bottom) {
    gradientVStops(r, {{0.f, top}, {1.f, bottom}});
}

void Canvas::gradientVStops(const Rect& r, const std::vector<std::pair<float, Color>>& stops) {
    Rect q = r.intersect(clip_);
    if (q.empty() || stops.empty()) return;
    int y0 = std::max(0, (int)std::floor(q.y));
    int y1 = std::min(height_, (int)std::ceil(q.bottom()));
    for (int y = y0; y < y1; y++) {
        float t = (y + 0.5f - r.y) / std::max(1.f, r.h);
        t = std::clamp(t, 0.f, 1.f);
        auto it = stops.begin();
        while (it + 1 != stops.end() && t > (it + 1)->first) ++it;
        Color c = it->second;
        if (it + 1 != stops.end()) {
            float span = std::max(0.0001f, (it + 1)->first - it->first);
            c = Color::lerp(it->second, (it + 1)->second, (t - it->first) / span);
        }
        fillRect(Rect(q.x, (float)y, q.w, 1), c);
    }
}

void Canvas::line(float x1, float y1, float x2, float y2, Color c, float width) {
    float hw = std::max(0.5f, width * 0.5f);
    int ix0 = std::max(0, (int)std::floor(std::min(x1, x2) - hw - 1));
    int ix1 = std::min(width_, (int)std::ceil(std::max(x1, x2) + hw + 1));
    int iy0 = std::max(0, (int)std::floor(std::min(y1, y2) - hw - 1));
    int iy1 = std::min(height_, (int)std::ceil(std::max(y1, y2) + hw + 1));
    for (int y = iy0; y < iy1; y++) {
        for (int x = ix0; x < ix1; x++) {
            float px = x + 0.5f, py = y + 0.5f;
            float d = segmentDist(px, py, x1, y1, x2, y2);
            float cov = std::clamp(hw + 0.5f - d, 0.f, 1.f);
            if (cov > 0 && clip_.contains(px, py))
                blendPixelRaw(pixels_[(size_t)y * width_ + x], c.r, c.g, c.b, (int)(cov * c.a));
        }
    }
}

void Canvas::fillCircle(float cx, float cy, float radius, Color c) {
    if (radius <= 0) return;
    int x0 = std::max(0, (int)std::floor(cx - radius - 1));
    int x1 = std::min(width_, (int)std::ceil(cx + radius + 1));
    int y0 = std::max(0, (int)std::floor(cy - radius - 1));
    int y1 = std::min(height_, (int)std::ceil(cy + radius + 1));
    for (int y = y0; y < y1; y++) {
        for (int x = x0; x < x1; x++) {
            float dx = x + 0.5f - cx, dy = y + 0.5f - cy;
            float d = std::sqrt(dx * dx + dy * dy);
            float cov = std::clamp(radius + 0.5f - d, 0.f, 1.f);
            if (cov > 0 && clip_.contains(x + 0.5f, y + 0.5f))
                blendPixelRaw(pixels_[(size_t)y * width_ + x], c.r, c.g, c.b, (int)(cov * c.a));
        }
    }
}

void Canvas::fillTriangle(float x1, float y1, float x2, float y2, float x3, float y3, Color c) {
    int ix0 = std::max(0, (int)std::floor(std::min({x1, x2, x3})));
    int ix1 = std::min(width_, (int)std::ceil(std::max({x1, x2, x3})));
    int iy0 = std::max(0, (int)std::floor(std::min({y1, y2, y3})));
    int iy1 = std::min(height_, (int)std::ceil(std::max({y1, y2, y3})));
    auto edge = [](float ax, float ay, float bx, float by, float px, float py) {
        return (px - ax) * (by - ay) - (py - ay) * (bx - ax);
    };
    for (int y = iy0; y < iy1; y++) {
        for (int x = ix0; x < ix1; x++) {
            float px = x + 0.5f, py = y + 0.5f;
            float e0 = edge(x1, y1, x2, y2, px, py);
            float e1 = edge(x2, y2, x3, y3, px, py);
            float e2 = edge(x3, y3, x1, y1, px, py);
            if ((e0 >= 0 && e1 >= 0 && e2 >= 0) || (e0 <= 0 && e1 <= 0 && e2 <= 0)) {
                if (clip_.contains(px, py))
                    blendPixelRaw(pixels_[(size_t)y * width_ + x], c.r, c.g, c.b, c.a);
            }
        }
    }
}

void Canvas::strokeCircle(float cx, float cy, float radius, Color c, float width) {
    if (radius <= 0) return;
    float hw = std::max(0.5f, width * 0.5f);
    int x0 = std::max(0, (int)std::floor(cx - radius - hw - 1));
    int x1 = std::min(width_, (int)std::ceil(cx + radius + hw + 1));
    int y0 = std::max(0, (int)std::floor(cy - radius - hw - 1));
    int y1 = std::min(height_, (int)std::ceil(cy + radius + hw + 1));
    for (int y = y0; y < y1; y++) {
        for (int x = x0; x < x1; x++) {
            float dx = x + 0.5f - cx, dy = y + 0.5f - cy;
            float d = std::abs(std::sqrt(dx * dx + dy * dy) - radius);
            float cov = std::clamp(hw + 0.5f - d, 0.f, 1.f);
            if (cov > 0 && clip_.contains(x + 0.5f, y + 0.5f))
                blendPixelRaw(pixels_[(size_t)y * width_ + x], c.r, c.g, c.b, (int)(cov * c.a));
        }
    }
}

void Canvas::arc(float cx, float cy, float radius, float startRad, float endRad, Color c,
                 float width) {
    float hw = std::max(0.5f, width * 0.5f);
    int x0 = std::max(0, (int)std::floor(cx - radius - hw - 1));
    int x1 = std::min(width_, (int)std::ceil(cx + radius + hw + 1));
    int y0 = std::max(0, (int)std::floor(cy - radius - hw - 1));
    int y1 = std::min(height_, (int)std::ceil(cy + radius + hw + 1));
    for (int y = y0; y < y1; y++) {
        for (int x = x0; x < x1; x++) {
            float dx = x + 0.5f - cx, dy = y + 0.5f - cy;
            float ang = std::atan2(dy, dx);
            while (ang < startRad) ang += 6.2831853f;
            if (ang > endRad) continue;
            float d = std::abs(std::sqrt(dx * dx + dy * dy) - radius);
            float cov = std::clamp(hw + 0.5f - d, 0.f, 1.f);
            if (cov > 0 && clip_.contains(x + 0.5f, y + 0.5f))
                blendPixelRaw(pixels_[(size_t)y * width_ + x], c.r, c.g, c.b, (int)(cov * c.a));
        }
    }
}

void Canvas::shadowDown(const Rect& r, float height, uint8_t alpha) {
    for (int i = 0; i < (int)height; i++) {
        float t = 1.f - (float)i / std::max(1.f, height);
        fillRect(Rect(r.x, r.bottom() + i, r.w, 1), Color(0, 0, 0, (uint8_t)(alpha * t * t)));
    }
}

void Canvas::shadowAround(const Rect& r, float radius, uint8_t alpha) {
    for (int i = (int)radius; i >= 1; i--) {
        float t = (float)i / radius;
        uint8_t a = (uint8_t)(alpha * (1.f - t) * (1.f - t));
        Rect q(r.x - i, r.y - i, r.w + 2 * i, r.h + 2 * i);
        fillRect(Rect(q.x, q.y, q.w, 2), Color(0, 0, 0, a));
        fillRect(Rect(q.x, q.bottom() - 2, q.w, 2), Color(0, 0, 0, a));
        fillRect(Rect(q.x, q.y, 2, q.h), Color(0, 0, 0, a));
        fillRect(Rect(q.right() - 2, q.y, 2, q.h), Color(0, 0, 0, a));
    }
}

void Canvas::blit(const uint32_t* src, int sw, int sh, const Rect& dst) {
    Rect q = dst.intersect(clip_);
    int dx0 = std::max(0, (int)std::floor(q.x));
    int dy0 = std::max(0, (int)std::floor(q.y));
    int dx1 = std::min(width_, (int)std::ceil(q.right()));
    int dy1 = std::min(height_, (int)std::ceil(q.bottom()));
    for (int y = dy0; y < dy1; y++) {
        int sy = (int)((y - dst.y) * sh / std::max(1.f, dst.h));
        if (sy < 0 || sy >= sh) continue;
        for (int x = dx0; x < dx1; x++) {
            int sx = (int)((x - dst.x) * sw / std::max(1.f, dst.w));
            if (sx < 0 || sx >= sw) continue;
            uint32_t p = src[(size_t)sy * sw + sx];
            int a = (p >> 24) & 255;
            if (a) blendPixelRaw(pixels_[(size_t)y * width_ + x], (p >> 16) & 255, (p >> 8) & 255, p & 255, a);
        }
    }
}

void Canvas::blitScaled(const uint32_t* src, int sw, int sh, const Rect& dst, bool smooth) {
    Rect q = dst.intersect(clip_);
    int dx0 = std::max(0, (int)std::floor(q.x));
    int dy0 = std::max(0, (int)std::floor(q.y));
    int dx1 = std::min(width_, (int)std::ceil(q.right()));
    int dy1 = std::min(height_, (int)std::ceil(q.bottom()));
    for (int y = dy0; y < dy1; y++) {
        float fy = (y + 0.5f - dst.y) * sh / std::max(1.f, dst.h) - 0.5f;
        for (int x = dx0; x < dx1; x++) {
            float fx = (x + 0.5f - dst.x) * sw / std::max(1.f, dst.w) - 0.5f;
            uint32_t p;
            if (smooth) {
                int x0 = (int)std::floor(fx), y0 = (int)std::floor(fy);
                float tx = fx - x0, ty = fy - y0;
                auto at = [&](int xx, int yy) -> uint32_t {
                    xx = std::clamp(xx, 0, sw - 1); yy = std::clamp(yy, 0, sh - 1);
                    return src[(size_t)yy * sw + xx];
                };
                uint32_t a = at(x0, y0), b = at(x0 + 1, y0), c2 = at(x0, y0 + 1), d = at(x0 + 1, y0 + 1);
                auto chan = [&](int shift) {
                    float v = ((a >> shift) & 255) * (1 - tx) * (1 - ty) +
                              ((b >> shift) & 255) * tx * (1 - ty) +
                              ((c2 >> shift) & 255) * (1 - tx) * ty +
                              ((d >> shift) & 255) * tx * ty;
                    return (uint32_t)std::clamp(v, 0.f, 255.f);
                };
                p = (chan(24) << 24) | (chan(16) << 16) | (chan(8) << 8) | chan(0);
            } else {
                int sx = std::clamp((int)fx, 0, sw - 1), sy = std::clamp((int)fy, 0, sh - 1);
                p = src[(size_t)sy * sw + sx];
            }
            int aa = (p >> 24) & 255;
            if (aa) blendPixelRaw(pixels_[(size_t)y * width_ + x], (p >> 16) & 255, (p >> 8) & 255, p & 255, aa);
        }
    }
}

void Canvas::blitTinted(const uint32_t* src, int sw, int sh, const Rect& dst, Color tint) {
    Rect q = dst.intersect(clip_);
    int dx0 = std::max(0, (int)std::floor(q.x));
    int dy0 = std::max(0, (int)std::floor(q.y));
    int dx1 = std::min(width_, (int)std::ceil(q.right()));
    int dy1 = std::min(height_, (int)std::ceil(q.bottom()));
    for (int y = dy0; y < dy1; y++) {
        int sy = (int)((y - dst.y) * sh / std::max(1.f, dst.h));
        if (sy < 0 || sy >= sh) continue;
        for (int x = dx0; x < dx1; x++) {
            int sx = (int)((x - dst.x) * sw / std::max(1.f, dst.w));
            if (sx < 0 || sx >= sw) continue;
            uint32_t p = src[(size_t)sy * sw + sx];
            int a = (int)(((p >> 24) & 255) * tint.a / 255);
            if (a) blendPixelRaw(pixels_[(size_t)y * width_ + x], tint.r, tint.g, tint.b, a);
        }
    }
}

void Canvas::blitScaledTinted(const uint32_t* src, int sw, int sh, const Rect& dst, Color tint,
                              bool smooth) {
    Rect q = dst.intersect(clip_);
    int dx0 = std::max(0, (int)std::floor(q.x));
    int dy0 = std::max(0, (int)std::floor(q.y));
    int dx1 = std::min(width_, (int)std::ceil(q.right()));
    int dy1 = std::min(height_, (int)std::ceil(q.bottom()));
    for (int y = dy0; y < dy1; y++) {
        float fy = (y + 0.5f - dst.y) * sh / std::max(1.f, dst.h) - 0.5f;
        for (int x = dx0; x < dx1; x++) {
            float fx = (x + 0.5f - dst.x) * sw / std::max(1.f, dst.w) - 0.5f;
            int aa = 0;
            if (smooth) {
                int x0 = (int)std::floor(fx), y0 = (int)std::floor(fy);
                float tx = fx - x0, ty = fy - y0;
                auto alphaAt = [&](int xx, int yy) -> float {
                    xx = std::clamp(xx, 0, sw - 1); yy = std::clamp(yy, 0, sh - 1);
                    return (float)((src[(size_t)yy * sw + xx] >> 24) & 255);
                };
                float a = alphaAt(x0, y0), b = alphaAt(x0 + 1, y0),
                      c2 = alphaAt(x0, y0 + 1), d = alphaAt(x0 + 1, y0 + 1);
                aa = (int)std::clamp(a * (1 - tx) * (1 - ty) + b * tx * (1 - ty) +
                                     c2 * (1 - tx) * ty + d * tx * ty, 0.f, 255.f);
            } else {
                int sx = std::clamp((int)fx, 0, sw - 1), sy = std::clamp((int)fy, 0, sh - 1);
                aa = (int)((src[(size_t)sy * sw + sx] >> 24) & 255);
            }
            int a = aa * tint.a / 255;
            if (a) blendPixelRaw(pixels_[(size_t)y * width_ + x], tint.r, tint.g, tint.b, a);
        }
    }
}

void Canvas::pushClip(const Rect& r) {
    Rect n = r.intersect(clip_);
    clips_.push_back(clip_);
    clip_ = n;
}

void Canvas::popClip() {
    if (!clips_.empty()) { clip_ = clips_.back(); clips_.pop_back(); }
}

bool Canvas::scaledSnapshot(int outW, int outH, std::vector<uint32_t>& out) const {
    if (outW <= 0 || outH <= 0 || width_ <= 0 || height_ <= 0) return false;
    out.resize((size_t)outW * outH);
    for (int y = 0; y < outH; y++) {
        int sy0 = (int)((int64_t)y * height_ / outH);
        int sy1 = std::max(sy0 + 1, (int)((int64_t)(y + 1) * height_ / outH));
        for (int x = 0; x < outW; x++) {
            int sx0 = (int)((int64_t)x * width_ / outW);
            int sx1 = std::max(sx0 + 1, (int)((int64_t)(x + 1) * width_ / outW));
            uint64_t r = 0, g = 0, b = 0, n = 0;
            for (int yy = sy0; yy < sy1; yy += 2)
                for (int xx = sx0; xx < sx1; xx += 2) {
                    uint32_t p = pixels_[(size_t)yy * width_ + xx];
                    r += (p >> 16) & 255; g += (p >> 8) & 255; b += p & 255; n++;
                }
            uint32_t rr = (uint32_t)(r / std::max<uint64_t>(1, n));
            uint32_t gg = (uint32_t)(g / std::max<uint64_t>(1, n));
            uint32_t bb = (uint32_t)(b / std::max<uint64_t>(1, n));
            out[(size_t)y * outW + x] = 0xff000000u | (rr << 16) | (gg << 8) | bb;
        }
    }
    return true;
}

}  // namespace holo
