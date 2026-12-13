#include "flowos/services.h"

#include <chrono>
#include <ctime>


namespace flowos {
namespace {
int64_t monoMs() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}
}  // namespace

void SimulationService::init(System& sys) {
    sys_ = &sys;
    started_ = monoMs();
    nextAutoSms_ = started_ + 240000;
    nextAutoCall_ = started_ + 420000;
    nextUsage_ = started_ + 15000;
    callAt_ = 0;
    smsAt_ = 0;
}

bool SimulationService::autoCalls() const {
    return sys_ && sys_->settings.getBool("sim_incoming_calls", false);
}

bool SimulationService::autoSms() const {
    return sys_ && sys_->settings.getBool("sim_incoming_sms", false);
}

void SimulationService::setAutoCalls(bool on) {
    if (!sys_) return;
    sys_->settings.setBool("sim_incoming_calls", on);
    nextAutoCall_ = monoMs() + 120000;
}

void SimulationService::setAutoSms(bool on) {
    if (!sys_) return;
    sys_->settings.setBool("sim_incoming_sms", on);
    nextAutoSms_ = monoMs() + 60000;
}

void SimulationService::triggerCallIn(int ms) {
    callAt_ = monoMs() + ms;
}

void SimulationService::triggerSmsIn(int ms) {
    smsAt_ = monoMs() + ms;
}

void SimulationService::triggerSignalChange() {
    if (sys_) {
        int bars = (int)(monoMs() / 1000 % 4);
        sys_->network.simulateSignal(bars);
    }
}

void SimulationService::tick(int64_t nowMs) {
    if (!sys_) return;
    if (callAt_ > 0 && nowMs >= callAt_) {
        callAt_ = 0;
        std::string number = sys_->telephony.nextIncomingNumber();
        if (number.empty() || normalizeNumber(number).empty()) number = "(555) 010-4477";
        sys_->telephony.triggerIncoming(number);
    }
    if (smsAt_ > 0 && nowMs >= smsAt_) {
        smsAt_ = 0;
        static const char* msgs[] = {
            "Testing the flowOS LTE simulation. Are you seeing five bars?",
            "Incoming test message: the telephony service is working.",
            "Hey! This SMS arrived through the simulated network.",
            "flowOS test: message received, persisted, and ready to reply.",
        };
        std::string number = sys_->settings.get("sim_sms_number", "(555) 010-5520");
        if (normalizeNumber(number).empty()) number = "(555) 010-5520";
        std::string sender = sys_->contacts.displayName(number);
        sys_->messaging.receive(number, msgs[(smsCounter_++) % 4]);
        if (sys_->toast) sys_->toast("New simulated message from " + sender);
    }
    if (autoSms() && nowMs >= nextAutoSms_) {
        nextAutoSms_ = nowMs + 180000 + (nowMs / 1000 % 90) * 1000;
        smsAt_ = nowMs + 1000;
    }
    if (autoCalls() && nowMs >= nextAutoCall_) {
        nextAutoCall_ = nowMs + 300000;
        callAt_ = nowMs + 2000;
    }
    if (nowMs >= nextUsage_) {
        nextUsage_ = nowMs + 18000;
        if (sys_->settings.getBool("sim_usage", true) && sys_->network.state().dataEnabled) {
            int64_t rx = 12000 + (nowMs / 1000 % 38000);
            int64_t tx = 2000 + (nowMs / 1000 % 5000);
            sys_->network.addUsage(rx, tx);
        }
    }
}

}  // namespace flowos
