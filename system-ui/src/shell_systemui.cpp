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
    fonts_.regular(27)->drawCenter(canvas_, ui.dateText(), Rect(0, 315, 720, 42), Color::hex(0xd5dde1));
    fonts_.regular(21)->drawCenter(canvas_, sys_.settings.get("owner_name", "flowOS User") + " · flowOS 1.0",
                                  Rect(0, 360, 720, 32), Color(255, 255, 255, 140));
    if (auto* next = sys_.alarms.nextAlarm(epochMs_ / 1000)) {
        char b[40];
        std::snprintf(b, sizeof(b), "%d:%02d %s", next->hour % 12 == 0 ? 12 : next->hour % 12,
                      next->minute, next->hour < 12 ? "AM" : "PM");
        Rect a(230, 402, 260, 34);
        drawIcon(canvas_, Icon::Alarm, Rect(a.x - 34, a.y + 2, 28, 28), Color(255, 255, 255, 160), 2);
        fonts_.regular(20)->draw(canvas_, b, a.x, a.y + 24, Color(255, 255, 255, 160));
    }

    // Unlock ring.
    float cx = 360, cy = 842 + (float)lockRingDrag_;
    float fade = 1.f - std::min(1.f, std::fabs((float)lockRingDrag_) / 230.f);
    for (int i = 0; i < 4; i++) {
        canvas_.strokeCircle(cx, cy, 94 + i * 6, theme_.accent.withAlpha((uint8_t)(10 * fade)), 2);
    }
    canvas_.strokeCircle(cx, cy, 94, Color(235, 245, 250, (uint8_t)(210 * fade)), 3);
    canvas_.fillCircle(cx, cy, 68, Color(0, 0, 0, (uint8_t)(70 * fade)));
    drawIcon(canvas_, Icon::Lock, Rect(cx - 35, cy - 35, 70, 70),
             Color(245, 250, 252, (uint8_t)(235 * fade)), 3);
    drawIcon(canvas_, Icon::ChevronUp, Rect(cx - 22, cy - 160, 44, 42),
             Color(255, 255, 255, (uint8_t)(110 * fade)), 2.4f);
    fonts_.regular(18)->drawCenter(canvas_, "Slide up to unlock",
                                  Rect(0, 1020, 720, 28), Color(255, 255, 255, (uint8_t)(130 * fade)));

    // Lock screen shortcuts.
    struct Shortcut { float x; Icon icon; const char* label; const char* app; };
    Shortcut shortcuts[] = {{160, Icon::Phone, "Phone", "phone"}, {560, Icon::Camera, "Gallery", "gallery"}};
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
    drawIcon(canvas_, icon, box, Color(232, 236, 238, 235), 2.f);
}

void Shell::drawStatusBar(UI& ui) {
    (void)ui;
    canvas_.fillRect(Rect(0, 0, 720, 48), Color::hex(0x000000));
    canvas_.gradientV(Rect(0, 0, 720, 20), Color(255, 255, 255, 9), Color(255, 255, 255, 0));
    int ix = 18;
    int shown = 0;
    for (auto& n : sys_.notifications.all()) {
        if (shown >= 4) break;
        drawNotificationIcon(ui, n, Rect(ix, 11, 26, 26));
        ix += 34;
        shown++;
    }
    if (sys_.telephony.state() != TelephonyService::State::Idle) {
        drawIcon(canvas_, Icon::Phone, Rect(ix, 11, 26, 26), Color(220, 226, 230, 220), 2.f);
    }
    // Right-side cluster: clock, battery, LTE, signal.
    std::string clock = ui.clockText(false);
    Font* cf = fonts_.regular(22);
    float right = 702;
    float clockW = cf->measure(clock);
    cf->drawRightCenter(canvas_, clock, right, Rect(0, 0, 720, 48), Color::hex(0xdedede));
    float batteryRight = right - clockW - 12;
    float bw = 30, bh = 15, by = 17;
    Rect batt(batteryRight - bw, by, bw, bh);
    canvas_.strokeRect(batt, Color(222, 226, 228, 220), 2);
    canvas_.fillRect(Rect(batt.right(), by + 5, 3, 5), Color(222, 226, 228, 220));
    float level = std::clamp((float)sys_.battery.state.level / 100.f, 0.f, 1.f);
    Color fill = sys_.battery.state.level <= 15 ? Color::hex(0xef5350) : Color::hex(0xdde3e6);
    canvas_.fillRect(Rect(batt.x + 3, batt.y + 3, (batt.w - 6) * level, batt.h - 6), fill);

    const auto& net = sys_.network.state();
    float batteryLeft = batt.x;
    bool showLte = net.registered && !net.airplane;
    float lteRight = batteryLeft - 14;
    if (net.roaming) {
        fonts_.medium(17)->drawRightCenter(canvas_, "R", lteRight - 4,
                                           Rect(0, 0, 720, 48), Color::hex(0xffbb33));
        lteRight -= 24;
    }
    if (showLte) {
        Font* lf = fonts_.medium(16);
        std::string tech = net.tech.empty() ? "LTE" : net.tech;
        float w = lf->measure(tech);
        lf->drawRightCenter(canvas_, tech, lteRight, Rect(0, 0, 720, 48),
                            net.dataEnabled ? Color(220, 226, 230, 230) : Color(140, 148, 152, 200));
        lteRight -= w + 9;
    }
    float sigRight = lteRight;
    if (net.airplane) {
        drawIcon(canvas_, Icon::Airplane, Rect(sigRight - 30, 11, 26, 26), Color(220, 226, 230, 230), 2);
    } else {
        for (int i = 0; i < 4; i++) {
            int h = 5 + i * 4;
            int bx = (int)sigRight - 30 + i * 8;
            Color col = (i < net.signalBars && net.registered) ? Color(222, 226, 228, 235) : Color(116, 124, 128, 180);
            canvas_.fillRect(Rect(bx, 36 - h, 5, h), col);
        }
        if (!net.registered) {
            canvas_.line(sigRight - 28, 15, sigRight - 2, 36, Color(235, 90, 80, 220), 2);
        }
    }
    canvas_.fillRect(Rect(0, 47, 720, 1), Color(255, 255, 255, 20));
}

