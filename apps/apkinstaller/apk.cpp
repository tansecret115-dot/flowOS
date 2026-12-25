#include "apps.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <utility>

#include "shell.h"
#include "ui.h"

using namespace holo;

namespace flowos {
namespace {
std::string sizeText(int64_t b) {
    char buf[32];
    if (b >= 1024LL * 1024) std::snprintf(buf, sizeof(buf), "%.1f MB", b / 1024.0 / 1024.0);
    else std::snprintf(buf, sizeof(buf), "%.0f KB", b / 1024.0);
    return buf;
}
// English labels from AOSP AppSecurityPermissions / PermissionInfo where the
// common Android 4.0 permission is known; otherwise the raw leaf name.
std::string permissionLabel(const std::string& raw) {
    static const std::pair<const char*, const char*> kMap[] = {
        {"android.permission.INTERNET", "full Internet access"},
        {"android.permission.ACCESS_NETWORK_STATE", "view network status"},
        {"android.permission.ACCESS_WIFI_STATE", "view Wi-Fi status"},
        {"android.permission.CHANGE_WIFI_STATE", "change Wi-Fi state"},
        {"android.permission.WRITE_EXTERNAL_STORAGE", "modify/delete USB storage contents"},
        {"android.permission.READ_EXTERNAL_STORAGE", "read USB storage contents"},
        {"android.permission.CAMERA", "take pictures and videos"},
        {"android.permission.READ_CONTACTS", "read contact data"},
        {"android.permission.WRITE_CONTACTS", "write contact data"},
        {"android.permission.READ_PHONE_STATE", "read phone state and identity"},
        {"android.permission.CALL_PHONE", "directly call phone numbers"},
        {"android.permission.SEND_SMS", "send SMS messages"},
        {"android.permission.RECEIVE_SMS", "receive SMS messages"},
        {"android.permission.RECEIVE_BOOT_COMPLETED", "automatically start at boot"},
        {"android.permission.VIBRATE", "control vibrator"},
        {"android.permission.WAKE_LOCK", "prevent phone from sleeping"},
        {"android.permission.ACCESS_FINE_LOCATION", "fine (GPS) location"},
        {"android.permission.ACCESS_COARSE_LOCATION", "coarse (network-based) location"},
        {"android.permission.WRITE_SETTINGS", "modify global system settings"},
        {"android.permission.BLUETOOTH", "connect to paired Bluetooth devices"},
        {"android.permission.RECORD_AUDIO", "record audio"},
        {"android.permission.INSTALL_PACKAGES", "install packages"},
        {"android.permission.MANAGE_ACCOUNTS", "manage accounts"},
        {"android.permission.USE_CREDENTIALS", "use account authentication credentials"},
    };
    for (auto& kv : kMap) if (raw == kv.first) return kv.second;
    size_t dot = raw.rfind('.');
    std::string leaf = dot == std::string::npos ? raw : raw.substr(dot + 1);
    std::string out;
    bool start = true;
    for (char ch : leaf) {
        char c = ch == '_' ? ' ' : (char)std::tolower((unsigned char)ch);
        if (start && c >= 'a' && c <= 'z') c = (char)std::toupper((unsigned char)c);
        out += c;
        start = (c == ' ');
    }
    return out;
}

// AOSP PackageInstaller app_details.xml: 24dp top padding + 16dp side
// padding, 32dp icon with 8dp left margin, 22sp app name, and the
// progress_bar in the 4dp-padded FrameLayout below it. mode: 0 = confirm
// screen (no progress bar, thin rule), 1 = indeterminate install/uninstall
// progress, 2 = finished (progress bar INVISIBLE).
void drawPackageSnippet(UI& ui, const apk::Package& p, int mode) {
    Canvas& c = ui.c;
    Rect icon(48, 96, 64, 64);
    drawAppIcon(c, "apk", icon);
    Font* tf = ui.font(44);
    std::string title = p.label.empty() ? p.package : p.label;
    tf->draw(c, tf->ellipsize(title, 720 - 144 - 48), 144, 96 + 44, ui.theme.textPrimary);
    float barY = 48 + 48 + 64 + 16;
    if (mode == 1) {
        ui.progressBar(Rect(32, barY, 656, 8), 0.f, true);
    } else if (mode == 0) {
        c.fillRect(Rect(32, barY, 656, 2), ui.theme.divider);
    }
}

void drawResultStatus(UI& ui, bool ok, const std::string& label) {
    Canvas& c = ui.c;
    const char* asset = ok ? "apk/ic_success" : "apk/ic_fail";
    // TextView compound drawable (ic_result_status level 0/1, 24dp), drawn
    // to the left of the textAppearanceMedium status line.
    if (!drawImageAsset(c, asset, Rect(64, 220, 48, 48)))
        drawIcon(c, ok ? Icon::Check : Icon::Close, Rect(64, 220, 48, 48),
                 ok ? ui.theme.accent : ui.theme.textPrimary, 3.f);
    ui.font(32)->draw(c, label, 112, 260, ui.theme.textPrimary);
}

void drawCenterWrapped(UI& ui, Font* font, const std::string& text, const Rect& box,
                       Color col, float lineHeight) {
    std::string line, out;
    std::vector<std::string> lines;
    size_t i = 0;
    while (i < text.size()) {
        size_t sp = text.find(' ', i);
        std::string word = text.substr(i, sp == std::string::npos ? std::string::npos : sp - i);
        std::string trial = line.empty() ? word : line + " " + word;
        if (!line.empty() && font->measure(trial) > box.w) {
            lines.push_back(line);
            line = word;
        } else {
            line = trial;
        }
        if (sp == std::string::npos) break;
        i = sp + 1;
    }
    if (!line.empty()) lines.push_back(line);
    float y = box.y;
    for (auto& ln : lines) {
        if (y + lineHeight > box.bottom() + 0.5f) break;
        font->drawCenter(ui.c, ln, Rect(box.x, y, box.w, lineHeight), col);
        y += lineHeight;
    }
}
}  // namespace

void ApkInstallerApp::onResume() {
    std::string req = shell().requestedPath();
    if (req.size() > 4 && lower(req).substr(req.size() - 4) == ".apk") {
        loadSource(req);
        installStep_ = 0;
    }
    refresh();
}

bool ApkInstallerApp::onBack() {
    if (uninstall_.step != 0) {
        return handleUninstallBack(uninstall_, [this] { finishUninstall(); });
    }
    if (installStep_ != 0) {
        if (installStep_ != 2) installStep_ = 0;
        return true;
    }
    return false;
}

void ApkInstallerApp::finishUninstall() {
    bool removedCurrent = uninstall_.ok && current_.package == uninstall_.pkg.package;
    if (removedCurrent) {
        hasCurrent_ = false;
        current_ = {};
        sourcePath_.clear();
        installStep_ = 0;
        parseErrorPending_ = false;
    }
    refresh();
}

void ApkInstallerApp::refresh() {
    installed_ = apk::listInstalled(appsRoot_);
}

void ApkInstallerApp::loadSource(const std::string& path) {
    sourcePath_ = path;
    current_ = {};
    hasCurrent_ = false;
    error_.clear();
    std::string err;
    apk::Package p;
    parseErrorPending_ = false;
    if (apk::probe(path, p, err)) {
        current_ = p;
        hasCurrent_ = true;
    } else {
        error_ = err;
        parseErrorPending_ = true;
    }
}

void ApkInstallerApp::drawDetails(UI& ui, const apk::Package& p, bool installActions) {
    Canvas& c = ui.c;
    auto& sys = shell().system();
    const std::string compatText =
        "flowOS 1.0 can parse the APK container, Android binary manifest and DEX metadata, "
        "install the package into persistent storage, and report its details. The Android "
        "Activity/View runtime is not complete, so third-party APK activities are not claimed "
        "to launch. Installed packages remain available and can be uninstalled here.";
    const size_t maxPerms = std::min<size_t>(p.permissions.size(), 14);
    const float permsH = p.permissions.empty() ? 48.f
        : (float)maxPerms * 32.f + (p.permissions.size() > maxPerms ? 32.f : 0.f);
    const float compatH = ui.wrappedHeight(ui.font(22), compatText, 656, 32);
    float contentH = (installActions ? 550.f : 442.f) + 50.f + 7.f * 58.f + 8.f + 46.f + permsH +
                     14.f + 48.f + compatH + 30.f + (p.installed ? 116.f : 0.f);
    float base = ui.beginScroll(UI::id("apk.details.scroll") + (int)(p.package.size() * 31),
                                Rect(0, 144, 720, 1040), contentH, 0);
    float y = base + 16.f;
    // Flat Holo app-info header (no Material-style rounded card).
    Rect card(24, y, 672, 258);
    c.fillRect(Rect(24, card.bottom() - 4, 672, 1), ui.theme.divider);
    drawAppIcon(c, "apk", Rect(card.x + 24, card.y + 24, 100, 100));
    ui.medium(34)->draw(c, p.label.empty() ? p.package : p.label, card.x + 144, card.y + 62,
                        ui.theme.textPrimary);
    ui.font(24)->draw(c, p.package, card.x + 144, card.y + 98, ui.theme.textSecondary);
    ui.font(24)->draw(c, "version " + (p.versionName.empty() ? "?" : p.versionName) + " (" +
                      std::to_string(p.versionCode) + ")", card.x + 144, card.y + 130,
                      ui.theme.textSecondary);
    ui.font(22)->draw(c, sizeText(p.size) + " · " + std::to_string(p.zipEntries) + " ZIP entries · " +
                      (p.hasDex ? "classes.dex present" : "no DEX"), card.x + 144, card.y + 162,
                      ui.theme.textSecondary);
    drawIcon(c, p.launchable ? Icon::Check : Icon::Warning,
             Rect(card.right() - 50, card.y + 22, 30, 30),
             p.launchable ? ui.theme.accent : Color::hex(0xffbb33), 2.4f);
    ui.font(22)->draw(c, p.launchable ? "Launchable activity declared" : "No launcher activity",
                      card.x + 24, card.y + 198, p.launchable ? ui.theme.accent :
                      ui.theme.textSecondary);
    ui.font(22)->draw(c, p.dexSummary.empty() ? "DEX metadata unavailable" : p.dexSummary,
                      card.x + 24, card.y + 226, ui.theme.textSecondary);

    y += 282;
    if (installActions) {
        Rect install(24, y, 300, 88), files(348, y, 300, 88);
        if (ui.button(UI::id("apk.install"), install,
                      p.installed ? "Reinstall" : "Install package",
                      UI::ButtonStyle::Primary)) {
            startInstallConfirm(ui);
        }
        if (ui.button(UI::id("apk.openfiles"), files, "Open File Manager",
                      UI::ButtonStyle::Normal)) {
            shell().openFiles("/data");
        }
        y += 108;
    }

    ui.sectionHeader("Android manifest", 32, y);
    y += 50;
    auto kv = [&](const std::string& k, const std::string& v) {
        ui.font(24)->draw(c, k, 32, y + 30, ui.theme.textSecondary);
        ui.font(24)->drawRightCenter(c, v, 688, Rect(0, y, 720, 42), ui.theme.textPrimary);
        c.fillRect(Rect(32, y + 48, 656, 1), ui.theme.divider);
        y += 58;
    };
    kv("Package", p.package);
    kv("Launch activity", p.activity.empty() ? "None" : p.activity);
    kv("Min SDK", p.minSdk ? std::to_string(p.minSdk) : "Unknown");
    kv("Target SDK", p.targetSdk ? std::to_string(p.targetSdk) : "Unknown");
    kv("DEX classes", p.hasDex ? std::to_string(p.dexClasses) : "n/a");
    kv("DEX methods", p.hasDex ? std::to_string(p.dexMethods) : "n/a");
    kv("Installed", p.installed ? formatDateTime(p.installedAt) : "No");
    y += 8;
    ui.sectionHeader("Permissions", 32, y);
    y += 46;
    if (p.permissions.empty()) {
        ui.font(24)->draw(c, "No permissions declared", 32, y + 28, ui.theme.textSecondary);
        y += 48;
    } else {
        for (size_t i = 0; i < maxPerms; i++) {
            ui.font(22)->draw(c, p.permissions[i], 32, y + 28,
                              ui.theme.textSecondary);
            y += 32;
        }
        if (p.permissions.size() > maxPerms) {
            ui.font(21)->draw(c, "+" + std::to_string(p.permissions.size() - maxPerms) + " more",
                              32, y + 22, ui.theme.textSecondary);
            y += 32;
        }
    }
    y += 14;
    ui.sectionHeader("Compatibility", 32, y);
    y += 48;
    y = ui.drawWrapped(ui.font(22), compatText, 32, y, 656, ui.theme.textSecondary, 32);
    if (p.installed) {
        y += 24;
        Rect un(32, y, 300, 88);
        if (ui.button(UI::id("apk.uninstall"), un, "Uninstall", UI::ButtonStyle::Danger)) {
            apk::Package pkg = p;
            uninstall_ = {};
            uninstall_.pkg = pkg;
            uninstall_.step = 1;
            installStep_ = 0;
            ui.clearFocus();
            ui.hideKeyboard();
        }
    }
    ui.endScroll();
}

void ApkInstallerApp::draw(UI& ui) {
    Canvas& c = ui.c;
    refresh();
    c.clear(ui.theme.window);
    if (uninstall_.step != 0) {
        drawUninstallFlow(ui, uninstall_, appsRoot_, [this] { finishUninstall(); });
        return;
    }
    if (installStep_ == 1) { drawInstallConfirm(ui); return; }
    if (installStep_ >= 2) { drawInstallProgress(ui); return; }
    if (parseErrorPending_ && !ui.anyOverlay()) {
        parseErrorPending_ = false;
        ui.alert("Parse error", "There is a problem parsing the package.");
    }
    std::vector<ActionItem> actions;
    actions.push_back({Icon::Refresh, "Refresh", [this] { refresh(); }, true});
    ui.actionBar(Rect(0, 48, 720, 96), "APK Installer", false, actions);
    if (hasCurrent_) {
        drawDetails(ui, current_, !current_.installed);
    } else {
        float y = 170;
        ui.sectionHeader("Android 4.0 APK compatibility · partial", 32, 160);
        y = 260;
        drawIcon(c, Icon::Download, Rect(324, y, 72, 72), ui.theme.accent, 2.4f);
        ui.font(34)->drawCenter(c, "Inspect an Android package", Rect(0, y + 92, 720, 44),
                                ui.theme.textPrimary);
        ui.font(24)->drawCenter(c, "Open an .apk from File Manager to parse and install it.",
                                Rect(0, y + 140, 720, 34), ui.theme.textSecondary);
        if (error_.size()) {
            ui.drawWrapped(ui.font(20), error_, 60, y + 190, 600, Color::hex(0xff4444), 28);
        }
        Rect files(200, y + 246, 320, 88);
        if (ui.button(UI::id("apk.browse"), files, "Open File Manager", UI::ButtonStyle::Primary))
            shell().openFiles("/data");
        y += 350;
        ui.sectionHeader("Installed APK packages", 32, y);
        y += 54;
        if (installed_.empty()) {
            ui.font(20)->draw(c, "No APK packages installed.", 32, y + 28, ui.theme.textSecondary);
        }
    }

    if (!hasCurrent_) {
        float y = 700;
        for (auto& p : installed_) {
            Rect row(0, y, 720, 112);
            if (ui.pointer.down && row.contains(ui.pointer.x, ui.pointer.y))
                c.fillRect(row, ui.theme.rowPressed);
            drawAppIcon(c, "apk", Rect(28, y + 20, 64, 64));
            ui.font(34)->draw(c, p.label.empty() ? p.package : p.label, 108, y + 48,
                              ui.theme.textPrimary);
            ui.font(24)->draw(c, p.package + " · " + p.dexSummary, 108, y + 84,
                              ui.theme.textSecondary);
            c.fillRect(Rect(28, y + 111, 664, 1), ui.theme.divider);
            if (ui.tap(UI::id("apk.installed.") + (int)(y), row)) {
                current_ = p;
                hasCurrent_ = true;
                sourcePath_ = p.path;
            }
            y += 112;
        }
    }


}


void ApkInstallerApp::startInstallConfirm(UI& ui) {
    auto& sys = shell().system();
    if (!sys.settings.getBool("unknown_sources", true)) {
        // AOSP PackageInstallerActivity DLG_UNKNOWN_APPS.
        ui.showDialog("Install blocked",
                      "For security, your phone is set to block installation of applications not obtained from Android Market.",
                      {{"Cancel", [] {}, false, true},
                       {"Settings", [this] { shell().openSettings("security"); }, true, true}},
                      true);
        return;
    }
    installStep_ = 1;
    installStepAt_ = ui.now;
}

void ApkInstallerApp::drawInstallSnippet(UI& ui, const apk::Package& p, float progress,
                                         bool showProgress) {
    (void)progress;
    drawPackageSnippet(ui, p, showProgress ? 1 : 0);
}

void ApkInstallerApp::drawInstallConfirm(UI& ui) {
    Canvas& c = ui.c;
    const auto& p = current_;
    drawPackageSnippet(ui, p, 0);
    // Bottom button bar style: 16dp top padding, horizontal divider, two
    // equal-weight borderless Holo buttons (Cancel / Install).
    const float buttonY = 1184.f - 96.f;
    const float dividerY = buttonY - 32.f;
    c.fillRect(Rect(0, dividerY, 720, 1), ui.theme.divider);
    auto barButton = [&](int idv, float x, float w, const char* label) {
        Rect r(x, buttonY, w, 96);
        bool down = ui.pointer.down && r.contains(ui.pointer.x, ui.pointer.y) && ui.appInputEnabled;
        if (down) c.fillRect(r, ui.theme.rowPressed);
        ui.font(28)->drawCenter(c, label, r, ui.theme.textPrimary);
        return ui.tap(idv, r);
    };
    if (barButton(UI::id("apk.confirm.cancel"), 0, 360, "Cancel")) {
        installStep_ = 0;
        return;
    }
    if (barButton(UI::id("apk.confirm.install"), 360, 360, "Install")) {
        installStep_ = 2;
        installStepAt_ = ui.now;
        installError_.clear();
        return;
    }
    // install_confirm.xml: 8dp outer padding + 16dp padded text; question and
    // "Allow this application to:" use textAppearanceMedium (16sp = 32px);
    // permissions are in a scrollable list above the button bar.
    float y = 208.f;   // below the app_details snippet (48 + 24dp + 32dp)
    ui.font(32)->draw(c, "Do you want to install this application?", 48, y + 32,
                      ui.theme.textPrimary);
    y += 34 + 30;
    std::vector<std::string> perms;
    for (auto& raw : p.permissions) perms.push_back(permissionLabel(raw));
    if (!perms.empty()) {
        ui.font(32)->draw(c, "Allow this application to:", 48, y + 32, ui.theme.textPrimary);
        y += 34 + 10;
        const float lineH = 38;
        float listBottom = dividerY - 16;
        float listH = std::max(60.f, listBottom - y);
        float contentH = (float)perms.size() * lineH + 8;
        float oy = ui.beginScroll(UI::id("apk.confirm.perms"), Rect(40, y, 640, listH),
                                  contentH, 0);
        for (size_t i = 0; i < perms.size(); i++) {
            std::string line = "•  " + perms[i];
            ui.font(28)->draw(c, ui.font(28)->ellipsize(line, 620), 64, oy + (float)i * lineH + 28,
                              ui.theme.textSecondary);
        }
        ui.endScroll();
    }
}

void ApkInstallerApp::drawInstallProgress(UI& ui) {
    Canvas& c = ui.c;
    const float buttonY = 1184.f - 96.f;
    const float dividerY = buttonY - 32.f;
    if (installStep_ == 2) {
        if (ui.now - installStepAt_ >= 900) {
            std::string err;
            apk::Package result;
            if (apk::install(sourcePath_, appsRoot_, result, err)) {
                installResult_ = result;
                current_ = result;
                hasCurrent_ = true;
                sourcePath_ = result.path;
                refresh();
                installStep_ = 3;
                installStepAt_ = ui.now;
            } else {
                // InstallAppProgress: stays on the progress screen, shows
                // "Application not installed" (ic_result_status level 1),
                // the reason as center_explanation, and Done (Open invisible).
                installError_ = err;
                installStep_ = 4;
                installStepAt_ = ui.now;
                refresh();
            }
        }
    }
    // op_progress.xml: app_details snippet top (indeterminate progress bar
    // while installing, invisible afterwards), status text with the result
    // compound drawable, optional centered explanation, buttons bottom.
    if (installStep_ == 2) {
        // buttons_panel is INVISIBLE while installing (op_progress.xml).
        drawPackageSnippet(ui, current_, 1);
        ui.font(32)->draw(c, "Installing…", 64, 260, ui.theme.textPrimary);
        return;
    }
    if (installStep_ == 3) {
        drawPackageSnippet(ui, installResult_, 2);
        drawResultStatus(ui, true, "Application installed");
    } else {
        drawPackageSnippet(ui, current_, 2);
        drawResultStatus(ui, false, "Application not installed");
        if (!installError_.empty()) {
            drawCenterWrapped(ui, ui.font(28), installError_, Rect(64, 300, 592, 300),
                              ui.theme.textSecondary, 38);
        }
    }
    c.fillRect(Rect(0, dividerY, 720, 1), ui.theme.divider);
    auto barButton = [&](int idv, float x, float w, const char* label, bool enabled) {
        Rect r(x, buttonY, w, 96);
        bool down = enabled && ui.pointer.down && r.contains(ui.pointer.x, ui.pointer.y) &&
                    ui.appInputEnabled;
        if (down) c.fillRect(r, ui.theme.rowPressed);
        ui.font(28)->drawCenter(c, label, r,
                                enabled ? ui.theme.textPrimary : ui.theme.textDisabled);
        return enabled && ui.tap(idv, r);
    };
    if (installStep_ == 3) {
        if (barButton(UI::id("apk.done"), 0, 360, "Done", true)) {
            installStep_ = 0;
            return;
        }
        if (barButton(UI::id("apk.open"), 360, 360, "Open", true)) {
            ui.alert("Cannot open app",
                     "flowOS 1.0 does not include a complete Android Activity runtime, "
                     "so third-party APK activities cannot be launched yet. The package "
                     "is installed and can be managed here or uninstalled.");
        }
    } else if (installStep_ == 4) {
        if (barButton(UI::id("apk.failed.done"), 0, 360, "Done", true)) {
            installStep_ = 0;
            return;
        }
    }
}

// AOSP UninstallerActivity (uninstall_confirm.xml) and UninstallAppProgress
// (uninstall_progress.xml) on Theme.Holo.DialogWhenLarge.NoActionBar.
bool drawUninstallFlow(UI& ui, UninstallFlow& f, const std::string& appsRoot,
                       const std::function<void()>& onDone) {
    if (f.step == 0) return false;
    Canvas& c = ui.c;
    const float buttonY = 1184.f - 96.f;
    const float dividerY = buttonY - 32.f;
    if (f.step == 2) {
        if (f.stepAt == 0) f.stepAt = ui.now;
        if (ui.now - f.stepAt >= 900) {
            std::string err;
            f.ok = apk::uninstall(appsRoot, f.pkg.package, err);
            f.error = err;
            f.step = 3;
            f.stepAt = ui.now;
        }
    }
    if (f.step == 1) {
        drawPackageSnippet(ui, f.pkg, 0);
        // uninstall_confirm.xml: textAppearanceMedium, paddingLeft 24dp.
        ui.font(32)->draw(c, "This application will be uninstalled.", 48, 224,
                          ui.theme.textSecondary);
        c.fillRect(Rect(0, dividerY, 720, 1), ui.theme.divider);
        Rect cancel(0, buttonY, 360, 96), ok(360, buttonY, 360, 96);
        if (ui.pointer.down && cancel.contains(ui.pointer.x, ui.pointer.y))
            c.fillRect(cancel, ui.theme.rowPressed);
        if (ui.pointer.down && ok.contains(ui.pointer.x, ui.pointer.y))
            c.fillRect(ok, ui.theme.rowPressed);
        ui.font(28)->drawCenter(c, "Cancel", cancel, ui.theme.textPrimary);
        ui.font(28)->drawCenter(c, "OK", ok, ui.theme.textPrimary);
        if (ui.tap(UI::id("uninstall.cancel"), cancel)) {
            f.step = 0;
            return false;
        }
        if (ui.tap(UI::id("uninstall.ok"), ok)) {
            f.step = 2;
            f.stepAt = ui.now;
            f.ok = true;
            f.error.clear();
        }
        return true;
    }
    // UninstallAppProgress: app snippet, "Uninstalling…" while running, then
    // "Uninstall finished"/"Uninstall not successful" and a full-width OK.
    drawPackageSnippet(ui, f.pkg, f.step == 2 ? 1 : 2);
    if (f.step == 2) {
        ui.font(32)->draw(c, "Uninstalling…", 64, 260, ui.theme.textPrimary);
        return true;
    }
    ui.font(32)->draw(c, f.ok ? "Uninstall finished" : "Uninstall not successful",
                      64, 260, ui.theme.textPrimary);
    if (!f.ok && !f.error.empty()) {
        drawCenterWrapped(ui, ui.font(28), f.error, Rect(64, 300, 592, 300),
                          ui.theme.textSecondary, 38);
    }
    c.fillRect(Rect(0, dividerY, 720, 1), ui.theme.divider);
    Rect ok(0, buttonY, 720, 96);
    if (ui.pointer.down && ok.contains(ui.pointer.x, ui.pointer.y))
        c.fillRect(ok, ui.theme.rowPressed);
    ui.font(28)->drawCenter(c, "OK", ok, ui.theme.textPrimary);
    if (ui.tap(UI::id("uninstall.done"), ok)) {
        f.step = 0;
        if (onDone) onDone();
        return false;
    }
    return true;
}

bool handleUninstallBack(UninstallFlow& f, const std::function<void()>& onDone) {
    if (f.step == 0) return false;
    if (f.step == 1) { f.step = 0; return true; }
    if (f.step == 2) return true;   // ignore back while uninstalling
    if (f.step == 3) {
        f.step = 0;
        if (onDone) onDone();
        return true;
    }
    return false;
}

}  // namespace flowos
