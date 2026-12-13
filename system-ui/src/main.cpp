// flowOS system server entry point.
// The system server owns the framebuffer, input, system UI and all applications.
#include <fcntl.h>
#include <signal.h>
#include <sys/reboot.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <string>
#include <thread>

#include "holo/canvas.h"
#include "holo/font.h"
#include "platform.h"
#include "shell.h"
#include "virtual_touch.h"

using namespace holo;

namespace {
volatile sig_atomic_t gStop = 0;
void onSignal(int) { gStop = 1; }

std::string assetRoot() {
    if (access("/usr/share/flowos/fonts/Roboto-Regular.ttf", R_OK) == 0) return "/usr/share/flowos";
    return "assets";
}

void kmsg(const char* msg) {
    int fd = open("/dev/kmsg", O_WRONLY | O_CLOEXEC);
    if (fd >= 0) {
        write(fd, msg, strlen(msg));
        close(fd);
    }
    fprintf(stderr, "%s\n", msg);
}

int64_t steadyMs() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

// The Holo UI is always rendered at the Galaxy Nexus logical size. Smaller or
// larger physical framebuffers receive an aspect-correct, centered copy.
constexpr int kLogicalWidth = 720;
constexpr int kLogicalHeight = 1280;

struct DisplayLayout {
    int dstW = kLogicalWidth;
    int dstH = kLogicalHeight;
    int dstX = 0;
    int dstY = 0;
};

DisplayLayout fitDisplay(int physW, int physH) {
    DisplayLayout layout;
    if (physW <= 0 || physH <= 0) return layout;
    if (physW == kLogicalWidth && physH == kLogicalHeight) return layout;
    const float scale = std::min((float)physW / kLogicalWidth,
                                 (float)physH / kLogicalHeight);
    layout.dstW = std::max(1, (int)std::lround(kLogicalWidth * scale));
    layout.dstH = std::max(1, (int)std::lround(kLogicalHeight * scale));
    layout.dstX = (physW - layout.dstW) / 2;
    layout.dstY = (physH - layout.dstH) / 2;
    return layout;
}

bool isNative(const DisplayLayout& layout) {
    return layout.dstW == kLogicalWidth && layout.dstH == kLogicalHeight &&
           layout.dstX == 0 && layout.dstY == 0;
}

// Physical framebuffer pixels -> logical 720x1280 UI coordinates.
void mapPointer(const DisplayLayout& layout, flowos::PlatformInput& in) {
    if (isNative(layout)) return;
    const float x = (in.x - layout.dstX + 0.5f) * kLogicalWidth / layout.dstW - 0.5f;
    const float y = (in.y - layout.dstY + 0.5f) * kLogicalHeight / layout.dstH - 0.5f;
    in.x = std::clamp((int)std::lround(x), 0, kLogicalWidth - 1);
    in.y = std::clamp((int)std::lround(y), 0, kLogicalHeight - 1);
}

// Draw a desktop-style arrow for real mouse/tablet input. Touch and the
// automated virtual-touch channel never set mouseMotion, so no cursor appears
// in that path.
void drawMouseCursor(Canvas& canvas, int x, int y, bool down) {
    const Color outline(0, 0, 0, 235);
    const Color fill = down ? Color::hex(0x33b5e5) : Color::hex(0xf5f7f8);
    auto tri = [&](float ax, float ay, float bx, float by, float cx, float cy, Color c) {
        canvas.fillTriangle(x + ax, y + ay, x + bx, y + by, x + cx, y + cy, c);
    };
    auto quad = [&](float ax, float ay, float bx, float by, float cx, float cy,
                    float dx, float dy, Color c) {
        tri(ax, ay, bx, by, cx, cy, c);
        tri(ax, ay, cx, cy, dx, dy, c);
    };
    tri(0, 0, 0, 29, 22, 19, outline);
    quad(7, 16, 11, 31, 16, 29, 12, 15, outline);
    tri(3, 6, 3, 22, 16, 16, fill);
    quad(10, 19, 13, 27, 14, 26, 11, 17, fill);
}

void presentFrame(Canvas& frame, Canvas& scaled, flowos::FbPlatform& platform,
                  const DisplayLayout& layout) {
    if (isNative(layout)) {
        memcpy(platform.pixels(), frame.pixels(), frame.byteSize());
    } else {
        scaled.clear(Color::hex(0x000000));
        scaled.blitScaled(frame.pixels(), frame.width(), frame.height(),
                          Rect((float)layout.dstX, (float)layout.dstY,
                               (float)layout.dstW, (float)layout.dstH));
        memcpy(platform.pixels(), scaled.pixels(), scaled.byteSize());
    }
    platform.present();
}
}  // namespace

