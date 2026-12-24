#include "apps.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <ctime>

#include "shell.h"
#include "ui.h"

using namespace holo;

namespace flowos {
namespace {
std::string alarmTime(const AlarmService::Alarm& a, bool h24) {
    char b[24];
    int h = a.hour % 12;
    if (h == 0) h = 12;
    if (h24) std::snprintf(b, sizeof(b), "%02d:%02d", a.hour, a.minute);
    else std::snprintf(b, sizeof(b), "%d:%02d %s", h, a.minute, a.hour < 12 ? "AM" : "PM");
    return b;
}
std::string msClock(int64_t ms) {
    if (ms < 0) ms = 0;
    int mins = (int)(ms / 60000);
    int secs = (int)((ms / 1000) % 60);
    int cs = (int)((ms / 10) % 100);
    char b[32];
    std::snprintf(b, sizeof(b), "%02d:%02d.%02d", mins, secs, cs);
    return b;
}
std::string timerClock(int totalSeconds) {
    totalSeconds = std::max(0, totalSeconds);
    char b[24];
    std::snprintf(b, sizeof(b), "%02d:%02d", totalSeconds / 60, totalSeconds % 60);
    return b;
}
}  // namespace

void ClockApp::onResume() {
    int t = 0;
    std::string req = shell().requestedSection();
    if (!req.empty()) {
        try { t = std::stoi(req); } catch (...) { t = 0; }
        tab_ = std::clamp(t, 0, 3);
    }
}

bool ClockApp::onBack() {
    if (editing_) { editing_ = false; return true; }
    return false;
}

void ClockApp::draw(UI& ui) {
    // Holo Clock (desk clock/alarms) uses dark surfaces with blue accents.
    if (!ui.theme.dark) ui.theme = holo::Theme::holoDark();
    Canvas& c = ui.c;
    c.clear(ui.theme.window);
    if (editing_) { drawAlarmEditor(ui); return; }

    std::vector<ActionItem> actions;
    if (tab_ == 0) {
        actions.push_back({Icon::Add, "Add alarm", [this] {
            edit_ = {};
            edit_.hour = 7;
            edit_.minute = 0;
            edit_.label = "Alarm";
            edit_.enabled = true;
            editLabel_ = edit_.label;
            editing_ = true;
            adding_ = true;
        }});
    }
    ui.actionBar(Rect(0, 48, 720, 96), "Clock", false, actions);
    int tab = tab_;
    if (ui.tabBar(Rect(0, 144, 720, 96), {"ALARMS", "CLOCK", "STOPWATCH", "TIMER"}, tab))
        tab_ = tab;
    float top = 240;
    switch (tab_) {
        case 0: drawAlarms(ui); break;
        case 1: drawClock(ui); break;
        case 2: drawStopwatch(ui); break;
        default: drawTimer(ui); break;
    }
    (void)c; (void)top;
}

void ClockApp::drawAlarms(UI& ui) {
    Canvas& c = ui.c;
    auto& alarms = shell().system().alarms;
    auto& sys = shell().system();
    float contentH = std::max(944.f, 232.f + alarms.alarms().size() * 112.f);
    float y = ui.beginScroll(UI::id("clock.alarm.scroll"), Rect(0, 240, 720, 944), contentH, 0);
    auto* next = alarms.nextAlarm(sys.epochMs() / 1000);
    if (next) {
        Rect card(28, y + 10, 664, 118);
        c.fillRoundRect(card, 4, Color(255, 255, 255, 8));
        c.strokeRoundRect(card, 4, Color(255, 255, 255, 24), 1);
        ui.font(18)->draw(c, "NEXT ALARM", card.x + 22, card.y + 38, ui.theme.accent, 1.4f);
        ui.light(44)->draw(c, alarmTime(*next, sys.settings.getBool("use_24h", false)),
                          card.x + 22, card.y + 90, ui.theme.textPrimary);
        ui.font(20)->drawRightCenter(c, next->label, card.right() - 22,
                                    Rect(card.x, card.y + 56, card.w, 32), ui.theme.textSecondary);
        y += 132;
    } else {
        ui.font(20)->drawCenter(c, "No alarms enabled", Rect(0, y + 20, 720, 34),
                               ui.theme.textSecondary);
        y += 56;
    }
    if (alarms.alarms().empty()) {
        ui.font(24)->drawCenter(c, "Tap + to add an alarm", Rect(0, y + 260, 720, 40),
                               ui.theme.textSecondary);
    }
    for (auto& a : alarms.alarms()) {
        Rect row(0, y, 720, 112);
        if (ui.pointer.down && row.contains(ui.pointer.x, ui.pointer.y))
            c.fillRect(row, ui.theme.rowPressed);
        ui.light(46)->draw(c, alarmTime(a, sys.settings.getBool("use_24h", false)),
                          32, y + 68, a.enabled ? ui.theme.textPrimary : ui.theme.textDisabled);
        ui.font(21)->draw(c, a.label, 32, y + 94,
                          a.enabled ? ui.theme.textSecondary : ui.theme.textDisabled);
        bool val = a.enabled;
        Rect sw(496, y + 27, 192, 58);
        if (ui.switchControl(UI::id("clock.alarm.sw.") + a.id, sw, val)) {
            alarms.setEnabled(a.id, val);
        }
        if (ui.tap(UI::id("clock.alarm.row.") + a.id, Rect(0, y, 488, 112))) {
            edit_ = a;
            editLabel_ = a.label;
            editing_ = true;
            adding_ = false;
        }
        c.fillRect(Rect(28, y + 111, 664, 1), ui.theme.divider);
        y += 112;
    }
    ui.endScroll();
}

void ClockApp::drawClock(UI& ui) {
    Canvas& c = ui.c;
    auto& sys = shell().system();
    time_t tv = (time_t)(sys.epochMs() / 1000);
    struct tm tm {};
    localtime_r(&tv, &tm);
    float cx = 360, cy = 500;
    c.fillCircle(cx, cy, 214, Color(255, 255, 255, 8));
    c.strokeCircle(cx, cy, 208, Color(255, 255, 255, 110), 3);
    for (int i = 0; i < 60; i++) {
        float a = i * 6.28318f / 60.f - 1.5708f;
        float r1 = (i % 5 == 0) ? 182.f : 191.f;
        Color col = (i % 5 == 0) ? Color(240, 245, 247, 200) : Color(240, 245, 247, 90);
        c.line(cx + std::cos(a) * r1, cy + std::sin(a) * r1,
               cx + std::cos(a) * 202, cy + std::sin(a) * 202, col, i % 5 == 0 ? 3.f : 1.5f);
    }
    auto hand = [&](float angle, float len, Color color, float width) {
        float a = angle - 3.14159265f / 2.f;
        c.line(cx, cy, cx + std::cos(a) * len, cy + std::sin(a) * len, color, width);
    };
    hand((tm.tm_hour % 12 + tm.tm_min / 60.f) * 6.28318f / 12.f, 108, Color(244, 247, 248), 7);
    hand((tm.tm_min + tm.tm_sec / 60.f) * 6.28318f / 60.f, 158, Color(244, 247, 248), 4);
    hand(tm.tm_sec * 6.28318f / 60.f, 172, ui.theme.accent, 2);
    c.fillCircle(cx, cy, 8, ui.theme.accent);
    char timebuf[32];
    std::strftime(timebuf, sizeof(timebuf), sys.settings.getBool("use_24h", false) ? "%H:%M" : "%-I:%M %p", &tm);
    ui.light(72)->drawCenter(c, timebuf, Rect(0, 750, 720, 100), ui.theme.textPrimary);
    char datebuf[64];
    std::strftime(datebuf, sizeof(datebuf), "%A, %B %d", &tm);
    ui.font(24)->drawCenter(c, datebuf, Rect(0, 850, 720, 36), ui.theme.textSecondary);
    auto* next = sys.alarms.nextAlarm(sys.epochMs() / 1000);
    if (next) {
        drawIcon(c, Icon::Alarm, Rect(255, 910, 34, 34), ui.theme.accent.withAlpha(200), 2);
        ui.font(24)->draw(c, "Next alarm " + alarmTime(*next, sys.settings.getBool("use_24h", false)),
                          300, 936, ui.theme.textSecondary);
    }
    ui.font(18)->drawCenter(c, "Local time · simulated clock", Rect(0, 980, 720, 28),
                            Color(255, 255, 255, 70));
}

void ClockApp::drawStopwatch(UI& ui) {
    Canvas& c = ui.c;
    int64_t elapsed = stopwatchAccum_ + (stopwatchRunning_ ? (ui.now - stopwatchStart_) : 0);
    ui.thin(96)->drawCenter(c, msClock(elapsed), Rect(0, 260, 720, 130), ui.theme.textPrimary);
    Rect startBtn(90, 480, 250, 84), lapBtn(380, 480, 250, 84);
    if (ui.button(UI::id("clock.sw.start"), startBtn, stopwatchRunning_ ? "Stop" : "Start",
                  stopwatchRunning_ ? UI::ButtonStyle::Danger : UI::ButtonStyle::Primary)) {
        if (stopwatchRunning_) {
            stopwatchAccum_ += ui.now - stopwatchStart_;
            stopwatchRunning_ = false;
        } else {
            stopwatchStart_ = ui.now;
            stopwatchRunning_ = true;
        }
    }
    if (ui.button(UI::id("clock.sw.lap"), lapBtn, stopwatchRunning_ ? "Lap" : "Reset",
                  UI::ButtonStyle::Normal)) {
        if (stopwatchRunning_) {
            int64_t e = stopwatchAccum_ + (ui.now - stopwatchStart_);
            laps_.insert(laps_.begin(), e);
        } else {
            stopwatchAccum_ = 0;
            laps_.clear();
        }
    }
    float y = ui.beginScroll(UI::id("clock.sw.scroll"), Rect(0, 600, 720, 580),
                            std::max(580.f, (float)laps_.size() * 74.f), 0);
    if (laps_.empty()) {
        ui.font(22)->drawCenter(c, "No laps", Rect(0, y + 40, 720, 34), ui.theme.textSecondary);
    }
    int i = 0;
    for (auto lap : laps_) {
        Rect row(0, y, 720, 74);
        ui.font(20)->draw(c, "Lap " + std::to_string(laps_.size() - i), 32, y + 46,
                          ui.theme.textSecondary);
        ui.font(28)->drawRightCenter(c, msClock(lap), 682, Rect(0, y + 14, 720, 50),
                                     ui.theme.textPrimary);
        c.fillRect(Rect(32, y + 73, 656, 1), ui.theme.divider);
        y += 74;
        i++;
    }
    ui.endScroll();
}

void ClockApp::drawTimer(UI& ui) {
    Canvas& c = ui.c;
    int total = timerMinutes_ * 60 + timerSeconds_;
    int remaining = total;
    if (timerRunning_) {
        remaining = (int)std::max<int64_t>(0, (timerEnd_ - ui.now + 999) / 1000);
        if (remaining == 0 && !timerDone_) {
            timerRunning_ = false;
            timerDone_ = true;
            shell().toast("Timer finished");
        }
    }
    ui.thin(96)->drawCenter(c, timerClock(timerDone_ ? 0 : remaining), Rect(0, 260, 720, 130),
                            timerDone_ ? ui.theme.accent : ui.theme.textPrimary);
    if (!timerRunning_) {
        Rect minusM(90, 460, 120, 84), plusM(510, 460, 120, 84);
        if (ui.button(UI::id("clock.timer.minus"), minusM, "- 1 min", UI::ButtonStyle::Normal, timerMinutes_ > 1))
            timerMinutes_--;
        if (ui.button(UI::id("clock.timer.plus"), plusM, "+ 1 min", UI::ButtonStyle::Normal, timerMinutes_ < 99))
            timerMinutes_++;
        ui.font(22)->drawCenter(c, "Duration", Rect(0, 420, 720, 30), ui.theme.textSecondary);
    }
    Rect start(210, 650, 300, 84);
    if (ui.button(UI::id("clock.timer.toggle"), start,
                  timerRunning_ ? "Pause" : (timerDone_ ? "Reset" : "Start"),
                  timerRunning_ ? UI::ButtonStyle::Danger : UI::ButtonStyle::Primary)) {
        if (timerRunning_) {
            timerMinutes_ = remaining / 60;
            timerSeconds_ = remaining % 60;
            timerRunning_ = false;
        } else if (timerDone_) {
            timerDone_ = false;
            timerMinutes_ = 5;
            timerSeconds_ = 0;
        } else {
            timerEnd_ = ui.now + (int64_t)total * 1000;
            timerRunning_ = true;
        }
    }
    if (!timerRunning_ && !timerDone_) {
        Rect reset(210, 760, 300, 74);
        if (ui.button(UI::id("clock.timer.reset"), reset, "Set 5 minutes", UI::ButtonStyle::Normal)) {
            timerMinutes_ = 5;
            timerSeconds_ = 0;
        }
    }
    ui.font(20)->drawCenter(c, timerDone_ ? "Timer complete" : "Simulated timer",
                            Rect(0, 880, 720, 30), ui.theme.textSecondary);
}

void ClockApp::drawAlarmEditor(UI& ui) {
    Canvas& c = ui.c;
    auto& sys = shell().system();
    auto& alarms = sys.alarms;
    ActionItem save{Icon::Check, "Save", [this, &alarms] {
        edit_.label = editLabel_.empty() ? "Alarm" : editLabel_;
        if (adding_) alarms.add(edit_.hour, edit_.minute, edit_.label, edit_.enabled);
        else alarms.update(edit_);
        editing_ = false;
    }, true};
    std::vector<ActionItem> actions{save};
    if (!adding_) {
        actions.push_back({Icon::Delete, "Delete", [this, &alarms] {
            alarms.remove(edit_.id);
            editing_ = false;
        }, true});
    }
    ui.actionBar(Rect(0, 48, 720, 96), adding_ ? "New alarm" : "Edit alarm", true, actions,
                 [this] { editing_ = false; });
    bool h24 = sys.settings.getBool("use_24h", false);
    float y = 220;
    int displayHour = h24 ? edit_.hour : (edit_.hour % 12 == 0 ? 12 : edit_.hour % 12);
    char tb[24];
    std::snprintf(tb, sizeof(tb), "%02d:%02d", displayHour, edit_.minute);
    ui.thin(110)->drawCenter(c, tb, Rect(0, y, 720, 150), ui.theme.textPrimary);
    auto toggleButton = [&](int idv, const Rect& r, const char* label, bool on) {
        bool down = ui.pointer.down && r.contains(ui.pointer.x, ui.pointer.y) && ui.appInputEnabled;
        Color top = down ? ui.theme.buttonPressedTop : ui.theme.buttonTop;
        Color bot = down ? ui.theme.buttonPressedBottom : ui.theme.buttonBottom;
        c.gradientV(r, top, bot);
        c.strokeRoundRect(r, 4, down ? ui.theme.buttonPressedBorder : ui.theme.buttonBorder, 2);
        if (on) c.fillRect(Rect(r.x + 4, r.bottom() - 9, r.w - 8, 5), ui.theme.accent);
        ui.medium(28)->drawCenter(c, label, r, on ? ui.theme.accent : ui.theme.buttonText);
        return ui.tap(idv, r);
    };
    if (!h24) {
        Rect am(270, 380, 84, 56), pm(366, 380, 84, 56);
        if (toggleButton(UI::id("clock.edit.am"), am, "AM", edit_.hour < 12) && edit_.hour >= 12)
            edit_.hour -= 12;
        if (toggleButton(UI::id("clock.edit.pm"), pm, "PM", edit_.hour >= 12) && edit_.hour < 12)
            edit_.hour += 12;
    }
    // Hour and minute steppers (clear of the AM/PM row).
    ui.font(20)->drawCenter(c, "HOUR", Rect(190, 452, 100, 24), ui.theme.textSecondary);
    ui.font(20)->drawCenter(c, "MINUTE", Rect(430, 452, 100, 24), ui.theme.textSecondary);
    Rect hourUp(190, 484, 100, 70), hourDown(190, 566, 100, 70);
    Rect minUp(430, 484, 100, 70), minDown(430, 566, 100, 70);
    if (ui.button(UI::id("clock.edit.hup"), hourUp, "+", UI::ButtonStyle::Normal)) edit_.hour = (edit_.hour + 1) % 24;
    if (ui.button(UI::id("clock.edit.hdown"), hourDown, "-", UI::ButtonStyle::Normal)) edit_.hour = (edit_.hour + 23) % 24;
    if (ui.button(UI::id("clock.edit.mup"), minUp, "+", UI::ButtonStyle::Normal)) edit_.minute = (edit_.minute + 1) % 60;
    if (ui.button(UI::id("clock.edit.mdown"), minDown, "-", UI::ButtonStyle::Normal)) edit_.minute = (edit_.minute + 59) % 60;

    ui.font(20)->draw(c, "LABEL", 70, 664, ui.theme.accent, 1.4f);
    ui.textField(UI::id("clock.edit.label"), Rect(70, 676, 580, 64), editLabel_, "Alarm label");
    bool en = edit_.enabled;
    ui.font(24)->draw(c, "Enabled", 70, 818, ui.theme.textPrimary);
    if (ui.switchControl(UI::id("clock.edit.enabled"), Rect(488, 786, 192, 58), en))
        edit_.enabled = en;
    ui.font(19)->draw(c, "Alarms are simulated and use the flowOS clock.", 70, 900,
                      ui.theme.textSecondary);
}

}  // namespace flowos
