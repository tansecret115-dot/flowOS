#include "virtual_touch.h"

#include <fcntl.h>
#include <termios.h>
#include <unistd.h>

#include <algorithm>
#include <cstdio>
#include <cstring>

namespace flowos {

bool VirtualTouch::init(const std::string& device) {
    fd_ = open(device.c_str(), O_RDWR | O_NONBLOCK | O_CLOEXEC);
    if (fd_ < 0) return false;
    struct termios tio {};
    if (tcgetattr(fd_, &tio) == 0) {
        cfmakeraw(&tio);
        tcsetattr(fd_, TCSANOW, &tio);
    }
    return true;
}

void VirtualTouch::handleLine(const std::string& line, int64_t now) {
    if (line.empty()) return;
    char cmd[16] = {};
    int x1 = 0, y1 = 0, x2 = 0, y2 = 0, dur = 240;
    if (std::sscanf(line.c_str(), "TAP %d %d", &x1, &y1) == 2) {
        enabled_ = true;
        steps_.push_back({now, x1, y1, Step::Press});
        steps_.push_back({now + 110, x1, y1, Step::Release});
    } else if (std::sscanf(line.c_str(), "DRAG %d %d %d %d %d", &x1, &y1, &x2, &y2, &dur) >= 4) {
        enabled_ = true;
        dur = std::max(80, std::min(1400, dur));
        steps_.push_back({now, x1, y1, Step::Press});
        int n = 18;
        for (int i = 1; i <= n; i++) {
            int x = x1 + (x2 - x1) * i / n;
            int y = y1 + (y2 - y1) * i / n;
            steps_.push_back({now + (int64_t)dur * i / (n + 1), x, y, Step::Move});
        }
        steps_.push_back({now + dur, x2, y2, Step::Release});
    } else if (std::sscanf(line.c_str(), "DOWN %d %d", &x1, &y1) == 2) {
        enabled_ = true;
        steps_.push_back({now, x1, y1, Step::Press});
    } else if (std::sscanf(line.c_str(), "MOVE %d %d", &x1, &y1) == 2) {
        if (enabled_) steps_.push_back({now, x1, y1, Step::Move});
    } else if (line == "UP") {
        if (enabled_) steps_.push_back({now, vx_, vy_, Step::Release});
    }
    std::sort(steps_.begin(), steps_.end(), [](const Step& a, const Step& b) { return a.at < b.at; });
}

void VirtualTouch::readSerial(int64_t now) {
    if (fd_ < 0) return;
    char buf[1024];
    for (;;) {
        ssize_t n = read(fd_, buf, sizeof(buf));
        if (n <= 0) break;
        for (ssize_t i = 0; i < n; i++) {
            char c = buf[i];
            if (c == '\r') continue;
            if (c == '\n') {
                handleLine(buffer_, now);
                buffer_.clear();
            } else if (buffer_.size() < 256) {
                buffer_ += c;
            }
        }
    }
}

void VirtualTouch::apply(int64_t now, PlatformInput& input) {
    readSerial(now);
    lastPressed_ = false;
    lastReleased_ = false;
    if (!enabled_) return;
    while (!steps_.empty() && steps_.front().at <= now) {
        const Step s = steps_.front();
        steps_.erase(steps_.begin());
        vx_ = s.x;
        vy_ = s.y;
        if (s.kind == Step::Press) {
            vdown_ = true;
            lastPressed_ = true;
        } else if (s.kind == Step::Release) {
            vdown_ = false;
            lastReleased_ = true;
        }
    }
    input.x = vx_;
    input.y = vy_;
    input.down = vdown_;
    input.pressed = lastPressed_;
    input.released = lastReleased_;
}

}  // namespace flowos
