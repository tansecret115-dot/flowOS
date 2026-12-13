#pragma once
#include <map>
#include <string>

#include "holo/theme.h"
#include "flowos/store.h"

namespace flowos {

class Settings {
public:
    void init(Store& store);
    void save();
    std::string get(const std::string& key, const std::string& fallback = "") const;
    bool getBool(const std::string& key, bool fallback = false) const;
    int getInt(const std::string& key, int fallback = 0) const;
    int64_t getInt64(const std::string& key, int64_t fallback = 0) const;
    void set(const std::string& key, const std::string& value);
    void setBool(const std::string& key, bool value);
    void setInt(const std::string& key, int value);
    void setInt64(const std::string& key, int64_t value);
    holo::ThemeId themeId() const;
    void setThemeId(holo::ThemeId id);
    void resetDefaults();
    bool firstBoot() const { return firstBoot_; }

private:
    Store* store_ = nullptr;
    std::map<std::string, std::string> values_;
    bool firstBoot_ = true;
};

}  // namespace flowos
