#include "shell.h"

#include <sys/reboot.h>
#include <unistd.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>

#include "app.h"
#include "launcher.h"

using namespace holo;

namespace flowos {
namespace {
int64_t steadyNow() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}
bool isNavX(float x) { return x >= 190 && x <= 530; }
int navButtonAt(float x) {
    // AOSP navigation_bar.xml: 80dp (160px) buttons at x = 80..240, 280..440,
    // 480..640 with 40dp outer margins.
    if (x >= 80 && x < 240) return 1;
    if (x >= 280 && x < 440) return 2;
    if (x >= 480 && x <= 640) return 3;
    return 0;
}
}  // namespace

Shell::Shell(Canvas& canvas, Fonts& fonts, System& system)
    : canvas_(canvas), fonts_(fonts), sys_(system), ui_(canvas) {
    theme_ = Theme::get(sys_.settings.themeId());
}

Shell::~Shell() = default;

std::string Shell::assetPath(const std::string& rel) const {
    std::string vm = "/usr/share/flowos/" + rel;
    if (access(vm.c_str(), R_OK) == 0) return vm;
    std::string repo = "assets/" + rel;
    if (access(repo.c_str(), R_OK) == 0) return repo;
    return vm;
}

void Shell::init() {
    holo::setIconAssetDirectory(assetPath("icons"));
    startMs_ = steadyNow();
    nowMs_ = startMs_;
    theme_ = Theme::get(sys_.settings.themeId());
    wallpaperName_ = sys_.settings.get("wallpaper", "phase-beam");
    setWallpaper(wallpaperName_);
    loadImage(assetPath("boot/android-logo-mask.png"), bootMask_);
    loadImage(assetPath("boot/android-logo-shine.png"), bootShine_);

    for (auto& meta : appCatalog()) {
        auto app = createApp(meta.id);
        if (!app) continue;
        app->onStart(*this);
        apps_[meta.id] = std::move(app);
    }
    if (!launcher_) launcher_ = std::make_unique<Launcher>(*this);
    locked_ = sys_.settings.get("screen_lock", "slide") != "none";
    currentApp_ = nullptr;
    currentAppId_.clear();
    sys_.toast = [this](const std::string& s) { toast(s); };
    // A fresh notification list is rebuilt by System init; make sure the shade
    // treats calls as visible only on request.
    showCallUI_ = false;
    lastCallState_ = sys_.telephony.state();
}

void Shell::applyThemeFromSettings() {
    theme_ = Theme::get(sys_.settings.themeId());
}

void Shell::setWallpaper(const std::string& name) {
    std::string chosen = name.empty() ? "phase-beam" : name;
    Image img;
    if (!loadImage(assetPath("wallpapers/" + chosen + ".png"), img)) {
        if (!loadImage(assetPath("wallpapers/phase-beam.png"), img)) {
            img = makePlaceholderImage(720, 1280, 0xff06121c);
        }
        chosen = "phase-beam";
    }
    wallpaper_ = std::move(img);
    wallpaperName_ = chosen;
    if (sys_.settings.get("wallpaper") != chosen) sys_.settings.set("wallpaper", chosen);
}

std::string Shell::wallpaperName() const { return wallpaperName_; }

void Shell::toast(const std::string& text, int64_t ms) {
    ui_.toast(text, ms);
}

std::string Shell::appTitle(const std::string& id) { return appTitleFor(id); }

App* Shell::appById(const std::string& id) {
    auto it = apps_.find(id);
    return it == apps_.end() ? nullptr : it->second.get();
}

void Shell::captureRecent(const std::string& appId) {
    if (appId.empty()) return;
    RecentThumb t;
    t.w = 240;
    t.h = 426;
    if (!canvas_.scaledSnapshot(t.w, t.h, t.pixels)) return;
    t.taken = nowMs_;
    thumbs_[appId] = std::move(t);
    recentOrder_.erase(std::remove(recentOrder_.begin(), recentOrder_.end(), appId), recentOrder_.end());
    recentOrder_.insert(recentOrder_.begin(), appId);
    while (recentOrder_.size() > 5) recentOrder_.pop_back();
}

