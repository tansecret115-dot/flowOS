#pragma once
#include <cstdint>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "flowos/models.h"
#include "flowos/settings.h"

namespace flowos {

class System;
class Store;

class ContactsService {
public:
    void init(Store& store);
    const std::vector<Contact>& all() const { return contacts_; }
    std::vector<const Contact*> sorted() const;
    Contact* byId(int id);
    const Contact* byId(int id) const;
    Contact* byNumber(const std::string& number);
    const Contact* byNumber(const std::string& number) const;
    std::vector<const Contact*> search(const std::string& query) const;
    int add(const std::string& name, const std::string& number, const std::string& email = "");
    bool update(const Contact& c);
    bool remove(int id);
    std::string displayName(const std::string& number) const;
    bool empty() const { return contacts_.empty(); }
    void load();
    void save();

private:
    Store* store_ = nullptr;
    std::vector<Contact> contacts_;
    int nextId_ = 1;
};

class MessagingService {
public:
    void init(Store& store, Settings& settings, ContactsService& contacts);
    const std::vector<SmsThread>& threads() const { return threads_; }
    std::vector<SmsThread*> threadsSorted();
    SmsThread* thread(int id);
    const SmsThread* thread(int id) const;
    SmsThread* threadForNumber(const std::string& number);
    int openThread(const std::string& number);
    void send(int threadId, const std::string& text,
              const std::string& attachmentKind = "",
              const std::string& attachmentName = "",
              const std::string& attachmentDetail = "");
    void receive(const std::string& number, const std::string& text);
    void markRead(int threadId);
    void markAllRead();
    bool deleteMessage(int threadId, int messageId);
    bool deleteThread(int threadId);
    void saveThread(SmsThread& t);
    void saveIndex();
    int unreadCount() const;
    void tick(int64_t nowEpochMs);
    void setHooks(std::function<void(int)> onIncoming,
                  std::function<void(int)> onThreadRead,
                  std::function<void()> onChanged) {
        onIncoming_ = std::move(onIncoming);
        onThreadRead_ = std::move(onThreadRead);
        onChanged_ = std::move(onChanged);
    }
    const std::string& lastSimSender() const { return lastSimSender_; }

private:
    struct Pending { int threadId; int messageId; int64_t due; bool autoReply; std::string replyNumber; std::string replyText; };
    std::string autoReplyFor(const std::string& body, const std::string& name);
    Store* store_ = nullptr;
    Settings* settings_ = nullptr;
    ContactsService* contacts_ = nullptr;
    std::vector<SmsThread> threads_;
    std::vector<Pending> pending_;
    int nextThreadId_ = 1;
    std::string lastSimSender_ = "Taylor Brooks";
    std::function<void(int)> onIncoming_;
    std::function<void(int)> onThreadRead_;
    std::function<void()> onChanged_;
};

class TelephonyService {
public:
    enum class State { Idle, Dialing, Active, Incoming, Ended };
    void init(Store& store, Settings& settings, ContactsService& contacts);
    void tick(int64_t nowMs, int64_t epochMs);
    bool dial(const std::string& number);
    bool answer();
    bool decline();
    bool hangup();
    void triggerIncoming(const std::string& number);
    void setNextIncomingNumber(const std::string& n) { nextIncomingNumber_ = n; }
    const std::string& nextIncomingNumber() const { return nextIncomingNumber_; }
    bool setIncomingNumber(const std::string& number);
    State state() const { return state_; }
    const std::string& number() const { return number_; }
    std::string displayName() const;
    int durationSec() const;
    const std::vector<CallRecord>& callLog() const { return callLog_; }
    std::vector<CallRecord>& callLog() { return callLog_; }
    void markCallLogSeen();
    void addSeedCall(const std::string& number, CallType type, int64_t time, int duration, bool seen);
    void saveCallLog();
    void loadCallLog();
    int missedUnseenCount() const;
    bool clir() const { return false; }
    void setHooks(std::function<void()> onChanged,
                  std::function<void(const CallRecord&)> onMissed) {
        onChanged_ = std::move(onChanged);
        onMissed_ = std::move(onMissed);
    }
    bool simulated() const { return true; }

private:
    void startRecord(CallType type, int duration);
    Store* store_ = nullptr;
    Settings* settings_ = nullptr;
    ContactsService* contacts_ = nullptr;
    State state_ = State::Idle;
    std::string number_ = "";
    int64_t stateAt_ = 0;
    int64_t activeAt_ = 0;
    std::vector<CallRecord> callLog_;
    int nextCallId_ = 1;
    int64_t ringDeadline_ = 0;
    int64_t lastNow_ = 0;
    std::string nextIncomingNumber_ = "(555) 010-4477";
    std::function<void()> onChanged_;
    std::function<void(const CallRecord&)> onMissed_;
};

class NetworkService {
public:
    void init(Store& store, Settings& settings);
    NetworkState& state() { return state_; }
    const NetworkState& state() const { return state_; }
    void setAirplane(bool on);
    void setDataEnabled(bool on);
    void setRoamingAllowed(bool on);
    void setRoaming(bool on);
    void setOperatorName(const std::string& name);
    void setApn(const Apn& apn);
    void addUsage(int64_t rx, int64_t tx);
    void simulateSignal(int bars);
    void simulateLoss(bool lost);
    void triggerScan();
    std::vector<std::string> availableOperators() const;
    std::string carrierBanner() const;
    void save();
    void load();
    void tick(int64_t nowMs);
    void setOnRegistrationChanged(std::function<void(bool)> cb) { onRegistration_ = std::move(cb); }

private:
    Store* store_ = nullptr;
    Settings* settings_ = nullptr;
    NetworkState state_;
    int64_t nextSignalChange_ = 0;
    int64_t lossUntil_ = 0;
    bool scanning_ = false;
    int64_t scanUntil_ = 0;
    bool lastRegistered_ = true;
    std::function<void(bool)> onRegistration_;
    void notifyRegistration();
};

// The real, QEMU user-mode NAT link. This is deliberately separate from
// NetworkService, which is the simulated LTE radio.
struct HostNetworkState {
    bool present = false;
    bool up = false;
    bool hasIp = false;
    std::string iface = "eth0";
    std::string operstate = "unknown";
    std::string mac;
    std::string ip;
    std::string gateway;
    std::string dns;
    int64_t rxBytes = 0;
    int64_t txBytes = 0;
    bool testing = false;
    bool tested = false;
    bool online = false;
    std::string testResult;
    int testMs = 0;
    int64_t testedAtMs = 0;
};

class HostNetworkService {
public:
    HostNetworkService() = default;
    ~HostNetworkService();
    HostNetworkService(const HostNetworkService&) = delete;
    HostNetworkService& operator=(const HostNetworkService&) = delete;