int main(int argc, char** argv) {
    signal(SIGTERM, onSignal);
    signal(SIGINT, onSignal);
    signal(SIGHUP, onSignal);
    std::string dataRoot = "/data";
    if (argc > 2 && !strcmp(argv[1], "--data")) dataRoot = argv[2];

    std::string err;
    flowos::FbPlatform platform;
    if (!platform.init(&err)) {
        fprintf(stderr, "flowOS fatal: %s\n", err.c_str());
        return 1;
    }
    const int physW = platform.width(), physH = platform.height();
    const DisplayLayout layout = fitDisplay(physW, physH);
    Canvas canvas(kLogicalWidth, kLogicalHeight);
    Canvas scaled;
    if (!isNative(layout)) scaled.resize(physW, physH);
    canvas.clear(Color::hex(0x05080b));
    presentFrame(canvas, scaled, platform, layout);
    {
        const char* label = "custom";
        if (physW == 720 && physH == 1280) label = "720p";
        else if (physW == 480 && physH == 854) label = "480p";
        char msg[160];
        snprintf(msg, sizeof(msg),
                 "flowOS: %s display %dx%d, logical %dx%d%s", label, physW, physH,
                 kLogicalWidth, kLogicalHeight, isNative(layout) ? "" : " (scaled)");
        kmsg(msg);
    }

    Fonts fonts;
    std::string assets = assetRoot();
    if (!fonts.loadAll(assets + "/fonts")) {
        fprintf(stderr, "flowOS fatal: %s\n", fonts.error().c_str());
        return 1;
    }
    flowos::VirtualTouch virtualTouch;
    if (virtualTouch.init("/dev/ttyS1")) kmsg("flowOS: virtual touch channel ready /dev/ttyS1");
    flowos::System system;
    if (!system.init(dataRoot, &err)) {
        fprintf(stderr, "flowOS fatal: %s\n", err.c_str());
        return 1;
    }
    system.toast = nullptr;
    flowos::Shell shell(canvas, fonts, system);
    shell.init();
    kmsg("flowOS: system server started");

    int64_t lastFrame = 0;
    bool cursorVisible = false;
    int cursorX = 0, cursorY = 0;
    bool cursorDown = false;
    while (!gStop && !shell.shouldQuit()) {
        flowos::PlatformInput input;
        platform.poll(input);
        mapPointer(layout, input);
        const bool mouseMoved = input.mouseMotion;
        const int mouseX = input.x, mouseY = input.y;
        const bool mouseDown = input.down;
        virtualTouch.apply(steadyMs(), input);
        if (input.quit) break;
        shell.frame(input);
        if (mouseMoved) {
            cursorVisible = true;
            cursorX = mouseX;
            cursorY = mouseY;
            cursorDown = mouseDown;
        }
        if (cursorVisible) drawMouseCursor(canvas, cursorX, cursorY, cursorDown);
        presentFrame(canvas, scaled, platform, layout);
        int64_t now = steadyMs();
        int64_t spent = now - lastFrame;
        lastFrame = now;
        int sleepMs = spent < 16 ? (int)(16 - spent) : 1;
        std::this_thread::sleep_for(std::chrono::milliseconds(sleepMs));
    }
    kmsg("flowOS: system server stopping");
    platform.shutdown();
    return 0;
}
