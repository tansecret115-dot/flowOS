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
std::string clockText12(int hour, int minute, bool h24, bool* pm = nullptr) {
    if (pm) *pm = hour >= 12;
    char b[24];
    if (h24) {
        std::snprintf(b, sizeof(b), "%02d:%02d", hour, minute);
    } else {
        int h = hour % 12;
        if (h == 0) h = 12;
        std::snprintf(b, sizeof(b), "%d:%02d", h, minute);
    }
    return b;
}
const char* kDayShort[7] = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};
const char* kDayLong[7] = {"Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday"};
std::string repeatSummary(int days) {
    days &= 0x7f;
    if (days == 0) return "Never";
    if (days == 0x7f) return "Every day";
    int bits = 0;
    for (int i = 0; i < 7; i++) if (days & (1 << i)) bits++;
    std::string out;
    for (int i = 0; i < 7; i++) {
        if (!(days & (1 << i))) continue;
        if (!out.empty()) out += ", ";
        out += bits == 1 ? kDayLong[i] : kDayShort[i];
    }
    return out;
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
void drawCheckVisual(Canvas& c, const UI& ui, const Rect& box, bool checked) {
    const float side = std::min(box.w, box.h);
    Rect b(box.x + (box.w - side) * 0.5f, box.y + (box.h - side) * 0.5f, side, side);
    Rect frame = b.inset(side * 0.14f);
    if (checked) {
        c.strokeRect(frame, ui.theme.accent.withAlpha(34), 2);
        drawIcon(c, Icon::Check, b.inset(side * 0.04f), ui.theme.accent, side * 0.12f);
    } else {
        c.strokeRect(frame, Color(0xcc, 0xcc, 0xcc, 150), 2);
    }
}
}  // namespace

void ClockApp::onResume() {
    std::string req = shell().requestedSection();
    editing_ = false;
    modal_ = Modal::None;
    if (req.empty()) return;
    if (req == "0") view_ = View::Alarms;
    else if (req == "1") view_ = View::Desk;
    else if (req == "2") view_ = View::Stopwatch;
    else if (req == "3") view_ = View::Timer;
}

bool ClockApp::onBack() {
    if (modal_ != Modal::None) { modal_ = Modal::None; return true; }
    if (editing_) {
        editing_ = false;
        view_ = View::Alarms;
        shell().ui().clearFocus();
        shell().ui().hideKeyboard();
        return true;
    }
    if (view_ == View::Desk) return false;
    if (view_ == View::Alarms) { view_ = View::Desk; return true; }
    view_ = View::Alarms;
    return true;
}

void ClockApp::openEditor(const AlarmService::Alarm* existing) {
    modal_ = Modal::None;
    if (existing) {
        edit_ = *existing;
        adding_ = false;
        editLabel_ = existing->label;
        editRepeat_ = existing->repeatDays;
    } else {
        edit_ = {};
        edit_.hour = 7;
        edit_.minute = 0;
        edit_.enabled = true;
        adding_ = true;
        editLabel_.clear();
        editRepeat_ = 0;
    }
    editVibrate_ = true;
    editRingtone_ = "Silent";
    editing_ = true;
    view_ = View::Alarms;
    shell().ui().clearFocus();
    shell().ui().hideKeyboard();
}

void ClockApp::draw(UI& ui) {
    // Stock DeskClock is a fixed Holo Dark app (Theme.Holo.DialogWhenLarge /
    // Theme.Holo.Wallpaper.NoTitleBar / Theme.Holo.NoActionBar).
    if (!ui.theme.dark) ui.theme = holo::Theme::holoDark();
    Canvas& c = ui.c;
    c.clear(Color::hex(0x000000));
    if (editing_) { drawAlarmEditor(ui); return; }
    switch (view_) {
        case View::Desk: drawDesk(ui); break;
        case View::Alarms: drawAlarms(ui); break;
        case View::Settings: drawClockSettings(ui); break;
        case View::Stopwatch: drawStopwatch(ui); break;
        case View::Timer: drawTimer(ui); break;
    }
}

