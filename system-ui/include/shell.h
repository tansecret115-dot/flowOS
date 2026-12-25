#pragma once
#include <cstdint>
#include <deque>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "app.h"
#include "holo/font.h"
#include "holo/image.h"
#include "holo/theme.h"
#include "ui.h"

namespace flowos {

class Launcher;

class Shell {
public:
    Shell(holo::Canvas& canvas, holo::Fonts& fonts, System& system);
    ~Shell();
    void init();
    void frame(const PlatformInput& input);
    void pollToasts();
    bool shouldQuit() const { return quit_; }
    void quit() { quit_ = true; }

    UI& ui() { return ui_; }
    System& system() { return sys_; }
    holo::Canvas& canvas() { return canvas_; }
    holo::Fonts& fontManager() { return fonts_; }
    const holo::Theme& holoTheme() const { return theme_; }
    holo::Theme& holoThemeMutable() { return theme_; }
    void applyThemeFromSettings();

    // Navigation / cross-app intents.
    void launchApp(const std::string& id);
    void goHome();
    void openThread(int threadId);
    void openContact(int contactId);
    void openCallLog();
    void callNumber(const std::string& number);
    void composeTo(const std::string& number);
    void openSettings(const std::string& section = "");
    void openClock(int tab = 0);
    void openGallery(const std::string& album = "");
    void openApkInstaller(const std::string& path);
    void openBrowser(const std::string& url = "");
    void openFiles(const std::string& dir = "");
    void showPowerMenu();
    void requestPowerOff();
    void requestReboot();
    void setWallpaper(const std::string& name);
    std::string wallpaperName() const;
    const holo::Image& wallpaper() const { return wallpaper_; }
    void toast(const std::string& text, int64_t ms = 2600);
    App* appById(const std::string& id);
    App* currentApp() { return currentApp_; }
    const std::string& currentAppId() const { return currentAppId_; }
    bool inApp() const { return currentApp_ != nullptr; }
    bool isLocked() const { return locked_; }
    void unlock();
    void lock();
    void captureRecent(const std::string& appId);
    std::string assetPath(const std::string& rel) const;
    int64_t nowMs() const { return nowMs_; }
    int64_t epochMs() const { return epochMs_; }
    void setRequestedThread(int id) { requestedThread_ = id; }
    int requestedThread() { int v = requestedThread_; requestedThread_ = -1; return v; }
    void setRequestedContact(int id) { requestedContact_ = id; }
    int requestedContact() { int v = requestedContact_; requestedContact_ = -1; return v; }
    void setRequestedPath(const std::string& p) { requestedPath_ = p; }
    std::string requestedPath() { std::string v = requestedPath_; requestedPath_.clear(); return v; }
    void setRequestedSection(const std::string& s) { requestedSection_ = s; }
    std::string requestedSection() { std::string v = requestedSection_; requestedSection_.clear(); return v; }
    void setRequestedUrl(const std::string& s) { requestedUrl_ = s; }
    std::string requestedUrl() { std::string v = requestedUrl_; requestedUrl_.clear(); return v; }

    // System bars.
    void drawStatusBar(UI& ui);
    void drawNavigationBar(UI& ui);
    void drawShade(UI& ui);
    void drawRecents(UI& ui);
    void drawCallScreen(UI& ui);
    void drawAlarmScreen(UI& ui);
    void drawPowerMenu(UI& ui);
    void handleNavAndStatus(UI& ui, const PlatformInput& input);

private:
    void beginBoot();
    void drawBoot();
    void drawLockScreen(UI& ui);
    void drawHome(UI& ui);
    void drawToasts(UI& ui);
    void drawTransition(UI& ui);
    void handleLockGesture(UI& ui, const PlatformInput& input);
    void handleShadeGesture(UI& ui, const PlatformInput& input);
    void handleHardwareBack();
    void performShutdown();
    void drawNotificationIcon(UI& ui, const Notification& n, const holo::Rect& box);
    void updateCallState();
    void toggleAirplaneFromMenu();
    std::string appTitle(const std::string& id);

    holo::Canvas& canvas_;
    holo::Fonts& fonts_;
    System& sys_;
    UI ui_;
    holo::Theme theme_;
    std::unique_ptr<Launcher> launcher_;
    std::map<std::string, std::unique_ptr<App>> apps_;
    App* currentApp_ = nullptr;
    std::string currentAppId_;
    holo::Image wallpaper_;
    holo::Image bootMask_, bootShine_;
    std::string wallpaperName_;

    bool quit_ = false;
    bool booted_ = false;
    bool locked_ = true;
    int64_t startMs_ = 0;
    int64_t nowMs_ = 0;
    int64_t epochMs_ = 0;
    int64_t unlockedAt_ = 0;

    float shade_ = 0;
    bool shadeGesture_ = false;
    bool shadeOpen_ = false;
    int64_t shadeDragStart_ = 0;

    bool recents_ = false;
    std::vector<std::string> recentOrder_;
    struct RecentThumb {
        std::vector<uint32_t> pixels;
        int w = 0, h = 0;
        int64_t taken = 0;
    };
    std::map<std::string, RecentThumb> thumbs_;
    float recentsScroll_ = 0;
    int recentsTouch_ = 0;
    int recentIndex_ = 0;
    bool systemGestureCaptured_ = false;

    bool powerMenu_ = false;
    int powerAction_ = 0;  // 1 power off, 2 reboot
    int64_t powerAt_ = 0;

    bool callScreenWasOpen_ = false;
    bool showCallUI_ = false;
    TelephonyService::State lastCallState_ = TelephonyService::State::Idle;
    int64_t callEndedAt_ = 0;
    bool muted_ = false, speaker_ = false, dialpad_ = false, hold_ = false;
    std::string dtmfDigits_;
    bool callDragging_ = false;
    float callDragX_ = 0.f, callDragY_ = 0.f;
    int callActiveTarget_ = 0;

    int64_t navDownAt_ = 0;
    int navDownButton_ = 0;   // 1 back, 2 home, 3 recents
    bool navActionFired_ = false;
    int64_t statusDownAt_ = 0;
    bool statusGesture_ = false;

    int64_t lastFullDraw_ = 0;
    int requestedThread_ = -1;
    int requestedContact_ = -1;
    std::string requestedPath_;
    std::string requestedSection_;
    std::string requestedUrl_;
    int requestedClockTab_ = 0;

    float transitionT_ = 1.f;
    int64_t transitionStart_ = 0;
    bool welcomeShown_ = false;
    int64_t lastInputAt_ = 0;
    float lockDragX_ = 0;
    float lockDragY_ = 0;
    int lockActiveTarget_ = 0;
    bool lockDragging_ = false;

    friend class Launcher;
};

}  // namespace flowos
