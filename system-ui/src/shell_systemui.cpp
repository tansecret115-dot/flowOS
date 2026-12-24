#include "shell.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <cctype>

#include "app.h"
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

// AOSP SystemUI ic_sysbar_back: curved back arrow (not a plain chevron).
void drawNavBack(Canvas& c, const Rect& b, Color col, float stroke) {
    const float s = b.w / 24.f;
    auto X = [&](float v) { return b.x + v * s; };
    auto Y = [&](float v) { return b.y + v * s; };
    c.line(X(5.2f), Y(7.6f), X(16.6f), Y(7.6f), col, stroke);
    c.arc(X(16.6f), Y(12.6f), 5.0f * s, -1.5708f, 1.5708f, col, stroke);
    c.line(X(16.6f), Y(17.6f), X(11.2f), Y(17.6f), col, stroke);
    c.fillCircle(X(11.2f), Y(17.6f), stroke * 0.5f, col);
    c.line(X(5.2f), Y(7.6f), X(8.7f), Y(4.3f), col, stroke);
    c.line(X(5.2f), Y(7.6f), X(8.7f), Y(10.9f), col, stroke);
    c.fillCircle(X(5.2f), Y(7.6f), stroke * 0.5f, col);
}

// AOSP ic_sysbar_home: outlined house without a door.
void drawNavHome(Canvas& c, const Rect& b, Color col, float stroke) {
    const float s = b.w / 24.f;
    auto X = [&](float v) { return b.x + v * s; };
    auto Y = [&](float v) { return b.y + v * s; };
    c.line(X(3.6f), Y(10.8f), X(12.0f), Y(3.6f), col, stroke);
    c.line(X(12.0f), Y(3.6f), X(20.4f), Y(10.8f), col, stroke);
    c.line(X(5.6f), Y(9.2f), X(5.6f), Y(20.4f), col, stroke);
    c.line(X(18.4f), Y(9.2f), X(18.4f), Y(20.4f), col, stroke);
    c.line(X(5.6f), Y(20.4f), X(18.4f), Y(20.4f), col, stroke);
}

// AOSP ic_sysbar_recent: two overlapping outlined rectangles.
void drawNavRecents(Canvas& c, const Rect& b, Color col, float stroke) {
    const float s = b.w / 24.f;
    auto R = [&](float x, float y, float w, float h) {
        return Rect(b.x + x * s, b.y + y * s, w * s, h * s);
    };
    c.strokeRect(R(8.6f, 3.4f, 11.8f, 12.4f), col, stroke);
    Rect front = R(3.6f, 8.4f, 11.8f, 12.4f);
    c.fillRect(front.inset(stroke * 0.5f), Color(0, 0, 0));
    c.strokeRect(front, col, stroke);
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
    float t = std::clamp((float)(nowMs_ - startMs_) / 2100.f, 0.f, 1.f);
    canvas_.gradientV(Rect(0, 0, 720, 1280), Color::hex(0x07131f), Color::hex(0x010306));
    // Soft Holo glow fields.
    for (int i = 8; i >= 1; i--) {
        float r = 280.f + i * 52.f;
        canvas_.fillCircle(360, 470, r, Color(19, 126, 170, (uint8_t)(3 + i * 2)));
    }
    canvas_.fillCircle(200, 260, 260, Color(10, 80, 140, 12));
    canvas_.fillCircle(560, 700, 300, Color(70, 30, 140, 10));

    drawFlowLogo(canvas_, Rect(250, 340, 220, 220), Color::hex(0xf5fbff), theme_.accent, true);
    fonts_.light(70)->drawCenter(canvas_, "flowOS", Rect(0, 600, 720, 90), Color::hex(0xf5fbff));
    fonts_.medium(19)->drawCenter(canvas_, "H O L O   S Y S T E M", Rect(0, 696, 720, 30),
                                 theme_.accent);
    fonts_.regular(22)->drawCenter(canvas_, "Android 4.0 inspired · simulated LTE",
                                  Rect(0, 744, 720, 30), Color::hex(0x8a9aa4));

    float cx = 360, cy = 860;
    for (int i = 0; i < 12; i++) {
        float a = (float)(nowMs_ % 1200) / 1200.f * 6.28318f + i * 0.5236f;
        uint8_t alpha = (uint8_t)(35 + i * 18);
        canvas_.line(cx + std::cos(a) * 16, cy + std::sin(a) * 16,
                     cx + std::cos(a) * 30, cy + std::sin(a) * 30,
                     theme_.accent.withAlpha(alpha), 5);
    }
    float barW = 280;
    canvas_.fillRect(Rect(360 - barW / 2, 940, barW, 3), Color(255, 255, 255, 22));
    canvas_.fillRect(Rect(360 - barW / 2, 940, barW * t, 3), theme_.accent);
    fonts_.regular(18)->drawCenter(canvas_, "Starting system services...",
                                  Rect(0, 966, 720, 28), Color(255, 255, 255, 95));
    fonts_.regular(16)->drawCenter(canvas_, "flowOS 1.0 · x86_64 virtual machine",
                                  Rect(0, 1210, 720, 26), Color(255, 255, 255, 60));
}