void Shell::launchApp(const std::string& id) {
    auto it = apps_.find(id);
    if (it == apps_.end()) return;
    if (currentApp_ == it->second.get() && !locked_) {
        shadeOpen_ = false;
        recents_ = false;
        powerMenu_ = false;
        return;
    }
    if (currentApp_) {
        captureRecent(currentAppId_);
        currentApp_->onPause();
    }
    currentApp_ = it->second.get();
    currentAppId_ = id;
    currentApp_->onResume();
    ui_.clearFocus();
    ui_.hideKeyboard();
    shadeOpen_ = false;
    shade_ = 0;
    recents_ = false;
    powerMenu_ = false;
    locked_ = false;
    showCallUI_ = false;
    transitionStart_ = nowMs_;
    transitionT_ = 0.f;
    sys_.setActiveThread(-1);
}

void Shell::goHome() {
    if (currentAppId_.empty()) {
        if (launcher_) launcher_->reset();
        return;
    }
    captureRecent(currentAppId_);
    if (currentApp_) currentApp_->onPause();
    currentApp_ = nullptr;
    currentAppId_.clear();
    ui_.clearFocus();
    ui_.hideKeyboard();
    shadeOpen_ = false;
    shade_ = 0;
    recents_ = false;
    powerMenu_ = false;
    dialpad_ = false;
    showCallUI_ = false;
    sys_.setActiveThread(-1);
    if (launcher_) launcher_->reset();
    transitionStart_ = nowMs_;
    transitionT_ = 0.f;
}

void Shell::openThread(int threadId) {
    requestedThread_ = threadId;
    shadeOpen_ = false;
    recents_ = false;
    launchApp("messaging");
}

void Shell::openContact(int contactId) {
    requestedContact_ = contactId;
    shadeOpen_ = false;
    launchApp("contacts");
}

void Shell::openCallLog() {
    requestedSection_ = "calllog";
    shadeOpen_ = false;
    launchApp("phone");
}

void Shell::callNumber(const std::string& number) {
    shadeOpen_ = false;
    if (!sys_.network.state().airplane && sys_.telephony.dial(number)) {
        showCallUI_ = true;
        shade_ = 0;
    } else if (sys_.network.state().airplane) {
        toast("Turn off airplane mode to place the simulated call");
    }
}

void Shell::composeTo(const std::string& number) {
    int tid = sys_.messaging.openThread(number);
    openThread(tid);
}

void Shell::openSettings(const std::string& section) {
    requestedSection_ = section;
    shadeOpen_ = false;
    recents_ = false;
    launchApp("settings");
}

void Shell::openClock(int tab) {
    requestedClockTab_ = tab;
    requestedSection_ = std::to_string(tab);
    launchApp("clock");
}

void Shell::openGallery(const std::string& album) {
    requestedSection_ = album;
    launchApp("gallery");
}

void Shell::openApkInstaller(const std::string& path) {
    requestedPath_ = path;
    launchApp("apk");
}

void Shell::openBrowser(const std::string& url) {
    requestedUrl_ = url;
    launchApp("browser");
}

void Shell::openFiles(const std::string& dir) {
    requestedPath_ = dir;
    launchApp("files");
}

void Shell::showPowerMenu() {
    navDownButton_ = 0;
    navActionFired_ = true;
    powerMenu_ = true;
    recents_ = false;
    shadeOpen_ = false;
    ui_.hideKeyboard();
}

void Shell::requestPowerOff() {
    powerAction_ = 1;
    powerAt_ = nowMs_ + 900;
    powerMenu_ = false;
}

void Shell::requestReboot() {
    powerAction_ = 2;
    powerAt_ = nowMs_ + 900;
    powerMenu_ = false;
}

void Shell::updateCallState() {
    auto st = sys_.telephony.state();
    if (st != lastCallState_) {
        if (st == TelephonyService::State::Incoming || st == TelephonyService::State::Dialing)
            showCallUI_ = true;
        if (st == TelephonyService::State::Active && lastCallState_ == TelephonyService::State::Idle)
            showCallUI_ = true;
        if (st == TelephonyService::State::Idle) {
            showCallUI_ = false;
            dialpad_ = false;
            dtmfDigits_.clear();
        }
        lastCallState_ = st;
    }
}

void Shell::handleHardwareBack() {
    if (ui_.dialogOpen()) { ui_.closeDialog(); return; }
    if (ui_.menuOpen()) { ui_.closeMenu(); return; }
    if (powerMenu_) { powerMenu_ = false; return; }
    if (sys_.alarms.ringing()) return;
    if (ui_.keyboardOpen()) { ui_.hideKeyboard(); return; }
    if (shadeOpen_ || shade_ > 0.05f) { shadeOpen_ = false; return; }
    if (recents_) { recents_ = false; return; }
    if (showCallUI_) {
        if (sys_.telephony.state() == TelephonyService::State::Incoming) sys_.telephony.decline();
        else showCallUI_ = false;
        return;
    }
    if (locked_) return;
    if (currentApp_) {
        if (!currentApp_->onBack()) goHome();
        return;
    }
    if (launcher_) launcher_->onBack();
}

