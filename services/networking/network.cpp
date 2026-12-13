#include "flowos/services.h"

#include <chrono>
#include <sstream>

namespace flowos {
namespace {
int64_t monoMs() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}
}

void NetworkService::init(Store& store, Settings& settings) {
    store_ = &store;
    settings_ = &settings;
    load();
    if (state_.dailyMb.empty()) {
        state_.dailyMb.resize(30);
        for (int i = 0; i < 30; i++) {
            double v = 24 + 18 * std::sin(i * 0.7) + 11 * std::sin(i * 0.23 + 1.4) + (i % 7) * 2;
            if (v < 3) v = 3;
            state_.dailyMb[i] = (uint32_t)v;
        }
        save();
    }
    nextSignalChange_ = monoMs() + 22000;
}

void NetworkService::load() {
    std::string data;
    if (!store_ || !store_->read("system/network.txt", data)) return;
    std::istringstream in(data);
    std::string line;
    while (std::getline(in, line)) {
        auto p = line.find('=');
        if (p == std::string::npos) continue;
        std::string k = line.substr(0, p), v = unescapeField(line.substr(p + 1));
        try {
            if (k == "operator") state_.operatorName = v;
            else if (k == "airplane") state_.airplane = v == "1";
            else if (k == "data") state_.dataEnabled = v == "1";
            else if (k == "roaming_allowed") state_.dataRoaming = v == "1";
            else if (k == "roaming") state_.roaming = v == "1";
            else if (k == "registered") state_.registered = v == "1";
            else if (k == "signal") state_.signalBars = std::stoi(v);
            else if (k == "dbm") state_.signalDbm = std::stoi(v);
            else if (k == "tech") state_.tech = v;
            else if (k == "data_state") state_.dataState = v;
            else if (k == "service_state") state_.serviceState = v;
            else if (k == "rx") state_.dataRx = std::stoll(v);
            else if (k == "tx") state_.dataTx = std::stoll(v);
            else if (k == "cycle_rx") state_.cycleRx = std::stoll(v);
            else if (k == "cycle_tx") state_.cycleTx = std::stoll(v);
            else if (k == "apn_name") state_.apn.name = v;
            else if (k == "apn") state_.apn.apn = v;
            else if (k == "apn_mcc") state_.apn.mcc = v;
            else if (k == "apn_mnc") state_.apn.mnc = v;
            else if (k == "apn_type") state_.apn.type = v;
            else if (k == "daily") {
                state_.dailyMb.clear();
                std::stringstream ss(v);
                std::string item;
                while (std::getline(ss, item, ',')) if (!item.empty()) state_.dailyMb.push_back((uint32_t)std::stoul(item));
            }
        } catch (...) {}
    }
    if (!state_.airplane && state_.registered) {
        state_.serviceState = "In service";
        state_.dataState = state_.dataEnabled ? "Connected" : "Disconnected";
    }
    lastRegistered_ = state_.registered;
}

void NetworkService::notifyRegistration() {
    if (state_.registered == lastRegistered_) return;
    lastRegistered_ = state_.registered;
    if (onRegistration_) onRegistration_(state_.registered);
}

void NetworkService::save() {
    if (!store_) return;
    std::string daily;
    for (size_t i = 0; i < state_.dailyMb.size(); i++) {
        if (i) daily += ",";
        daily += std::to_string(state_.dailyMb[i]);
    }
    std::string data;
    data += "operator=" + escapeField(state_.operatorName) + "\n";
    data += "airplane=" + std::string(state_.airplane ? "1" : "0") + "\n";
    data += "data=" + std::string(state_.dataEnabled ? "1" : "0") + "\n";
    data += "roaming_allowed=" + std::string(state_.dataRoaming ? "1" : "0") + "\n";
    data += "roaming=" + std::string(state_.roaming ? "1" : "0") + "\n";
    data += "registered=" + std::string(state_.registered ? "1" : "0") + "\n";
    data += "signal=" + std::to_string(state_.signalBars) + "\n";
    data += "dbm=" + std::to_string(state_.signalDbm) + "\n";
    data += "tech=" + state_.tech + "\n";
    data += "data_state=" + state_.dataState + "\n";
    data += "service_state=" + state_.serviceState + "\n";
    data += "rx=" + std::to_string(state_.dataRx) + "\n";
    data += "tx=" + std::to_string(state_.dataTx) + "\n";
    data += "cycle_rx=" + std::to_string(state_.cycleRx) + "\n";
    data += "cycle_tx=" + std::to_string(state_.cycleTx) + "\n";
    data += "apn_name=" + escapeField(state_.apn.name) + "\n";
    data += "apn=" + escapeField(state_.apn.apn) + "\n";
    data += "apn_mcc=" + state_.apn.mcc + "\n";
    data += "apn_mnc=" + state_.apn.mnc + "\n";
    data += "apn_type=" + escapeField(state_.apn.type) + "\n";
    data += "daily=" + daily + "\n";
    store_->write("system/network.txt", data);
}