void Shell::drawLockScreen(UI& ui) {
    if (!wallpaper_.ok()) canvas_.clear(Color::hex(0x061018));
    else canvas_.blitScaled(wallpaper_.pixels.data(), wallpaper_.width, wallpaper_.height, Rect(0, 0, 720, 1280));
    canvas_.gradientV(Rect(0, 0, 720, 620), Color(0, 0, 0, 150), Color(0, 0, 0, 0));
    canvas_.gradientV(Rect(0, 760, 720, 520), Color(0, 0, 0, 0), Color(0, 0, 0, 190));

    time_t tv = (time_t)(epochMs_ / 1000);
    struct tm tm {};
    localtime_r(&tv, &tm);
    std::string clock = ui.clockText(false);
    fonts_.thin(118)->drawCenter(canvas_, clock, Rect(0, 170, 720, 140), Color::hex(0xf7f7f7));
    fonts_.regular(28)->drawCenter(canvas_, ui.dateText(), Rect(0, 315, 720, 42), Color::hex(0xd5dde1));
    fonts_.regular(22)->drawCenter(canvas_, sys_.settings.get("owner_name", "flowOS User"),
                                   Rect(0, 360, 720, 32), Color::hex(0x9a9a9a));
    if (auto* next = sys_.alarms.nextAlarm(epochMs_ / 1000)) {
        char b[40];
        std::snprintf(b, sizeof(b), "%d:%02d %s", next->hour % 12 == 0 ? 12 : next->hour % 12,
                      next->minute, next->hour < 12 ? "AM" : "PM");
        Rect a(230, 402, 260, 34);
        drawIcon(canvas_, Icon::Alarm, Rect(a.x - 34, a.y + 2, 28, 28), Color(255, 255, 255, 160), 2);
        fonts_.regular(20)->draw(canvas_, b, a.x, a.y + 24, Color(255, 255, 255, 160));
    }

    // Unlock ring (AOSP Keyguard ring: soft Holo glow, white ring, lock glyph).
    float cx = 360, cy = 842 + (float)lockRingDrag_;
    float fade = 1.f - std::min(1.f, std::fabs((float)lockRingDrag_) / 230.f);
    for (int i = 5; i >= 1; i--) {
        canvas_.strokeCircle(cx, cy, 94 + i * 5, theme_.accent.withAlpha((uint8_t)(12 * fade)), 3);
    }
    canvas_.fillCircle(cx, cy, 94, Color(0, 0, 0, (uint8_t)(55 * fade)));
    canvas_.strokeCircle(cx, cy, 94, Color(235, 245, 250, (uint8_t)(220 * fade)), 4);
    drawIcon(canvas_, Icon::Lock, Rect(cx - 36, cy - 36, 72, 72),
             Color(245, 250, 252, (uint8_t)(240 * fade)), 3);

    // Lock screen shortcuts: Phone and Camera, as on the Galaxy Nexus ICS keyguard.
    struct Shortcut { float x; Icon icon; const char* label; const char* app; };
    Shortcut shortcuts[] = {{160, Icon::Phone, "Phone", "phone"}, {560, Icon::Camera, "Camera", "gallery"}};
    for (auto& s : shortcuts) {
        bool down = ui.pointer.down && Rect(s.x - 62, 1060, 124, 124).contains(ui.pointer.x, ui.pointer.y);
        canvas_.fillCircle(s.x, 1120, 54, Color(0, 0, 0, down ? 120 : 70));
        canvas_.strokeCircle(s.x, 1120, 54, Color(235, 245, 250, 150), 2);
        drawIcon(canvas_, s.icon, Rect(s.x - 25, 1095, 50, 50), Color(240, 246, 248, 220), 2.4f);
        fonts_.regular(17)->drawCenter(canvas_, s.label, Rect(s.x - 70, 1180, 140, 26),
                                      Color(255, 255, 255, 150));
        if (ui.pointer.pressed && Rect(s.x - 62, 1060, 124, 124).contains(ui.pointer.x, ui.pointer.y)) {
            unlock();
            launchApp(s.app);
            return;
        }
    }
    drawFlowLogo(canvas_, Rect(330, 1192, 28, 28), Color(240, 247, 250, 130), theme_.accent.withAlpha(160));
    fonts_.regular(15)->draw(canvas_, "flowOS", 366, 1214, Color(255, 255, 255, 100), 1.2f);

    // Ring drag.
    if (ui.pointer.pressed && Rect(cx - 150, cy - 150, 300, 300).contains(ui.pointer.x, ui.pointer.y)) {
        lockDragging_ = true;
        lockRingDrag_ = 0;
    }
    if (lockDragging_ && ui.pointer.down) {
        lockRingDrag_ = std::min(0.f, ui.pointer.y - ui.pointer.downY);
        if (lockRingDrag_ < -165) {
            lockDragging_ = false;
            lockRingDrag_ = 0;
            unlock();
            return;
        }
    }
    if (lockDragging_ && ui.pointer.released) {
        lockDragging_ = false;
        lockRingDrag_ = 0;
    }
}

