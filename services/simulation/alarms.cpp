#include "flowos/services.h"

#include <algorithm>
#include <ctime>
#include <sstream>

namespace flowos {

void AlarmService::load() {
    alarms_.clear();
    nextId_ = 1;
    std::string data;
    if (!store_ || !store_->read("system/alarms.tsv", data)) return;
    std::istringstream in(data);
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        auto f = splitEscaped(line);
        if (f.size() < 6) continue;
        Alarm a{};
        try {
            a.id = std::stoi(f[0]);
            a.hour = std::stoi(f[1]);
            a.minute = std::stoi(f[2]);
            a.enabled = f[4] == "1";
            a.lastFired = std::stoll(f[5]);
            if (f.size() >= 7) a.repeatDays = std::stoi(f[6]);
        } catch (...) { continue; }
        a.label = f[3];
        alarms_.push_back(a);
        nextId_ = std::max(nextId_, a.id + 1);
    }
}

void AlarmService::save() {
    if (!store_) return;
    std::string data = "# flowOS alarms v1\n# id,hour,minute,label,enabled,lastFired,repeatDays\n";
    for (auto& a : alarms_) {
        data += joinEscaped({std::to_string(a.id), std::to_string(a.hour), std::to_string(a.minute),
                             a.label, a.enabled ? "1" : "0", std::to_string(a.lastFired),
                             std::to_string(a.repeatDays)}) + "\n";
    }
    store_->write("system/alarms.tsv", data);
}

void AlarmService::init(Store& store, Settings& settings) {
    store_ = &store;
    settings_ = &settings;
    load();
}

int AlarmService::add(int hour, int minute, const std::string& label, bool enabled,
                      int repeatDays) {
    Alarm a{};
    a.id = nextId_++;
    a.hour = std::clamp(hour, 0, 23);
    a.minute = std::clamp(minute, 0, 59);
    a.label = label.empty() ? "Alarm" : label;
    a.enabled = enabled;
    a.lastFired = 0;
    a.repeatDays = repeatDays & 0x7f;
    alarms_.push_back(a);
    save();
    return a.id;
}

void AlarmService::update(const Alarm& a) {
    for (auto& x : alarms_) if (x.id == a.id) { x = a; save(); return; }
}

void AlarmService::remove(int id) {
    alarms_.erase(std::remove_if(alarms_.begin(), alarms_.end(), [id](const Alarm& a) { return a.id == id; }),
                  alarms_.end());
    if (ringingId_ == id) { ringing_ = false; ringingId_ = -1; }
    save();
}

void AlarmService::setEnabled(int id, bool enabled) {
    if (Alarm* a = find(id)) { a->enabled = enabled; save(); }
}

AlarmService::Alarm* AlarmService::find(int id) {
    for (auto& a : alarms_) if (a.id == id) return &a;
    return nullptr;
}

void AlarmService::tick(int64_t nowMs, int64_t epochMs) {
    if (ringing_) return;
    int64_t nowSec = epochMs / 1000;
    time_t tv = (time_t)nowSec;
    struct tm tm {};
    localtime_r(&tv, &tm);
    if (snoozeUntil_ > 0) {
        if (nowSec < snoozeUntil_) return;
        int id = snoozedAlarmId_;
        snoozeUntil_ = 0;
        snoozedAlarmId_ = -1;
        if (Alarm* a = find(id)) {
            ringing_ = true;
            ringingId_ = a->id;
            if (onRing_) onRing_(*a);
        }
        return;
    }
    int weekday = (tm.tm_wday + 6) % 7;  // 0 = Monday ... 6 = Sunday
    for (auto& a : alarms_) {
        if (!a.enabled) continue;
        if (a.repeatDays != 0 && !(a.repeatDays & (1 << weekday))) continue;
        if (tm.tm_hour == a.hour && tm.tm_min == a.minute) {
            if (nowSec - a.lastFired < 90) continue;
            a.lastFired = nowSec;
            ringing_ = true;
            ringingId_ = a.id;
            save();
            if (onRing_) onRing_(a);
            break;
        }
    }
    lastTick_ = nowMs;
}

void AlarmService::dismiss() {
    // AOSP AlarmAlertFullScreen dismisses and turns off a non-repeating alarm.
    if (Alarm* a = find(ringingId_)) {
        if (a->repeatDays == 0) a->enabled = false;
    }
    ringing_ = false;
    ringingId_ = -1;
    snoozeUntil_ = 0;
    snoozedAlarmId_ = -1;
    save();
}

void AlarmService::snooze(int minutes) {
    if (!ringing_) return;
    time_t now = time(nullptr);
    snoozeUntil_ = (int64_t)now + (int64_t)minutes * 60;
    snoozedAlarmId_ = ringingId_;
    ringing_ = false;
    ringingId_ = -1;
    save();
}

AlarmService::Alarm* AlarmService::nextAlarm(int64_t epochSec) {
    Alarm* best = nullptr;
    int64_t bestDelta = INT64_MAX;
    time_t tv = (time_t)epochSec;
    struct tm now {};
    localtime_r(&tv, &now);
    const int64_t nowMin = (int64_t)now.tm_hour * 60 + now.tm_min;
    for (auto& a : alarms_) {
        if (!a.enabled) continue;
        int64_t target = (int64_t)a.hour * 60 + a.minute;
        int64_t delta = INT64_MAX;
        if (a.repeatDays == 0) {
            delta = target - (epochSec % 60 == 0 ? nowMin : nowMin + 1);
            if (delta < 0) delta += 24 * 60;
        } else {
            for (int d = 0; d < 8; d++) {
                time_t dt = (time_t)(epochSec + (int64_t)d * 86400);
                struct tm day {};
                localtime_r(&dt, &day);
                int wi = (day.tm_wday + 6) % 7;
                if (!(a.repeatDays & (1 << wi))) continue;
                int64_t cand = (int64_t)d * 1440 + target - (epochSec % 60 == 0 ? nowMin : nowMin + 1);
                if (cand < 0) continue;
                if (cand < delta) delta = cand;
                break;
            }
        }
        if (delta < bestDelta) { bestDelta = delta; best = &a; }
    }
    return best;
}

}  // namespace flowos