void ClockApp::drawDesk(UI& ui) {
    Canvas& c = ui.c;
    auto& sys = shell().system();
    // Theme.Holo.Wallpaper.NoTitleBar: the launcher wallpaper with FLAG_DIM_BEHIND
    // dimAmount 0.4, then the right-aligned DigitalClock (92dp time, 20dp
    // AM/PM, 15sp date, 15sp next-alarm line with ic_lock_idle_alarm).
    const holo::Image& wall = shell().wallpaper();
    if (wall.ok())
        c.blitScaled(wall.pixels.data(), wall.width, wall.height, Rect(0, 0, 720, 1280));
    else
        c.fillRect(Rect(0, 0, 720, 1280), Color::hex(0x081018));
    c.fillRect(Rect(0, 0, 720, 1280), Color(0, 0, 0, 102));  // dimAmount 0.4

    time_t tv = (time_t)(sys.epochMs() / 1000);
    struct tm tm {};
    localtime_r(&tv, &tm);
    bool h24 = sys.settings.getBool("use_24h", false);
    std::string timeStr = clockText12(tm.tm_hour, tm.tm_min, h24);
    Font* clockF = ui.thin(184);   // time_text_size 92dip
    Font* ampmF = ui.bold(40);     // ampm_text_size 20dip
    Font* dateF = ui.font(30);     // date_text_size 15sp
    Font* nextF = ui.font(30);     // next_alarm_text_size 15sp
    float timeH = clockF->lineHeight();
    float dateH = dateF->lineHeight();
    float nextH = nextF->lineHeight();
    float blockH = timeH + 28 + dateH - 8 + nextH;
    float blockTop = (48.f + 1184.f) * 0.5f - blockH * 0.5f;
    const Color timeCol = Color::hex(0xffffff, 0xE6);     // #E6FFFFFF
    const Color ampmCol = Color::hex(0xffffff, 0x99);     // #99FFFFFF
    const Color dateCol = Color::hex(0xffffff, 0xE6);
    const Color nextCol = Color::hex(0xffffff, 0x99);
    float timeRight = 720.f - 96.f;   // 48dp marginRight equivalent
    float timeBase = blockTop + clockF->ascent();
    float tw = clockF->measure(timeStr);
    clockF->draw(c, timeStr, timeRight - tw, timeBase, timeCol);
    if (!h24) {
        // am_pm: 48dp wide, paddingLeft 4dp, aligned baseline to time digits.
        ampmF->draw(c, tm.tm_hour < 12 ? "AM" : "PM", timeRight + 8, timeBase, ampmCol);
    }
    std::string dateStr = ui.dateText();  // EEEE, MMMM d
    float dateTop = blockTop + timeH + 28;
    float dateW = dateF->measure(dateStr);
    dateF->draw(c, dateStr, 720.f - 96.f - 8.f - dateW, dateTop + dateF->ascent(), dateCol);

    // Next alarm / Set alarm line with the AOSP ic_lock_idle_alarm drawable.
    auto* next = sys.alarms.nextAlarm(sys.epochMs() / 1000);
    std::string nextStr = next ? ("Alarm set: " + alarmTime(*next, h24)) : "Set alarm";
    float nextTop = dateTop + dateH - 8;
    float nw = nextF->measure(nextStr);
    float nextRight = 720.f - 96.f - 8.f;
    float nextX = nextRight - nw;
    nextF->draw(c, nextStr, nextX, nextTop + nextF->ascent(), nextCol);
    Rect iconRect(nextX - 8 - 44, nextTop + (nextH - 44) * 0.5f, 44, 44);
    if (!drawImageAsset(c, "clock/ic_lock_idle_alarm", iconRect))
        drawIcon(c, Icon::Alarm, iconRect, nextCol, 2.2f);
    Rect alarmHit(std::max(0.f, iconRect.x - 16), nextTop - 8,
                  nextRight - std::max(0.f, iconRect.x - 16) + 16, nextH + 16);
    // Generous invisible tap target around the alarm line (the visible TextViews
    // are small; the whole line opens Alarms).
    if (ui.tap(UI::id("clock.desk.alarm"), alarmHit)) view_ = View::Alarms;
}