void Shell::drawNotificationIcon(UI& ui, const Notification& n, const Rect& box) {
    Icon icon = Icon::Info;
    switch (n.kind) {
        case NotificationKind::Sms: icon = Icon::Message; break;
        case NotificationKind::MissedCall: icon = Icon::PhoneMissed; break;
        case NotificationKind::Alarm: icon = Icon::Alarm; break;
        case NotificationKind::Music: icon = Icon::Music; break;
        case NotificationKind::Update: icon = Icon::Download; break;
        default: icon = Icon::Info; break;
    }
    // AOSP draws status-bar notification icons at 18dp (36px) and 55% opacity.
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
        drawIcon(canvas_, Icon::Phone, Rect(ix, 6, 36, 36), Color(243, 243, 243, 180), 2.4f);
    }

    // Clock: SystemUI TextAppearance.StatusBar.Clock = 16dp, holo_blue_light.
    std::string clock = ui.clockText(false);
    Font* cf = fonts_.regular(28);
    const float right = 702;
    const float clockW = cf->measure(clock);
    cf->drawRightCenter(canvas_, clock, right, Rect(0, 0, 720, 48), theme_.accent);

    // Battery: vertical 24x36px stat_sys_battery (404040 outline, 3792b4 fill).
    const float bw = 24, bh = 36, by = 6;
    float batteryRight = right - clockW - 12;
    Rect batt(batteryRight - bw, by, bw, bh);
    canvas_.fillRect(Rect(batt.x + 7, batt.y, 10, 4), Color::hex(0x404040));
    canvas_.fillRoundRect(Rect(batt.x, batt.y + 4, bw, bh - 4), 2, Color::hex(0x161616));
    canvas_.strokeRoundRect(Rect(batt.x, batt.y + 4, bw, bh - 4), 2, Color::hex(0x404040), 2);
    float level = std::clamp((float)sys_.battery.state.level / 100.f, 0.f, 1.f);
    Color fillCol = level <= 0.15f ? Color::hex(0xff4444) : Color::hex(0x3792b4);
    float fillH = (bh - 10) * level;
    if (fillH > 0.5f)
        canvas_.fillRect(Rect(batt.x + 4, batt.bottom() - 3 - fillH, bw - 8, fillH), fillCol);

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
    if (net.airplane) {
        drawIcon(canvas_, Icon::Airplane, Rect(sigRight - 34, 7, 32, 32),
                 Color(243, 243, 243, 220), 2.2f);
    } else {
        Rect sig(sigRight - 36, 8, 36, 34);
        drawSignalWedge(canvas_, sig, net.signalBars, net.registered, net.dataEnabled, net.airplane);
        if (!net.registered) {
            canvas_.line(sig.x + 4, sig.y + 4, sig.right() - 4, sig.bottom() - 4,
                         Color(0xff, 0x44, 0x44, 230), 2.5f);
        }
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
        Rect box(b.cx - 28, 1204, 56, 56);
        if (b.id == 1) drawNavBack(canvas_, box, col, 4.6f);
        else if (b.id == 2) drawNavHome(canvas_, box, col, 4.6f);
        else drawNavRecents(canvas_, box, col, 4.6f);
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
    Color clearCol = theme_.accent.withAlpha(totalShown > 0 ? 235 : 70);
    drawIcon(canvas_, Icon::Close, Rect(clearBtn.x + 10, clearBtn.y + 10, 36, 36), clearCol, 5.0f);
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
    canvas_.gradientV(Rect(0, 0, 720, 1280), Color::hex(0x0b3348), Color::hex(0x010407));
    canvas_.fillCircle(360, 320, 320, Color(51, 181, 229, 10));
    canvas_.fillCircle(360, 320, 220, Color(51, 181, 229, 10));
    Font* callTag = fonts_.medium(17);
    float callTagW = callTag->measure("SIMULATED LTE CALL", 2.0f);
    callTag->draw(canvas_, "SIMULATED LTE CALL", 360 - callTagW / 2, 93,
                  Color(255, 255, 255, 130), 2.0f);
    auto state = sys_.telephony.state();
    std::string number = sys_.telephony.number();
    const Contact* contact = sys_.contacts.byNumber(number);
    std::string name = contact ? contact->name : "Unknown caller";
    Color avatar = palette::avatarColor(contact ? contact->colorIndex : 2);
    canvas_.fillCircle(360, 292, 104, avatar);
    char ib[4];
    initialsFor(name, ib, sizeof(ib));
    fonts_.light(82)->drawCenter(canvas_, ib, Rect(360 - 104, 292 - 90, 208, 180), Color::hex(0xf5f8f9));
    fonts_.light(48)->drawCenter(canvas_, name, Rect(0, 430, 720, 70), Color::hex(0xf6f8f9));
    fonts_.regular(25)->drawCenter(canvas_, number, Rect(0, 500, 720, 38), Color(255, 255, 255, 155));

    std::string status;
    if (state == TelephonyService::State::Dialing) status = "Calling...";
    else if (state == TelephonyService::State::Incoming) status = "Incoming call";
    else if (state == TelephonyService::State::Active) status = durationText(sys_.telephony.durationSec());
    else if (state == TelephonyService::State::Ended) status = "Call ended";
    fonts_.medium(26)->drawCenter(canvas_, status, Rect(0, 560, 720, 44),
                                 state == TelephonyService::State::Incoming ? theme_.accent :
                                 Color(255, 255, 255, 180));

    // Pulsing answer rings for an incoming call.
    if (state == TelephonyService::State::Incoming) {
        float pulse = 1.f + 0.08f * std::sin((float)(nowMs_ % 1600) / 1600.f * 6.28318f);
        canvas_.strokeCircle(520, 1000, 86 * pulse, Color(153, 204, 0, 90), 3);
        canvas_.fillCircle(200, 1000, 76, Color::hex(0xcc0000));
        canvas_.fillCircle(520, 1000, 76, Color::hex(0x669900));
        drawIcon(canvas_, Icon::CallEnd, Rect(200 - 34, 1000 - 34, 68, 68), Color::hex(0xffffff), 3);
        drawIcon(canvas_, Icon::Phone, Rect(520 - 34, 1000 - 34, 68, 68), Color::hex(0xffffff), 3);
        fonts_.regular(20)->drawCenter(canvas_, "Decline", Rect(200 - 100, 1086, 200, 30), Color(255, 255, 255, 190));
        fonts_.regular(20)->drawCenter(canvas_, "Answer", Rect(520 - 100, 1086, 200, 30), Color(255, 255, 255, 190));
        if (ui.pointer.pressed && std::hypot(ui.pointer.x - 200, ui.pointer.y - 1000) <= 84) {
            sys_.telephony.decline();
        } else if (ui.pointer.pressed && std::hypot(ui.pointer.x - 520, ui.pointer.y - 1000) <= 84) {
            sys_.telephony.answer();
            locked_ = false;
            showCallUI_ = true;
        }
    } else if (state != TelephonyService::State::Ended) {
        struct Ctrl { float x; Icon icon; const char* label; bool* toggle; };
        Ctrl ctrls[] = {{170, Icon::Mute, "Mute", &muted_}, {550, Icon::Speaker, "Speaker", &speaker_}};
        for (auto& ctl : ctrls) {
            bool on = *ctl.toggle;
            canvas_.fillCircle(ctl.x, 870, 48, on ? theme_.accent.withAlpha(65) : Color(255, 255, 255, 18));
            drawIcon(canvas_, ctl.icon, Rect(ctl.x - 24, 846, 48, 48),
                     on ? theme_.accent : Color(240, 245, 248, 210), 2.2f);
            fonts_.regular(18)->drawCenter(canvas_, ctl.label, Rect(ctl.x - 80, 926, 160, 26),
                                          Color(255, 255, 255, 150));
            if (ui.pointer.pressed && std::hypot(ui.pointer.x - ctl.x, ui.pointer.y - 870) < 56) {
                *ctl.toggle = !*ctl.toggle;
            }
        }
        canvas_.fillCircle(360, 1010, 78, Color::hex(0xcc0000));
        canvas_.strokeCircle(360, 1010, 84, Color(255, 255, 255, 25), 2);
        drawIcon(canvas_, Icon::CallEnd, Rect(360 - 34, 1010 - 34, 68, 68), Color::hex(0xffffff), 3);
        fonts_.regular(20)->drawCenter(canvas_, "End call", Rect(0, 1096, 720, 30), Color(255, 255, 255, 190));
        if (ui.pointer.pressed && std::hypot(ui.pointer.x - 360, ui.pointer.y - 1010) <= 86) {
            sys_.telephony.hangup();
        }
    } else {
        fonts_.regular(22)->drawCenter(canvas_, "Returning...", Rect(0, 760, 720, 34),
                                      Color(255, 255, 255, 100));
    }
    fonts_.regular(16)->drawCenter(canvas_, "No real cellular service is used by this call",
                                  Rect(0, 1150, 720, 26), Color(255, 255, 255, 70));
}

