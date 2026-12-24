#include "flowos/services.h"

#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <chrono>
#include <ctime>
#include <tuple>

namespace flowos {
namespace {
int64_t steadyMs() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}
std::string snippet(const std::string& body, size_t maxLen = 80) {
    std::string s = body;
    for (auto& c : s) if (c == '\n' || c == '\r') c = ' ';
    if (s.size() > maxLen) s = s.substr(0, maxLen - 3) + "...";
    return s;
}
}  // namespace

int64_t System::epochMs() const {
    using namespace std::chrono;
    return duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
}

const Contact* System::contactFor(const std::string& number) const {
    return contacts.byNumber(number);
}

std::string System::nameForNumber(const std::string& number) const {
    return contacts.displayName(number);
}

bool System::init(const std::string& dataRoot, std::string* error) {
    dataRoot_ = dataRoot;
    startedMs_ = steadyMs();
    if (!store.init(dataRoot, error)) return false;
    store.mkdirs("system");
    store.mkdirs("contacts");
    store.mkdirs("messages");
    store.mkdirs("calllog");
    store.mkdirs("apps");
    store.mkdirs("media");
    store.mkdirs("media/screenshots");
    settings.init(store);
    firstBoot = settings.firstBoot();
    contacts.init(store);
    network.init(store, settings);
    hostNetwork.init();
    network.setOnRegistrationChanged([this](bool up) {
        Notification n;
        n.kind = NotificationKind::Info;
        n.appId = "settings";
        n.title = "Mobile network";
        n.text = up ? ("Registered on " + network.state().operatorName + " (simulated)")
                    : "No service · simulated LTE";
        n.time = epochMs();
        notifications.add(n);
        if (toast) toast(n.text);
    });
    messaging.init(store, settings, contacts);
    telephony.init(store, settings, contacts);
    alarms.init(store, settings);
    battery.init(settings);
    if (firstBoot || contacts.empty()) seedDefaults();
    // Wire notification hooks only after seed data exists.
    messaging.setHooks(
        [this](int tid) { notifySmsNow(tid); },
        [this](int tid) { notifications.removeByThread(tid); },
        nullptr);
    telephony.setHooks(
        nullptr,
        [this](const CallRecord& r) {
            Notification n;
            n.kind = NotificationKind::MissedCall;
            n.appId = "phone";
            n.title = "Missed call";
            n.text = r.name + "  " + r.number;
            n.time = epochMs();
            notifications.add(n);
            if (toast) toast("Missed call from " + r.name);
        });
    alarms.setOnRing([this](const AlarmService::Alarm& a) {
        Notification n;
        n.kind = NotificationKind::Alarm;
        n.appId = "clock";
        n.title = a.label;
        n.text = "Alarm ringing";
        n.time = epochMs();
        n.ongoing = true;
        notifications.add(n);
    });
    rebuildNotifications();
    telephony.setNextIncomingNumber(settings.get("sim_call_number", "(555) 010-4477"));
    if (firstBoot) {
        Notification n;
        n.kind = NotificationKind::Info;
        n.appId = "settings";
        n.title = "flowOS 1.0";
        n.text = "Holo UI ready. Cellular connectivity is simulated.";
        n.time = epochMs();
        notifications.add(n);
    }
    simulation.init(*this);
    return true;
}