void Shell::drawNavigationBar(UI& ui) {
    (void)ui;
    if (sys_.alarms.ringing()) return;
    canvas_.fillRect(Rect(0, 1184, 720, 96), Color::hex(0x000000));
    canvas_.gradientV(Rect(0, 1184, 720, 18), Color(255, 255, 255, 8), Color(255, 255, 255, 0));
    canvas_.fillRect(Rect(0, 1184, 720, 1), Color(255, 255, 255, 18));
    struct Btn { int id; float cx; Icon icon; };
    Btn buttons[] = {{1, 254, Icon::Back}, {2, 360, Icon::Home}, {3, 466, Icon::Recents}};
    for (auto& b : buttons) {
        bool pressed = (navDownButton_ == b.id) ||
                       (ui_.pointer.down && std::abs(ui_.pointer.x - b.cx) < 56 &&
                        ui_.pointer.y >= 1184);
        if (pressed) canvas_.fillCircle(b.cx, 1232, 38, theme_.accent.withAlpha(28));
        Color col = b.id == 2 ? Color(242, 246, 248) : Color(196, 202, 205);
        if (navDownButton_ == b.id) col = theme_.accent;
        drawIcon(canvas_, b.icon, Rect(b.cx - 27, 1205, 54, 54), col, 2.8f);
    }
}

