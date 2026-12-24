#include "holo/icons.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>

#include "holo/image.h"
#include "holo/theme.h"

namespace holo {
namespace {

struct G {
    Canvas& c;
    Rect r;
    float s, ox, oy;
    Color col;
    float sw;
    G(Canvas& cv, const Rect& box, Color color, float stroke)
        : c(cv), r(box), col(color), sw(stroke) {
        s = std::min(box.w, box.h) / 24.f;
        ox = box.x + (box.w - 24 * s) * 0.5f;
        oy = box.y + (box.h - 24 * s) * 0.5f;
    }
    float X(float v) const { return ox + v * s; }
    float Y(float v) const { return oy + v * s; }
    void L(float x1, float y1, float x2, float y2) const { c.line(X(x1), Y(y1), X(x2), Y(y2), col, sw); }
    void R(float x, float y, float w, float h) const { c.fillRect(Rect(X(x), Y(y), w * s, h * s), col); }
    void RO(float x, float y, float w, float h) const { c.strokeRect(Rect(X(x), Y(y), w * s, h * s), col, sw); }
    void RR(float x, float y, float w, float h, float rad, bool fill = true) const {
        if (fill) c.fillRoundRect(Rect(X(x), Y(y), w * s, h * s), rad * s, col);
        else c.strokeRoundRect(Rect(X(x), Y(y), w * s, h * s), rad * s, col, sw);
    }
    void CI(float x, float y, float rad, bool fill = true) const {
        if (fill) c.fillCircle(X(x), Y(y), rad * s, col);
        else c.strokeCircle(X(x), Y(y), rad * s, col, sw);
    }
    void A(float x, float y, float rad, float a0, float a1) const {
        c.arc(X(x), Y(y), rad * s, a0, a1, col, sw);
    }
    void T(float x1, float y1, float x2, float y2, float x3, float y3) const {
        c.fillTriangle(X(x1), Y(y1), X(x2), Y(y2), X(x3), Y(y3), col);
    }
};

std::string gIconAssetDir;
std::map<std::string, Image> gIconAssetCache;

const Image* cachedIconAsset(const std::string& name) {
    auto it = gIconAssetCache.find(name);
    if (it != gIconAssetCache.end())
        return it->second.ok() ? &it->second : nullptr;
    Image im;
    if (gIconAssetDir.empty() || !loadImage(gIconAssetDir + "/" + name + ".png", im))
        im = Image{};
    auto res = gIconAssetCache.emplace(name, std::move(im));
    return res.first->second.ok() ? &res.first->second : nullptr;
}

Color mix(Color a, Color b, float t) { return Color::lerp(a, b, t); }

void appTile(G& g, Color top, Color bottom, bool border = true) {
    Rect tile(g.X(1.2f), g.Y(1.2f), 21.6f * g.s, 21.6f * g.s);
    g.c.shadowAround(tile, 3, 90);
    g.c.gradientV(tile, top, bottom);
    g.c.fillRoundRect(tile, 2.4f * g.s, Color(255, 255, 255, 10));
    // Holo-era subtle top highlight and hairline.
    g.c.gradientV(Rect(tile.x, tile.y + 2, tile.w, tile.h * 0.42f), Color(255, 255, 255, 38), Color(255, 255, 255, 0));
    if (border) g.c.strokeRoundRect(tile, 2.4f * g.s, Color(255, 255, 255, 36), 1.2f);
}

void handset(G& g, bool endCall) {
    // Holo-era telephone receiver: a solid, rounded bent handset rather than
    // a thin wire glyph. Used by Phone, Call end, lock screen and contacts.
    auto seg = [&](float x1, float y1, float x2, float y2, float w) {
        g.c.line(g.X(x1), g.Y(y1), g.X(x2), g.Y(y2), g.col, w * g.s);
    };
    auto cap = [&](float x, float y, float r) {
        g.c.fillCircle(g.X(x), g.Y(y), r * g.s, g.col);
    };
    if (!endCall) {
        // Curved receiver: perpendicular earpiece/mouthpiece blocks joined by
        // a bent handle (matches the ICS green Phone icon silhouette).
        seg(4.0f, 8.2f, 8.2f, 4.0f, 4.2f);
        seg(15.8f, 20.0f, 20.0f, 15.8f, 4.2f);
        const float neck[][2] = {{7.5f, 8.0f}, {9.5f, 7.6f}, {11.5f, 8.8f},
                                 {13.0f, 10.8f}, {14.0f, 13.0f}, {15.5f, 15.5f}};
        for (int i = 0; i < 5; i++)
            seg(neck[i][0], neck[i][1], neck[i + 1][0], neck[i + 1][1], 3.4f);
        cap(4.0f, 8.2f, 2.1f); cap(8.2f, 4.0f, 2.1f);
        cap(15.8f, 20.0f, 2.1f); cap(20.0f, 15.8f, 2.1f);
    } else {
        // Horizontal receiver with both ends angled down (end-call glyph).
        seg(4.2f, 7.2f, 19.8f, 7.2f, 3.5f);
        seg(4.2f, 7.2f, 5.1f, 12.2f, 3.2f);
        seg(19.8f, 7.2f, 18.9f, 12.2f, 3.2f);
        cap(4.2f, 7.2f, 1.9f); cap(19.8f, 7.2f, 1.9f);
        cap(5.1f, 12.2f, 1.6f); cap(18.9f, 12.2f, 1.6f);
    }
}

void bubble(G& g) {
    g.RR(2.8f, 4.0f, 18.4f, 13.5f, 2.4f);
    g.T(6.0f, 16.8f, 6.0f, 21.0f, 11.0f, 17.0f);
    // little message lines cut out
    Color cut = Color(19, 33, 47, 230);
    g.c.fillRect(Rect(g.X(6.3f), g.Y(8.0f), g.s * 11.4f, g.s * 1.3f), cut);
    g.c.fillRect(Rect(g.X(6.3f), g.Y(11.3f), g.s * 8.2f, g.s * 1.3f), cut);
}

void person(G& g) {
    g.CI(12.0f, 8.0f, 3.7f);
    g.c.pushClip(Rect(g.X(0), g.Y(13.0f), g.s * 24, g.s * 11));
    g.CI(12.0f, 22.8f, 7.6f);
    g.c.popClip();
}

void logoCloud(G& g, Color cloud, Color flow) {
    // Original flowOS cloud: three lobes, a flat base, and a flow ribbon leaving the cloud.
    g.c.fillCircle(g.X(8.0f), g.Y(11.0f), 4.4f * g.s, cloud);
    g.c.fillCircle(g.X(12.5f), g.Y(8.6f), 5.2f * g.s, cloud);
    g.c.fillCircle(g.X(16.6f), g.Y(11.2f), 4.0f * g.s, cloud);
    g.c.fillRoundRect(Rect(g.X(5.0f), g.Y(10.5f), 14.0f * g.s, 5.2f * g.s), 2.6f * g.s, cloud);
    // Swoosh: a ribbon with a bright crest and a tapered tail.
    Color f = flow;
    g.c.line(g.X(5.4f), g.Y(14.4f), g.X(12.7f), g.Y(14.4f), f, 2.0f * g.s);
    g.c.arc(g.X(12.7f), g.Y(11.0f), 3.4f * g.s, 1.5708f, 3.55f, f, 2.0f * g.s);
    g.c.line(g.X(12.7f), g.Y(7.6f), g.X(17.3f), g.Y(7.6f), f, 2.0f * g.s);
    g.c.fillCircle(g.X(18.2f), g.Y(7.6f), 1.1f * g.s, f);
}

}  // namespace

void drawFlowLogo(Canvas& c, const Rect& box, Color cloud, Color flow, bool glow) {
    G g(c, box, cloud, 2);
    if (glow) {
        float r = std::min(box.w, box.h) * 0.48f;
        for (int i = 8; i >= 1; i--) {
            float a = 0.035f * (9 - i);
            c.fillCircle(box.cx(), box.cy(), r * (0.8f + i * 0.055f), flow.withAlpha((uint8_t)(a * 255)));
        }
    }
    logoCloud(g, cloud, flow);
}

void drawIcon(Canvas& c, Icon icon, const Rect& box, Color color, float stroke) {
    float sw = stroke > 0 ? stroke : std::max(1.6f, box.w * 0.055f);
    G g(c, box, color, sw);
    switch (icon) {
        case Icon::Back:
            // AOSP ic_ab_back_holo: a plain chevron (no shaft).
            g.L(15.5f, 4.0f, 7.0f, 12.0f); g.L(7.0f, 12.0f, 15.5f, 20.0f);
            break;
        case Icon::Backspace:
            g.L(20.0f, 6.0f, 9.5f, 6.0f); g.L(9.5f, 6.0f, 3.5f, 12.0f);
            g.L(3.5f, 12.0f, 9.5f, 18.0f); g.L(9.5f, 18.0f, 20.0f, 18.0f); g.L(20.0f, 18.0f, 20.0f, 6.0f);
            g.L(12.0f, 9.2f, 17.2f, 14.8f); g.L(17.2f, 9.2f, 12.0f, 14.8f);
            break;
        case Icon::Up:
            g.L(4.5f, 15.0f, 12.0f, 7.5f); g.L(12.0f, 7.5f, 19.5f, 15.0f);
            break;
        case Icon::ArrowUp:
            g.L(12.0f, 20.0f, 12.0f, 4.5f); g.L(5.2f, 11.0f, 12.0f, 4.2f); g.L(18.8f, 11.0f, 12.0f, 4.2f);
            break;
        case Icon::ArrowDown:
            g.L(12.0f, 4.0f, 12.0f, 19.5f); g.L(5.2f, 13.0f, 12.0f, 19.8f); g.L(18.8f, 13.0f, 12.0f, 19.8f);
            break;
        case Icon::Forward:
            g.L(8.5f, 4.0f, 17.0f, 12.0f); g.L(17.0f, 12.0f, 8.5f, 20.0f);
            g.L(16.6f, 12.0f, 4.0f, 12.0f);
            break;
        case Icon::ChevronDown: g.L(5.5f, 8.0f, 12.0f, 15.0f); g.L(12.0f, 15.0f, 18.5f, 8.0f); break;
        case Icon::ChevronUp: g.L(5.5f, 16.0f, 12.0f, 9.0f); g.L(12.0f, 9.0f, 18.5f, 16.0f); break;
        case Icon::ChevronRight: g.L(8.0f, 5.5f, 15.0f, 12.0f); g.L(15.0f, 12.0f, 8.0f, 18.5f); break;
        case Icon::Close: g.L(5.5f, 5.5f, 18.5f, 18.5f); g.L(18.5f, 5.5f, 5.5f, 18.5f); break;
        case Icon::Check: g.L(4.5f, 12.5f, 9.5f, 17.5f); g.L(9.5f, 17.5f, 19.5f, 6.5f); break;
        case Icon::Menu:
        case Icon::Overflow:
            // AOSP ic_menu_moreoverflow: three vertically stacked squares.
            for (int i = 0; i < 3; i++)
                g.c.fillRect(Rect(g.X(10.2f), g.Y(5.2f + i * 5.8f), 3.6f * g.s, 3.6f * g.s), color);
            break;
        case Icon::Search:
            g.CI(10.2f, 10.2f, 6.4f, false);
            g.L(15.0f, 15.0f, 20.5f, 20.5f);
            break;
        case Icon::Add: g.L(12.0f, 4.0f, 12.0f, 20.0f); g.L(4.0f, 12.0f, 20.0f, 12.0f); break;
        case Icon::Remove: g.L(4.0f, 12.0f, 20.0f, 12.0f); break;
        case Icon::Delete:
            g.L(5.0f, 6.5f, 19.0f, 6.5f); g.L(9.0f, 6.5f, 9.5f, 3.7f); g.L(14.5f, 3.7f, 15.0f, 6.5f);
            g.L(6.8f, 6.5f, 8.0f, 21.0f); g.L(8.0f, 21.0f, 16.0f, 21.0f); g.L(16.0f, 21.0f, 17.2f, 6.5f);
            g.L(10.2f, 9.5f, 10.7f, 18.0f); g.L(13.8f, 9.5f, 13.3f, 18.0f);
            break;
        case Icon::Edit:
            g.L(4.0f, 20.0f, 5.0f, 15.5f); g.L(5.0f, 15.5f, 16.4f, 4.1f); g.L(16.4f, 4.1f, 19.9f, 7.6f);
            g.L(19.9f, 7.6f, 8.5f, 19.0f); g.L(8.5f, 19.0f, 4.0f, 20.0f); g.L(14.0f, 6.5f, 17.5f, 10.0f);
            break;
        case Icon::Share:
            g.CI(6.0f, 12.0f, 2.4f, false); g.CI(18.0f, 6.0f, 2.4f, false); g.CI(18.0f, 18.0f, 2.4f, false);
            g.L(8.1f, 10.8f, 15.9f, 7.1f); g.L(8.1f, 13.2f, 15.9f, 16.9f);
            break;
        case Icon::Refresh:
            g.A(12.0f, 12.0f, 7.5f, 0.55f, 5.55f);
            g.L(17.1f, 3.8f, 18.8f, 8.7f); g.L(18.8f, 8.7f, 13.8f, 7.0f);
            break;
        case Icon::Info:
            g.CI(12.0f, 12.0f, 8.8f, false);
            g.c.fillCircle(g.X(12.0f), g.Y(7.7f), sw * 0.95f, color);
            g.L(12.0f, 11.0f, 12.0f, 17.0f);
            break;
        case Icon::Home:
            g.L(3.8f, 11.5f, 12.0f, 4.0f); g.L(12.0f, 4.0f, 20.2f, 11.5f);
            g.L(6.3f, 9.8f, 6.3f, 20.0f); g.L(17.7f, 9.8f, 17.7f, 20.0f);
            g.L(6.3f, 20.0f, 17.7f, 20.0f); g.RO(9.7f, 13.0f, 4.6f, 7.0f);
            break;
        case Icon::Recents:
            g.RR(4.0f, 5.0f, 12.0f, 14.0f, 1.4f, false);
            g.RR(8.0f, 7.0f, 12.0f, 14.0f, 1.4f, false);
            break;
        case Icon::Phone: handset(g, false); break;
        case Icon::CallEnd: handset(g, true); break;
        case Icon::PhoneIncoming: {
            const float hs[][2] = {{4.2f, 5.8f}, {7.4f, 7.6f}, {8.4f, 10.8f},
                                   {11.6f, 13.8f}, {14.8f, 14.8f}, {15.8f, 17.8f}};
            for (int i = 0; i < 5; i++)
                g.c.line(g.X(hs[i][0]), g.Y(hs[i][1]), g.X(hs[i + 1][0]), g.Y(hs[i + 1][1]),
                         color, 2.2f * g.s);
            g.c.fillCircle(g.X(4.2f), g.Y(5.8f), 1.2f * g.s, color);
            g.c.fillCircle(g.X(15.8f), g.Y(17.8f), 1.2f * g.s, color);
            g.L(15.5f, 4.0f, 20.5f, 4.0f); g.L(20.5f, 4.0f, 20.5f, 9.0f); g.L(20.2f, 4.3f, 14.8f, 9.7f);
            break;
        }
        case Icon::PhoneOutgoing: {
            const float hs[][2] = {{4.2f, 5.8f}, {7.4f, 7.6f}, {8.4f, 10.8f},
                                   {11.6f, 13.8f}, {14.8f, 14.8f}, {15.8f, 17.8f}};
            for (int i = 0; i < 5; i++)
                g.c.line(g.X(hs[i][0]), g.Y(hs[i][1]), g.X(hs[i + 1][0]), g.Y(hs[i + 1][1]),
                         color, 2.2f * g.s);
            g.c.fillCircle(g.X(4.2f), g.Y(5.8f), 1.2f * g.s, color);
            g.c.fillCircle(g.X(15.8f), g.Y(17.8f), 1.2f * g.s, color);
            g.L(14.0f, 9.8f, 20.5f, 3.3f); g.L(20.5f, 3.3f, 20.5f, 8.8f); g.L(20.5f, 3.3f, 15.0f, 3.3f);
            break;
        }
        case Icon::PhoneMissed: {
            const float hs[][2] = {{4.2f, 5.8f}, {7.4f, 7.6f}, {8.4f, 10.8f},
                                   {11.6f, 13.8f}, {14.8f, 14.8f}, {15.8f, 17.8f}};
            for (int i = 0; i < 5; i++)
                g.c.line(g.X(hs[i][0]), g.Y(hs[i][1]), g.X(hs[i + 1][0]), g.Y(hs[i + 1][1]),
                         color, 2.2f * g.s);
            g.c.fillCircle(g.X(4.2f), g.Y(5.8f), 1.2f * g.s, color);
            g.c.fillCircle(g.X(15.8f), g.Y(17.8f), 1.2f * g.s, color);
            g.L(14.7f, 3.8f, 20.5f, 9.6f); g.L(20.5f, 3.8f, 14.7f, 9.6f);
            break;
        }
        case Icon::Message:
            g.RR(2.8f, 4.0f, 18.4f, 13.5f, 2.4f, false);
            g.L(6.0f, 16.7f, 6.0f, 21.0f); g.L(6.0f, 21.0f, 11.0f, 17.0f);
            g.L(7.0f, 8.2f, 17.0f, 8.2f); g.L(7.0f, 12.2f, 14.0f, 12.2f);
            break;
        case Icon::Person:
        case Icon::Account:
            g.CI(12.0f, 8.0f, 3.7f, false);
            g.c.pushClip(Rect(g.X(0), g.Y(12.5f), g.s * 24, g.s * 11.5f));
            g.A(12.0f, 22.5f, 7.4f, 3.1416f, 6.2832f);
            g.c.popClip();
            break;
        case Icon::People:
            g.CI(8.5f, 8.2f, 3.2f, false);
            g.c.pushClip(Rect(g.X(0), g.Y(12.5f), g.s * 18, g.s * 11.5f));
            g.A(8.5f, 22.0f, 6.2f, 3.1416f, 6.2832f); g.c.popClip();
            g.A(17.8f, 10.0f, 3.1f, 4.2f, 6.2832f);
            g.A(18.6f, 22.0f, 4.6f, 3.6f, 6.2832f);
            break;
        case Icon::Settings: {
            for (int i = 0; i < 8; i++) {
                float a = i * 0.7854f;
                c.line(g.X(12.0f + std::cos(a) * 6.0f), g.Y(12.0f + std::sin(a) * 6.0f),
                       g.X(12.0f + std::cos(a) * 9.8f), g.Y(12.0f + std::sin(a) * 9.8f),
                       color, sw * 1.6f);
            }
            c.strokeCircle(g.X(12.0f), g.Y(12.0f), 6.2f * g.s, color, sw * 1.25f);
            c.fillCircle(g.X(12.0f), g.Y(12.0f), 2.5f * g.s, color);
            break;
        }
        case Icon::Clock:
            g.CI(12.0f, 12.0f, 8.8f, false);
            g.L(12.0f, 6.6f, 12.0f, 12.3f); g.L(12.0f, 12.3f, 16.2f, 14.4f);
            break;
        case Icon::Alarm:
            g.CI(12.0f, 12.6f, 7.7f, false);
            g.L(12.0f, 8.0f, 12.0f, 12.8f); g.L(12.0f, 12.8f, 15.4f, 14.6f);
            g.L(4.0f, 4.6f, 6.6f, 2.5f); g.L(20.0f, 4.6f, 17.4f, 2.5f);
            break;
        case Icon::Timer:
        case Icon::Stopwatch:
            g.CI(12.0f, 13.2f, 7.5f, false);
            g.L(12.0f, 13.2f, 12.0f, 8.7f);
            g.R(10.4f, 2.0f, 3.2f, 2.0f); g.L(12.0f, 3.2f, 12.0f, 5.2f);
            break;
        case Icon::Calculator:
            g.RR(5.0f, 2.5f, 14.0f, 19.0f, 1.5f, false);
            g.R(7.2f, 5.0f, 9.6f, 3.5f);
            for (int yy = 0; yy < 3; yy++)
                for (int xx = 0; xx < 3; xx++) g.c.fillCircle(g.X(8.0f + xx * 4.0f), g.Y(12.0f + yy * 3.0f), sw * 0.7f, color);
            break;
        case Icon::Gallery:
            g.RO(3.2f, 5.0f, 17.6f, 14.0f);
            g.T(5.0f, 17.0f, 10.2f, 10.2f, 14.4f, 17.0f);
            g.T(11.0f, 17.0f, 15.4f, 12.0f, 19.6f, 17.0f);
            g.CI(16.2f, 8.6f, 1.5f, true);
            break;
        case Icon::Music:
            g.CI(7.2f, 17.4f, 2.4f, true); g.CI(17.0f, 15.5f, 2.4f, true);
            g.R(8.8f, 5.4f, 1.5f, 12.0f); g.R(18.6f, 3.5f, 1.5f, 12.0f);
            g.L(8.8f, 5.6f, 20.1f, 3.0f);
            break;
        case Icon::Browser:
            g.CI(12.0f, 12.0f, 9.0f, false);
            g.L(3.0f, 12.0f, 21.0f, 12.0f);
            g.A(12.0f, 12.0f, 9.0f, 2.55f, 3.73f); // not an ellipse, but reads as globe
            g.A(12.0f, 12.0f, 9.0f, 5.69f, 6.87f);
            g.A(12.0f, 12.0f, 3.8f, 0.0f, 6.2832f);
            break;
        case Icon::Folder:
            g.RR(3.0f, 6.5f, 18.0f, 13.5f, 1.2f, false);
            g.L(3.4f, 9.0f, 3.4f, 6.5f); g.L(3.4f, 6.5f, 9.2f, 6.5f); g.L(9.2f, 6.5f, 10.6f, 8.0f);
            g.L(10.6f, 8.0f, 21.0f, 8.0f);
            break;
        case Icon::File:
            g.L(6.0f, 2.8f, 13.4f, 2.8f); g.L(13.4f, 2.8f, 18.4f, 7.8f); g.L(18.4f, 7.8f, 18.4f, 21.2f);
            g.L(18.4f, 21.2f, 6.0f, 21.2f); g.L(6.0f, 21.2f, 6.0f, 2.8f);
            g.L(13.2f, 3.0f, 13.2f, 8.0f); g.L(13.2f, 8.0f, 18.2f, 8.0f);
            break;
        case Icon::Image:
            g.RO(3.0f, 4.0f, 18.0f, 16.0f);
            g.CI(8.0f, 9.0f, 2.0f, true);
            g.T(3.5f, 18.0f, 10.0f, 10.0f, 15.0f, 18.0f);
            g.T(11.0f, 18.0f, 16.0f, 13.0f, 20.5f, 18.0f);
            break;
        case Icon::Download:
            g.L(12.0f, 3.0f, 12.0f, 15.0f); g.L(6.5f, 10.0f, 12.0f, 15.5f); g.L(17.5f, 10.0f, 12.0f, 15.5f);
            g.L(4.0f, 20.0f, 20.0f, 20.0f);
            break;
        case Icon::Lock:
            g.RR(5.0f, 10.0f, 14.0f, 11.0f, 1.5f, false);
            g.A(12.0f, 10.2f, 4.3f, 3.1416f, 6.2832f);
            g.c.fillCircle(g.X(12.0f), g.Y(15.7f), sw * 0.9f, color);
            break;
        case Icon::Camera:
            g.RR(3.0f, 7.0f, 18.0f, 13.0f, 1.6f, false);
            g.CI(12.0f, 13.5f, 4.0f, false);
            g.L(8.2f, 7.2f, 9.4f, 4.8f); g.L(9.4f, 4.8f, 14.6f, 4.8f); g.L(14.6f, 4.8f, 15.8f, 7.2f);
            g.c.fillCircle(g.X(17.7f), g.Y(9.6f), sw * 0.65f, color);
            break;
        case Icon::Play: g.T(6.5f, 3.8f, 6.5f, 20.2f, 19.6f, 12.0f); break;
        case Icon::Pause: g.R(5.8f, 4.0f, 3.6f, 16.0f); g.R(14.6f, 4.0f, 3.6f, 16.0f); break;
        case Icon::Next: g.T(5.5f, 4.5f, 5.5f, 19.5f, 15.0f, 12.0f); g.R(16.4f, 4.5f, 2.2f, 15.0f); break;
        case Icon::Prev: g.T(18.5f, 4.5f, 18.5f, 19.5f, 9.0f, 12.0f); g.R(5.4f, 4.5f, 2.2f, 15.0f); break;
        case Icon::Shuffle:
            g.L(3.0f, 7.0f, 7.0f, 7.0f); g.L(7.0f, 7.0f, 17.0f, 17.0f); g.L(17.0f, 17.0f, 21.0f, 17.0f);
            g.L(3.0f, 17.0f, 7.0f, 17.0f); g.L(7.0f, 17.0f, 17.0f, 7.0f); g.L(17.0f, 7.0f, 21.0f, 7.0f);
            g.L(17.0f, 4.4f, 20.8f, 7.0f); g.L(20.8f, 7.0f, 17.0f, 9.6f);
            g.L(17.0f, 14.4f, 20.8f, 17.0f); g.L(20.8f, 17.0f, 17.0f, 19.6f);
            break;
        case Icon::Repeat:
            g.A(12.0f, 12.0f, 7.7f, 1.0f, 4.4f); g.A(12.0f, 12.0f, 7.7f, 4.2f, 7.5f);
            g.L(18.0f, 4.0f, 20.1f, 7.8f); g.L(20.1f, 7.8f, 16.0f, 7.3f);
            g.L(6.0f, 20.0f, 3.9f, 16.2f); g.L(3.9f, 16.2f, 8.0f, 16.7f);
            break;
        case Icon::Speaker:
            g.T(3.0f, 9.0f, 7.0f, 9.0f, 12.0f, 4.0f); g.R(3.0f, 9.0f, 4.0f, 6.0f); g.R(12.0f, 4.0f, 1.5f, 16.0f);
            g.L(14.5f, 8.2f, 15.5f, 10.2f); g.L(15.5f, 10.2f, 15.5f, 13.8f); g.L(15.5f, 13.8f, 14.5f, 15.8f);
            g.A(15.5f, 12.0f, 5.0f, 5.3f, 7.2f);
            break;
        case Icon::Mute:
            g.T(3.0f, 9.0f, 7.0f, 9.0f, 12.0f, 4.0f); g.R(3.0f, 9.0f, 4.0f, 6.0f); g.R(12.0f, 4.0f, 1.5f, 16.0f);
            g.L(14.5f, 9.0f, 20.5f, 15.0f); g.L(20.5f, 9.0f, 14.5f, 15.0f);
            break;
        case Icon::Speakerphone:
            g.T(3.0f, 9.0f, 7.0f, 9.0f, 12.0f, 4.0f); g.R(3.0f, 9.0f, 4.0f, 6.0f); g.R(12.0f, 4.0f, 1.5f, 16.0f);
            g.L(14.8f, 7.0f, 17.5f, 4.3f); g.L(15.8f, 12.0f, 20.0f, 12.0f); g.L(14.8f, 17.0f, 17.5f, 19.7f);
            break;
        case Icon::Mic:
            g.RR(9.0f, 3.0f, 6.0f, 11.0f, 3.0f, false);
            g.A(12.0f, 13.2f, 6.0f, 0.0f, 3.1416f);
            g.L(12.0f, 19.2f, 12.0f, 21.5f); g.L(8.0f, 21.5f, 16.0f, 21.5f);
            break;
        case Icon::Keypad:
            for (int y = 0; y < 3; y++)
                for (int x = 0; x < 3; x++) g.c.fillCircle(g.X(6.0f + x * 6.0f), g.Y(8.0f + y * 5.5f), sw * 0.9f, color);
            break;
        case Icon::Wifi:
            g.A(12.0f, 17.0f, 9.5f, 3.55f, 5.87f); g.A(12.0f, 17.0f, 6.0f, 3.55f, 5.87f);
            g.A(12.0f, 17.0f, 2.6f, 3.55f, 5.87f); g.c.fillCircle(g.X(12.0f), g.Y(18.6f), sw * 0.95f, color);
            break;
        case Icon::Signal:
            g.R(3.0f, 16.0f, 3.0f, 5.0f); g.R(8.0f, 12.0f, 3.0f, 9.0f); g.R(13.0f, 8.0f, 3.0f, 13.0f); g.R(18.0f, 4.0f, 3.0f, 17.0f);
            break;
        case Icon::Battery:
            g.RO(3.0f, 7.0f, 16.0f, 10.0f); g.R(19.0f, 10.0f, 2.0f, 4.0f); g.R(5.0f, 9.0f, 9.0f, 6.0f);
            break;
        case Icon::Data:
            g.R(4.0f, 13.0f, 4.0f, 7.0f); g.R(10.0f, 9.0f, 4.0f, 11.0f); g.R(16.0f, 5.0f, 4.0f, 15.0f);
            break;
        case Icon::Airplane:
            g.L(12.0f, 3.0f, 12.0f, 21.0f);
            g.T(12.0f, 11.5f, 2.8f, 13.8f, 12.0f, 15.8f);
            g.T(12.0f, 11.5f, 21.2f, 13.8f, 12.0f, 15.8f);
            g.T(12.0f, 18.6f, 8.8f, 21.5f, 12.0f, 20.6f);
            g.T(12.0f, 18.6f, 15.2f, 21.5f, 12.0f, 20.6f);
            break;
        case Icon::Bluetooth:
            g.L(8.0f, 6.5f, 16.0f, 17.4f); g.L(16.0f, 6.6f, 8.0f, 17.5f);
            g.L(12.0f, 3.0f, 12.0f, 21.0f); g.L(8.0f, 6.5f, 12.0f, 3.0f); g.L(16.0f, 6.6f, 12.0f, 3.0f);
            g.L(8.0f, 17.5f, 12.0f, 21.0f); g.L(16.0f, 17.4f, 12.0f, 21.0f);
            break;
        case Icon::Volume:
            g.T(3.0f, 9.0f, 7.0f, 9.0f, 12.0f, 4.0f); g.R(3.0f, 9.0f, 4.0f, 6.0f); g.R(12.0f, 4.0f, 1.5f, 16.0f);
            g.A(15.0f, 12.0f, 5.0f, 5.3f, 7.2f); g.A(15.0f, 12.0f, 8.0f, 5.3f, 7.2f);
            break;
        case Icon::Brightness:
            g.CI(12.0f, 12.0f, 4.5f, false);
            for (int i = 0; i < 8; i++) {
                float a = i * 0.7854f;
                g.L(12.0f + std::cos(a) * 7.0f, 12.0f + std::sin(a) * 7.0f,
                    12.0f + std::cos(a) * 9.6f, 12.0f + std::sin(a) * 9.6f);
            }
            break;
        case Icon::Storage:
            g.A(12.0f, 5.8f, 8.0f, 3.1416f, 6.2832f);
            g.L(4.0f, 5.8f, 4.0f, 18.2f); g.L(20.0f, 5.8f, 20.0f, 18.2f);
            g.A(12.0f, 18.2f, 8.0f, 0.0f, 3.1416f);
            g.A(12.0f, 10.0f, 8.0f, 0.0f, 3.1416f);
            g.A(12.0f, 14.3f, 8.0f, 0.0f, 3.1416f);
            break;
        case Icon::Apps:
            for (int y = 0; y < 3; y++)
                for (int x = 0; x < 3; x++)
                    g.c.fillRoundRect(Rect(g.X(4.6f + x * 5.6f), g.Y(4.6f + y * 5.6f), g.s * 3.4f, g.s * 3.4f),
                                      g.s * 0.5f, color);
            break;
        case Icon::Warning:
            g.L(12.0f, 3.2f, 22.2f, 21.0f); g.L(22.2f, 21.0f, 1.8f, 21.0f); g.L(1.8f, 21.0f, 12.0f, 3.2f);
            g.L(12.0f, 9.5f, 12.0f, 15.0f); g.c.fillCircle(g.X(12.0f), g.Y(18.2f), sw * 0.9f, color);
            break;
        case Icon::Star: {
            float pts[10][2];
            for (int i = 0; i < 10; i++) {
                float a = -1.5708f + i * 0.62832f;
                float r = (i & 1) ? 4.1f : 9.4f;
                pts[i][0] = 12.0f + std::cos(a) * r;
                pts[i][1] = 12.0f + std::sin(a) * r;
            }
            for (int i = 0; i < 10; i++) {
                int j = (i + 1) % 10;
                g.T(12.0f, 12.0f, pts[i][0], pts[i][1], pts[j][0], pts[j][1]);
            }
            break;
        }
        case Icon::Location:
            g.A(12.0f, 11.0f, 7.0f, 3.6f, 5.85f);
            g.L(5.4f, 8.6f, 12.0f, 21.0f); g.L(18.6f, 8.6f, 12.0f, 21.0f);
            g.CI(12.0f, 11.0f, 2.7f, false);
            break;
        case Icon::Shield:
            g.L(12.0f, 2.5f, 20.0f, 6.0f); g.L(20.0f, 6.0f, 19.0f, 15.5f); g.L(19.0f, 15.5f, 12.0f, 21.5f);
            g.L(12.0f, 21.5f, 5.0f, 15.5f); g.L(5.0f, 15.5f, 4.0f, 6.0f); g.L(4.0f, 6.0f, 12.0f, 2.5f);
            g.L(8.5f, 12.0f, 11.0f, 14.5f); g.L(11.0f, 14.5f, 16.0f, 8.5f);
            break;
        case Icon::Globe:
        case Icon::Language:
            g.CI(12.0f, 12.0f, 9.0f, false);
            g.L(3.0f, 12.0f, 21.0f, 12.0f);
            g.A(12.0f, 12.0f, 9.0f, 2.55f, 3.73f); g.A(12.0f, 12.0f, 9.0f, 5.69f, 6.87f);
            g.A(12.0f, 12.0f, 4.0f, 0.0f, 6.2832f);
            break;
        case Icon::Backup:
            g.A(12.0f, 13.0f, 8.0f, 0.8f, 5.5f); g.L(4.2f, 8.0f, 3.8f, 13.2f); g.L(3.8f, 13.2f, 9.0f, 12.7f);
            g.L(9.0f, 8.0f, 15.0f, 8.0f); g.A(12.0f, 13.0f, 5.0f, 3.1416f, 6.2832f);
            break;
        case Icon::About:
            g.CI(12.0f, 12.0f, 9.0f, false); g.L(12.0f, 10.5f, 12.0f, 17.0f); g.c.fillCircle(g.X(12.0f), g.Y(7.5f), sw * 0.9f, color);
            break;
        case Icon::Power:
            g.A(12.0f, 13.0f, 7.7f, 0.7f, 5.58f); g.L(12.0f, 2.5f, 12.0f, 10.5f);
            break;
        case Icon::Reboot:
            g.A(12.0f, 12.0f, 8.2f, 0.8f, 5.1f); g.L(17.8f, 4.0f, 19.3f, 9.1f); g.L(19.3f, 9.1f, 14.2f, 7.8f);
            break;
        case Icon::History:
            g.A(12.0f, 12.0f, 8.7f, 0.8f, 5.5f); g.L(4.0f, 4.8f, 4.4f, 10.2f); g.L(4.4f, 10.2f, 9.6f, 9.4f);
            g.L(12.0f, 7.4f, 12.0f, 12.4f); g.L(12.0f, 12.4f, 15.4f, 14.2f);
            break;
        case Icon::Send:
            g.L(3.0f, 20.5f, 21.0f, 12.0f); g.L(21.0f, 12.0f, 3.0f, 3.5f); g.L(3.0f, 3.5f, 7.0f, 12.0f); g.L(7.0f, 12.0f, 3.0f, 20.5f);
            break;
        case Icon::Attach:
            g.A(9.0f, 9.0f, 4.0f, 0.0f, 6.2832f);
            g.L(9.0f, 3.5f, 9.0f, 16.5f); g.L(9.0f, 16.5f, 7.0f, 18.5f); g.L(7.0f, 18.5f, 3.5f, 15.0f);
            g.L(14.0f, 6.0f, 14.0f, 17.0f); g.A(10.5f, 17.0f, 3.5f, 0.0f, 3.1416f);
            break;
        case Icon::Grid:
            for (int y = 0; y < 2; y++) for (int x = 0; x < 2; x++) g.RO(3.5f + x * 9.0f, 3.5f + y * 9.0f, 7.0f, 7.0f);
            break;
        case Icon::List:
            for (int i = 0; i < 3; i++) { g.c.fillCircle(g.X(4.5f), g.Y(6.0f + i * 6.0f), sw, color); g.L(8.0f, 6.0f + i * 6.0f, 20.5f, 6.0f + i * 6.0f); }
            break;
        case Icon::Sort:
            g.L(4.0f, 6.5f, 15.0f, 6.5f); g.L(4.0f, 12.0f, 11.0f, 12.0f); g.L(4.0f, 17.5f, 7.0f, 17.5f);
            break;
        case Icon::Favorite:
        case Icon::Heart:
            g.A(8.2f, 9.0f, 4.2f, 3.1416f, 6.2832f); g.A(15.8f, 9.0f, 4.2f, 3.1416f, 6.2832f);
            g.L(4.2f, 9.5f, 12.0f, 20.5f); g.L(19.8f, 9.5f, 12.0f, 20.5f);
            break;
        case Icon::FlowLogo: drawFlowLogo(c, box, color, color); break;
        default:
            g.CI(12.0f, 12.0f, 8.5f, false); g.L(12.0f, 10.5f, 12.0f, 17.0f);
            break;
    }
}

void setIconAssetDirectory(const std::string& dir) {
    gIconAssetDir = dir;
    gIconAssetCache.clear();
}

bool drawImageAsset(Canvas& c, const std::string& name, const Rect& box, bool smooth) {
    const Image* im = cachedIconAsset(name);
    if (!im) return false;
    c.blitScaled(im->pixels.data(), im->width, im->height, box, smooth);
    return true;
}

bool drawImageAssetTinted(Canvas& c, const std::string& name, const Rect& box, Color tint,
                          bool smooth) {
    const Image* im = cachedIconAsset(name);
    if (!im) return false;
    c.blitScaledTinted(im->pixels.data(), im->width, im->height, box, tint, smooth);
    return true;
}

bool drawNinePatchAsset(Canvas& c, const std::string& name, const Rect& box) {
    // AOSP xhdpi *.9.png: one-pixel marker border; black pixels along the top
    // and left edges delimit the stretchable region of the content area.
    const Image* im = cachedIconAsset(name);
    if (!im || im->width < 5 || im->height < 5) return false;
    const int w = im->width, h = im->height;
    auto opaqueAt = [&](int x, int y) { return (im->pixels[(size_t)y * w + x] >> 24) != 0; };
    int sx0 = -1, sx1 = -1, sy0 = -1, sy1 = -1;
    for (int x = 1; x < w - 1; x++)
        if (opaqueAt(x, 0)) { if (sx0 < 0) sx0 = x; sx1 = x + 1; }
    for (int y = 1; y < h - 1; y++)
        if (opaqueAt(0, y)) { if (sy0 < 0) sy0 = y; sy1 = y + 1; }
    if (sx0 < 0) { sx0 = 1; sx1 = w - 1; }
    if (sy0 < 0) { sy0 = 1; sy1 = h - 1; }
    const int cw = w - 2, ch = h - 2;
    // Destination corner sizes equal the source corner sizes (density 1:1).
    float left = (float)(sx0 - 1), right = (float)((w - 1) - sx1);
    float top = (float)(sy0 - 1), bottom = (float)((h - 1) - sy1);
    if (left + right > box.w) { float k = box.w / std::max(1.f, left + right); left *= k; right *= k; }
    if (top + bottom > box.h) { float k = box.h / std::max(1.f, top + bottom); top *= k; bottom *= k; }
    const int dx[4] = {0, (int)std::lround(left), (int)std::lround(box.w - right), (int)std::lround(box.w)};
    const int dy[4] = {0, (int)std::lround(top), (int)std::lround(box.h - bottom), (int)std::lround(box.h)};
    const int sxs[4] = {1, sx0, sx1, w - 1};
    const int sys[4] = {1, sy0, sy1, h - 1};
    (void)cw; (void)ch;
    for (int j = 0; j < 3; j++) {
        for (int i = 0; i < 3; i++) {
            int pw = sxs[i + 1] - sxs[i], ph = sys[j + 1] - sys[j];
            int dw = dx[i + 1] - dx[i], dh = dy[j + 1] - dy[j];
            if (pw <= 0 || ph <= 0 || dw <= 0 || dh <= 0) continue;
            std::vector<uint32_t> patch((size_t)pw * ph);
            for (int y = 0; y < ph; y++)
                std::memcpy(&patch[(size_t)y * pw], &im->pixels[(size_t)(sys[j] + y) * w + sxs[i]],
                            (size_t)pw * sizeof(uint32_t));
            Rect dst(box.x + dx[i], box.y + dy[j], (float)dw, (float)dh);
            c.blitScaled(patch.data(), pw, ph, dst, false);
        }
    }
    return true;
}

void drawAppIcon(Canvas& c, const std::string& appId, const Rect& box) {
    // Use the bundled AOSP Android 4.0.4 launcher drawable when available
    // (phone, messaging, contacts, browser, calculator, clock, gallery, music,
    // settings, camera); custom flowOS-only apps fall through to vector art.
    if (drawImageAsset(c, appId, box)) return;
    G g(c, box, Color::hex(0xffffff), std::max(1.4f, box.w * 0.025f));
    if (appId == "phone") {
        appTile(g, Color::hex(0x7dc242), Color::hex(0x3f8f19));
        g.c.pushClip(g.r);
        handset(g, false);
        g.c.popClip();
    } else if (appId == "messaging") {
        appTile(g, Color::hex(0x4ec3ed), Color::hex(0x1773a6));
        bubble(g);
    } else if (appId == "contacts") {
        appTile(g, Color::hex(0x5bc7e8), Color::hex(0x276c9d));
        g.CI(9.0f, 9.0f, 3.2f);
        g.c.pushClip(Rect(g.X(2), g.Y(11), g.s * 15, g.s * 10));
        g.CI(9.0f, 21.0f, 6.2f);
        g.c.popClip();
        g.c.pushClip(Rect(g.X(14), g.Y(7), g.s * 9, g.s * 13));
        g.CI(17.0f, 10.5f, 2.6f);
        g.CI(17.8f, 20.5f, 5.0f);
        g.c.popClip();
    } else if (appId == "settings") {
        appTile(g, Color::hex(0x6b7075), Color::hex(0x30343a));
        for (int i = 0; i < 8; i++) {
            float a = i * 0.7854f;
            c.line(g.X(12.0f + std::cos(a) * 5.8f), g.Y(12.0f + std::sin(a) * 5.8f),
                   g.X(12.0f + std::cos(a) * 9.6f), g.Y(12.0f + std::sin(a) * 9.6f),
                   Color::hex(0xe8ecef), g.s * 1.5f);
        }
        c.strokeCircle(g.X(12.0f), g.Y(12.0f), 6.0f * g.s, Color::hex(0xe8ecef), g.s * 1.1f);
        c.fillCircle(g.X(12.0f), g.Y(12.0f), 2.2f * g.s, Color::hex(0x30343a));
        c.strokeCircle(g.X(12.0f), g.Y(12.0f), 2.2f * g.s, Color::hex(0xe8ecef), g.s * 0.5f);
    } else if (appId == "clock") {
        appTile(g, Color::hex(0xe9f3f8), Color::hex(0x91bdd6));
        g.CI(12.0f, 12.0f, 8.6f);
        g.c.strokeCircle(g.X(12.0f), g.Y(12.0f), 8.7f * g.s, Color::hex(0x224d6b), g.s * 0.6f);
        for (int i = 0; i < 12; i++) {
            float a = i * 0.5236f;
            g.c.line(g.X(12 + std::sin(a) * 7.3f), g.Y(12 - std::cos(a) * 7.3f),
                     g.X(12 + std::sin(a) * 8.1f), g.Y(12 - std::cos(a) * 8.1f),
                     Color::hex(0x224d6b), g.s * 0.35f);
        }
        g.c.line(g.X(12), g.Y(12), g.X(12), g.Y(7.4f), Color::hex(0x102c3d), g.s * 0.9f);
        g.c.line(g.X(12), g.Y(12), g.X(15.8f), g.Y(13.7f), Color::hex(0x102c3d), g.s * 0.7f);
        g.c.fillCircle(g.X(12), g.Y(12), g.s * 0.8f, Color::hex(0x33b5e5));
    } else if (appId == "calculator") {
        appTile(g, Color::hex(0x414141), Color::hex(0x171717));
        g.RR(4.5f, 3.0f, 15.0f, 18.0f, 1.2f, false);
        g.R(6.5f, 5.2f, 11.0f, 3.4f);
        Color keys[3] = {Color::hex(0xf0f0f0), Color::hex(0x33b5e5), Color::hex(0xf0a030)};
        for (int y = 0; y < 4; y++)
            for (int x = 0; x < 3; x++)
                g.c.fillRoundRect(Rect(g.X(6.4f + x * 3.8f), g.Y(10.2f + y * 2.8f), g.s * 2.7f, g.s * 1.9f),
                                  g.s * 0.3f, keys[(x + (y == 3)) % 3]);
    } else if (appId == "gallery") {
        appTile(g, Color::hex(0xe4e4e4), Color::hex(0x9a9a9a));
        g.c.gradientV(Rect(g.X(4.0f), g.Y(5.0f), g.s * 16.0f, g.s * 14.0f), Color::hex(0x74d2ef), Color::hex(0xe7f6fb));
        g.c.fillRect(Rect(g.X(4.0f), g.Y(16.0f), g.s * 16.0f, g.s * 3.0f), Color::hex(0x8dbf58));
        g.T(4.0f, 19.0f, 9.0f, 10.5f, 14.0f, 19.0f);
        g.T(10.0f, 19.0f, 15.0f, 12.5f, 20.0f, 19.0f);
        g.c.fillCircle(g.X(16.8f), g.Y(8.8f), g.s * 1.5f, Color::hex(0xffe066));
        g.c.strokeRect(Rect(g.X(4.0f), g.Y(5.0f), g.s * 16.0f, g.s * 14.0f), Color::hex(0x333333), g.s * 0.8f);
    } else if (appId == "music") {
        appTile(g, Color::hex(0x5b5b5b), Color::hex(0x202020));
        g.c.fillCircle(g.X(12.0f), g.Y(11.3f), g.s * 6.7f, Color::hex(0xf4a623));
        g.c.fillCircle(g.X(12.0f), g.Y(11.3f), g.s * 5.3f, Color::hex(0x2c2c2c));
        g.c.line(g.X(9.5f), g.Y(14.8f), g.X(9.5f), g.Y(8.6f), Color::hex(0xf7f7f7), g.s * 0.8f);
        g.c.line(g.X(9.5f), g.Y(8.6f), g.X(15.4f), g.Y(7.4f), Color::hex(0xf7f7f7), g.s * 0.8f);
        g.c.fillCircle(g.X(8.3f), g.Y(15.3f), g.s * 1.6f, Color::hex(0xf7f7f7));
        g.c.fillCircle(g.X(14.2f), g.Y(14.1f), g.s * 1.6f, Color::hex(0xf7f7f7));
    } else if (appId == "browser") {
        appTile(g, Color::hex(0x787878), Color::hex(0x262626));
        g.c.fillCircle(g.X(12.0f), g.Y(12.0f), g.s * 7.4f, Color::hex(0x1a83c9));
        g.c.fillCircle(g.X(12.0f), g.Y(12.0f), g.s * 6.1f, Color::hex(0x3eb4ee));
        g.c.line(g.X(5.9f), g.Y(12.0f), g.X(18.1f), g.Y(12.0f), Color::hex(0x0d4d7a), g.s * 0.45f);
        g.c.line(g.X(9.2f), g.Y(6.2f), g.X(9.2f), g.Y(17.8f), Color::hex(0x0d4d7a), g.s * 0.4f);
        g.c.line(g.X(14.8f), g.Y(6.2f), g.X(14.8f), g.Y(17.8f), Color::hex(0x0d4d7a), g.s * 0.4f);
        g.c.line(g.X(5.9f), g.Y(9.0f), g.X(18.1f), g.Y(9.0f), Color::hex(0x0d4d7a), g.s * 0.35f);
        g.c.line(g.X(5.9f), g.Y(15.0f), g.X(18.1f), g.Y(15.0f), Color::hex(0x0d4d7a), g.s * 0.35f);
        g.c.strokeCircle(g.X(12.0f), g.Y(12.0f), g.s * 6.1f, Color::hex(0x0d4d7a), g.s * 0.4f);
    } else if (appId == "files") {
        appTile(g, Color::hex(0x2f3740), Color::hex(0x11151a));
        g.c.fillRoundRect(Rect(g.X(4.0f), g.Y(7.5f), g.s * 16.0f, g.s * 11.0f), g.s * 1.0f, Color::hex(0xf2b632));
        g.c.fillRect(Rect(g.X(4.0f), g.Y(6.0f), g.s * 7.0f, g.s * 3.0f), Color::hex(0xffd158));
        g.c.strokeRect(Rect(g.X(4.0f), g.Y(7.5f), g.s * 16.0f, g.s * 11.0f), Color::hex(0xb98114), g.s * 0.45f);
    } else if (appId == "apk" || appId == "installer") {
        appTile(g, Color::hex(0x5fa832), Color::hex(0x2d6514));
        g.c.fillRoundRect(Rect(g.X(5.0f), g.Y(8.0f), g.s * 14.0f, g.s * 10.0f), g.s * 1.3f, Color::hex(0xd7f3c0));
        g.L(8.5f, 8.1f, 7.2f, 4.6f); g.L(15.5f, 8.1f, 16.8f, 4.6f);
        g.c.fillCircle(g.X(9.4f), g.Y(11.6f), g.s * 0.8f, Color::hex(0x295c13));
        g.c.fillCircle(g.X(14.6f), g.Y(11.6f), g.s * 0.8f, Color::hex(0x295c13));
        g.L(8.5f, 18.0f, 10.8f, 15.7f); g.L(15.5f, 18.0f, 13.2f, 15.7f);
        g.L(12.0f, 12.0f, 12.0f, 16.8f); g.L(9.8f, 14.6f, 12.0f, 16.9f); g.L(14.2f, 14.6f, 12.0f, 16.9f);
    } else if (appId == "about" || appId == "flowos") {
        appTile(g, Color::hex(0x123a52), Color::hex(0x04101b));
        logoCloud(g, Color::hex(0xf5fbff), Color::hex(0x33b5e5));
    } else if (appId == "camera") {
        appTile(g, Color::hex(0x4a4a4a), Color::hex(0x181818));
        g.c.fillRoundRect(Rect(g.X(4.0f), g.Y(7.0f), g.s * 16.0f, g.s * 12.0f), g.s * 1.4f, Color::hex(0x9da4a8));
        g.CI(12.0f, 13.0f, 4.2f, false); g.CI(12.0f, 13.0f, 2.7f, true);
        g.R(7.3f, 7.1f, 3.3f, 1.8f);
    } else {
        appTile(g, Color::hex(0x3a3a3a), Color::hex(0x1a1a1a));
        drawIcon(c, Icon::Apps, box.inset(box.w * 0.22f), Color::hex(0x33b5e5));
    }
}

const char* iconName(Icon icon) {
    switch (icon) {
        case Icon::Back: return "back"; case Icon::Home: return "home"; case Icon::Recents: return "recents";
        case Icon::Search: return "search"; case Icon::Menu: return "menu"; default: return "icon";
    }
}

}  // namespace holo
