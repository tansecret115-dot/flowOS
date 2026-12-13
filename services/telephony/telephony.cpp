#include "flowos/services.h"

#include <algorithm>
#include <ctime>
#include <sstream>

namespace flowos {

void TelephonyService::loadCallLog() {
    callLog_.clear();
    nextCallId_ = 1;
    std::string data;
    if (!store_ || !store_->read("calllog/calls.tsv", data)) return;
    std::istringstream in(data);
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        auto f = splitEscaped(line);
        if (f.size() < 7) continue;
        CallRecord r;
        try {
            r.id = std::stoi(f[0]);
            r.number = f[1];
            r.name = f[2];
            r.type = (CallType)std::stoi(f[3]);
            r.time = std::stoll(f[4]);
            r.durationSec = std::stoi(f[5]);
            r.seen = f[6] == "1";
        } catch (...) { continue; }
        callLog_.push_back(r);
        nextCallId_ = std::max(nextCallId_, r.id + 1);
    }
}

void TelephonyService::saveCallLog() {
    if (!store_) return;
    std::string data = "# flowOS call log v1\n# id,number,name,type,time,duration,seen\n";
    for (auto& r : callLog_) {
        data += joinEscaped({std::to_string(r.id), r.number, r.name, std::to_string((int)r.type),
                             std::to_string(r.time), std::to_string(r.durationSec),
                             r.seen ? "1" : "0"}) + "\n";
    }
    store_->write("calllog/calls.tsv", data);
}

void TelephonyService::init(Store& store, Settings& settings, ContactsService& contacts) {
    store_ = &store;
    settings_ = &settings;
    contacts_ = &contacts;
    store.mkdirs("calllog");
    loadCallLog();
    state_ = State::Idle;
}

void TelephonyService::startRecord(CallType type, int duration) {
    CallRecord r;
    r.id = nextCallId_++;
    r.number = number_;
    r.name = contacts_ ? contacts_->displayName(number_) : prettyNumber(number_);
    r.type = type;
    r.time = (int64_t)time(nullptr);
    r.durationSec = duration;
    r.seen = type != CallType::Missed;
    callLog_.insert(callLog_.begin(), r);
    if (callLog_.size() > 120) callLog_.pop_back();
    saveCallLog();
    if (type == CallType::Missed && onMissed_) onMissed_(r);
}

void TelephonyService::tick(int64_t nowMs, int64_t epochMs) {
    (void)epochMs;
    lastNow_ = nowMs;
    if (state_ == State::Dialing && nowMs - stateAt_ >= 1900) {
        state_ = State::Active;
        activeAt_ = nowMs;
        if (onChanged_) onChanged_();
    } else if (state_ == State::Incoming && ringDeadline_ > 0 && nowMs >= ringDeadline_) {
        startRecord(CallType::Missed, 0);
        state_ = State::Ended;
        stateAt_ = nowMs;
        if (onChanged_) onChanged_();
    } else if (state_ == State::Ended && nowMs - stateAt_ > 900) {
        state_ = State::Idle;
        number_.clear();
        if (onChanged_) onChanged_();
    }
}

bool TelephonyService::dial(const std::string& number) {
    if (state_ != State::Idle || normalizeNumber(number).empty()) return false;
    number_ = prettyNumber(number);
    state_ = State::Dialing;
    stateAt_ = lastNow_;
    activeAt_ = 0;
    ringDeadline_ = 0;
    if (onChanged_) onChanged_();
    return true;
}

bool TelephonyService::answer() {
    if (state_ != State::Incoming) return false;
    state_ = State::Active;
    activeAt_ = lastNow_;
    ringDeadline_ = 0;
    if (onChanged_) onChanged_();
    return true;
}

bool TelephonyService::decline() {
    if (state_ != State::Incoming) return false;
    startRecord(CallType::Incoming, 0);
    state_ = State::Ended;
    stateAt_ = lastNow_;
    ringDeadline_ = 0;
    if (onChanged_) onChanged_();
    return true;
}

bool TelephonyService::hangup() {
    if (state_ == State::Idle) return false;
    if (state_ == State::Incoming) return decline();
    int duration = state_ == State::Active ? (int)std::max<int64_t>(0, (lastNow_ - activeAt_) / 1000) : 0;
    startRecord(CallType::Outgoing, duration);
    state_ = State::Ended;
    stateAt_ = lastNow_;
    ringDeadline_ = 0;
    if (onChanged_) onChanged_();
    return true;
}

void TelephonyService::triggerIncoming(const std::string& number) {
    if (state_ != State::Idle) return;
    number_ = prettyNumber(number);
    state_ = State::Incoming;
    stateAt_ = lastNow_;
    ringDeadline_ = lastNow_ + 20000;
    if (onChanged_) onChanged_();
}

bool TelephonyService::setIncomingNumber(const std::string& number) {
    if (normalizeNumber(number).empty()) return false;
    nextIncomingNumber_ = prettyNumber(number);
    return true;
}

std::string TelephonyService::displayName() const {
    if (contacts_) return contacts_->displayName(number_);
    return prettyNumber(number_);
}

int TelephonyService::durationSec() const {
    if (state_ != State::Active) return 0;
    return (int)std::max<int64_t>(0, (lastNow_ - activeAt_) / 1000);
}

void TelephonyService::addSeedCall(const std::string& number, CallType type, int64_t time, int duration, bool seen) {
    CallRecord r;
    r.id = nextCallId_++;
    r.number = prettyNumber(number);
    r.name = contacts_ ? contacts_->displayName(number) : r.number;
    r.type = type;
    r.time = time;
    r.durationSec = duration;
    r.seen = seen;
    callLog_.push_back(r);
    std::sort(callLog_.begin(), callLog_.end(), [](const CallRecord& a, const CallRecord& b) { return a.time > b.time; });
    saveCallLog();
}

void TelephonyService::markCallLogSeen() {
    bool changed = false;
    for (auto& r : callLog_) if (!r.seen) { r.seen = true; changed = true; }
    if (changed) saveCallLog();
}

int TelephonyService::missedUnseenCount() const {
    int n = 0;
    for (auto& r : callLog_) if (r.type == CallType::Missed && !r.seen) n++;
    return n;
}

}  // namespace flowos
