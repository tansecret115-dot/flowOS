#include "flowos/services.h"

#include <algorithm>

namespace flowos {

void BatteryService::init(Settings& settings) {
    state.level = std::clamp(settings.getInt("battery_level", 84), 5, 100);
    state.charging = false;
    state.status = "Discharging";
    state.health = "Good";
    state.temperatureC = 27;
    state.voltageMv = 3970;
    state.history.clear();
    int level = state.level;
    for (int i = 0; i < 40; i++) {
        state.history.push_back((uint8_t)std::clamp(level + (int)(i / 6), 1, 100));
    }
}

void BatteryService::tick(int64_t nowMs) {
    static int64_t last = 0;
    static bool initialized = false;
    if (!initialized) { last = nowMs; initialized = true; }
    if (nowMs - last < 600000) return;  // 1% every ten minutes
    last = nowMs;
    state.level = std::max(5, state.level - 1);
    state.history.erase(state.history.begin());
    state.history.push_back((uint8_t)state.level);
}

}  // namespace flowos
