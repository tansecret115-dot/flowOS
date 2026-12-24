#pragma once
#include <cstdint>
#include <string>
#include <vector>

#include "holo/types.h"

namespace flowos {

// All network/telephony data in flowOS is simulated. Numbers use the reserved
// fictional 555-01xx range.
struct Contact {
    int id = 0;
    std::string name;
    std::string number;
    std::string email;
    bool favorite = false;
    int colorIndex = 0;
    int64_t created = 0;
};

enum class SmsStatus { Sent, Delivered, Received, Failed };
enum class SmsDirection { Incoming, Outgoing };

struct SmsMessage {
    int id = 0;
    int64_t time = 0;
    SmsDirection direction = SmsDirection::Incoming;
    std::string body;
    SmsStatus status = SmsStatus::Received;
    // Simulated MMS attachment (empty for plain SMS). Persisted so MMS
    // conversations survive reboots like the rest of the message store.
    std::string attachmentKind;    // picture | audio | video | slideshow
    std::string attachmentName;
    std::string attachmentDetail;
};

struct SmsThread {
    int id = 0;
    std::string number;
    int contactId = -1;
    int64_t updated = 0;
    int unread = 0;
    std::string draft;
    std::vector<SmsMessage> messages;
    int nextMessageId = 1;
};

enum class CallType { Incoming, Outgoing, Missed };
struct CallRecord {
    int id = 0;
    std::string number;
    std::string name;
    CallType type = CallType::Outgoing;
    int64_t time = 0;
    int durationSec = 0;
    bool seen = true;
};

enum class NotificationKind { Sms, MissedCall, Alarm, Music, Update, Info };
struct Notification {
    int id = 0;
    NotificationKind kind = NotificationKind::Info;
    std::string appId;
    std::string title;
    std::string text;
    int64_t time = 0;
    int threadId = -1;
    bool ongoing = false;
};

struct Apn {
    std::string name = "flow LTE";
    std::string apn = "flow.lte";
    std::string mcc = "310";
    std::string mnc = "990";
    std::string type = "default";
    bool selected = true;
};

struct NetworkState {
    std::string operatorName = "flow Wireless LTE";
    bool airplane = false;
    bool dataEnabled = true;
    bool dataRoaming = false;
    bool roaming = false;
    bool registered = true;
    bool emergencyOnly = false;
    int signalBars = 4;       // 0..4
    int signalDbm = -67;
    std::string tech = "LTE";
    std::string dataState = "Connected";
    std::string serviceState = "In service";
    int64_t dataRx = 134217728;  // simulated counters
    int64_t dataTx = 15360000;
    int64_t cycleRx = 0;
    int64_t cycleTx = 0;
    std::vector<uint32_t> dailyMb;  // last 30 days, simulated
    Apn apn;
};

struct BatteryState {
    int level = 84;
    bool charging = false;
    std::string status = "Discharging";
    std::string health = "Good";
    int temperatureC = 28;
    int voltageMv = 3970;
    std::vector<uint8_t> history;  // last 40 samples
};

struct InstalledApk {
    std::string package;
    std::string label;
    std::string versionName;
    int versionCode = 0;
    std::string path;
    std::string activity;      // first launchable activity, if known
    std::string permissions;   // comma separated
    int64_t installedAt = 0;
    bool launchable = false;
};

namespace palette {
inline holo::Color avatarColor(int idx) {
    static const uint32_t colors[] = {0x33b5e5, 0x99cc00, 0xffbb33, 0xff4444,
                                      0xaa66cc, 0x00bfa5, 0x5c6bc0, 0xef6c00};
    uint32_t v = colors[(idx % 8 + 8) % 8];
    return holo::Color::hex(v);
}
}  // namespace palette

}  // namespace flowos
