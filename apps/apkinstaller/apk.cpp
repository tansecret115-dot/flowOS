#include "apps.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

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
}  // namespace

void ApkInstallerApp::onResume() {
    std::string req = shell().requestedPath();
    if (req.size() > 4 && lower(req).substr(req.size() - 4) == ".apk") {
        loadSource(req);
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
    if (apk::probe(path, p, err)) {
        current_ = p;
        hasCurrent_ = true;
    } else {
        error_ = err;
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
    Rect card(24, y, 672, 258);
    c.fillRoundRect(card, 4, ui.theme.textPrimary.withAlpha(10));
    c.strokeRoundRect(card, 4, ui.theme.textPrimary.withAlpha(28), 1);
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
            std::string err;
            apk::Package result;
            if (apk::install(sourcePath_, appsRoot_, result, err)) {
                current_ = result;
                hasCurrent_ = true;
                refresh();
                shell().toast("APK installed to /data/apps");
            } else {
                ui.alert("Install failed", err);
            }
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
            std::string pkg = p.package;
            ui.confirm("Uninstall package", "Remove " + pkg + " from flowOS?", "Uninstall",
                       [this, pkg] {
                           std::string err;
                           if (!apk::uninstall(appsRoot_, pkg, err)) {
                               shell().toast(err);
                           } else {
                               shell().toast("APK uninstalled");
                               hasCurrent_ = false;
                               current_ = {};
                               refresh();
                           }
                       });
        }
    }
    ui.endScroll();
}

void ApkInstallerApp::draw(UI& ui) {
    Canvas& c = ui.c;
    refresh();
    c.clear(ui.theme.window);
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

}  // namespace flowos