void Shell::handleNavAndStatus(UI& ui, const PlatformInput& input) {
    systemGestureCaptured_ = false;
    if (!booted_) return;
    if (input.backKey) handleHardwareBack();
    if (input.homeKey && !locked_) { recents_ = false; powerMenu_ = false; shadeOpen_ = false; goHome(); return; }
    if (sys_.alarms.ringing()) return;
    if (powerMenu_) return;
    if (powerAction_ != 0) return;

    bool navVisible = !locked_ && !sys_.alarms.ringing();
    bool inStatus = input.y < 48 && !locked_;
    bool inNav = navVisible && input.y >= 1184;
    if (input.pressed && inStatus && !recents_) {
        statusGesture_ = true;
        statusDownAt_ = nowMs_;
        systemGestureCaptured_ = true;
        ui.clearFocus();
        ui.hideKeyboard();
    }
    if (statusGesture_) {
        systemGestureCaptured_ = true;
        if (input.down) {
            if (!shadeOpen_) {
                float drag = (float)input.y - 48.f;
                shade_ = std::clamp(drag / 560.f, 0.f, 1.f);
                shadeDragStart_ = nowMs_;
            }
        }
    }
    // Recompute the shade release using UI pointer state (it has the down Y).
    if (statusGesture_ && input.released) {
        float dy = ui.pointer.releaseY - ui.pointer.downY;
        bool wasOpen = shadeOpen_;
        if (wasOpen) {
            if (std::abs(dy) < 12) shadeOpen_ = false;
        } else {
            shadeOpen_ = shade_ > 0.26f || std::abs(dy) < 12;
        }
        if (shadeOpen_) {
            shade_ = std::max(shade_, 0.15f);
        } else {
            shade_ = std::min(shade_, 0.85f);
        }
        statusGesture_ = false;
    }
    if (!statusGesture_) {
        float target = shadeOpen_ ? 1.f : 0.f;
        float dt = (float)std::max<int64_t>(1, ui.frameTimeMs);
        shade_ += (target - shade_) * std::min(1.f, dt / 90.f);
        if (std::abs(shade_ - target) < 0.005f) shade_ = target;
    }

    if (input.pressed && inNav) {
        int button = navButtonAt(input.x);
        if (button) {
            navDownButton_ = button;
            navDownAt_ = nowMs_;
            navActionFired_ = false;
            systemGestureCaptured_ = true;
            ui.hideKeyboard();
        }
    }
    if (navDownButton_ == 2 && input.down && !navActionFired_ && nowMs_ - navDownAt_ > 620) {
        navActionFired_ = true;
        showPowerMenu();
        systemGestureCaptured_ = true;
    }
    if (navDownButton_ != 0) systemGestureCaptured_ = true;
    if (input.released && navDownButton_ != 0) {
        int button = navButtonAt(input.x);
        bool inBar = input.y >= 1184;
        int fired = navDownButton_;
        bool longFired = navActionFired_;
        navDownButton_ = 0;
        navActionFired_ = false;
        if (inBar && button == fired && !longFired) {
            if (fired == 1) {
                handleHardwareBack();
            } else if (fired == 2) {
                bool incoming = sys_.telephony.state() == TelephonyService::State::Incoming;
                if (showCallUI_ && !incoming) showCallUI_ = false;
                else if (showCallUI_) showCallUI_ = false;
                powerMenu_ = false;
                recents_ = false;
                shadeOpen_ = false;
                dialpad_ = false;
                goHome();
            } else if (fired == 3) {
                if (currentApp_) captureRecent(currentAppId_);
                else if (currentAppId_.empty()) { /* home */ }
                shadeOpen_ = false;
                powerMenu_ = false;
                recents_ = !recents_;
                recentIndex_ = 0;
            }
        }
        systemGestureCaptured_ = true;
    }
}

void Shell::performShutdown() {
    sync();
    if (powerAction_ == 2) reboot(RB_AUTOBOOT);
    else reboot(RB_POWER_OFF);
    quit_ = true;
}