void ClockApp::drawAlarms(UI& ui) {
    Canvas& c = ui.c;
    auto& sys = shell().system();
    auto& alarms = sys.alarms;
    bool h24 = sys.settings.getBool("use_24h", false);
    std::vector<ActionItem> actions;
    ActionItem more;
    more.icon = Icon::Overflow;
    more.label = "More";
    more.action = [this, &ui] {
        ui.showMenu(600, 144, {
            {Icon::None, "Desk clock", [this] { view_ = View::Desk; }, false, false},
            {Icon::None, "Add alarm", [this] { openEditor(nullptr); }, false, false},
            {Icon::None, "Settings", [this] { view_ = View::Settings; }, false, false},
            {Icon::None, "Stopwatch", [this] { view_ = View::Stopwatch; }, false, false},
            {Icon::None, "Timer", [this] { view_ = View::Timer; }, false, false}
        });
    };
    actions.push_back(more);
    ui.actionBar(Rect(0, 48, 720, 96), "Alarms", false, actions);

    // alarm_clock.xml: fixed "Add alarm" row (listPreferredItemHeight, 68dp
    // left icon column), divider, then the scrolling alarm list.
    const float addH = 136.f;
    Rect addRow(0, 144, 720, addH);
    bool addDown = ui.pointer.down && addRow.contains(ui.pointer.x, ui.pointer.y);
    if (addDown) c.fillRect(addRow, ui.theme.rowPressed);
    drawImageAsset(c, "clock/ic_menu_add", Rect(68 - 32, 144 + addH / 2 - 32, 64, 64));
    ui.font(44)->draw(c, "Add alarm", 136, 144 + addH / 2 + 16, ui.theme.textPrimary);
    if (ui.tap(UI::id("clock.addalarm"), addRow)) openEditor(nullptr);
    c.fillRect(Rect(0, 144 + addH, 720, 2), ui.theme.divider);
    float listTop = 144 + addH + 2;
    float viewH = 1184.f - listTop;
    float contentH = std::max(viewH, (float)alarms.alarms().size() * 136.f);
    float y = ui.beginScroll(UI::id("clock.alarm.scroll"), Rect(0, listTop, 720, viewH),
                             contentH, 0);
    for (auto& a : alarms.alarms()) {
        Rect row(0, y, 720, 136);
        bool down = ui.pointer.down && row.contains(ui.pointer.x, ui.pointer.y);
        if (down) c.fillRect(row, ui.theme.rowPressed);
        // Left 68dp indicator column with the Holo checkbox.
        bool en = a.enabled;
        Rect cb(68 - 22, y + 68 - 22, 44, 44);
        if (ui.pointer.down && Rect(0, y, 136, 136).contains(ui.pointer.x, ui.pointer.y) &&
            !cb.contains(ui.pointer.x, ui.pointer.y)) {
            // Press feedback on the indicator column (DontPressWithParentLayout).
            c.fillRect(Rect(0, y, 136, 136), Color(0x33, 0xb5, 0xe5, 70));
        }
        bool changed = ui.checkbox(UI::id("clock.alarm.sw.") + a.id, cb, en);
        // Also allow tapping anywhere in the 68dp indicator column.
        if (!changed && ui.tap(UI::id("clock.alarm.col.") + a.id, Rect(0, y, 136, 136))) {
            en = !en;
            changed = true;
        }
        if (changed) {
            int aid = a.id;
            alarms.setEnabled(aid, en);
            if (en) shell().toast("Alarm set for " + alarmTime(a, h24));
        }
        c.fillRect(Rect(136, y + 8, 2, 120), ui.theme.divider);
        // DigitalClock: time 18sp, bold 18sp AM/PM, label 14sp bold secondary
        // right-aligned, repeat days 14sp tertiary below.
        std::string tstr = clockText12(a.hour, a.minute, h24);
        Font* tf = ui.font(36);
        Font* af = ui.bold(36);
        Font* lf = ui.bold(28);
        Font* df = ui.font(28);
        bool hasDays = a.repeatDays != 0;
        float th = tf->lineHeight();
        float dh = df->lineHeight();
        float contentHeight = th + (hasDays ? 4 + dh : 0);
        float timeTop = y + (136.f - contentHeight) * 0.5f;
        float base = timeTop + tf->ascent();
        float tx = 136 + 32;
        tf->draw(c, tstr, tx, base, ui.theme.textPrimary);
        float afterTime = tx + tf->measure(tstr) + 12;
        if (!h24) {
            const char* ap = a.hour < 12 ? "AM" : "PM";
            af->draw(c, ap, afterTime, base, ui.theme.textPrimary);
            afterTime += af->measure(ap) + 20;
        }
        std::string label = a.label;
        if (!label.empty()) {
            float labelRight = 720 - 32;
            float avail = std::max(40.f, labelRight - afterTime);
            lf->drawRightCenter(c, lf->ellipsize(label, avail), labelRight,
                                Rect(afterTime, timeTop, avail, th), ui.theme.textSecondary);
        }
        if (hasDays) {
            df->draw(c, repeatSummary(a.repeatDays), tx,
                     timeTop + th + 4 + df->ascent(), Color(255, 255, 255, 130));
        }
        int rowHitId = UI::id("clock.alarm.row.") + a.id;
        bool rowTapped = ui.tap(rowHitId, Rect(136, y, 584, 136));
        bool rowHeld = ui.longPress(rowHitId, row);
        if (rowTapped) openEditor(&a);
        if (rowHeld) {
            AlarmService::Alarm acopy = a;
            int aid = acopy.id;
            bool wasEnabled = acopy.enabled;
            ui.showMenu(ui.pointer.x, ui.pointer.y, {
                {Icon::None, wasEnabled ? "Turn alarm off" : "Turn alarm on",
                 [this, aid, wasEnabled] {
                     shell().system().alarms.setEnabled(aid, !wasEnabled);
                 }, false, false},
                {Icon::Edit, "Edit alarm", [this, acopy] { openEditor(&acopy); }, false, false},
                {Icon::Delete, "Delete alarm", [this, &ui, aid] {
                    ui.showDialog("Delete alarm", "Delete this alarm?",
                                  {{"Cancel", [] {}, false, true},
                                   {"OK", [this, aid] {
                                       shell().system().alarms.remove(aid);
                                   }, true, true}}, true);
                }, true, false}
            });
        }
        c.fillRect(Rect(0, y + 135, 720, 1), Color(255, 255, 255, 30));
        y += 136;
    }
    ui.endScroll();
}

