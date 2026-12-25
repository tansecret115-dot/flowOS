#include "shell.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <cctype>
#include <string>

#include "app.h"
#include "flowos/store.h"
#include "launcher.h"

using namespace holo;

namespace flowos {
namespace {
Color withA(Color c, uint8_t a) { return c.withAlpha(a); }
const char* initialsFor(const std::string& name, char* buf, size_t n) {
    buf[0] = '?'; buf[1] = 0;
    size_t i = 0;
    while (i < name.size() && name[i] == ' ') i++;
    if (i < name.size()) buf[0] = (char)toupper((unsigned char)name[i]);
    return buf;
}
std::string durationText(int sec) {
    char b[32];
    std::snprintf(b, sizeof(b), "%02d:%02d", sec / 60, sec % 60);
    return b;
}

// AOSP SystemUI navigation glyphs. Geometry is traced from the 160x96 px
// xhdpi assets ic_sysbar_back/home/recent in Android 4.0.4 SystemUI.
void drawNavBack(Canvas& c, const Rect& b, Color col, float stroke) {
    const float sx = b.w / 160.f, sy = b.h / 96.f;
    auto X = [&](float v) { return b.x + v * sx; };
    auto Y = [&](float v) { return b.y + v * sy; };
    const float w = (stroke > 0 ? stroke : 4.5f) * sx;
    c.line(X(60), Y(33.5f), X(45.0f), Y(46.0f), col, w);
    c.line(X(45.0f), Y(46.0f), X(60), Y(65.5f), col, w);
    c.line(X(45.0f), Y(46.0f), X(105.0f), Y(46.0f), col, w);
    c.arc(X(105.0f), Y(55.5f), 9.5f * sy, -1.5708f, 1.5708f, col, w);
    c.line(X(105.0f), Y(65.5f), X(80.0f), Y(65.5f), col, w);
}

// AOSP ic_sysbar_home: closed pentagon house outline, no door, no eaves.
void drawNavHome(Canvas& c, const Rect& b, Color col, float stroke) {
    const float sx = b.w / 160.f, sy = b.h / 96.f;
    auto X = [&](float v) { return b.x + v * sx; };
    auto Y = [&](float v) { return b.y + v * sy; };
    const float w = (stroke > 0 ? stroke : 4.5f) * sx;
    const float p[5][2] = {{46.0f, 65.5f}, {46.0f, 45.0f}, {80.0f, 29.0f},
                           {114.0f, 45.0f}, {114.0f, 65.5f}};
    for (int i = 0; i < 5; i++) {
        int j = (i + 1) % 5;
        c.line(X(p[i][0]), Y(p[i][1]), X(p[j][0]), Y(p[j][1]), col, w);
    }
}

// AOSP ic_sysbar_recent: open back sheet (top + right edge) behind a complete
// front sheet outline.
void drawNavRecents(Canvas& c, const Rect& b, Color col, float stroke) {
    const float sx = b.w / 160.f, sy = b.h / 96.f;
    auto X = [&](float v) { return b.x + v * sx; };
    auto Y = [&](float v) { return b.y + v * sy; };
    const float t = 4.0f * std::min(sx, sy);
    c.fillRect(Rect(X(64), Y(34), 52 * sx, t), col);          // back top
    c.fillRect(Rect(X(112), Y(34), t, 24 * sy), col);         // back right
    c.fillRect(Rect(X(48), Y(44), 56 * sx, t), col);          // front top
    c.fillRect(Rect(X(48), Y(64), 56 * sx, t), col);          // front bottom
    c.fillRect(Rect(X(48), Y(44), t, 24 * sy), col);          // front left
    c.fillRect(Rect(X(100), Y(44), t, 24 * sy), col);         // front right
}

// AOSP ic_notify_quicksettings: three slider lines with rounded knobs.
void drawQuickSettingsIcon(Canvas& c, const Rect& b, Color col, float stroke) {
    const float s = b.w / 24.f;
    auto X = [&](float v) { return b.x + v * s; };
    auto Y = [&](float v) { return b.y + v * s; };
    const float ys[3] = {6.0f, 12.0f, 18.0f};
    const float knobs[3] = {8.8f, 16.0f, 10.6f};
    for (int i = 0; i < 3; i++) {
        c.line(X(3.0f), Y(ys[i]), X(21.0f), Y(ys[i]), col, stroke);
        c.fillRoundRect(Rect(X(knobs[i]) - 2.4f * s, Y(ys[i]) - 5.4f * s, 4.8f * s, 10.8f * s),
                        2.2f * s, col);
    }
}

void drawSignalWedge(Canvas& c, const Rect& b, int bars, bool registered, bool dataActive,
                     bool airplane) {
    Color active = (registered && !airplane && dataActive) ? Color::hex(0x2789af)
                                                           : Color::hex(0x999999);
    Color inactive = Color::hex(0x404040);
    const float gap = 3.0f;
    const float bw = (b.w - gap * 3.0f) / 4.0f;
    const float bottom = b.bottom() - 2.0f;
    for (int i = 0; i < 4; i++) {
        float x0 = b.x + i * (bw + gap);
        float x1 = x0 + bw;
        auto top = [&](float x) {
            return bottom - 6.0f - (x - b.x) / std::max(1.f, b.w) * (b.h - 10.0f);
        };
        bool on = registered && !airplane && i < std::clamp(bars, 0, 4);
        Color col = on ? active : inactive;
        c.fillTriangle(x0, bottom, x1, bottom, x1, top(x1), col);
        c.fillTriangle(x0, bottom, x1, top(x1), x0, top(x0), col);
    }
}
}  // namespace

void Shell::drawBoot() {
    // AOSP Android 4.0.4 generic boot-animation technique
    // (BootAnimation::android()): black screen with the android-logo-shine.png
    // texture sliding left to right under the flowOS wordmark mask. The
    // semi-transparent mask glyphs pick up the shine as it passes, turning the
    // gray flowOS wordmark white.
    canvas_.clear(Color::hex(0x000000));
    if (bootMask_.ok() && bootShine_.ok()) {
        const float scale = 2.0f;  // 256x64 asset on the 720x1280 xhdpi canvas
        const float lw = bootMask_.width * scale;
        const float lh = bootMask_.height * scale;
        const float xc = std::floor((720.f - lw) * 0.5f);
        const float yc = std::floor((1280.f - lh) * 0.5f);
        // AOSP: frames = time / 16667us; t = 4 * frames / shineWidth;
        // offset = (1 - frac(t)) * shineWidth; shine drawn at x and x + width.
        double frames = (double)(nowMs_ - startMs_) / 16.667;
        double t = 4.0 * frames / (double)bootShine_.width;
        double frac = t - std::floor(t);
        double offset = (1.0 - frac) * (double)bootShine_.width;
        float sw = bootShine_.width * scale;
        float sx = xc - (float)(offset * scale);
        canvas_.pushClip(Rect(xc, yc, lw, lh));
        canvas_.blitScaled(bootShine_.pixels.data(), bootShine_.width, bootShine_.height,
                           Rect(sx, yc, sw, lh), true);
        canvas_.blitScaled(bootShine_.pixels.data(), bootShine_.width, bootShine_.height,
                           Rect(sx + sw, yc, sw, lh), true);
        canvas_.popClip();
        canvas_.blitScaled(bootMask_.pixels.data(), bootMask_.width, bootMask_.height,
                           Rect(xc, yc, lw, lh), true);
    } else {
        // Fallback if boot assets are missing: black + centered flowOS text.
        fonts_.medium(88)->drawCenter(canvas_, "flowOS", Rect(0, 590, 720, 100),
                                      Color::hex(0xa8a8a8));
    }
}

void Shell::drawLockScreen(UI& ui) {
    if (!wallpaper_.ok()) canvas_.clear(Color::hex(0x061018));
    else canvas_.blitScaled(wallpaper_.pixels.data(), wallpaper_.width, wallpaper_.height, Rect(0, 0, 720, 1280));
    canvas_.gradientV(Rect(0, 0, 720, 620), Color(0, 0, 0, 150), Color(0, 0, 0, 0));
    canvas_.gradientV(Rect(0, 760, 720, 520), Color(0, 0, 0, 0), Color(0, 0, 0, 190));

    // AOSP keyguard_screen_tab_unlock.xml: DigitalClock and status lines are
    // right-aligned with a 42dp (84px) margin; clock size is 80dp = 160px.
    const float rightEdge = 636.f;
    time_t tv = (time_t)(epochMs_ / 1000);
    struct tm tm {};
    localtime_r(&tv, &tm);
    std::string clock = ui.clockText(false);
    fonts_.light(152)->drawRightCenter(canvas_, clock, rightEdge, Rect(0, 76, 720, 164),
                                       Color::hex(0xf7f7f7));
    fonts_.regular(28)->drawRightCenter(canvas_, ui.dateText(), rightEdge,
                                        Rect(0, 250, 720, 38), Color::hex(0xd5dde1));
    fonts_.regular(28)->drawRightCenter(canvas_, sys_.settings.get("owner_name", "flowOS User"),
                                        rightEdge, Rect(0, 290, 720, 38), Color(0x9a, 0x9a, 0x9a));
    if (auto* next = sys_.alarms.nextAlarm(epochMs_ / 1000)) {
        char b[40];
        std::snprintf(b, sizeof(b), "%d:%02d %s", next->hour % 12 == 0 ? 12 : next->hour % 12,
                      next->minute, next->hour < 12 ? "AM" : "PM");
        Font* af = fonts_.regular(28);
        float tw = af->measure(b);
        drawIcon(canvas_, Icon::Alarm, Rect(rightEdge - tw - 44, 340, 30, 30),
                 Color(215, 221, 225, 190), 2);
        af->drawRightCenter(canvas_, b, rightEdge, Rect(0, 332, 720, 38),
                            Color(215, 221, 225, 200));
    }

    const auto& net = sys_.network.state();
    std::string carrier = net.operatorName.empty() ? "flow Wireless LTE" : net.operatorName;
    if (net.airplane) carrier += " · Airplane mode";
    fonts_.regular(26)->drawCenter(canvas_, carrier, Rect(0, 1222, 720, 34),
                                   Color(190, 190, 190, 220));

    // AOSP MultiWaveView lock ring: view height 302dp, verticalOffset 60dp,
    // target placement radius 135dp, hit radius 60dp, outer ring 2dp #1affffff.
    const float cx = 360.f, cy = 1098.f;
    const float outerR = 270.f;
    const float hitR = 120.f;
    canvas_.strokeCircle(cx, cy, outerR, Color(255, 255, 255, 26), 4.0f);

    auto dist = [](float x1, float y1, float x2, float y2) {
        return std::hypot(x1 - x2, y1 - y2);
    };
    if (ui.pointer.pressed && !lockDragging_ &&
        dist(ui.pointer.x, ui.pointer.y, cx, cy) <= 125.f) {
        lockDragging_ = true;
        lockDragX_ = lockDragY_ = 0.f;
        lockActiveTarget_ = 0;
    }
    if (lockDragging_ && ui.pointer.down) {
        float dx = ui.pointer.x - cx, dy = ui.pointer.y - cy;
        float r = std::hypot(dx, dy);
        if (r > outerR) { dx *= outerR / r; dy *= outerR / r; }
        const float px = cx + dx, py = cy + dy;
        int active = 0;
        const float du = dist(px, py, cx + outerR, cy);  // unlock (right)
        const float dc = dist(px, py, cx - outerR, cy);  // camera (left)
        if (du <= hitR && du <= dc) active = 1;
        else if (dc <= hitR) active = 2;
        lockActiveTarget_ = active;
        if (active) {
            lockDragX_ = (active == 1 ? outerR : -outerR);
            lockDragY_ = 0.f;
        } else {
            lockDragX_ = dx;
            lockDragY_ = dy;
        }
    }
    if (lockDragging_ && ui.pointer.released) {
        const int active = lockActiveTarget_;
        lockDragging_ = false;
        lockDragX_ = lockDragY_ = 0.f;
        lockActiveTarget_ = 0;
        if (active == 1) { unlock(); return; }
        if (active == 2) { unlock(); launchApp("gallery"); return; }
    }

    // AOSP lockscreen_targets_with_camera: camera on the left, unlock on right.
    // Draw the actual 216x216 px xhdpi lock drawables (108dp asset box) so the
    // normal glyphs and glowing activated discs match Android 4.0.4 exactly.
    auto drawTarget = [&](float tx, bool camera) {
        const int id = camera ? 2 : 1;
        const bool active = lockDragging_ && lockActiveTarget_ == id;
        const char* asset = camera
            ? (active ? "lock/camera_activated" : "lock/camera_normal")
            : (active ? "lock/unlock_activated" : "lock/unlock_normal");
        Rect box(tx - 108.f, cy - 108.f, 216.f, 216.f);
        if (drawImageAsset(canvas_, asset, box, true)) return;
        // Vector fallback if the bundled AOSP drawable is unavailable.
        if (active) {
            canvas_.fillCircle(tx, cy, 86.f, Color(255, 255, 255, 238));
            if (camera)
                drawIcon(canvas_, Icon::Camera, Rect(tx - 34, cy - 29, 68, 58),
                         Color(18, 22, 26, 238), 3.0f);
            else
                drawIcon(canvas_, Icon::Lock, Rect(tx - 24, cy - 30, 48, 60),
                         Color(18, 22, 26, 238), 3.4f);
        } else if (camera) {
            drawIcon(canvas_, Icon::Camera, Rect(tx - 36, cy - 29, 72, 58),
                     Color(255, 255, 255, 220), 2.6f);
        } else {
            drawIcon(canvas_, Icon::Lock, Rect(tx - 25, cy - 32, 50, 64),
                     Color(255, 255, 255, 220), 2.8f);
        }
    };
    drawTarget(cx - outerR, true);
    drawTarget(cx + outerR, false);

    // handleDrawable = ic_lockscreen_handle_normal/pressed (216x216 px).
    if (!(lockDragging_ && lockActiveTarget_ != 0)) {
        const float hx = cx + (lockDragging_ ? lockDragX_ : 0.f);
        const float hy = cy + (lockDragging_ ? lockDragY_ : 0.f);
        const char* handleAsset = lockDragging_ ? "lock/handle_pressed" : "lock/handle_normal";
        Rect hbox(hx - 108.f, hy - 108.f, 216.f, 216.f);
        if (!drawImageAsset(canvas_, handleAsset, hbox, true)) {
            canvas_.fillCircle(hx, hy, 82.f, Color(0, 0, 0, 70));
            canvas_.strokeCircle(hx, hy, 84.f, Color(255, 255, 255, 235), 5.0f);
            drawIcon(canvas_, Icon::Lock, Rect(hx - 25, hy - 27, 50, 54),
                     Color(255, 255, 255, 238), 3.4f);
        }
    }
}

void Shell::drawNotificationIcon(UI& ui, const Notification& n, const Rect& box) {
    Icon icon = Icon::Info;
    const char* asset = nullptr;
    switch (n.kind) {
        case NotificationKind::Sms: icon = Icon::Message; asset = "status/notify_chat"; break;
        case NotificationKind::MissedCall:
            icon = Icon::PhoneMissed; asset = "status/notify_missed_call"; break;
        case NotificationKind::Alarm: icon = Icon::Alarm; asset = "status/notify_alarm"; break;
        case NotificationKind::Music: icon = Icon::Music; break;
        case NotificationKind::Update: icon = Icon::Download; asset = "status/notify_download"; break;
        default: icon = Icon::Info; break;
    }
    // AOSP draws status-bar notification icons at 18dp (36px) and 55% opacity.
    if (asset && drawImageAssetTinted(canvas_, asset, box, Color(255, 255, 255, 170), true))
        return;
    drawIcon(canvas_, icon, box, Color(243, 243, 243, 170), 2.2f);
}

void Shell::drawStatusBar(UI& ui) {
    (void)ui;
    // AOSP ICS StatusBar: black 25dp bar; notification icons left (18dp,
    // 55% alpha); right cluster = signal wedge, tech, vertical battery, blue clock.
    canvas_.fillRect(Rect(0, 0, 720, 48), Color::hex(0x000000));
    canvas_.gradientV(Rect(0, 0, 720, 20), Color(255, 255, 255, 10), Color(255, 255, 255, 0));
    int ix = 12;
    int shown = 0;
    for (auto& n : sys_.notifications.all()) {
        if (shown >= 4) break;
        drawNotificationIcon(ui, n, Rect(ix, 6, 36, 36));
        ix += 42;
        shown++;
    }
    if (sys_.telephony.state() != TelephonyService::State::Idle) {
        if (!drawImageAssetTinted(canvas_, "status/notify_call", Rect(ix, 6, 36, 36),
                                  Color(255, 255, 255, 185), true))
            drawIcon(canvas_, Icon::Phone, Rect(ix, 6, 36, 36), Color(243, 243, 243, 180), 2.4f);
    }

    // Clock: SystemUI TextAppearance.StatusBar.Clock = 16dp, holo_blue_light.
    std::string clock = ui.clockText(false);
    Font* cf = fonts_.regular(28);
    const float right = 702;
    const float clockW = cf->measure(clock);
    cf->drawRightCenter(canvas_, clock, right, Rect(0, 0, 720, 48), theme_.accent);

    // Battery: exact AOSP xhdpi stat_sys_battery_* frame (24x36 px).
    const float bw = 24, bh = 36, by = 6;
    float batteryRight = right - clockW - 12;
    Rect batt(batteryRight - bw, by, bw, bh);
    const int frames[] = {0, 15, 28, 43, 57, 71, 85, 100};
    int levelPct = std::clamp(sys_.battery.state.level, 0, 100);
    int frame = 0, bestDiff = 1000;
    for (int f : frames) {
        int d = std::abs(levelPct - f);
        if (d < bestDiff) { bestDiff = d; frame = f; }
    }
    char battName[40];
    std::snprintf(battName, sizeof(battName), "status/battery_%d", frame);
    if (!drawImageAsset(canvas_, battName, batt, true)) {
        canvas_.fillRect(Rect(batt.x + 7, batt.y, 10, 4), Color::hex(0x404040));
        canvas_.fillRoundRect(Rect(batt.x, batt.y + 4, bw, bh - 4), 2, Color::hex(0x161616));
        canvas_.strokeRoundRect(Rect(batt.x, batt.y + 4, bw, bh - 4), 2, Color::hex(0x404040), 2);
        float level = std::clamp((float)levelPct / 100.f, 0.f, 1.f);
        Color fillCol = level <= 0.15f ? Color::hex(0xff4444) : Color::hex(0x3792b4);
        float fillH = (bh - 10) * level;
        if (fillH > 0.5f)
            canvas_.fillRect(Rect(batt.x + 4, batt.bottom() - 3 - fillH, bw - 8, fillH), fillCol);
    }

    const auto& net = sys_.network.state();
    bool showLte = net.registered && !net.airplane;
    float lteRight = batt.x - 10;
    if (net.roaming) {
        fonts_.medium(17)->drawRightCenter(canvas_, "R", lteRight - 2,
                                           Rect(0, 0, 720, 48), Color::hex(0xffbb33));
        lteRight -= 22;
    }
    if (showLte) {
        Font* lf = fonts_.medium(16);
        std::string tech = net.tech.empty() ? "LTE" : net.tech;
        float w = lf->measure(tech);
        lf->drawRightCenter(canvas_, tech, lteRight, Rect(0, 0, 720, 48),
                            net.dataEnabled ? Color(243, 243, 243, 220) : Color(153, 153, 153, 200));
        lteRight -= w + 8;
    }
    const float sigRight = lteRight;
    Rect sig(sigRight - 39, 6, 39, 36);
    if (net.airplane) {
        if (!drawImageAsset(canvas_, "status/stat_sys_signal_flightmode", sig, true))
            drawIcon(canvas_, Icon::Airplane, Rect(sigRight - 34, 7, 32, 32),
                     Color(243, 243, 243, 220), 2.2f);
    } else if (!net.registered) {
        if (!drawImageAsset(canvas_, "status/stat_sys_signal_null", sig, true))
            drawSignalWedge(canvas_, sig.inset(2), 0, false, net.dataEnabled, false);
    } else {
        int bars = std::clamp(net.signalBars, 0, 4);
        char sigName[48];
        std::snprintf(sigName, sizeof(sigName), "status/stat_sys_signal_%d%s", bars,
                      net.dataEnabled ? "_fully" : "");
        if (!drawImageAsset(canvas_, sigName, sig, true))
            drawSignalWedge(canvas_, sig.inset(2), bars, true, net.dataEnabled, false);
    }
    canvas_.fillRect(Rect(0, 47, 720, 1), Color(255, 255, 255, 22));
}

void Shell::drawNavigationBar(UI& ui) {
    (void)ui;
    if (sys_.alarms.ringing()) return;
    // AOSP navigation_bar.xml: black 48dp bar, 80dp buttons at x = 160/360/560
    // with 40dp margins, using ic_sysbar_back/home/recent glyphs.
    canvas_.fillRect(Rect(0, 1184, 720, 96), Color::hex(0x000000));
    struct Btn { int id; float cx; };
    Btn buttons[] = {{1, 160}, {2, 360}, {3, 560}};
    for (auto& b : buttons) {
        bool pressed = (navDownButton_ == b.id) ||
                       (ui_.pointer.down && std::abs(ui_.pointer.x - b.cx) < 80 &&
                        ui_.pointer.y >= 1184);
        if (pressed) canvas_.fillCircle(b.cx, 1232, 46, theme_.accent.withAlpha(40));
        Color col = navDownButton_ == b.id ? theme_.accent : Color(0xd9, 0xdd, 0xdf, 235);
        Rect box(b.cx - 80, 1184, 160, 96);
        if (b.id == 1) drawNavBack(canvas_, box, col, 4.5f);
        else if (b.id == 2) drawNavHome(canvas_, box, col, 4.5f);
        else drawNavRecents(canvas_, box, col, 4.5f);
    }
}

void Shell::drawShade(UI& ui) {
    float open = std::clamp(shade_, 0.f, 1.f);
    if (open <= 0.015f) return;
    // AOSP 4.0.4 SystemUI status_bar_expanded.xml: 52dp header with blue date,
    // quick-settings sliders and clear-all X, 2dp holo blue hr, 65dp rows with
    // 64dp notification icons, then the scrolled notification list.
    Rect shadeArea(0, 48, 720, 1136);
    float visibleH = 1136.f * open;
    canvas_.pushClip(Rect(0, 48, 720, visibleH));
    canvas_.gradientV(shadeArea, Color::hex(0x141414), Color::hex(0x090909));
    // Header.
    canvas_.gradientV(Rect(0, 48, 720, 104), Color::hex(0x1b1b1b), Color::hex(0x121212));
    canvas_.fillRect(Rect(0, 48, 720, 2), Color(255, 255, 255, 12));
    Font* dateFont = fonts_.regular(30);
    const std::string date = ui.dateText();
    const float dateW = dateFont->measure(date);
    dateFont->drawLeftCenter(canvas_, date, 32, Rect(0, 48, 720, 104), theme_.accent);
    // Quick settings sliders button follows the date (layout_toRightOf=date).
    Rect quick(32 + dateW + 10, 72, 56, 56);
    if (!drawImageAsset(canvas_, "status/notify_quicksettings", quick, true))
        drawQuickSettingsIcon(canvas_, Rect(quick.x + 8, quick.y + 8, 40, 40),
                              theme_.accent.withAlpha(235), 3.0f);
    const bool full = open > 0.93f;
    if (ui.pointer.pressed && full && quick.inset(-10).contains(ui.pointer.x, ui.pointer.y)) {
        shadeOpen_ = false;
        openSettings("");
        return;
    }
    // Clear all X at the right edge of the header.
    const int totalShown = (int)sys_.notifications.count();
    Rect clearBtn(648, 72, 56, 56);
    if (totalShown > 0) {
        if (!drawImageAsset(canvas_, "status/notify_clear", clearBtn, true))
            drawIcon(canvas_, Icon::Close, Rect(clearBtn.x + 10, clearBtn.y + 10, 36, 36),
                     theme_.accent.withAlpha(235), 5.0f);
    } else {
        drawIcon(canvas_, Icon::Close, Rect(clearBtn.x + 10, clearBtn.y + 10, 36, 36),
                 theme_.accent.withAlpha(70), 5.0f);
    }
    if (ui.pointer.pressed && full && totalShown > 0 &&
        clearBtn.inset(-6).contains(ui.pointer.x, ui.pointer.y)) {
        sys_.clearNotifications();
    }
    // AOSP status_bar_hr: black edge + 4px holo_blue_light divider.
    canvas_.fillRect(Rect(0, 152, 720, 1), Color::hex(0x000000));
    canvas_.fillRect(Rect(0, 153, 720, 4), theme_.accent);
    canvas_.fillRect(Rect(0, 157, 720, 1), Color::hex(0x000000));

    const float rowH = 130;
    float y = 158;
    int shown = 0;
    bool acted = false;
    // Ongoing call item stays visible when the call screen is hidden.
    if (sys_.telephony.state() != TelephonyService::State::Idle && shown < 6) {
        Rect row(0, y, 720, rowH);
        bool down = ui.pointer.down && row.contains(ui.pointer.x, ui.pointer.y);
        if (down) canvas_.fillRect(row, theme_.rowPressed);
        drawAppIcon(canvas_, "phone", Rect(26, y + 11, 108, 108));
        fonts_.bold(28)->draw(canvas_, "Ongoing simulated call", 156, y + 54, theme_.textPrimary);
        fonts_.regular(26)->draw(canvas_, sys_.telephony.displayName() + " · " +
                                 durationText(sys_.telephony.durationSec()), 156, y + 92,
                                 theme_.textSecondary);
        fonts_.medium(20)->drawRightCenter(canvas_, "LTE", 690, Rect(0, y + 24, 720, 30),
                                           theme_.accent);
        canvas_.fillRect(Rect(32, y + rowH - 1, 656, 1), theme_.divider);
        if (ui.pointer.pressed && full && row.contains(ui.pointer.x, ui.pointer.y)) {
            showCallUI_ = true;
            shadeOpen_ = false;
            acted = true;
        }
        y += rowH;
        shown++;
    }
    for (auto& n : sys_.notifications.all()) {
        if (shown >= 6) break;
        Rect row(0, y, 720, rowH);
        bool down = ui.pointer.down && row.contains(ui.pointer.x, ui.pointer.y);
        if (down) canvas_.fillRect(row, theme_.rowPressed);
        drawAppIcon(canvas_, n.appId, Rect(26, y + 11, 108, 108));
        Font* tf = fonts_.bold(28);
        Font* sf = fonts_.regular(26);
        tf->draw(canvas_, tf->ellipsize(n.title, 470), 156, y + 52, theme_.textPrimary);
        sf->draw(canvas_, sf->ellipsize(n.text, 500), 156, y + 90, theme_.textSecondary);
        fonts_.regular(20)->drawRightCenter(canvas_, formatRelative(n.time, epochMs_), 690,
                                           Rect(0, y + 20, 720, 30),
                                           Color(255, 255, 255, 125));
        canvas_.fillRect(Rect(32, y + rowH - 1, 656, 1), theme_.divider);
        if (ui.pointer.pressed && full && row.contains(ui.pointer.x, ui.pointer.y)) {
            int nid = n.id;
            switch (n.kind) {
                case NotificationKind::Sms: {
                    int tid = n.threadId;
                    sys_.notifications.remove(nid);
                    shadeOpen_ = false;
                    openThread(tid);
                    break;
                }
                case NotificationKind::MissedCall:
                    sys_.telephony.markCallLogSeen();
                    sys_.notifications.remove(nid);
                    shadeOpen_ = false;
                    openCallLog();
                    break;
                case NotificationKind::Alarm:
                    sys_.notifications.remove(nid);
                    shadeOpen_ = false;
                    openClock(0);
                    break;
                default:
                    sys_.notifications.remove(nid);
                    shadeOpen_ = false;
                    openSettings("about");
                    break;
            }
            acted = true;
            break;
        }
        y += rowH;
        shown++;
    }
    if (!acted && sys_.notifications.count() == 0 &&
        sys_.telephony.state() == TelephonyService::State::Idle) {
        fonts_.regular(32)->draw(canvas_, "No notifications", 32, 158 + 56,
                                 theme_.textPrimary);
    }
    // Keep the simulation disclosure in the shade footer.
    fonts_.regular(17)->drawCenter(canvas_,
        "SIMULATED NETWORK · Cellular connectivity is simulated by flowOS",
        Rect(0, 48 + 1078, 720, 28), Color(255, 255, 255, 85));
    canvas_.popClip();
    // Dim the content below the panel while the shade is partially open.
    if (open < 0.999f) {
        Rect below(0, 48 + visibleH, 720, 1136 - visibleH);
        canvas_.fillRect(below, Color(0, 0, 0, 50));
    }
}

void Shell::drawRecents(UI& ui) {
    canvas_.fillRect(Rect(0, 0, 720, 1280), Color(0, 0, 0, 245));
    canvas_.gradientV(Rect(0, 48, 720, 1136), Color(0, 9, 15, 240), Color(0, 0, 0, 245));
    for (int i = 5; i >= 1; i--) canvas_.fillCircle(360, 540, 240 + i * 34, Color(20, 120, 150, 4));
    if (recentOrder_.empty()) {
        fonts_.regular(30)->drawCenter(canvas_, "No recent apps",
                                      Rect(0, 400, 720, 40), theme_.textSecondary);
        return;
    }
    if (recentIndex_ >= (int)recentOrder_.size()) recentIndex_ = (int)recentOrder_.size() - 1;
    if (recentIndex_ < 0) recentIndex_ = 0;
    int avail = (int)recentOrder_.size() - recentIndex_;
    int drawN = std::min(3, avail);
    bool acted = false;
    bool frontTapped = false;
    Rect frontCard;
    std::string frontId;
    for (int j = drawN - 1; j >= 0; j--) {
        int idx = recentIndex_ + j;
        const std::string& appId = recentOrder_[idx];
        float scale = 1.f - j * 0.075f;
        float w = 430.f - j * 24.f;
        float h = 640.f - j * 30.f;
        Rect card(360 - w / 2, 204 - j * 30, w, h);
        if (j == 0) { frontCard = card; frontId = appId; }
        canvas_.shadowAround(card, 9, j == 0 ? 210 : 130);
        canvas_.fillRoundRect(card, 5, Color::hex(0x1d1d1d));
        canvas_.strokeRect(card, j == 0 ? Color(255, 255, 255, 50) : Color(255, 255, 255, 25), 1);
        auto it = thumbs_.find(appId);
        Rect thumb(card.x + 6, card.y + 6, card.w - 12, card.h - 84);
        if (it != thumbs_.end() && it->second.w > 0) {
            canvas_.pushClip(thumb);
            canvas_.blitScaled(it->second.pixels.data(), it->second.w, it->second.h, thumb);
            canvas_.popClip();
        } else {
            canvas_.fillRect(thumb, Color::hex(0x11171b));
            drawAppIcon(canvas_, appId, Rect(thumb.cx() - 60, thumb.cy() - 60, 120, 120));
        }
        canvas_.fillRect(Rect(card.x, card.bottom() - 78, card.w, 78), Color(0, 0, 0, 185));
        drawAppIcon(canvas_, appId, Rect(card.x + 18, card.bottom() - 62, 46, 46));
        fonts_.medium(24)->draw(canvas_, appTitle(appId), card.x + 80, card.bottom() - 34,
                                Color::hex(0xf0f0f0));
        if (j == 0) {
            Rect close(card.right() - 48, card.y + 16, 34, 34);
            canvas_.fillCircle(close.cx(), close.cy(), 17, Color(0, 0, 0, 150));
            drawIcon(canvas_, Icon::Close, close.inset(9), Color(240, 240, 240, 210), 2.2f);
            if (ui.pointer.pressed && close.contains(ui.pointer.x, ui.pointer.y)) {
                recentOrder_.erase(recentOrder_.begin() + idx);
                thumbs_.erase(appId);
                recentsTouch_ = 0;
                if (recentOrder_.empty()) recents_ = false;
                acted = true;
            }
        }
    }
    if (!acted && !frontCard.empty()) {
        if (ui.pointer.pressed && frontCard.contains(ui.pointer.x, ui.pointer.y)) {
            recentsTouch_ = 1;
        }
        if (ui.pointer.released && recentsTouch_) {
            float dy = ui.pointer.releaseY - ui.pointer.downY;
            recentsTouch_ = 0;
            if (std::fabs(dy) > 90.f) {
                if (dy < 0) recentIndex_ = std::min((int)recentOrder_.size() - 1, recentIndex_ + 1);
                else recentIndex_ = std::max(0, recentIndex_ - 1);
            } else if (frontCard.contains(ui.pointer.x, ui.pointer.y) && !ui.pointer.dragging) {
                frontTapped = true;
            }
        }
        if (frontTapped) {
            recents_ = false;
            launchApp(frontId);
        }
    }
    if (recentOrder_.size() > 1) {
        fonts_.regular(17)->drawCenter(canvas_, std::to_string(recentIndex_ + 1) + " / " +
                                      std::to_string(recentOrder_.size()),
                                      Rect(0, 1010, 720, 28), Color(255, 255, 255, 100));
    }
}

void Shell::drawCallScreen(UI& ui) {
    auto state = sys_.telephony.state();
    std::string number = sys_.telephony.number();
    const Contact* contact = sys_.contacts.byNumber(number);
    std::string name = contact ? contact->name : prettyNumber(number);
    std::string numberLine = contact ? prettyNumber(number) : "";

    // AOSP Phone call_card.xml / Theme.InCallScreen: full-bleed contact photo
    // (the bundled xhdpi picture_unknown.png center-cropped when no photo is
    // set) with a semi-transparent black 80dp call banner at the top.
    canvas_.clear(Color::hex(0x000000));
    if (!drawImageAsset(canvas_, "phone/picture_unknown", Rect(-280, 0, 1280, 1280), true))
        canvas_.fillRect(Rect(0, 0, 720, 1280), Color::hex(0x292929));
    Rect banner(0, 48, 720, 160);
    canvas_.fillRect(banner, Color(0, 0, 0, 0xa0));   // #A0000000
    Font* nameF = fonts_.medium(36);
    nameF->draw(canvas_, nameF->ellipsize(name, 560), 48, 48 + 32 + 34, Color::hex(0xffffff));
    if (!numberLine.empty())
        fonts_.regular(28)->draw(canvas_, numberLine, 48, 48 + 32 + 36 + 28, Color::hex(0xffffff));
    if (state == TelephonyService::State::Active) {
        fonts_.medium(36)->drawRightCenter(canvas_, durationText(sys_.telephony.durationSec()),
                                           672, banner, Color::hex(0xffffff));
    }

    // Call state label: full-width #8033b5e5 strip below the banner, 14sp
    // white all-caps text right-aligned with 24dp padding (callStateLabel).
    std::string stateLabel;
    if (state == TelephonyService::State::Dialing) stateLabel = "DIALING...";
    else if (state == TelephonyService::State::Incoming) stateLabel = "INCOMING CALL";
    else if (state == TelephonyService::State::Ended) stateLabel = "CALL ENDED";
    if (!stateLabel.empty()) {
        Rect sl(0, 208, 720, 60);
        canvas_.fillRect(sl, Color(0x80, 0x33, 0xb5, 0xe5));
        fonts_.regular(28)->drawRightCenter(canvas_, stateLabel, 672, sl, Color::hex(0xffffff));
    }

    if (state == TelephonyService::State::Incoming) {
        // AOSP incall_touch_ui incomingCallWidget: black MultiWaveView panel
        // with 3-way targets (answer right, respond-via-SMS up, decline left),
        // 135dp target radius, 60dp hit radius, handleDrawable 216x216 px.
        canvas_.fillRect(Rect(0, 660, 720, 620), Color::hex(0x000000));
        const float cx = 360.f, cy = 1014.f;
        const float outerR = 270.f, hitR = 120.f;
        canvas_.strokeCircle(cx, cy, outerR, Color(255, 255, 255, 26), 4.0f);
        auto dist = [](float x1, float y1, float x2, float y2) {
            return std::hypot(x1 - x2, y1 - y2);
        };
        const float answerX = cx + outerR, answerY = cy;
        const float smsX = cx, smsY = cy - outerR;
        const float declineX = cx - outerR, declineY = cy;
        if (ui.pointer.pressed && !callDragging_ &&
            dist(ui.pointer.x, ui.pointer.y, cx, cy) <= 125.f) {
            callDragging_ = true;
            callDragX_ = callDragY_ = 0.f;
            callActiveTarget_ = 0;
        }
        if (callDragging_ && ui.pointer.down) {
            float dx = ui.pointer.x - cx, dy = ui.pointer.y - cy;
            float r = std::hypot(dx, dy);
            if (r > outerR) { dx *= outerR / r; dy *= outerR / r; }
            const float px = cx + dx, py = cy + dy;
            int active = 0;
            const float da = dist(px, py, answerX, answerY);
            const float ds = dist(px, py, smsX, smsY);
            const float dd = dist(px, py, declineX, declineY);
            if (da <= hitR && da <= ds && da <= dd) active = 1;
            else if (ds <= hitR && ds <= dd) active = 2;
            else if (dd <= hitR) active = 3;
            callActiveTarget_ = active;
            if (active == 1) { callDragX_ = outerR; callDragY_ = 0.f; }
            else if (active == 2) { callDragX_ = 0.f; callDragY_ = -outerR; }
            else if (active == 3) { callDragX_ = -outerR; callDragY_ = 0.f; }
            else { callDragX_ = dx; callDragY_ = dy; }
        }
        if (callDragging_ && ui.pointer.released) {
            const int active = callActiveTarget_;
            callDragging_ = false;
            callDragX_ = callDragY_ = 0.f;
            callActiveTarget_ = 0;
            if (active == 1) {
                sys_.telephony.answer();
                locked_ = false;
                showCallUI_ = true;
            } else if (active == 2) {
                // Respond via SMS: decline the call and send the outgoing SMS.
                sys_.telephony.decline();
                int tid = sys_.messaging.openThread(number);
                sys_.messaging.send(tid, "Can't talk right now. I'll call you back.");
                toast("Responded via SMS");
            } else if (active == 3) {
                sys_.telephony.decline();
            }
        }
        auto drawTarget = [&](float tx, float ty, int id, bool active,
                              const char* normalAsset, const char* activeAsset) {
            const char* asset = active ? activeAsset : normalAsset;
            Rect box(tx - 108.f, ty - 108.f, 216.f, 216.f);
            if (!drawImageAsset(canvas_, asset, box, true)) {
                canvas_.fillCircle(tx, ty, 72.f, active ? Color::hex(0x33b5e5) : Color(0, 0, 0, 90));
                drawIcon(canvas_, id == 2 ? Icon::Message : (id == 1 ? Icon::Phone : Icon::CallEnd),
                         Rect(tx - 32, ty - 32, 64, 64), Color::hex(0xffffff), 3.0f);
            }
        };
        const bool dragging = callDragging_;
        drawTarget(answerX, answerY, 1, dragging && callActiveTarget_ == 1,
                   "lock/ic_lockscreen_answer_normal", "lock/ic_lockscreen_answer_active");
        drawTarget(smsX, smsY, 2, dragging && callActiveTarget_ == 2,
                   "lock/ic_lockscreen_text_normal", "lock/ic_lockscreen_text_activated");
        drawTarget(declineX, declineY, 3, dragging && callActiveTarget_ == 3,
                   "lock/ic_lockscreen_decline_normal", "lock/ic_lockscreen_decline_activated");
        if (!(dragging && callActiveTarget_ != 0)) {
            const float hx = cx + (dragging ? callDragX_ : 0.f);
            const float hy = cy + (dragging ? callDragY_ : 0.f);
            if (!drawImageAsset(canvas_, "phone/ic_in_call_touch_handle_normal",
                                Rect(hx - 108.f, hy - 108.f, 216.f, 216.f), true)) {
                canvas_.fillCircle(hx, hy, 82.f, Color(0, 0, 0, 70));
                canvas_.strokeCircle(hx, hy, 84.f, Color(255, 255, 255, 235), 5.0f);
            }
        }
    } else if (state != TelephonyService::State::Ended) {
        // AOSP incall_touch_ui bottomButtons: 74dp red end-call row above the
        // 76dp dialpad/audio/mute/hold/add-call batch row on dark texture.
        const float mainY = 1184.f - 152.f;   // 76dp
        const float endY = mainY - 148.f;     // 74dp
        // Red end-call row: endcall_background_texture #a30e0e, 103x90px icon.
        Rect endRow(0, endY, 720, 148);
        bool endDown = ui.pointer.down && endRow.contains(ui.pointer.x, ui.pointer.y);
        canvas_.fillRect(endRow, endDown ? Color::hex(0x8f0c0c) : Color::hex(0xa30e0e));
        if (!drawImageAsset(canvas_, "phone/ic_end_call",
                            Rect(360 - 51.5f, endRow.cy() - 45, 103, 90), true)) {
            drawIcon(canvas_, Icon::CallEnd, Rect(326, endRow.cy() - 34, 68, 68),
                     Color::hex(0xffffff), 3);
        }
        if (ui.pointer.pressed && endRow.contains(ui.pointer.x, ui.pointer.y)) {
            sys_.telephony.hangup();
            return;
        }
        // Main batch row: 5 compound buttons (56dp wide, 76dp tall) with 20dp
        // cluster side padding and weight-1 gaps, on dialpad_background.
        canvas_.fillRect(Rect(0, mainY, 720, 152), Color::hex(0x111111));
        for (float gy = mainY + 4; gy < 1184; gy += 10)
            for (float gx = 4; gx < 720; gx += 10)
                canvas_.fillRect(Rect(gx, gy, 2, 2), Color::hex(0x242424));
        struct InCallBtn { const char* asset; bool* toggle; const char* name; };
        bool addCallState = false;
        InCallBtn btns[5] = {
            {"phone/ic_dialpad_holo_dark", &dialpad_, "dialpad"},
            {"phone/ic_sound_speakerphone_holo_dark", &speaker_, "speaker"},
            {"phone/ic_mute_holo_dark", &muted_, "mute"},
            {"phone/ic_hold_pause_holo_dark", &hold_, "hold"},
            {"phone/ic_add_contact_holo_dark", &addCallState, "add"}
        };
        const float sidePad = 40.f, btnW = 112.f, btnH = 152.f;
        const float gap = (720.f - sidePad * 2 - btnW * 5) / 6.f;
        for (int i = 0; i < 5; i++) {
            Rect r(sidePad + gap + i * (btnW + gap), mainY, btnW, btnH);
            bool down = ui.pointer.down && r.contains(ui.pointer.x, ui.pointer.y);
            if (down) canvas_.fillRect(r, Color(0x33, 0xb5, 0xe5, 110));
            bool on = *btns[i].toggle;
            if (on) {
                // AOSP compound checked state: ic_active_state_dialer_holo_dark
                // with a 3dp holo_blue_light bar along the bottom edge.
                drawImageAsset(canvas_, "phone/ic_active_state_dialer_holo_dark", r, true);
                canvas_.fillRect(Rect(r.x + 10, r.bottom() - 6, r.w - 20, 6), theme_.accent);
            }
            Rect ib(r.cx() - 36, r.cy() - 36, 72, 72);
            if (on) drawImageAssetTinted(canvas_, btns[i].asset, ib, theme_.accent, true);
            else drawImageAsset(canvas_, btns[i].asset, ib, true);
            if (ui.pointer.pressed && r.contains(ui.pointer.x, ui.pointer.y)) {
                if (i < 4) *btns[i].toggle = !*btns[i].toggle;
            }
        }
        if (state == TelephonyService::State::Ended) {
            fonts_.regular(22)->drawCenter(canvas_, "Returning...", Rect(0, 760, 720, 34),
                                          Color(255, 255, 255, 100));
        }
    } else {
        fonts_.regular(22)->drawCenter(canvas_, "Returning...", Rect(0, 760, 720, 34),
                                      Color(255, 255, 255, 100));
    }
}

void Shell::drawAlarmScreen(UI& ui) {
    // AOSP DeskClock AlarmAlertFullScreen (Theme.Holo.Wallpaper.NoTitleBar):
    // wallpaper background + centered alarm_alert_fullscreen_bg panel with
    // 80dp DigitalClock, full-area Snooze button, divider and Dismiss button.
    if (wallpaper_.ok())
        canvas_.blitScaled(wallpaper_.pixels.data(), wallpaper_.width, wallpaper_.height,
                           Rect(0, 0, 720, 1280));
    else
        canvas_.clear(Color::hex(0x061018));
    canvas_.dim(Color(0, 0, 0, 90));
    Theme dark = Theme::holoDark();
    AlarmService::Alarm* a = sys_.alarms.ringingAlarm();
    time_t tv = (time_t)(epochMs_ / 1000);
    struct tm tm {};
    localtime_r(&tv, &tm);
    bool h24 = sys_.settings.getBool("use_24h", false);
    Font* clockF = fonts_.thin(160);
    float timeLineH = clockF ? clockF->lineHeight() : 190.f;
    float digitalH = 48.f + timeLineH + 160.f;   // paddingTop 24dp, bottom 80dp
    const float divH = 2.f, dismissH = 96.f;      // 48dp Dismiss row
    float panelH = digitalH + divH + dismissH;
    Rect panel(20, (1280.f - panelH) * 0.5f, 680, panelH);
    if (!drawNinePatchAsset(canvas_, "clock/alarm_alert_fullscreen_bg", panel)) {
        canvas_.shadowAround(panel, 10, 180);
        canvas_.fillRect(panel, Color::hex(0x282828));
    }
    // DigitalClock: 80dp clock font, right-aligned with 44dp margin, 20dp
    // bold AM/PM aligned to the baseline.
    char tb[24];
    if (h24) std::strftime(tb, sizeof(tb), "%H:%M", &tm);
    else {
        int h = tm.tm_hour % 12; if (h == 0) h = 12;
        std::snprintf(tb, sizeof(tb), "%d:%02d", h, tm.tm_min);
    }
    float timeRight = panel.right() - 40.f - 88.f;   // paddingRight 20dp + marginRight 44dp
    float timeBase = panel.y + 48.f + (clockF ? clockF->ascent() : 150.f);
    if (clockF) {
        float tw = clockF->measure(tb);
        clockF->draw(canvas_, tb, timeRight - tw, timeBase, dark.textPrimary);
    }
    if (!h24) {
        const char* ap = tm.tm_hour < 12 ? "AM" : "PM";
        fonts_.bold(40)->draw(canvas_, ap, panel.right() - 40.f - 80.f + 6.f, timeBase,
                              dark.textPrimary);
    }
    // Snooze button covers the whole DigitalClock area; its label sits at the
    // bottom with 16dp padding (buttonBarButtonStyle).
    Rect snoozeRect(panel.x, panel.y, panel.w, digitalH);
    bool snoozeDown = ui.pointer.down && snoozeRect.contains(ui.pointer.x, ui.pointer.y);
    if (snoozeDown) canvas_.fillRect(snoozeRect, dark.rowPressed);
    fonts_.regular(28)->drawCenter(canvas_, "Snooze",
                                   Rect(panel.x, panel.y + digitalH - 32.f - 36.f, panel.w, 36),
                                   dark.textPrimary);
    // 1dp horizontal divider inset 16dp on both sides.
    float divY = panel.y + digitalH;
    canvas_.fillRect(Rect(panel.x + 32, divY, panel.w - 64, divH), dark.divider);
    Rect dismissRect(panel.x, divY + divH, panel.w, dismissH);
    bool dismissDown = ui.pointer.down && dismissRect.contains(ui.pointer.x, ui.pointer.y);
    if (dismissDown) canvas_.fillRect(dismissRect, dark.rowPressed);
    fonts_.regular(28)->drawCenter(canvas_, "Dismiss", dismissRect, dark.textPrimary);
    (void)a;
    if (ui.pointer.pressed && sys_.alarms.ringing()) {
        if (snoozeRect.contains(ui.pointer.x, ui.pointer.y)) {
            int minutes = 10;
            try { minutes = std::stoi(sys_.settings.get("clock_snooze_duration", "10")); }
            catch (...) { minutes = 10; }
            if (minutes <= 0) minutes = 10;
            sys_.alarms.snooze(minutes);
            sys_.notifications.removeByApp("clock");
            toast("Snoozing for " + std::to_string(minutes) + " minutes.");
        } else if (dismissRect.contains(ui.pointer.x, ui.pointer.y)) {
            sys_.alarms.dismiss();
            sys_.notifications.removeByApp("clock");
        }
    }
}

void Shell::drawPowerMenu(UI& ui) {
    canvas_.fillRect(Rect(0, 0, 720, 1280), Color(0, 0, 0, 170));
    Rect panel(70, 390, 580, 480);
    canvas_.shadowAround(panel, 14, 215);
    canvas_.fillRoundRect(panel, 4, theme_.dialogBackground);
    canvas_.strokeRect(panel, theme_.dialogBorder, 1);
    fonts_.medium(42)->draw(canvas_, "Device options", panel.x + 32, panel.y + 72, theme_.accent);
    canvas_.fillRect(Rect(panel.x, panel.y + 92, panel.w, 4), theme_.accent);
    struct Row { Icon icon; std::string label; int action; };
    Row rows[] = {{Icon::Airplane, "Airplane mode", 1},
                  {Icon::Power, "Power off", 2},
                  {Icon::Reboot, "Reboot", 3}};
    float y = panel.y + 106;
    for (auto& row : rows) {
        Rect r(panel.x, y, panel.w, 108);
        bool down = ui.pointer.down && r.contains(ui.pointer.x, ui.pointer.y);
        if (down) canvas_.fillRect(r, theme_.rowPressed);
        drawIcon(canvas_, row.icon, Rect(r.x + 32, r.y + 30, 48, 48), theme_.textSecondary, 2.2f);
        fonts_.regular(32)->draw(canvas_, row.label, r.x + 104, r.y + 64, theme_.textPrimary);
        canvas_.fillRect(Rect(r.x + 28, r.y + 107, r.w - 56, 1), theme_.divider);
        if (row.action == 1) {
            bool air = sys_.network.state().airplane;
            Rect sw(r.right() - 220, y + 25, 192, 58);
            if (ui.switchControl(UI::id("powermenu.airplane"), sw, air)) {
                sys_.network.setAirplane(air);
            }
            if (ui.pointer.pressed && r.contains(ui.pointer.x, ui.pointer.y) &&
                !sw.contains(ui.pointer.x, ui.pointer.y)) {
                sys_.network.setAirplane(!sys_.network.state().airplane);
            }
        } else {
            drawIcon(canvas_, Icon::ChevronRight, Rect(r.right() - 58, r.y + 41, 26, 26),
                     theme_.textSecondary.withAlpha(160), 2.2f);
            if (ui.pointer.pressed && r.contains(ui.pointer.x, ui.pointer.y)) {
                if (row.action == 2) {
                    requestPowerOff();
                    return;
                } else if (row.action == 3) {
                    requestReboot();
                    return;
                }
            }
        }
        y += 108;
    }
    if (ui.pointer.pressed && !panel.contains(ui.pointer.x, ui.pointer.y)) {
        powerMenu_ = false;
    }
}

}  // namespace flowos