void Shell::frame(const PlatformInput& input) {
    nowMs_ = steadyNow();
    epochMs_ = sys_.epochMs();
    applyThemeFromSettings();
    ui_.begin(canvas_, fonts_, theme_, sys_, input, nowMs_, epochMs_);
    sys_.tick(nowMs_);
    updateCallState();
    if (input.down || input.pressed || input.released || input.text) lastInputAt_ = nowMs_;

    if (startMs_ == 0) startMs_ = nowMs_;
    if (!booted_) {
        drawBoot();
        if (nowMs_ - startMs_ > 3000) {
            booted_ = true;
            locked_ = sys_.settings.get("screen_lock", "slide") != "none";
            if (!locked_) {
                transitionStart_ = nowMs_;
                transitionT_ = 0;
                if (sys_.firstBoot && !welcomeShown_) {
                    welcomeShown_ = true;
                    ui_.toast("Welcome to flowOS 1.0. Cellular service is simulated.", 3600);
                }
            }
        }
        drawToasts(ui_);
        ui_.endFrame();
        return;
    }

    handleNavAndStatus(ui_, input);
    if (powerAction_ != 0 && nowMs_ >= powerAt_) {
        performShutdown();
        ui_.endFrame();
        return;
    }
    if (powerAction_ != 0) {
        canvas_.clear(Color::hex(0x05080b));
        drawFlowLogo(canvas_, Rect(280, 420, 160, 160), Color::hex(0xf4fbff), theme_.accent, true);
        fonts_.light(52)->drawCenter(canvas_, "flowOS", Rect(0, 620, 720, 70), theme_.textPrimary);
        fonts_.regular(24)->drawCenter(canvas_, powerAction_ == 2 ? "Rebooting..." : "Powering off...",
                                     Rect(0, 720, 720, 40), theme_.textSecondary);
        ui_.endFrame();
        return;
    }

    bool alarm = sys_.alarms.ringing();
    bool callVisible = showCallUI_ && sys_.telephony.state() != TelephonyService::State::Idle;
    bool overlay = locked_ || alarm || powerMenu_ || recents_ || shade_ > 0.015f ||
                   statusGesture_ || callVisible || ui_.dialogOpen() || ui_.menuOpen() ||
                   navDownButton_ != 0 || systemGestureCaptured_;
    ui_.appInputEnabled = !overlay;

    if (!alarm) {
        if (callVisible) {
            canvas_.clear(theme_.window);
            drawCallScreen(ui_);
        } else if (locked_) {
            drawLockScreen(ui_);
        } else if (currentApp_) {
            canvas_.clear(theme_.window);
            currentApp_->onTick(ui_);
            currentApp_->draw(ui_);
        } else {
            drawHome(ui_);
        }

        if (!locked_) {
            if (!callVisible) {
                if (ui_.menuOpen()) ui_.drawMenu();
                if (ui_.dialogOpen()) ui_.drawDialog();
            }
            if (recents_) drawRecents(ui_);
            if (!recents_ && shade_ > 0.015f) drawShade(ui_);
            bool allowKeyboard = !callVisible && !recents_ && !powerMenu_ && shade_ < 0.35f && !ui_.dialogOpen() && !ui_.menuOpen();
            if (allowKeyboard) ui_.drawSoftKeyboard();
            else if (ui_.keyboardOpen()) { ui_.hideKeyboard(); ui_.clearFocus(); }
        }
        drawStatusBar(ui_);
        if (!locked_ && !powerMenu_) drawNavigationBar(ui_);
        if (powerMenu_) drawPowerMenu(ui_);
    } else {
        drawAlarmScreen(ui_);
    }
    drawToasts(ui_);
    if (transitionStart_ > 0) {
        float t = std::clamp((nowMs_ - transitionStart_) / 190.f, 0.f, 1.f);
        if (t < 1.f) canvas_.fillRect(Rect(0, 0, 720, 1280), Color(0, 0, 0, (uint8_t)((1.f - t) * 225)));
        else transitionStart_ = 0;
    }
    if (sys_.settings.getBool("developer_touches", false)) {
        char dbg[96];
        std::snprintf(dbg, sizeof(dbg), "ptr %d,%d  %s", (int)ui_.pointer.x, (int)ui_.pointer.y,
                      ui_.pointer.down ? "DOWN" : "up");
        canvas_.fillRect(Rect(0, 48, 310, 30), Color(0, 0, 0, 190));
        fonts_.regular(18)->draw(canvas_, dbg, 8, 70, Color(255, 80, 80));
        canvas_.strokeCircle(ui_.pointer.x, ui_.pointer.y, 22, Color(255, 60, 60, 220), 2);
    }
    // Respect the brightness setting with a simple dim overlay.
    int brightness = sys_.settings.getInt("brightness", 82);
    if (brightness < 100) {
        int alpha = (int)((100 - std::clamp(brightness, 20, 100)) * 1.4f);
        if (alpha > 0) canvas_.fillRect(Rect(0, 0, 720, 1280), Color(0, 0, 0, (uint8_t)alpha));
    }
    ui_.endFrame();
}