void ClockApp::drawClockSettings(UI& ui) {
    Canvas& c = ui.c;
    auto& sys = shell().system();
    ui.actionBar(Rect(0, 48, 720, 96), "Settings", true, {},
                 [this] { view_ = View::Alarms; });
    float y = 144;
    auto prefRowBg = [&](const Rect& r) {
        bool down = ui.pointer.down && r.contains(ui.pointer.x, ui.pointer.y);
        if (down) c.fillRect(r, ui.theme.rowPressed);
    };
    // CheckBoxPreference: Alarm in silent mode
    {
        Rect row(0, y, 720, 104);
        prefRowBg(row);
        ui.font(36)->draw(c, "Alarm in silent mode", 32, y + 44, ui.theme.textPrimary);
        ui.font(28)->draw(c, "Play alarm even when the phone is in silent mode", 32, y + 78,
                          ui.theme.textSecondary);
        bool val = sys.settings.getBool("clock_silent_mode", true);
        bool changed = ui.checkbox(UI::id("clock.set.silent.cb"), Rect(640, y + 26, 52, 52), val);
        if (ui.tap(UI::id("clock.set.silent.row"), row)) { val = !val; changed = true; }
        if (changed) sys.settings.setBool("clock_silent_mode", val);
        c.fillRect(Rect(32, y + 103, 656, 1), ui.theme.divider);
        y += 104;
    }
    auto listPref = [&](const std::string& title, const std::string& summaryVal,
                        const std::string& listTitle,
                        const std::vector<std::string>& options, const std::string& current,
                        const std::string& settingKey, const std::string& defVal) {
        Rect row(0, y, 720, 104);
        prefRowBg(row);
        ui.font(36)->draw(c, title, 32, y + 44, ui.theme.textPrimary);
        ui.font(28)->draw(c, summaryVal, 32, y + 78, ui.theme.textSecondary);
        if (ui.tap(UI::id(std::string("clock.set.") + title), row)) {
            std::vector<ListDialogItem> items;
            for (auto& opt : options) {
                ListDialogItem it;
                it.label = opt;
                it.checked = (opt == current);
                it.action = [this, &sys, settingKey, defVal, opt] {
                    (void)defVal;
                    std::string value = opt;
                    if (settingKey == "clock_snooze_duration" || settingKey == "clock_auto_silence") {
                        size_t sp = opt.find(' ');
                        if (sp != std::string::npos) value = opt.substr(0, sp);
                    }
                    sys.settings.set(settingKey, value);
                };
                items.push_back(it);
            }
            ui.showListDialog(listTitle, "", std::move(items));
        }
        c.fillRect(Rect(32, y + 103, 656, 1), ui.theme.divider);
        y += 104;
    };
    std::string snooze = sys.settings.get("clock_snooze_duration", "");
    if (snooze.empty()) snooze = "10";
    listPref("Snooze duration", snooze + " minutes", "Snooze duration",
             std::vector<std::string>{"5 minutes", "10 minutes", "15 minutes", "20 minutes", "25 minutes", "30 minutes"},
             snooze + " minutes", "clock_snooze_duration", "");
    std::string autoSil = sys.settings.get("clock_auto_silence", "10");
    listPref("Auto-silence", autoSil + " minutes", "Auto-silence",
             std::vector<std::string>{"5 minutes", "10 minutes", "15 minutes", "20 minutes", "30 minutes"},
             autoSil + " minutes", "clock_auto_silence", "10");
    std::string volBtn = sys.settings.get("clock_volume_button", "Snooze");
    listPref("Volume button setting", volBtn, "Volume button setting",
             std::vector<std::string>{"Snooze", "Dismiss", "Do nothing"}, volBtn, "clock_volume_button", "Snooze");
    std::string ring = sys.settings.get("clock_default_ringtone", "Silent");
    listPref("Default ringtone", ring, "Default ringtone",
             std::vector<std::string>{"Silent", "Default ringtone (simulated)"}, ring, "clock_default_ringtone", "Silent");
}