void Shell::drawAlarmScreen(UI& ui) {
    canvas_.gradientV(Rect(0, 0, 720, 1280), Color::hex(0x0b2d40), Color::hex(0x01060a));
    for (int i = 7; i >= 1; i--) canvas_.fillCircle(360, 470, 190 + i * 42, Color(51, 181, 229, 4));
    AlarmService::Alarm* a = sys_.alarms.ringingAlarm();
    fonts_.medium(20)->drawCenter(canvas_, "S I M U L A T E D   A L A R M", Rect(0, 120, 720, 30),
                                 theme_.accent);
    time_t tv = (time_t)(epochMs_ / 1000);
    struct tm tm {};
    localtime_r(&tv, &tm);
    char clock[24];
    strftime(clock, sizeof(clock), sys_.settings.getBool("use_24h", false) ? "%H:%M" : "%-I:%M", &tm);
    fonts_.thin(128)->drawCenter(canvas_, clock, Rect(0, 250, 720, 160), Color::hex(0xf5f8f9));
    fonts_.regular(28)->drawCenter(canvas_, a ? a->label : "Alarm", Rect(0, 430, 720, 40),
                                 Color(255, 255, 255, 200));
    drawIcon(canvas_, Icon::Alarm, Rect(330, 520, 60, 60), Color(255, 255, 255, 120), 2.4f);
    Rect snooze(90, 930, 250, 98), dismiss(380, 930, 250, 98);
    canvas_.gradientV(snooze, theme_.buttonTop, theme_.buttonBottom);
    canvas_.strokeRoundRect(snooze, 4, theme_.buttonBorder, 2);
    canvas_.gradientV(dismiss, theme_.buttonTop, theme_.buttonBottom);
    canvas_.strokeRoundRect(dismiss, 4, theme_.buttonBorder, 2);
    fonts_.medium(28)->drawCenter(canvas_, "Snooze 5 min", snooze, theme_.buttonText);
    fonts_.medium(28)->drawCenter(canvas_, "Dismiss", dismiss, theme_.buttonText);
    if (ui.pointer.pressed && snooze.contains(ui.pointer.x, ui.pointer.y)) {
        sys_.alarms.snooze(5);
        sys_.notifications.removeByApp("clock");
    }
    if (ui.pointer.pressed && dismiss.contains(ui.pointer.x, ui.pointer.y)) {
        sys_.alarms.dismiss();
        sys_.notifications.removeByApp("clock");
    }
    fonts_.regular(16)->drawCenter(canvas_, "flowOS clock · simulated alarm",
                                  Rect(0, 1200, 720, 26), Color(255, 255, 255, 70));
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