void NetworkService::setAirplane(bool on) {
    if (state_.airplane == on) return;
    state_.airplane = on;
    if (on) {
        state_.registered = false;
        state_.signalBars = 0;
        state_.serviceState = "Airplane mode";
        state_.dataState = "Disconnected";
    } else {
        state_.registered = true;
        state_.signalBars = 3;
        state_.signalDbm = -74;
        state_.serviceState = "In service";
        state_.dataState = state_.dataEnabled ? "Connected" : "Disconnected";
    }
    save();
    notifyRegistration();
}

void NetworkService::setDataEnabled(bool on) {
    state_.dataEnabled = on;
    state_.dataState = (!on || on && !state_.registered || state_.airplane) ? "Disconnected" : "Connected";
    save();
}

void NetworkService::setRoamingAllowed(bool on) {
    state_.dataRoaming = on;
    save();
}

void NetworkService::setRoaming(bool on) {
    state_.roaming = on;
    save();
}

void NetworkService::setOperatorName(const std::string& name) {
    if (name.empty()) return;
    state_.operatorName = name;
    save();
}

void NetworkService::setApn(const Apn& apn) {
    state_.apn = apn;
    save();
}

void NetworkService::addUsage(int64_t rx, int64_t tx) {
    if (state_.airplane || !state_.registered || !state_.dataEnabled) return;
    state_.dataRx += rx;
    state_.dataTx += tx;
    state_.cycleRx += rx;
    state_.cycleTx += tx;
    if (state_.dailyMb.empty()) state_.dailyMb.resize(30, 0);
    state_.dailyMb.back() += (uint32_t)((rx + tx) / (1024 * 1024));
    save();
}

void NetworkService::simulateSignal(int bars) {
    bars = std::max(0, std::min(4, bars));
    state_.signalBars = bars;
    state_.signalDbm = -50 - (4 - bars) * 14;
    state_.registered = bars > 0;
    state_.serviceState = bars > 0 ? "In service" : "No service";
    state_.dataState = (!state_.dataEnabled || bars == 0 || state_.airplane) ? "Disconnected" : "Connected";
    save();
    notifyRegistration();
}

void NetworkService::simulateLoss(bool lost) {
    if (lost) {
        state_.registered = false;
        state_.signalBars = 0;
        state_.serviceState = "No service";
        state_.dataState = "Disconnected";
        lossUntil_ = monoMs() + 8000;
    } else {
        state_.registered = !state_.airplane;
        state_.signalBars = state_.airplane ? 0 : 3;
        state_.serviceState = state_.airplane ? "Airplane mode" : "In service";
        state_.dataState = (!state_.airplane && state_.dataEnabled) ? "Connected" : "Disconnected";
        lossUntil_ = 0;
    }
    save();
    notifyRegistration();
}

void NetworkService::triggerScan() {
    if (state_.airplane) return;
    scanning_ = true;
    scanUntil_ = monoMs() + 3200;
    state_.serviceState = "Searching...";
    state_.dataState = "Disconnected";
    save();
}

void NetworkService::tick(int64_t nowMs) {
    if (scanning_ && nowMs >= scanUntil_) {
        scanning_ = false;
        state_.registered = true;
        state_.serviceState = "In service";
        state_.dataState = state_.dataEnabled ? "Connected" : "Disconnected";
        state_.signalBars = 3;
        save();
        notifyRegistration();
    }
    if (lossUntil_ > 0 && nowMs >= lossUntil_) {
        lossUntil_ = 0;
        simulateLoss(false);
    }
    if (state_.airplane) return;
    if (nowMs >= nextSignalChange_) {
        nextSignalChange_ = nowMs + 25000 + (nowMs / 1000 % 40) * 1000;
        if (settings_ && settings_->getBool("sim_signal", true) && !scanning_ && lossUntil_ == 0) {
            int hour = (int)((nowMs / 1000) % 11);
            int bars = 2 + (hour % 3);
            if (!state_.registered) bars = 3;
            if (!settings_->getBool("data_alert", true) && !state_.dataEnabled) bars = 0;
            simulateSignal(bars);
        }
    }
}

std::vector<std::string> NetworkService::availableOperators() const {
    return {
        "flow Wireless LTE (simulated)",
        "Aeris LTE (simulated)",
        "Nexus Mobile (simulated)",
        "Atlantic Wireless (simulated)"
    };
}

std::string NetworkService::carrierBanner() const {
    if (state_.airplane) return "Airplane mode";
    if (!state_.registered) return "No service";
    return state_.operatorName;
}

}  // namespace flowos