void ClockApp::drawStopwatch(UI& ui) {
    Canvas& c = ui.c;
    ui.actionBar(Rect(0, 48, 720, 96), "Stopwatch", true, {}, [this] { view_ = View::Alarms; });
    int64_t elapsed = stopwatchAccum_ + (stopwatchRunning_ ? (ui.now - stopwatchStart_) : 0);
    ui.thin(96)->drawCenter(c, msClock(elapsed), Rect(0, 240, 720, 130), ui.theme.textPrimary);
    Rect startBtn(90, 460, 250, 84), lapBtn(380, 460, 250, 84);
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
    float y = ui.beginScroll(UI::id("clock.sw.scroll"), Rect(0, 580, 720, 600),
                            std::max(600.f, (float)laps_.size() * 74.f), 0);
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
    ui.actionBar(Rect(0, 48, 720, 96), "Timer", true, {}, [this] { view_ = View::Alarms; });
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
    ui.thin(96)->drawCenter(c, timerClock(timerDone_ ? 0 : remaining), Rect(0, 240, 720, 130),
                            timerDone_ ? ui.theme.accent : ui.theme.textPrimary);
    if (!timerRunning_) {
        Rect minusM(90, 440, 120, 84), plusM(510, 440, 120, 84);
        if (ui.button(UI::id("clock.timer.minus"), minusM, "- 1 min", UI::ButtonStyle::Normal, timerMinutes_ > 1))
            timerMinutes_--;
        if (ui.button(UI::id("clock.timer.plus"), plusM, "+ 1 min", UI::ButtonStyle::Normal, timerMinutes_ < 99))
            timerMinutes_++;
        ui.font(22)->drawCenter(c, "Duration", Rect(0, 400, 720, 30), ui.theme.textSecondary);
    }
    Rect start(210, 630, 300, 84);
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
        Rect reset(210, 740, 300, 74);
        if (ui.button(UI::id("clock.timer.reset"), reset, "Set 5 minutes", UI::ButtonStyle::Normal)) {
            timerMinutes_ = 5;
            timerSeconds_ = 0;
        }
    }
    ui.font(20)->drawCenter(c, timerDone_ ? "Timer complete" : "Simulated timer",
                            Rect(0, 860, 720, 30), ui.theme.textSecondary);
}

void ClockApp::drawModalScrim(UI& ui) {
    ui.c.dim(Color(0, 0, 0, 160));
}

void ClockApp::drawTimeModal(UI& ui, float dimFrom) {
    (void)dimFrom;
    Canvas& c = ui.c;
    auto& sys = shell().system();
    bool h24 = sys.settings.getBool("use_24h", false);
    // Holo AlertDialog-style TimePickerDialog (dark Theme.Holo SetAlarm).
    const float maxW = 656;
    const float titleH = 128, dividerH = 4, bodyH = 392, buttonsH = 96;
    float panelH = titleH + dividerH + bodyH + buttonsH;
    float py = (1280.f - panelH) * 0.5f - 20;
    Rect panel((720 - maxW) * 0.5f, py, maxW, panelH);
    c.shadowAround(panel, 12, 210);
    c.fillRoundRect(panel, 4, ui.theme.dialogBackground);
    c.strokeRect(panel, ui.theme.dialogBorder, 1);
    ui.medium(44)->drawLeftCenter(c, "Set time", panel.x + 32,
                                  Rect(panel.x, panel.y, panel.w, titleH), ui.theme.accent);
    c.fillRect(Rect(panel.x, panel.y + titleH, panel.w, dividerH), ui.theme.accent);
    float bodyY = panel.y + titleH + dividerH;
    float cx = panel.cx() - (h24 ? 0.f : 55.f);
    // Hour & minute wheel-style columns with up/down chevrons.
    auto column = [&](float x, int value, bool isHour, float colW) {
        Rect up(x - colW / 2, bodyY + 34, colW, 76);
        Rect down(x - colW / 2, bodyY + 280, colW, 76);
        bool upDown = ui.pointer.down && up.contains(ui.pointer.x, ui.pointer.y);
        bool dnDown = ui.pointer.down && down.contains(ui.pointer.x, ui.pointer.y);
        if (upDown) c.fillRoundRect(up, 4, ui.theme.rowPressed);
        if (dnDown) c.fillRoundRect(down, 4, ui.theme.rowPressed);
        drawIcon(c, Icon::ChevronUp, Rect(x - 24, up.cy() - 18, 48, 32),
                 ui.theme.accent.withAlpha(220), 3.0f);
        drawIcon(c, Icon::ChevronDown, Rect(x - 24, down.cy() - 14, 48, 32),
                 ui.theme.accent.withAlpha(220), 3.0f);
        char nb[8];
        std::snprintf(nb, sizeof(nb), "%02d", value);
        ui.font(96)->drawCenter(c, nb, Rect(x - colW / 2, bodyY + 122, colW, 148),
                                ui.theme.textPrimary);
        if (ui.overlayTap(UI::id(isHour ? "clock.tp.h.up" : "clock.tp.m.up"), up)) {
            if (isHour) tpHour_ = (tpHour_ + 1) % 24;
            else tpMinute_ = (tpMinute_ + 1) % 60;
        }
        if (ui.overlayTap(UI::id(isHour ? "clock.tp.h.dn" : "clock.tp.m.dn"), down)) {
            if (isHour) tpHour_ = (tpHour_ + 23) % 24;
            else tpMinute_ = (tpMinute_ + 59) % 60;
        }
    };
    column(cx - 86, h24 ? tpHour_ : (tpHour_ % 12 == 0 ? 12 : tpHour_ % 12), true, 150);
    ui.font(84)->drawCenter(c, ":", Rect(cx - 14, bodyY + 122, 28, 148), ui.theme.textPrimary);
    column(cx + 86, tpMinute_, false, 150);
    if (!h24) {
        Rect am(cx + 198, bodyY + 106, 110, 84);
        Rect pm(cx + 198, bodyY + 198, 110, 84);
        bool isPm = tpHour_ >= 12;
        bool amDown = ui.pointer.down && am.contains(ui.pointer.x, ui.pointer.y);
        bool pmDown = ui.pointer.down && pm.contains(ui.pointer.x, ui.pointer.y);
        if (!isPm && amDown) c.fillRoundRect(am, 4, ui.theme.rowPressed);
        if (isPm && pmDown) c.fillRoundRect(pm, 4, ui.theme.rowPressed);
        ui.bold(36)->drawCenter(c, "AM", am, isPm ? ui.theme.textSecondary : ui.theme.accent);
        ui.bold(36)->drawCenter(c, "PM", pm, isPm ? ui.theme.accent : ui.theme.textSecondary);
        if (!isPm) c.fillRect(Rect(am.x + 10, am.bottom() - 4, am.w - 20, 4), ui.theme.accent);
        else c.fillRect(Rect(pm.x + 10, pm.bottom() - 4, pm.w - 20, 4), ui.theme.accent);
        if (ui.overlayTap(UI::id("clock.tp.am"), am) && isPm) tpHour_ = (tpHour_ + 12) % 24;
        if (ui.overlayTap(UI::id("clock.tp.pm"), pm) && !isPm) tpHour_ = (tpHour_ + 12) % 24;
    }
    float by = panel.y + titleH + dividerH + bodyH;
    c.fillRect(Rect(panel.x, by, panel.w, 1), ui.theme.divider);
    Rect cancel(panel.x, by, panel.w / 2, buttonsH);
    Rect set(panel.x + panel.w / 2, by, panel.w / 2, buttonsH);
    if (ui.pointer.down && cancel.contains(ui.pointer.x, ui.pointer.y)) c.fillRect(cancel, ui.theme.rowPressed);
    if (ui.pointer.down && set.contains(ui.pointer.x, ui.pointer.y)) c.fillRect(set, ui.theme.rowPressed);
    ui.font(28)->drawCenter(c, "Cancel", cancel, ui.theme.textPrimary);
    ui.font(28)->drawCenter(c, "Set", set, ui.theme.textPrimary);
    if (ui.overlayTap(UI::id("clock.tp.cancel"), cancel)) {
        modal_ = Modal::None;
        return;
    }
    if (ui.overlayTap(UI::id("clock.tp.set"), set)) {
        edit_.hour = tpHour_;
        edit_.minute = tpMinute_;
        edit_.enabled = true;
        modal_ = Modal::None;
        return;
    }
    if (ui.pointer.pressed && !panel.contains(ui.pointer.x, ui.pointer.y)) modal_ = Modal::None;
}

