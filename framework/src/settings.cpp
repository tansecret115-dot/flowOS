#include "flowos/settings.h"

#include <cstdlib>
#include <sstream>

namespace flowos {

void Settings::resetDefaults() {
    values_.clear();
    values_["theme"] = "dark";
    values_["wallpaper"] = "phase-beam";
    values_["owner_name"] = "flowOS User";
    values_["screen_lock"] = "slide";
    values_["show_touches"] = "0";
    values_["use_24h"] = "0";
    values_["brightness"] = "82";
    values_["auto_rotate"] = "1";
    values_["screen_timeout"] = "60";
    values_["sound_enabled"] = "1";
    values_["ringtone"] = "Flow Signal";
    values_["notification_sound"] = "Holo Ping";
    values_["volume_ring"] = "80";
    values_["volume_media"] = "70";
    values_["volume_alarm"] = "90";
    values_["volume_notification"] = "65";
    values_["sim_autoreply"] = "1";
    values_["sim_signal"] = "1";
    values_["sim_incoming_sms"] = "0";
    values_["sim_incoming_calls"] = "0";
    values_["sim_usage"] = "1";
    values_["data_alert"] = "1";
    values_["unknown_sources"] = "1";
    values_["screen_lock_pin"] = "";
    values_["first_boot_epoch"] = "0";
    values_["boot_count"] = "0";
    values_["developer_touches"] = "0";
    values_["animation_scale"] = "1.0";
}

void Settings::init(Store& store) {
    store_ = &store;
    std::string data;
    firstBoot_ = !store.exists("system/settings.txt");
    resetDefaults();
    if (store.read("system/settings.txt", data)) {
        std::istringstream in(data);
        std::string line;
        while (std::getline(in, line)) {
            if (line.empty() || line[0] == '#') continue;
            auto pos = line.find('=');
            if (pos == std::string::npos) continue;
            values_[line.substr(0, pos)] = unescapeField(line.substr(pos + 1));
        }
        firstBoot_ = false;
    }
    setInt("boot_count", getInt("boot_count") + 1);
    save();
}

void Settings::save() {
    if (!store_) return;
    std::string data = "# flowOS settings\n";
    for (auto& kv : values_) data += kv.first + "=" + escapeField(kv.second) + "\n";
    store_->write("system/settings.txt", data);
}

std::string Settings::get(const std::string& key, const std::string& fallback) const {
    auto it = values_.find(key);
    return it == values_.end() ? fallback : it->second;
}

bool Settings::getBool(const std::string& key, bool fallback) const {
    std::string v = get(key, fallback ? "1" : "0");
    return v == "1" || v == "true" || v == "on";
}

int Settings::getInt(const std::string& key, int fallback) const {
    std::string v = get(key, "");
    if (v.empty()) return fallback;
    try { return std::stoi(v); } catch (...) { return fallback; }
}

int64_t Settings::getInt64(const std::string& key, int64_t fallback) const {
    std::string v = get(key, "");
    if (v.empty()) return fallback;
    try { return std::stoll(v); } catch (...) { return fallback; }
}

void Settings::set(const std::string& key, const std::string& value) {
    values_[key] = value;
    save();
}

void Settings::setBool(const std::string& key, bool value) { set(key, value ? "1" : "0"); }
void Settings::setInt(const std::string& key, int value) { set(key, std::to_string(value)); }
void Settings::setInt64(const std::string& key, int64_t value) { set(key, std::to_string(value)); }

holo::ThemeId Settings::themeId() const {
    return get("theme", "dark") == "light" ? holo::ThemeId::HoloLight : holo::ThemeId::HoloDark;
}

void Settings::setThemeId(holo::ThemeId id) {
    set("theme", id == holo::ThemeId::HoloLight ? "light" : "dark");
}

}  // namespace flowos