    void init();
    void refresh();
    void tick(int64_t nowMs);
    void startTest();
    const HostNetworkState& state() const { return state_; }

private:
    struct ProbeResult {
        bool done = false;
        bool ok = false;
        std::string detail;
        int ms = 0;
    };
    HostNetworkState state_;
    int64_t lastRefreshMs_ = 0;
    std::mutex testMutex_;
    ProbeResult test_;
    std::thread testThread_;
};

class NotificationService {
public:
    void clear();
    void add(const Notification& n);
    void remove(int id);
    void removeByThread(int threadId);
    void removeByApp(const std::string& appId);
    const std::vector<Notification>& all() const { return items_; }
    std::vector<Notification>& all() { return items_; }
    int count() const { return (int)items_.size(); }
    int nextId() { return nextId_++; }
    void setSimulatedLabel(bool v) { simulated_ = v; }
    int activeCallCount() const { return 0; }

private:
    std::vector<Notification> items_;
    int nextId_ = 1;
    bool simulated_ = true;
};

class AlarmService {
public:
    // repeatDays: bit 0 = Monday ... bit 6 = Sunday (AOSP Alarm.DaysOfWeek order);
    // 0 means a one-shot alarm.
    struct Alarm { int id; int hour; int minute; std::string label; bool enabled; int64_t lastFired; int repeatDays = 0; };
    void init(Store& store, Settings& settings);
    void tick(int64_t nowMs, int64_t epochMs);
    std::vector<Alarm>& alarms() { return alarms_; }
    const std::vector<Alarm>& alarms() const { return alarms_; }
    int add(int hour, int minute, const std::string& label, bool enabled = true,
            int repeatDays = 0);
    void update(const Alarm& a);
    void remove(int id);
    void setEnabled(int id, bool enabled);
    void save();
    void load();
    Alarm* nextAlarm(int64_t epochSec);
    Alarm* ringingAlarm() { return ringing_ ? find(ringingId_) : nullptr; }
    bool ringing() const { return ringing_; }
    void dismiss();
    void snooze(int minutes = 5);
    int64_t snoozeUntil() const { return snoozeUntil_; }
    void setSimulatedLabel(bool) {}
    void setOnRing(std::function<void(const Alarm&)> cb) { onRing_ = std::move(cb); }

private:
    Alarm* find(int id);
    Store* store_ = nullptr;
    Settings* settings_ = nullptr;
    std::vector<Alarm> alarms_;
    int nextId_ = 1;
    bool ringing_ = false;
    int ringingId_ = -1;
    int64_t snoozeUntil_ = 0;
    int64_t lastTick_ = 0;
    int snoozedAlarmId_ = -1;
    std::function<void(const Alarm&)> onRing_;
};

class SimulationService {
public:
    void init(System& sys);
    void tick(int64_t nowMs);
    void triggerCallIn(int ms);
    void triggerSmsIn(int ms);
    void triggerSignalChange();
    bool pendingCall() const { return callAt_ > 0; }
    bool pendingSms() const { return smsAt_ > 0; }
    void setAutoCalls(bool on);
    void setAutoSms(bool on);
    bool autoCalls() const;
    bool autoSms() const;

private:
    System* sys_ = nullptr;
    int64_t started_ = 0;
    int64_t nextAutoSms_ = 0;
    int64_t nextAutoCall_ = 0;
    int64_t nextSignal_ = 0;
    int64_t nextUsage_ = 0;
    int64_t callAt_ = 0;
    int64_t smsAt_ = 0;
    int smsCounter_ = 0;
    int callCounter_ = 0;
};

struct BatteryService {
    BatteryState state;
    void init(Settings& settings);
    void tick(int64_t nowMs);
    uint8_t iconLevel() const { return (uint8_t)state.level; }
};

class System {
public:
    Store store;
    Settings settings;
    ContactsService contacts;
    MessagingService messaging;
    TelephonyService telephony;
    NetworkService network;
    HostNetworkService hostNetwork;
    NotificationService notifications;
    AlarmService alarms;
    SimulationService simulation;
    BatteryService battery;

    bool init(const std::string& dataRoot, std::string* error);
    void tick(int64_t nowMs);
    void setActiveThread(int threadId) { activeThread_ = threadId; }
    int activeThread() const { return activeThread_; }
    void notifySmsNow(int threadId);
    void clearNotifications();
    void rebuildNotifications();
    const Contact* contactFor(const std::string& number) const;
    std::string nameForNumber(const std::string& number) const;
    int64_t epochMs() const;
    std::string dataRoot() const { return dataRoot_; }
    void resetAllData();
    std::function<void(const std::string&)> toast;
    bool firstBoot = false;

private:
    void seedDefaults();
    std::string dataRoot_;
    int activeThread_ = -1;
    int64_t startedMs_ = 0;
};

}  // namespace flowos