void System::seedDefaults() {
    if (!contacts.empty()) return;
    int alex = contacts.add("Alex Chen", "(555) 010-2201", "alex@flow.example");
    int jordan = contacts.add("Jordan Smith", "(555) 010-3312", "jordan@flow.example");
    int sam = contacts.add("Sam Rivera", "(555) 010-4477", "sam@flow.example");
    int taylor = contacts.add("Taylor Brooks", "(555) 010-5520", "taylor@flow.example");
    int casey = contacts.add("Casey Morgan", "(555) 010-6634", "casey@flow.example");
    int support = contacts.add("flowOS Support", "(555) 019-9000", "support@flowos.example");
    contacts.byId(alex)->created = (int64_t)time(nullptr) - 900000;
    contacts.byId(jordan)->created = (int64_t)time(nullptr) - 880000;
    contacts.byId(sam)->created = (int64_t)time(nullptr) - 860000;
    contacts.byId(taylor)->created = (int64_t)time(nullptr) - 840000;
    contacts.byId(casey)->created = (int64_t)time(nullptr) - 820000;
    contacts.byId(support)->created = (int64_t)time(nullptr) - 800000;
    contacts.save();

    int64_t now = epochMs();
    auto seedThread = [&](const std::string& number, int contactId, int64_t updated, int unread,
                          const std::vector<std::tuple<bool, std::string, int64_t, int>>& msgs) -> int {
        SmsThread t;
        t.id = messaging.threads().empty() ? 1 : 0;
        // Use the service's thread index so IDs remain consistent.
        int tid = messaging.openThread(number);
        SmsThread* pt = messaging.thread(tid);
        if (!pt) return -1;
        pt->contactId = contactId;
        pt->unread = unread;
        pt->updated = updated;
        for (auto& [out, body, ts, st] : msgs) {
            SmsMessage m;
            m.id = pt->nextMessageId++;
            m.time = ts;
            m.direction = out ? SmsDirection::Outgoing : SmsDirection::Incoming;
            m.status = (SmsStatus)st;
            m.body = body;
            pt->messages.push_back(m);
        }
        messaging.saveThread(*pt);
        return tid;
    };

    seedThread("(555) 010-2201", alex, now - 25 * 3600 * 1000LL, 0,
               {{false, "Hey, are we still on for dinner tonight?", now - 27 * 3600 * 1000LL, (int)SmsStatus::Received},
                {true, "Definitely. I'll bring the flowOS demo. You have to see the Holo UI.", now - 26 * 3600 * 1000LL, (int)SmsStatus::Delivered},
                {false, "Perfect. See you at 7.", now - 25 * 3600 * 1000LL, (int)SmsStatus::Received}});
    seedThread("(555) 010-5520", taylor, now - 2 * 3600 * 1000LL, 1,
               {{false, "Did you see the LTE simulation? Signal shows full bars.", now - 2 * 3600 * 1000LL, (int)SmsStatus::Received}});
    seedThread("(555) 019-9000", support, now - 45 * 60 * 1000LL, 1,
               {{false, "Welcome to flowOS 1.0. The lock screen, LTE network and calls here are simulated. Open Settings > System > Simulation to test incoming events.", now - 45 * 60 * 1000LL, (int)SmsStatus::Received}});

    int64_t nowSec = (int64_t)time(nullptr);
    telephony.addSeedCall("(555) 010-4477", CallType::Missed, nowSec - 3 * 3600, 0, false);
    telephony.addSeedCall("(555) 010-2201", CallType::Outgoing, nowSec - 26 * 3600, 326, true);
    telephony.addSeedCall("(555) 010-3312", CallType::Incoming, nowSec - 2 * 86400, 184, true);
    telephony.addSeedCall("(555) 010-5520", CallType::Outgoing, nowSec - 3 * 86400, 0, true);

    if (alarms.alarms().empty()) {
        alarms.add(7, 30, "Morning", false);
        alarms.add(9, 15, "Team sync", false);
    }
    settings.setInt64("first_boot_epoch", (int64_t)time(nullptr));
    settings.set("owner_name", settings.get("owner_name", "flowOS User"));
}

void System::notifySmsNow(int threadId) {
    if (activeThread_ == threadId) {
        messaging.markRead(threadId);
        return;
    }
    SmsThread* t = messaging.thread(threadId);
    if (!t) return;
    notifications.removeByThread(threadId);
    std::string body = "New message";
    for (auto it = t->messages.rbegin(); it != t->messages.rend(); ++it) {
        if (it->direction == SmsDirection::Incoming) { body = it->body; break; }
    }
    Notification n;
    n.kind = NotificationKind::Sms;
    n.appId = "messaging";
    n.title = nameForNumber(t->number);
    n.text = snippet(body);
    n.time = epochMs();
    n.threadId = threadId;
    notifications.add(n);
    if (toast) toast("New message from " + n.title);
}

void System::rebuildNotifications() {
    notifications.clear();
    for (auto& t : messaging.threads()) {
        if (t.unread <= 0) continue;
        std::string body = "New message";
        for (auto it = t.messages.rbegin(); it != t.messages.rend(); ++it) {
            if (it->direction == SmsDirection::Incoming) { body = it->body; break; }
        }
        Notification n;
        n.kind = NotificationKind::Sms;
        n.appId = "messaging";
        n.title = contacts.displayName(t.number);
        n.text = snippet(body);
        n.time = t.updated;
        n.threadId = t.id;
        notifications.add(n);
    }
    for (auto& r : telephony.callLog()) {
        if (r.type != CallType::Missed || r.seen) continue;
        Notification n;
        n.kind = NotificationKind::MissedCall;
        n.appId = "phone";
        n.title = "Missed call";
        n.text = r.name + "  " + r.number;
        n.time = r.time * 1000;
        notifications.add(n);
    }
}

void System::clearNotifications() {
    notifications.clear();
    messaging.markAllRead();
    telephony.markCallLogSeen();
}

void System::tick(int64_t nowMs) {
    int64_t epoch = epochMs();
    network.tick(nowMs);
    hostNetwork.tick(nowMs);
    messaging.tick(epoch);
    telephony.tick(nowMs, epoch);
    alarms.tick(nowMs, epoch);
    battery.tick(nowMs);
    simulation.tick(nowMs);
}

void System::resetAllData() {
    // Factory data reset wipes all user data under /data (simulated phone
    // databases, installed APKs, media, settings and any user-created files or
    // folders), then recreates the system settings directory for first-run
    // seeding after reboot.
    for (const auto& name : store.list("")) {
        const std::string rel = name;
        if (store.isDir(rel)) store.removeDir(rel);
        else store.remove(rel);
    }
    store.mkdirs("system");
}

}  // namespace flowos
