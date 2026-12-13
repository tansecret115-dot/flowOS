#include "platform.h"

#include <fcntl.h>
#include <linux/fb.h>
#include <linux/input.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <algorithm>
#include <dirent.h>

namespace flowos {
namespace {
int gX = 0, gY = 0;
bool gDown = false, gPressed = false, gReleased = false;
bool shiftDown = false;

bool hasBit(const unsigned long* bits, int bit) {
    return bits[bit / (8 * sizeof(long))] & (1UL << (bit % (8 * sizeof(long))));
}

void logmsg(const char* msg) {
    int fd = open("/dev/kmsg", O_WRONLY | O_CLOEXEC);
    if (fd >= 0) { write(fd, msg, strlen(msg)); close(fd); }
    fprintf(stderr, "%s\n", msg);
}

char mapKey(int code, bool shift) {
    if (code >= KEY_A && code <= KEY_Z) {
        char c = (char)('a' + code - KEY_A);
        return shift ? (char)(c - 32) : c;
    }
    if (code >= KEY_1 && code <= KEY_9) return (char)('1' + code - KEY_1);
    switch (code) {
        case KEY_0: return '0';
        case KEY_SPACE: return ' ';
        case KEY_DOT: return '.';
        case KEY_COMMA: return ',';
        case KEY_MINUS: return shift ? '_' : '-';
        case KEY_EQUAL: return shift ? '+' : '=';
        case KEY_SLASH: return shift ? '?' : '/';
        case KEY_SEMICOLON: return shift ? ':' : ';';
        case KEY_APOSTROPHE: return shift ? '"' : '\'';
        case KEY_LEFTBRACE: return shift ? '{' : '[';
        case KEY_RIGHTBRACE: return shift ? '}' : ']';
        case KEY_BACKSLASH: return shift ? '|' : '\\';
        case KEY_GRAVE: return shift ? '~' : '`';
        case KEY_2: return shift ? '@' : '2';
        case KEY_3: return shift ? '#' : '3';
        case KEY_4: return shift ? '$' : '4';
        case KEY_5: return shift ? '%' : '5';
        case KEY_6: return shift ? '^' : '6';
        case KEY_7: return shift ? '&' : '7';
        case KEY_8: return shift ? '*' : '8';
        case KEY_9: return shift ? '(' : '9';
        case KEY_TAB: return '\t';
        default: return 0;
    }
}
}  // namespace

bool FbPlatform::init(std::string* error) {
    fbFd_ = open("/dev/fb0", O_RDWR | O_CLOEXEC);
    if (fbFd_ < 0) { if (error) *error = "cannot open /dev/fb0"; return false; }
    struct fb_var_screeninfo vi {};
    struct fb_fix_screeninfo fi {};
    if (ioctl(fbFd_, FBIOGET_VSCREENINFO, &vi) || ioctl(fbFd_, FBIOGET_FSCREENINFO, &fi)) {
        if (error) *error = "fb ioctl failed"; return false;
    }
    if (vi.bits_per_pixel != 32) { if (error) *error = "unsupported fb bpp"; return false; }
    width_ = vi.xres;
    height_ = vi.yres;
    lineLength_ = fi.line_length;
    fbBytes_ = fi.line_length * vi.yres;
    fbMem_ = (uint32_t*)mmap(nullptr, fbBytes_, PROT_READ | PROT_WRITE, MAP_SHARED, fbFd_, 0);
    if (fbMem_ == MAP_FAILED) { if (error) *error = "fb mmap failed"; return false; }
    pixels_.assign((size_t)width_ * height_, 0xff000000u);
    logmsg("flowOS: framebuffer ready");

    DIR* d = opendir("/dev/input");
    if (d) {
        struct dirent* ent;
        while ((ent = readdir(d))) {
            if (strncmp(ent->d_name, "event", 5) != 0) continue;
            char path[128];
            snprintf(path, sizeof(path), "/dev/input/%s", ent->d_name);
            int fd = open(path, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
            if (fd < 0) continue;
            char devname[128] = "";
            ioctl(fd, EVIOCGNAME(sizeof(devname) - 1), devname);
            { char lb[300]; snprintf(lb, sizeof(lb), "flowOS: input %s name='%s'", path, devname); logmsg(lb); }
            unsigned long evbits[(EV_MAX + 8 * sizeof(long) - 1) / (8 * sizeof(long))] = {};
            unsigned long absbits[(ABS_MAX + 8 * sizeof(long) - 1) / (8 * sizeof(long))] = {};
            unsigned long relbits[(REL_MAX + 8 * sizeof(long) - 1) / (8 * sizeof(long))] = {};
            unsigned long keybits[(KEY_MAX + 8 * sizeof(long) - 1) / (8 * sizeof(long))] = {};
            ioctl(fd, EVIOCGBIT(0, sizeof(evbits)), evbits);
            ioctl(fd, EVIOCGBIT(EV_ABS, sizeof(absbits)), absbits);
            ioctl(fd, EVIOCGBIT(EV_REL, sizeof(relbits)), relbits);
            ioctl(fd, EVIOCGBIT(EV_KEY, sizeof(keybits)), keybits);
            const bool absPointer = hasBit(evbits, EV_ABS) && hasBit(absbits, ABS_X) && hasBit(absbits, ABS_Y);
            const bool relPointer = hasBit(evbits, EV_REL) && hasBit(relbits, REL_X) && hasBit(relbits, REL_Y);
            if (absPointer || relPointer) {
                pointerFd_ = fd;
                if (absPointer) {
                    struct input_absinfo ai {};
                    if (!ioctl(fd, EVIOCGABS(ABS_X), &ai)) { absMinX_ = ai.minimum; absMaxX_ = ai.maximum; lastX_ = width_ / 2; }
                    { char lb[240]; snprintf(lb, sizeof(lb), "flowOS: pointer ranges x=%d..%d", absMinX_, absMaxX_); logmsg(lb); }
                    if (!ioctl(fd, EVIOCGABS(ABS_Y), &ai)) { absMinY_ = ai.minimum; absMaxY_ = ai.maximum; lastY_ = height_ / 2; }
                    { char lb[240]; snprintf(lb, sizeof(lb), "flowOS: pointer ranges y=%d..%d", absMinY_, absMaxY_); logmsg(lb); }
                } else {
                    lastX_ = width_ / 2;
                    lastY_ = height_ / 2;
                    { char lb[240]; snprintf(lb, sizeof(lb), "flowOS: relative pointer %s", devname); logmsg(lb); }
                }
                const bool mouse = hasBit(keybits, BTN_LEFT) || hasBit(keybits, BTN_MOUSE) || relPointer;
                if (mouse) {
                    mouseFds_.push_back(fd);
                    { char lb[240]; snprintf(lb, sizeof(lb), "flowOS: pointer %s is mouse-like", devname); logmsg(lb); }
                } else {
                    { char lb[240]; snprintf(lb, sizeof(lb), "flowOS: pointer %s is touch-like", devname); logmsg(lb); }
                }
                inputFds_.push_back(fd);
            } else if (hasBit(evbits, EV_KEY) && hasBit(keybits, KEY_A)) {
                keyboardFd_ = fd;
                inputFds_.push_back(fd);
            } else {
                close(fd);
            }
        }
        closedir(d);
    }
    { char lb[200]; snprintf(lb, sizeof(lb), "flowOS: input enumeration done: pointer=%d mouse=%zu keyboard=%d fds=%zu", pointerFd_, mouseFds_.size(), keyboardFd_, inputFds_.size()); logmsg(lb); }
    return true;
}

void FbPlatform::shutdown() {
    if (fbMem_ && fbMem_ != MAP_FAILED) munmap(fbMem_, fbBytes_);
    for (int fd : inputFds_) close(fd);
    if (fbFd_ >= 0) close(fbFd_);
    fbFd_ = -1;
    fbMem_ = nullptr;
}

void FbPlatform::present() {
    if (!fbMem_) return;
    if (lineLength_ == (size_t)width_ * 4) {
        memcpy(fbMem_, pixels_.data(), (size_t)width_ * 4 * height_);
    } else {
        for (int y = 0; y < height_; y++)
            memcpy((uint8_t*)fbMem_ + y * lineLength_, pixels_.data() + (size_t)y * width_, (size_t)width_ * 4);
    }
}

void FbPlatform::poll(PlatformInput& in) {
    in = PlatformInput();
    gPressed = gReleased = false;
    mouseActivity_ = false;
    char ch = 0;
    bool specialBack = false, specialHome = false, specialMenu = false;
    for (int fd : inputFds_) {
        const bool mouseFd = std::find(mouseFds_.begin(), mouseFds_.end(), fd) != mouseFds_.end();
        struct input_event ev;
        int dbgEvents = 0;
        while (read(fd, &ev, sizeof(ev)) == (ssize_t)sizeof(ev)) {
            (void)dbgEvents;
            if (ev.type == EV_REL) {
                if (ev.code == REL_X) {
                    lastX_ = std::clamp(lastX_ + ev.value, 0, width_ - 1);
                    hasMove_ = true;
                    mouseActivity_ = true;
                } else if (ev.code == REL_Y) {
                    lastY_ = std::clamp(lastY_ + ev.value, 0, height_ - 1);
                    hasMove_ = true;
                    mouseActivity_ = true;
                }
            } else if (ev.type == EV_ABS) {
                if (ev.code == ABS_X) {
                    int range = std::max(1, absMaxX_ - absMinX_);
                    lastX_ = std::clamp((int)((int64_t)(ev.value - absMinX_) * (width_ - 1) / range), 0, width_ - 1);
                    hasMove_ = true;
                    if (mouseFd) mouseActivity_ = true;
                } else if (ev.code == ABS_Y) {
                    int range = std::max(1, absMaxY_ - absMinY_);
                    lastY_ = std::clamp((int)((int64_t)(ev.value - absMinY_) * (height_ - 1) / range), 0, height_ - 1);
                    hasMove_ = true;
                    if (mouseFd) mouseActivity_ = true;
                }
            } else if (ev.type == EV_KEY) {
                if (ev.code == BTN_LEFT || ev.code == BTN_TOUCH || ev.code == BTN_MOUSE) {
                    if (ev.value) { down_ = true; gPressed = true; }
                    else { down_ = false; gReleased = true; }
                    if (mouseFd && (ev.code == BTN_LEFT || ev.code == BTN_MOUSE)) mouseActivity_ = true;
                } else if (ev.code == KEY_LEFTSHIFT || ev.code == KEY_RIGHTSHIFT) {
                    shiftDown = ev.value != 0;
                } else if (ev.value) {
                    if (ev.code == KEY_BACK || ev.code == KEY_ESC) specialBack = true;
                    else if (ev.code == KEY_HOME) specialHome = true;
                    else if (ev.code == KEY_MENU) specialMenu = true;
                    else if (ev.code == KEY_ENTER || ev.code == KEY_KPENTER) ch = '\n';
                    else if (ev.code == KEY_BACKSPACE) ch = '\b';
                    else if (ev.code == KEY_DELETE) ch = 0x7f;
                    else { char c = mapKey(ev.code, shiftDown); if (c) ch = c; }
                }
            }
        }
    }
    in.x = lastX_;
    in.y = lastY_;
    in.down = down_;
    in.pressed = gPressed;
    in.released = gReleased;
    in.backKey = specialBack;
    in.homeKey = specialHome;
    in.menuKey = specialMenu;
    in.text = ch;
    in.mouseMotion = mouseActivity_;
    in.keyPressed = ch != 0 || specialBack || specialHome || specialMenu;
    in.keyCode = ch == '\b' ? KEY_BACKSPACE : (ch == '\n' ? KEY_ENTER : 0);
}

void FbPlatform::saveScreenshot(const std::string& path) {
    FILE* f = fopen(path.c_str(), "wb");
    if (!f) return;
    fprintf(f, "P6\n%d %d\n255\n", width_, height_);
    for (int y = 0; y < height_; y++)
        for (int x = 0; x < width_; x++) {
            uint32_t p = pixels_[(size_t)y * width_ + x];
            fputc((p >> 16) & 255, f); fputc((p >> 8) & 255, f); fputc(p & 255, f);
        }
    fclose(f);
}

bool SimPlatform::init(int w, int h, std::string*) {
    width_ = w;
    height_ = h;
    pixels_.assign((size_t)w * h, 0xff000000u);
    return true;
}

void SimPlatform::poll(PlatformInput& in) {
    if (hasQueued_) { in = queued_; hasQueued_ = false; }
    else in = PlatformInput();
}

bool SimPlatform::savePPM(const std::string& path) {
    FILE* f = fopen(path.c_str(), "wb");
    if (!f) return false;
    fprintf(f, "P6\n%d %d\n255\n", width_, height_);
    for (int y = 0; y < height_; y++)
        for (int x = 0; x < width_; x++) {
            uint32_t p = pixels_[(size_t)y * width_ + x];
            fputc((p >> 16) & 255, f); fputc((p >> 8) & 255, f); fputc(p & 255, f);
        }
    fclose(f);
    return true;
}

}  // namespace flowos