void ClockApp::drawRepeatModal(UI& ui, float dimFrom) {
    (void)dimFrom;
    Canvas& c = ui.c;
    const float maxW = 656;
    const float titleH = 128, dividerH = 4, rowH = 80, pad = 20, buttonsH = 96;
    float panelH = titleH + dividerH + 7 * rowH + pad * 2 + buttonsH;
    float py = (1280.f - panelH) * 0.5f - 20;
    Rect panel((720 - maxW) * 0.5f, py, maxW, panelH);
    c.shadowAround(panel, 12, 210);
    c.fillRoundRect(panel, 4, ui.theme.dialogBackground);
    c.strokeRect(panel, ui.theme.dialogBorder, 1);
    ui.medium(44)->drawLeftCenter(c, "Repeat", panel.x + 32,
                                  Rect(panel.x, panel.y, panel.w, titleH), ui.theme.accent);
    c.fillRect(Rect(panel.x, panel.y + titleH, panel.w, dividerH), ui.theme.accent);
    float y = panel.y + titleH + dividerH + pad;
    for (int i = 0; i < 7; i++) {
        Rect row(panel.x, y + i * rowH, panel.w, rowH);
        bool down = ui.pointer.down && row.contains(ui.pointer.x, ui.pointer.y);
        if (down) c.fillRect(row, ui.theme.rowPressed);
        ui.font(36)->drawLeftCenter(c, kDayLong[i], panel.x + 32, row, ui.theme.textPrimary);
        Rect cb(row.right() - 32 - 44, row.cy() - 22, 44, 44);
        drawCheckVisual(c, ui, cb, repeatSel_[i]);
        if (ui.overlayTap(UI::id("clock.rep.day.") + i, row)) repeatSel_[i] = !repeatSel_[i];
    }
    float by = panel.bottom() - buttonsH;
    c.fillRect(Rect(panel.x, by, panel.w, 1), ui.theme.divider);
    Rect cancel(panel.x, by, panel.w / 2, buttonsH);
    Rect ok(panel.x + panel.w / 2, by, panel.w / 2, buttonsH);
    if (ui.pointer.down && cancel.contains(ui.pointer.x, ui.pointer.y)) c.fillRect(cancel, ui.theme.rowPressed);
    if (ui.pointer.down && ok.contains(ui.pointer.x, ui.pointer.y)) c.fillRect(ok, ui.theme.rowPressed);
    ui.font(28)->drawCenter(c, "Cancel", cancel, ui.theme.textPrimary);
    ui.font(28)->drawCenter(c, "OK", ok, ui.theme.textPrimary);
    if (ui.overlayTap(UI::id("clock.rep.cancel"), cancel)) {
        modal_ = Modal::None;
        return;
    }
    if (ui.overlayTap(UI::id("clock.rep.ok"), ok)) {
        int mask = 0;
        for (int i = 0; i < 7; i++) if (repeatSel_[i]) mask |= (1 << i);
        editRepeat_ = mask;
        edit_.enabled = true;
        modal_ = Modal::None;
        return;
    }
    if (ui.pointer.pressed && !panel.contains(ui.pointer.x, ui.pointer.y)) modal_ = Modal::None;
}