void Shell::drawShade(UI& ui) {
    float open = std::clamp(shade_, 0.f, 1.f);
    if (open <= 0.015f) return;
    Rect shadeArea(0, 48, 720, 1136);
    float visibleH = 1136.f * open;
    canvas_.pushClip(Rect(0, 48, 720, visibleH));
    canvas_.gradientV(shadeArea, Color::hex(0x141414), Color::hex(0x090909));
    canvas_.fillRect(Rect(0, 48, 720, visibleH), Color(0, 0, 0, 30));
    // Accent at the bottom edge of the revealed panel.
    canvas_.fillRect(Rect(0, 48 + visibleH - 2, 720, 2), theme_.accent.withAlpha(180));

    Font* timeFont = fonts_.light(54);
    timeFont->draw(canvas_, ui.clockText(false), 32, 48 + 84, Color::hex(0xf4f4f4));
    fonts_.regular(22)->draw(canvas_, ui.dateText(), 34, 48 + 126, Color::hex(0x9ea6a9));
    Font* carrierFont = fonts_.medium(22);
    carrierFont->drawRightCenter(canvas_, sys_.network.carrierBanner(), 690,
                                 Rect(0, 48 + 58, 720, 30), Color::hex(0xe6e6e6));
    fonts_.regular(15)->drawRightCenter(canvas_, "SIMULATED NETWORK", 690,
                                       Rect(0, 48 + 92, 720, 24), theme_.accent);
    // Settings gear.
    Rect gear(636, 48 + 126, 58, 58);
    canvas_.fillCircle(gear.cx(), gear.cy(), 24, Color(255, 255, 255, 14));
    drawIcon(canvas_, Icon::Settings, Rect(gear.cx() - 18, gear.cy() - 18, 36, 36),
             Color(220, 225, 228, 220), 2.1f);
    bool full = open > 0.93f;
    if (ui.pointer.pressed && full && gear.contains(ui.pointer.x, ui.pointer.y)) {
        shadeOpen_ = false;
        openSettings("");
        return;
    }
    if (ui.pointer.pressed && full && Rect(0, 48 + 50, 630, 100).contains(ui.pointer.x, ui.pointer.y)) {
        shadeOpen_ = false;
        openSettings("mobile");
        return;
    }
    canvas_.fillRect(Rect(32, 48 + 196, 656, 1), Color(255, 255, 255, 24));

    float y = 48 + 214;
    int shown = 0;
    bool acted = false;
    // Ongoing call item stays visible when the call screen is hidden.
    if (sys_.telephony.state() != TelephonyService::State::Idle && shown < 6) {
        Rect row(0, y, 720, 106);
        bool down = ui.pointer.down && row.contains(ui.pointer.x, ui.pointer.y);
        if (down) canvas_.fillRect(row, Color(255, 255, 255, 10));
        drawAppIcon(canvas_, "phone", Rect(24, y + 22, 60, 60));
        fonts_.medium(26)->draw(canvas_, "Ongoing simulated call", 106, y + 40, Color::hex(0xf1f1f1));
        fonts_.regular(22)->draw(canvas_, sys_.telephony.displayName() + " · " +
                                 durationText(sys_.telephony.durationSec()), 106, y + 72,
                                 Color::hex(0x9da6aa));
        fonts_.regular(18)->drawRightCenter(canvas_, "LTE", 690, Rect(0, y + 20, 720, 26),
                                           theme_.accent);
        canvas_.fillRect(Rect(32, y + 105, 656, 1), Color(255, 255, 255, 18));
        if (ui.pointer.pressed && full && row.contains(ui.pointer.x, ui.pointer.y)) {
            showCallUI_ = true;
            shadeOpen_ = false;
            acted = true;
        }
        y += 106;
        shown++;
    }
    for (auto& n : sys_.notifications.all()) {
        if (shown >= 6) break;
        Rect row(0, y, 720, 106);
        bool full = shade_ > 0.93f;
        bool down = ui.pointer.down && row.contains(ui.pointer.x, ui.pointer.y);
        if (down) canvas_.fillRect(row, Color(255, 255, 255, 9));
        drawAppIcon(canvas_, n.appId, Rect(24, y + 21, 60, 60));
        Font* tf = fonts_.medium(26);
        Font* sf = fonts_.regular(22);
        tf->draw(canvas_, tf->ellipsize(n.title, 430), 106, y + 40, Color::hex(0xf2f2f2));
        sf->draw(canvas_, sf->ellipsize(n.text, 470), 106, y + 71, Color::hex(0x9ea6aa));
        fonts_.regular(18)->drawRightCenter(canvas_, formatRelative(n.time, epochMs_), 690,
                                           Rect(0, y + 17, 720, 24), Color(255, 255, 255, 120));
        canvas_.fillRect(Rect(32, y + 105, 656, 1), Color(255, 255, 255, 16));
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
        y += 106;
        shown++;
    }
    if (!acted && sys_.notifications.count() == 0 && sys_.telephony.state() == TelephonyService::State::Idle) {
        fonts_.regular(24)->drawCenter(canvas_, "No notifications",
                                      Rect(0, 48 + 300, 720, 40), Color(255, 255, 255, 90));
    }
    // Clear all.
    if (shown > 0) {
        Rect clear(470, 48 + 1020, 220, 52);
        bool down = ui.pointer.down && clear.contains(ui.pointer.x, ui.pointer.y);
        if (down) canvas_.fillRect(clear, Color(255, 255, 255, 12));
        fonts_.medium(20)->drawRightCenter(canvas_, "CLEAR ALL", 690, clear,
                                           theme_.accent);
        if (ui.pointer.pressed && full && clear.contains(ui.pointer.x, ui.pointer.y)) {
            int callKept = sys_.telephony.state() != TelephonyService::State::Idle ? 1 : 0;
            (void)callKept;
            sys_.clearNotifications();
        }
    }
    fonts_.regular(16)->drawCenter(canvas_, "Cellular connectivity is simulated by flowOS",
                                  Rect(0, 48 + 1080, 720, 28), Color(255, 255, 255, 65));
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
    Font* head = fonts_.medium(22);
    head->draw(canvas_, "RECENT APPS", 32, 92, theme_.accent, 2.0f);
    fonts_.regular(18)->draw(canvas_, "Swipe up or down · tap to open", 32, 122,
                             Color(255, 255, 255, 100));

    if (recentOrder_.empty()) {
        fonts_.regular(24)->drawCenter(canvas_, "No recent apps",
                                      Rect(0, 400, 720, 40), Color(255, 255, 255, 100));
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
        canvas_.strokeCircle(520, 1000, 86 * pulse, Color(93, 206, 110, 80), 3);
        canvas_.fillCircle(200, 1000, 76, Color::hex(0xc63b32));
        canvas_.fillCircle(520, 1000, 76, Color::hex(0x3f9a4b));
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
        canvas_.fillCircle(360, 1010, 78, Color::hex(0xc63b32));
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
    canvas_.strokeRoundRect(snooze, 5, theme_.buttonBorder, 2);
    canvas_.gradientV(dismiss, Color::hex(0x42c4ee), Color::hex(0x0c93bd));
    canvas_.strokeRoundRect(dismiss, 5, Color::hex(0x9fe4fa), 2);
    fonts_.medium(26)->drawCenter(canvas_, "Snooze 5 min", snooze, theme_.buttonText);
    fonts_.medium(26)->drawCenter(canvas_, "Dismiss", dismiss, Color::hex(0x062937));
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
    canvas_.fillRect(Rect(0, 0, 720, 1280), Color(0, 0, 0, 150));
    Rect panel(140, 430, 440, 380);
    canvas_.shadowAround(panel, 12, 210);
    canvas_.fillRoundRect(panel, 4, Color::hex(0x1b1b1b));
    canvas_.strokeRect(panel, theme_.dialogBorder, 1);
    canvas_.fillRect(Rect(panel.x, panel.y, panel.w, 3), theme_.accent);
    fonts_.medium(25)->draw(canvas_, "Device options", panel.x + 24, panel.y + 52, Color(242, 242, 242));
    struct Row { Icon icon; std::string label; int action; };
    Row rows[] = {{Icon::Airplane, "Airplane mode", 1},
                  {Icon::Power, "Power off", 2},
                  {Icon::Reboot, "Reboot", 3}};
    float y = panel.y + 88;
    for (auto& row : rows) {
        Rect r(panel.x, y, panel.w, 88);
        bool down = ui.pointer.down && r.contains(ui.pointer.x, ui.pointer.y);
        if (down) canvas_.fillRect(r, Color(255, 255, 255, 10));
        canvas_.fillRect(Rect(r.x + 24, y + 43, 44, 44), Color(255, 255, 255, 12));
        drawIcon(canvas_, row.icon, Rect(r.x + 32, y + 51, 28, 28), Color(225, 230, 233, 220), 2);
        fonts_.regular(27)->draw(canvas_, row.label, r.x + 96, y + 52, Color(242, 242, 242));
        if (row.action == 1) {
            bool air = sys_.network.state().airplane;
            Rect sw(panel.right() - 112, y + 27, 80, 34);
            canvas_.fillRoundRect(sw, 17, air ? theme_.accent : Color::hex(0x4a4a4a));
            float kx = air ? sw.right() - 17 : sw.x + 17;
            canvas_.fillCircle(kx, sw.cy(), 14, Color(245, 245, 245));
        } else {
            drawIcon(canvas_, Icon::ChevronRight, Rect(panel.right() - 46, y + 32, 26, 26),
                     Color(255, 255, 255, 90), 2);
        }
        canvas_.fillRect(Rect(r.x + 24, y + 87, r.w - 48, 1), Color(255, 255, 255, 18));
        if (ui.pointer.pressed && r.contains(ui.pointer.x, ui.pointer.y)) {
            if (row.action == 1) {
                sys_.network.setAirplane(!sys_.network.state().airplane);
            } else if (row.action == 2) {
                requestPowerOff();
                return;
            } else if (row.action == 3) {
                requestReboot();
                return;
            }
        }
        y += 88;
    }
    if (ui.pointer.pressed && !panel.contains(ui.pointer.x, ui.pointer.y)) {
        powerMenu_ = false;
    }
}

}  // namespace flowos
