#pragma once
#include <cstdint>
#include <string>
#include <vector>

#include "platform.h"

namespace flowos {

// Optional virtual touch controller for automated VM testing. Commands arrive
// as lines on a second QEMU serial port (ttyS1):
//   TAP x y
//   DOWN x y
//   MOVE x y
//   UP
//   DRAG x1 y1 x2 y2 [duration_ms]
// It schedules taps/drags on the normal frame timeline. No effect unless a
// serial port is present.
class VirtualTouch {
public:
    bool init(const std::string& device);
    void apply(int64_t nowMs, PlatformInput& input);
    bool enabled() const { return enabled_; }

private:
    struct Step {
        int64_t at = 0;
        int x = 0, y = 0;
        enum Kind { Press, Move, Release } kind = Move;
    };
    void readSerial(int64_t nowMs);
    void handleLine(const std::string& line, int64_t nowMs);
    int fd_ = -1;
    bool enabled_ = false;
    std::string buffer_;
    std::vector<Step> steps_;
    int vx_ = 0, vy_ = 0;
    bool vdown_ = false;
    bool lastPressed_ = false, lastReleased_ = false;
};

}  // namespace flowos