void Shell::drawHome(UI& ui) {
    if (wallpaper_.ok())
        canvas_.blitScaled(wallpaper_.pixels.data(), wallpaper_.width, wallpaper_.height, Rect(0, 0, 720, 1280));
    else canvas_.clear(Color::hex(0x06121c));
    canvas_.fillRect(Rect(0, 0, 720, 1280), Color(0, 0, 0, 45));
    if (!launcher_) launcher_ = std::make_unique<Launcher>(*this);
    launcher_->draw(ui);
}

void Shell::drawToasts(UI& ui) {
    int64_t now = nowMs_;
    ui.toasts.erase(std::remove_if(ui.toasts.begin(), ui.toasts.end(),
                                   [now](const UI::Toast& t) { return t.until < now; }),
                    ui.toasts.end());
    if (ui.toasts.empty()) return;
    float baseY = 1184.f - (ui.keyboardOpen() ? 0.f : 0.f) - 30.f;
    int shown = 0;
    for (auto it = ui.toasts.rbegin(); it != ui.toasts.rend() && shown < 2; ++it, ++shown) {
        Font* f = fonts_.regular(24);
        float maxW = 620;
        auto lines = [&](const std::string& s) {
            std::vector<std::string> out;
            std::string line;
            for (auto& word : [&] {
                     std::vector<std::string> w; size_t i = 0;
                     while (i < s.size()) { size_t j = s.find(' ', i); if (j == std::string::npos) j = s.size(); w.push_back(s.substr(i, j - i)); i = j + 1; }
                     return w;
                 }()) {
                std::string cand = line.empty() ? word : line + " " + word;
                if (f->measure(cand) > maxW - 44 && !line.empty()) { out.push_back(line); line = word; }
                else line = cand;
            }
            if (!line.empty()) out.push_back(line);
            if (out.empty()) out.push_back("");
            return out;
        };
        auto ls = lines(it->text);
        float h = std::max(64.f, 32.f + (float)ls.size() * 30.f);
        baseY -= h + 12;
        Rect box(360 - 330, baseY, 660, h);
        canvas_.shadowAround(box, 6, 140);
        canvas_.fillRoundRect(box, 7, theme_.toastBackground);
        canvas_.strokeRoundRect(box, 7, Color(255, 255, 255, 30), 1);
        float ty = baseY + 24;
        for (auto& l : ls) {
            f->drawCenter(canvas_, l, Rect(box.x, ty - f->ascent() + 2, box.w, 30), Color::hex(0xf2f2f2));
            ty += 30;
        }
    }
}

void Shell::pollToasts() {
    int64_t now = nowMs_;
    ui_.toasts.erase(std::remove_if(ui_.toasts.begin(), ui_.toasts.end(),
                                    [now](const UI::Toast& t) { return t.until < now; }),
                     ui_.toasts.end());
}

void Shell::unlock() {
    if (!locked_) return;
    locked_ = false;
    showCallUI_ = showCallUI_ && sys_.telephony.state() != TelephonyService::State::Idle;
    shade_ = 0;
    shadeOpen_ = false;
    transitionStart_ = nowMs_;
    transitionT_ = 0.f;
    if (sys_.firstBoot && !welcomeShown_) {
        welcomeShown_ = true;
        ui_.toast("Welcome to flowOS 1.0. Cellular service is simulated.", 3800);
    }
}

void Shell::lock() {
    locked_ = true;
    locked_ = true;
    recents_ = false;
    shadeOpen_ = false;
    shade_ = 0;
    powerMenu_ = false;
    showCallUI_ = false;
    ui_.clearFocus();
    ui_.hideKeyboard();
    lockDragging_ = false;
    lockDragX_ = lockDragY_ = 0;
    lockActiveTarget_ = 0;
}

}  // namespace flowos
