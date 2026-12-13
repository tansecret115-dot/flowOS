#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace flowos {

struct PlatformInput {
    int x = 0, y = 0;
    bool down = false;
    bool pressed = false;    // went down this frame
    bool released = false;   // went up this frame
    bool mouseMotion = false; // real mouse/tablet activity this frame
    bool backKey = false;
    bool homeKey = false;
    bool menuKey = false;
    bool keyPressed = false;
    int keyCode = 0;
    char text = 0;
    bool quit = false;
};

// The real VM backend: Linux fbdev + evdev.
class FbPlatform {
public:
    bool init(std::string* error);
    void shutdown();
    int width() const { return width_; }
    int height() const { return height_; }
    uint32_t* pixels() { return pixels_.data(); }
    size_t strideBytes() const { return (size_t)width_ * 4; }
    void present();
    void poll(PlatformInput& in);
    void setPointerVisible(bool visible) { (void)visible; }
    void saveScreenshot(const std::string& path);

private:
    int width_ = 0, height_ = 0;
    int fbFd_ = -1;
    uint32_t* fbMem_ = nullptr;
    size_t fbBytes_ = 0;
    size_t lineLength_ = 0;
    std::vector<uint32_t> pixels_;
    std::vector<int> inputFds_;
    std::vector<int> mouseFds_;
    int pointerFd_ = -1, keyboardFd_ = -1;
    bool mouseActivity_ = false;
    int lastX_ = 360, lastY_ = 640;
    int absMinX_ = 0, absMaxX_ = 32767, absMinY_ = 0, absMaxY_ = 32767;
    bool down_ = false;
    bool pendingDown_ = false, pendingUp_ = false;
    bool hasMove_ = false;
};

// Offscreen simulator backend used for fast visual iteration and tests.
class SimPlatform {
public:
    bool init(int w, int h, std::string* error);
    int width() const { return width_; }
    int height() const { return height_; }
    uint32_t* pixels() { return pixels_.data(); }
    size_t strideBytes() const { return (size_t)width_ * 4; }
    void present() {}
    void poll(PlatformInput& in);
    void setPendingInput(const PlatformInput& in) { queued_ = in; hasQueued_ = true; }
    bool savePPM(const std::string& path);

private:
    int width_ = 0, height_ = 0;
    std::vector<uint32_t> pixels_;
    PlatformInput queued_;
    bool hasQueued_ = false;
};

}  // namespace flowos