void ClockApp::drawAlarmEditor(UI& ui) {
    Canvas& c = ui.c;
    auto& sys = shell().system();
    auto& alarms = sys.alarms;
    bool h24 = sys.settings.getBool("use_24h", false);
    bool modalOpen = modal_ != Modal::None;
    // set_alarm.xml: full-screen SetAlarm activity with action bar, preference
    // list (Turn alarm on, Time, Repeat, Ringtone, Vibrate) + Label footer,
    // and Cancel / Delete / OK borderless button bar.
    ui.actionBar(Rect(0, 48, 720, 96), "Set alarm", false, {});
    float viewBottom = ui.keyboardOpen() ? (float)ui.keyboardTop() : 1184.f;
    float buttonY = viewBottom - 96.f;
    float dividerY = buttonY - 2.f;
    float listBottom = dividerY;
    bool oldInput = ui.appInputEnabled;
    if (modalOpen) ui.appInputEnabled = false;

    Rect viewport(0, 144, 720, std::max(80.f, listBottom - 144.f));
    float contentH = 5 * 100.f + 96.f;
    if (ui.keyboardOpen())
        ui.setScrollOffset(UI::id("clock.edit.list"), std::max(0.f, contentH - viewport.h));
    float y = ui.beginScroll(UI::id("clock.edit.list"), viewport, contentH, 0);
    auto rowBg = [&](const Rect& r) {
        bool down = ui.pointer.down && r.contains(ui.pointer.x, ui.pointer.y);
        if (down) c.fillRect(r, ui.theme.rowPressed);
    };
    auto prefDivider = [&](float yy) {
        c.fillRect(Rect(32, yy + 99, 656, 1), ui.theme.divider);
    };
    // 1. Turn alarm on (CheckBoxPreference: title left, checkbox right).
    {
        Rect row(0, y, 720, 100);
        rowBg(row);
        ui.font(36)->drawLeftCenter(c, "Turn alarm on", 32, row, ui.theme.textPrimary);
        bool en = edit_.enabled;
        bool changed = ui.checkbox(UI::id("clock.edit.enabled.cb"), Rect(640, y + 24, 52, 52), en);
        if (ui.tap(UI::id("clock.edit.enabled.row"), row)) { en = !en; changed = true; }
        if (changed) edit_.enabled = en;
        prefDivider(y);
        y += 100;
    }
    // 2. Time
    {
        Rect row(0, y, 720, 100);
        rowBg(row);
        ui.font(36)->drawLeftCenter(c, "Time", 32, Rect(0, y, 720, 56), ui.theme.textPrimary);
        ui.font(28)->drawLeftCenter(c, alarmTime(edit_, h24), 32, Rect(0, y + 42, 720, 52),
                                    ui.theme.textSecondary);
        if (ui.tap(UI::id("clock.edit.time"), row)) {
            tpHour_ = edit_.hour;
            tpMinute_ = edit_.minute;
            modal_ = Modal::Time;
            ui.clearFocus();
            ui.hideKeyboard();
        }
        prefDivider(y);
        y += 100;
    }
    // 3. Repeat
    {
        Rect row(0, y, 720, 100);
        rowBg(row);
        ui.font(36)->drawLeftCenter(c, "Repeat", 32, Rect(0, y, 720, 56), ui.theme.textPrimary);
        ui.font(28)->drawLeftCenter(c, repeatSummary(editRepeat_), 32, Rect(0, y + 42, 720, 52),
                                    ui.theme.textSecondary);
        if (ui.tap(UI::id("clock.edit.repeat"), row)) {
            for (int i = 0; i < 7; i++) repeatSel_[i] = !!(editRepeat_ & (1 << i));
            modal_ = Modal::Repeat;
            ui.clearFocus();
            ui.hideKeyboard();
        }
        prefDivider(y);
        y += 100;
    }
    // 4. Ringtone (AlarmPreference in alarm_prefs.xml)
    {
        Rect row(0, y, 720, 100);
        rowBg(row);
        ui.font(36)->drawLeftCenter(c, "Ringtone", 32, Rect(0, y, 720, 56), ui.theme.textPrimary);
        ui.font(28)->drawLeftCenter(c, editRingtone_, 32, Rect(0, y + 42, 720, 52),
                                    ui.theme.textSecondary);
        if (ui.tap(UI::id("clock.edit.ringtone"), row)) {
            std::vector<ListDialogItem> items;
            auto addRing = [&](const char* label) {
                ListDialogItem it;
                it.label = label;
                it.checked = (editRingtone_ == label);
                it.action = [this, label] {
                    editRingtone_ = label;
                    edit_.enabled = true;
                };
                items.push_back(it);
            };
            addRing("Silent");
            addRing("Default ringtone (simulated)");
            ui.showListDialog("Ringtone", "", std::move(items));
        }
        prefDivider(y);
        y += 100;
    }
    // 5. Vibrate
    {
        Rect row(0, y, 720, 100);
        rowBg(row);
        ui.font(36)->drawLeftCenter(c, "Vibrate", 32, row, ui.theme.textPrimary);
        bool v = editVibrate_;
        bool changed = ui.checkbox(UI::id("clock.edit.vibrate.cb"), Rect(640, y + 24, 52, 52), v);
        if (ui.tap(UI::id("clock.edit.vibrate.row"), row)) { v = !v; changed = true; }
        if (changed) { editVibrate_ = v; edit_.enabled = true; }
        prefDivider(y);
        y += 100;
    }
    // 6. Label EditText footer (alarm_label.xml: background @null, 18sp).
    {
        Rect field(48, y + 16, 624, 64);
        bool submit = ui.textFieldPlain(UI::id("clock.edit.label"), field, editLabel_, "Label",
                                        InputType::Text, Color(0x80, 0x80, 0x80, 255),
                                        ui.theme.textPrimary);
        (void)submit;
        y += 96;
    }
    ui.endScroll();

    // Bottom button bar (Cancel / Delete / OK; Delete hidden for new alarms).
    if (modalOpen) ui.appInputEnabled = oldInput;
    if (!modalOpen) {
        c.fillRect(Rect(32, dividerY, 656, 2), ui.theme.divider);
        int nbtn = adding_ ? 2 : 3;
        float bw = 720.f / nbtn;
        auto barBtn = [&](int idv, int idx, const char* label) {
            Rect r(idx * bw, buttonY, bw, 96);
            bool down = ui.pointer.down && r.contains(ui.pointer.x, ui.pointer.y) && ui.appInputEnabled;
            if (down) c.fillRect(r, ui.theme.rowPressed);
            ui.font(28)->drawCenter(c, label, r, ui.theme.textPrimary);
            return ui.tap(idv, r);
        };
        bool cancel = barBtn(UI::id("clock.edit.cancel"), 0, "Cancel");
        bool del = false, ok = false;
        if (!adding_) del = barBtn(UI::id("clock.edit.delete"), 1, "Delete");
        ok = barBtn(UI::id("clock.edit.ok"), nbtn - 1, "OK");
        if (cancel) {
            editing_ = false;
            ui.clearFocus();
            ui.hideKeyboard();
            return;
        }
        if (del) {
            int id = edit_.id;
            ui.showDialog("Delete alarm", "Delete this alarm?",
                          {{"Cancel", [] {}, false, true},
                           {"OK", [this, id] {
                               shell().system().alarms.remove(id);
                               editing_ = false;
                           }, true, true}}, true);
            return;
        }
        if (ok) {
            edit_.label = trim(editLabel_);
            if (edit_.label.empty()) edit_.label = adding_ ? "Alarm" : edit_.label;
            edit_.repeatDays = editRepeat_ & 0x7f;
            if (adding_) alarms.add(edit_.hour, edit_.minute, edit_.label, edit_.enabled,
                                    edit_.repeatDays);
            else alarms.update(edit_);
            if (edit_.enabled) shell().toast("Alarm set for " + alarmTime(edit_, h24));
            editing_ = false;
            ui.clearFocus();
            ui.hideKeyboard();
            return;
        }
    }
    if (modal_ != Modal::None) {
        drawModalScrim(ui);
        if (modal_ == Modal::Time) drawTimeModal(ui, 0);
        else if (modal_ == Modal::Repeat) drawRepeatModal(ui, 0);
    }
}

}  // namespace flowos
