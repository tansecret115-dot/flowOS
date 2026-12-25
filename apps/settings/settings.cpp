#include "apps.h"

#include <sys/utsname.h>
#include <unistd.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>

#include "shell.h"
#include "ui.h"

using namespace holo;

namespace flowos {
namespace {
std::string fmtBytes(int64_t b) {
    char buf[48];
    if (b >= 1024LL * 1024 * 1024)
        std::snprintf(buf, sizeof(buf), "%.1f GB", b / (1024.0 * 1024 * 1024));
    else if (b >= 1024LL * 1024)
        std::snprintf(buf, sizeof(buf), "%.1f MB", b / (1024.0 * 1024));
    else if (b >= 1024)
        std::snprintf(buf, sizeof(buf), "%.1f KB", b / 1024.0);
    else
        std::snprintf(buf, sizeof(buf), "%lld B", (long long)b);
    return buf;
}
Color rowAccent(UI& ui) { return ui.theme.accent; }

// AOSP Settings xhdpi preference icons (white glyphs tinted to the theme's
// secondary text colour); custom flowOS-only entries fall back to vectors.
void settingsGlyph(UI& ui, Icon icon, const Rect& box, Color col) {
    const char* name = nullptr;
    switch (icon) {
        case Icon::Wifi: name = "settings/wireless"; break;
        case Icon::Data: name = "settings/data_usage"; break;
        case Icon::Volume: name = "settings/sound"; break;
        case Icon::Brightness: name = "settings/display"; break;
        case Icon::Storage: name = "settings/storage"; break;
        case Icon::Battery: name = "settings/battery"; break;
        case Icon::Apps: name = "settings/applications"; break;
        case Icon::Shield: name = "settings/security"; break;
        case Icon::Language: name = "settings/language"; break;
        case Icon::Backup: name = "settings/backup"; break;
        case Icon::Clock: name = "settings/date_time"; break;
        case Icon::About: name = "settings/about"; break;
        case Icon::Power: name = "settings/phone_idle"; break;
        default: break;
    }
    if (name && drawImageAssetTinted(ui.c, name, box.inset(2), col, true)) return;
    drawIcon(ui.c, icon, box, col);
}
}  // namespace

void SettingsApp::go(Screen s) {
    if (screen_ != s) nav_.push_back(screen_);
    screen_ = s;
    Shell& sh = shell();
    sh.ui().clearFocus();
    sh.ui().hideKeyboard();
}

void SettingsApp::back() {
    if (!nav_.empty()) { screen_ = nav_.back(); nav_.pop_back(); }
    else screen_ = Main;
    shell().ui().clearFocus();
    shell().ui().hideKeyboard();
}

bool SettingsApp::onBack() {
    if (uninstall_.step != 0) {
        return handleUninstallBack(uninstall_, [this] { if (uninstall_.ok) back(); });
    }
    if (screen_ != Main) { back(); return true; }
    return false;
}

void SettingsApp::onResume() {
    std::string req = shell().requestedSection();
    if (req.empty()) return;
    if (req == "mobile") { nav_.clear(); screen_ = MobileNetwork; }
    else if (req == "about") { nav_.clear(); screen_ = About; }
    else if (req == "sim") { nav_.clear(); screen_ = Simulation; }
    else if (req == "wifi") { nav_.clear(); screen_ = Wifi; }
    else if (req == "wired") { nav_.clear(); screen_ = WiredNetwork; }
    else if (req == "display") { nav_.clear(); screen_ = Display; }
    else if (req == "sound") { nav_.clear(); screen_ = Sound; }
    else if (req == "apps") { nav_.clear(); screen_ = Apps; }
    else if (req == "security") { nav_.clear(); screen_ = Security; }
}

void SettingsApp::actionBar(UI& ui, const std::string& title, bool up) {
    ui.actionBar(Rect(0, 48, 720, 96), title, up, {},
                 up ? std::function<void()>([this] { back(); }) : nullptr);
}

void SettingsApp::rowHeader(UI& ui, float y, const std::string& text) {
    // Settings PreferenceCategory: 14sp bold all caps, holo_blue_light.
    ui.bold(28)->draw(ui.c, text, 32, y + 34, ui.theme.accent, 1.0f);
}

bool SettingsApp::row(UI& ui, float y, Icon icon, const std::string& title,
                      const std::string& summary, bool chevron, bool selected) {
    // AOSP Settings preference.xml: minHeight 48dp, 18sp title, 14sp summary.
    Rect r(0, y, 720, 100);
    bool down = ui.pointer.down && r.contains(ui.pointer.x, ui.pointer.y);
    if (selected) ui.c.fillRect(r, ui.theme.rowSelected);
    else if (down) ui.c.fillRect(r, ui.theme.rowPressed);
    settingsGlyph(ui, icon, Rect(28, y + 25, 48, 48), ui.theme.textSecondary);
    ui.font(36)->draw(ui.c, title, 100, y + 46, ui.theme.textPrimary);
    if (!summary.empty())
        ui.font(28)->draw(ui.c, ui.font(28)->ellipsize(summary, 472), 100, y + 80,
                          ui.theme.textSecondary);
    if (chevron) drawIcon(ui.c, Icon::ChevronRight, Rect(672, y + 38, 26, 26),
                          ui.theme.textSecondary.withAlpha(150), 2.2f);
    ui.c.fillRect(Rect(28, y + 99, 664, 1), ui.theme.divider);
    return ui.tap(UI::id("settings.row.") + (int)screen_ * 977 + UI::id(title), r);
}

void SettingsApp::toggleRow(UI& ui, float y, Icon icon, const std::string& title,
                            const std::string& summary, const std::string& setting, bool def) {
    Rect r(0, y, 720, 100);
    bool val = shell().system().settings.getBool(setting, def);
    bool down = ui.pointer.down && r.contains(ui.pointer.x, ui.pointer.y);
    if (down) ui.c.fillRect(r, ui.theme.rowPressed);
    settingsGlyph(ui, icon, Rect(28, y + 25, 48, 48), ui.theme.textSecondary);
    ui.font(36)->draw(ui.c, title, 100, y + 46, ui.theme.textPrimary);
    if (!summary.empty())
        ui.font(28)->draw(ui.c, ui.font(28)->ellipsize(summary, 388), 100, y + 80,
                          ui.theme.textSecondary);
    bool newVal = val;
    if (ui.switchControl(UI::id("settings.toggle.") + (int)screen_ * 991 + UI::id(title),
                         Rect(500, y + 21, 192, 58), newVal)) {
        shell().system().settings.setBool(setting, newVal);
        return;
    }
    if (ui.tap(UI::id("settings.togglerow.") + (int)screen_ * 983 + UI::id(title),
               Rect(0, y, 488, 100))) {
        shell().system().settings.setBool(setting, !val);
    }
    ui.c.fillRect(Rect(28, y + 99, 664, 1), ui.theme.divider);
}

void SettingsApp::draw(UI& ui) {
    ui.c.clear(ui.theme.window);
    if (uninstall_.step != 0) {
        drawUninstallFlow(ui, uninstall_, "/data/apps",
                          [this] { if (uninstall_.ok) back(); });
        return;
    }
    switch (screen_) {
        case Main: drawMain(ui); break;
        case Wifi: drawWifi(ui); break;
        case WiredNetwork: drawWiredNetwork(ui); break;
        case MobileNetwork: drawMobileNetwork(ui); break;
        case Operators: drawOperators(ui); break;
        case ApnEditor: drawApnEditor(ui); break;
        case DataUsage: drawDataUsage(ui); break;
        case Sound: drawSound(ui); break;
        case Display: drawDisplay(ui); break;
        case WallpaperPicker: drawWallpaperPicker(ui); break;
        case Storage: drawStorage(ui); break;
        case Battery: drawBattery(ui); break;
        case Apps: drawApps(ui); break;
        case AppInfo: drawAppInfo(ui); break;
        case Security: drawSecurity(ui); break;
        case OwnerInfo: drawOwnerInfo(ui); break;
        case Language: drawLanguage(ui); break;
        case Backup: drawBackup(ui); break;
        case DateTime: drawDateTime(ui); break;
        case Simulation: drawSimulation(ui); break;
        case SimNumbers: drawSimNumbers(ui); break;
        case About: drawAbout(ui); break;
        case Power: drawPower(ui); break;
        case CarrierName: drawCarrierName(ui); break;
    }
}

void SettingsApp::drawMain(UI& ui) {
    Canvas& c = ui.c;
    auto& sys = shell().system();
    ui.actionBar(Rect(0, 48, 720, 96), "Settings", false, {});
    float y = ui.beginScroll(UI::id("settings.main.scroll"), Rect(0, 144, 720, 1040), 2220, 0);
    rowHeader(ui, y, "WIRELESS & NETWORKS");
    y += 44;
    // Airplane mode is network state, not a plain setting.
    {
        Rect r(0, y, 720, 100);
        drawIcon(c, Icon::Airplane, Rect(28, y + 25, 48, 48), ui.theme.textSecondary);
        ui.font(36)->draw(c, "Airplane mode", 100, y + 46, ui.theme.textPrimary);
        const auto& net = sys.network.state();
        ui.font(28)->draw(c, net.airplane ? "Radio off" : "Radio on · simulated", 100, y + 80,
                          ui.theme.textSecondary);
        bool on = net.airplane;
        if (ui.switchControl(UI::id("settings.airplane"), Rect(500, y + 21, 192, 58), on))
            sys.network.setAirplane(on);
        c.fillRect(Rect(28, y + 99, 664, 1), ui.theme.divider);
        if (ui.tap(UI::id("settings.airplanerow"), Rect(0, y, 488, 100)))
            sys.network.setAirplane(!net.airplane);
        y += 100;
    }
    if (row(ui, y, Icon::Wifi, "Wi-Fi", sys.settings.getBool("wifi_enabled", true) ?
            "flowOS-VM · Connected (virtual)" : "Off", true)) go(Wifi);
    y += 100;
    {
        const auto& link = sys.hostNetwork.state();
        std::string summary;
        if (!link.present) summary = "No wired interface";
        else if (!link.hasIp) summary = "eth0 · waiting for DHCP";
        else summary = "QEMU NAT · " + link.ip + (link.up ? " · up" : " · down");
        if (row(ui, y, Icon::Globe, "Wired network", summary, true)) go(WiredNetwork);
        y += 100;
    }
    if (row(ui, y, Icon::Signal, "Mobile networks", sys.network.carrierBanner() +
            " · " + sys.network.state().tech + " · simulated", true)) go(MobileNetwork);
    y += 100;
    if (row(ui, y, Icon::Data, "Data usage", "Simulated LTE counters", true)) go(DataUsage);
    y += 100;
    rowHeader(ui, y, "DEVICE"); y += 44;
    if (row(ui, y, Icon::Volume, "Sound", "Volumes, ringtone, silent mode", true)) go(Sound);
    y += 100;
    if (row(ui, y, Icon::Brightness, "Display", "Holo theme, wallpaper, brightness", true)) go(Display);
    y += 100;
    if (row(ui, y, Icon::Storage, "Storage", "Persistent virtual data store", true)) go(Storage);
    y += 100;
    if (row(ui, y, Icon::Battery, "Battery", sys.battery.state.level == 0 ? "" :
            std::to_string(sys.battery.state.level) + "% · simulated", true)) go(Battery);
    y += 100;
    if (row(ui, y, Icon::Apps, "Apps", "Applications and compatibility", true)) go(Apps);
    y += 100;
    rowHeader(ui, y, "PERSONAL"); y += 44;
    if (row(ui, y, Icon::Shield, "Security", "Screen lock and unknown sources", true)) go(Security);
    y += 100;
    if (row(ui, y, Icon::Language, "Language & input", "English · flowOS keyboard", true)) go(Language);
    y += 100;
    if (row(ui, y, Icon::Backup, "Backup & reset", "Local backup, factory data reset", true)) go(Backup);
    y += 100;
    rowHeader(ui, y, "SYSTEM"); y += 44;
    if (row(ui, y, Icon::Clock, "Date & time", ui.clockText(false) + " · " + ui.dateText(), true))
        go(DateTime);
    y += 100;
    if (row(ui, y, Icon::Info, "Simulation", "Test calls, SMS and LTE events", true)) go(Simulation);
    y += 100;
    if (row(ui, y, Icon::Power, "Power", "Shut down, reboot, lock", true)) go(Power);
    y += 100;
    if (row(ui, y, Icon::About, "About phone", "flowOS 1.0 · simulated hardware", true)) go(About);
    y += 120;
    ui.endScroll();
}

void SettingsApp::drawWifi(UI& ui) {
    Canvas& c = ui.c;
    auto& sys = shell().system();
    actionBar(ui, "Wi-Fi", true);
    bool on = sys.settings.getBool("wifi_enabled", true);
    Rect sw(500, 180, 192, 58);
    drawIcon(c, Icon::Wifi, Rect(32, 165, 58, 58), ui.theme.accent, 2.4f);
    ui.font(36)->draw(c, "Wi-Fi", 112, 192, ui.theme.textPrimary);
    ui.font(28)->draw(c, "Virtual adapter · simulated", 112, 226, ui.theme.textSecondary);
    bool nv = on;
    if (ui.switchControl(UI::id("settings.wifi.toggle"), sw, nv)) {
        sys.settings.setBool("wifi_enabled", nv);
        on = nv;
    }
    c.fillRect(Rect(0, 260, 720, 1), ui.theme.divider);
    if (!on) {
        ui.font(24)->drawCenter(c, "Wi-Fi is off", Rect(0, 360, 720, 40), ui.theme.textSecondary);
        return;
    }
    ui.sectionHeader("Available networks", 32, 286);
    struct Net { const char* name; int signal; bool secure; };
    Net nets[] = {{"flowOS-VM", 4, true}, {"Cafe Guest", 3, false}, {"Nebraska", 1, true},
                  {"WPA2-Lab", 2, true}};
    std::string connected = sys.settings.get("wifi_ssid", "flowOS-VM");
    float y = 334;
    for (auto& n : nets) {
        Rect row(0, y, 720, 108);
        bool down = ui.pointer.down && row.contains(ui.pointer.x, ui.pointer.y);
        if (down) c.fillRect(row, ui.theme.rowPressed);
        for (int i = 0; i < 4; i++) {
            int h = 7 + i * 5;
            c.fillRect(Rect(44 + i * 8, y + 76 - h, 5, h),
                       i < n.signal ? ui.theme.accent.withAlpha(220) : ui.theme.textPrimary.withAlpha(50));
        }
        ui.font(34)->draw(c, n.name, 104, y + 52, ui.theme.textPrimary);
        ui.font(27)->draw(c, n.secure ? "Secured (simulated password)" : "Open network",
                          104, y + 86, ui.theme.textSecondary);
        if (connected == n.name) {
            drawIcon(c, Icon::Check, Rect(640, y + 38, 38, 38), ui.theme.accent, 3);
        }
        c.fillRect(Rect(28, y + 107, 664, 1), ui.theme.divider);
        if (ui.tap(UI::id("settings.wifi.net.") + (int)(y), row)) {
            sys.settings.set("wifi_ssid", n.name);
            shell().toast(std::string("Connected to ") + n.name + " (simulated)");
        }
        y += 108;
    }
    ui.font(22)->draw(c, "The virtual Wi-Fi network does not affect QEMU's real NAT link.",
                      32, y + 52, ui.theme.textSecondary);
}

void SettingsApp::drawWiredNetwork(UI& ui) {
    Canvas& c = ui.c;
    auto& sys = shell().system();
    const auto link = sys.hostNetwork.state();
    actionBar(ui, "Wired network", true);
    ui.sectionHeader("Real QEMU NAT link · not simulated LTE", 32, 160);
    float y = ui.beginScroll(UI::id("settings.wired.scroll"), Rect(0, 228, 720, 956), 1320, 0);
    ui.sectionHeader("WIRED CONNECTION", 32, y);
    y += 46;
    auto line = [&](const std::string& a, const std::string& b,
                    Color bcolor = Color(0, 0, 0, 0)) {
        ui.font(26)->draw(c, a, 32, y + 32, ui.theme.textSecondary);
        ui.font(26)->drawRightCenter(c, b, 688, Rect(0, y, 720, 38),
                                     bcolor.a ? bcolor : ui.theme.textPrimary);
        c.fillRect(Rect(32, y + 52, 656, 1), ui.theme.divider);
        y += 64;
    };
    const Color good = Color::hex(0x99cc00);
    const Color bad = Color::hex(0xff4444);
    if (!link.present) {
        drawIcon(c, Icon::Warning, Rect(32, y + 10, 44, 44), bad, 2.5f);
        ui.font(28)->draw(c, "No wired interface detected", 92, y + 40, ui.theme.textPrimary);
        ui.font(24)->draw(c, "Start QEMU with an e1000 NIC and user-mode networking.",
                          92, y + 76, ui.theme.textSecondary);
        y += 120;
    } else {
        line("Interface", link.iface + (link.up ? " · up" : " · down"),
             link.up ? good : bad);
        line("IPv4 address", link.hasIp ? link.ip : "Not assigned",
             link.hasIp ? ui.theme.textPrimary : bad);
        line("Gateway", link.gateway.empty() ? "—" : link.gateway);
        line("DNS", link.dns.empty() ? "—" : link.dns);
        line("Hardware address", link.mac.empty() ? "—" : link.mac);
        line("Traffic", fmtBytes(link.rxBytes) + " RX · " + fmtBytes(link.txBytes) + " TX");
    }
    y += 14;
    y = ui.drawWrapped(ui.font(24),
                       "QEMU user-mode networking provides this real NAT link to the host. "
                       "It is separate from the simulated LTE radio in the status bar.",
                       32, y, 656, ui.theme.textSecondary, 34);
    y += 22;
    ui.sectionHeader("CONNECTION TEST", 32, y);
    y += 46;
    y = ui.drawWrapped(ui.font(24),
                       "Resolves example.com and makes an HTTP HEAD request through the "
                       "NAT link. HTTPS is not tested.",
                       32, y, 656, ui.theme.textSecondary, 34);
    y += 20;
    Rect testButton(32, y, 320, 88);
    const bool testing = link.testing;
    if (ui.button(UI::id("settings.wired.test"), testButton,
                  testing ? "Testing..." : "Test internet",
                  UI::ButtonStyle::Primary, !testing && link.present)) {
        sys.hostNetwork.startTest();
    }
    y += 96;
    if (testing) {
        ui.spinner(Rect(350, testButton.y + 10, 56, 56), ui.theme.accent);
        ui.font(24)->draw(c, "Testing DNS and HTTP...", 32, y + 4, ui.theme.textSecondary);
        y += 60;
    } else if (link.tested) {
        const Color col = link.online ? good : bad;
        drawIcon(c, link.online ? Icon::Check : Icon::Warning,
                 Rect(32, y + 4, 40, 40), col, 3);
        ui.font(30)->draw(c, link.online ? "Online" : "Offline", 88, y + 36, col);
        ui.font(24)->draw(c, link.testResult, 88, y + 68, ui.theme.textSecondary);
        const int ago = (int)((ui.now - link.testedAtMs) / 1000);
        if (link.testedAtMs > 0 && ago >= 0)
            ui.font(20)->draw(c, "Last test " + std::to_string(ago) + "s ago",
                              32, y + 108, ui.theme.textSecondary);
        y += 136;
    } else {
        ui.font(24)->draw(c, "Not tested yet.", 32, y + 28, ui.theme.textSecondary);
        y += 68;
    }
    y = ui.drawWrapped(ui.font(22),
                       "The Browser uses this same link for http:// pages. The Wi-Fi and "
                       "LTE entries elsewhere in Settings remain simulations.",
                       32, y + 8, 656, ui.theme.textSecondary, 32);
    ui.endScroll();
}

void SettingsApp::drawMobileNetwork(UI& ui) {
    Canvas& c = ui.c;
    auto& sys = shell().system();
    actionBar(ui, "Mobile network", true);
    ui.sectionHeader("Simulated LTE network · no real carrier service", 32, 160);
    float y = ui.beginScroll(UI::id("settings.mobile.scroll"), Rect(0, 228, 720, 956), 1240, 0);
    auto& net = sys.network.state();
    ui.sectionHeader("Preferred network", 32, y);
    y += 42;
    std::vector<std::string> modes = {"LTE", "3G", "2G"};
    int mode = net.tech == "3G" ? 1 : (net.tech == "2G" ? 2 : 0);
    ui.dropdown(UI::id("settings.mobile.mode"), Rect(32, y, 400, 68), modes, mode,
                [this, &sys](int idx) {
                    static const char* values[] = {"LTE", "3G", "2G"};
                    sys.network.state().tech = values[std::clamp(idx, 0, 2)];
                    sys.network.save();
                    shell().toast(std::string("Preferred network: ") + values[std::clamp(idx, 0, 2)]);
                });
    y += 92;
    // Data enabled.
    {
        bool on = net.dataEnabled;
        drawIcon(c, Icon::Data, Rect(28, y + 25, 48, 48), ui.theme.textSecondary);
        ui.font(34)->draw(c, "Mobile data", 100, y + 45, ui.theme.textPrimary);
        ui.font(27)->draw(c, net.dataEnabled ? ("Connected · " + net.tech) : "Disconnected",
                          100, y + 78, ui.theme.textSecondary);
        bool nv = on;
        if (ui.switchControl(UI::id("settings.mobile.data"), Rect(500, y + 21, 192, 58), nv))
            sys.network.setDataEnabled(nv);
        c.fillRect(Rect(28, y + 99, 664, 1), ui.theme.divider);
        y += 100;
    }
    {
        bool roaming = net.dataRoaming;
        drawIcon(c, Icon::Globe, Rect(28, y + 25, 48, 48), ui.theme.textSecondary);
        ui.font(34)->draw(c, "Data roaming", 100, y + 45, ui.theme.textPrimary);
        ui.font(27)->draw(c, ui.font(27)->ellipsize("Allow simulated LTE data while roaming", 380),
                          100, y + 78, ui.theme.textSecondary);
        bool rv = roaming;
        if (ui.switchControl(UI::id("settings.mobile.roaming"), Rect(500, y + 21, 192, 58), rv))
            sys.network.setRoamingAllowed(rv);
        c.fillRect(Rect(28, y + 99, 664, 1), ui.theme.divider);
        y += 100;
    }
    {
        bool roaming = net.roaming;
        drawIcon(c, Icon::Signal, Rect(28, y + 25, 48, 48), ui.theme.textSecondary);
        ui.font(34)->draw(c, "Simulated roaming", 100, y + 45, ui.theme.textPrimary);
        ui.font(27)->draw(c, ui.font(27)->ellipsize("Show the roaming indicator in the status bar", 380),
                          100, y + 78, ui.theme.textSecondary);
        bool rv = roaming;
        if (ui.switchControl(UI::id("settings.mobile.roamstate"), Rect(500, y + 21, 192, 58), rv))
            sys.network.setRoaming(rv);
        c.fillRect(Rect(28, y + 99, 664, 1), ui.theme.divider);
        y += 100;
    }
    if (row(ui, y, Icon::Globe, "Network operators", sys.network.carrierBanner(), true)) {
        scanStarted_ = false;
        go(Operators);
    }
    y += 100;
    if (row(ui, y, Icon::Data, "Access Point Names", net.apn.name + " · " + net.apn.apn, true)) {
        apnEditing_ = false;
        go(ApnEditor);
    }
    y += 100;
    if (row(ui, y, Icon::Info, "Carrier name", net.operatorName, true)) {
        carrierEdit_ = false;
        go(CarrierName);
    }
    y += 100;
    ui.sectionHeader("Connection state", 32, y);
    y += 52;
    ui.font(26)->draw(c, "Service", 32, y + 32, ui.theme.textSecondary);
    ui.font(26)->drawRightCenter(c, net.serviceState, 692, Rect(0, y, 720, 40), ui.theme.textPrimary);
    c.fillRect(Rect(32, y + 52, 656, 1), ui.theme.divider);
    y += 62;
    ui.font(26)->draw(c, "Data state", 32, y + 32, ui.theme.textSecondary);
    ui.font(26)->drawRightCenter(c, net.dataState, 692, Rect(0, y, 720, 40), ui.theme.textPrimary);
    c.fillRect(Rect(32, y + 52, 656, 1), ui.theme.divider);
    y += 62;
    ui.font(26)->draw(c, "Signal", 32, y + 32, ui.theme.textSecondary);
    ui.font(26)->drawRightCenter(c, std::to_string(net.signalBars) + "/4 · " +
                                 std::to_string(net.signalDbm) + " dBm", 692,
                                 Rect(0, y, 720, 40), ui.theme.textPrimary);
    ui.endScroll();
}

void SettingsApp::drawCarrierName(UI& ui) {
    Canvas& c = ui.c;
    auto& sys = shell().system();
    if (!carrierEdit_) {
        carrierName_ = sys.network.state().operatorName;
        carrierEdit_ = true;
    }
    ui.actionBar(Rect(0, 48, 720, 96), "Carrier name", true,
                 {{Icon::Check, "Save", [this, &sys] {
                     if (trim(carrierName_).empty()) { shell().toast("Name cannot be empty"); return; }
                     sys.network.setOperatorName(trim(carrierName_));
                     carrierEdit_ = false;
                     back();
                 }, true}},
                 [this] { back(); });
    ui.sectionHeader("SIMULATED OPERATOR NAME", 32, 170);
    ui.textField(UI::id("settings.carrier.name"), Rect(32, 220, 656, 70), carrierName_, "Carrier name");
    ui.font(24)->draw(c, "Shown in the status shade and Settings.", 32, 336, ui.theme.textSecondary);
    ui.font(24)->draw(c, "This name does not identify a real cellular carrier.", 32, 374,
                      ui.theme.textSecondary);
}

void SettingsApp::drawOperators(UI& ui) {
    Canvas& c = ui.c;
    auto& sys = shell().system();
    actionBar(ui, "Network operators", true);
    if (!scanStarted_) {
        sys.network.triggerScan();
        scanStarted_ = true;
        scanAt_ = ui.now + 3400;
    }
    if (ui.now < scanAt_) {
        ui.spinner(Rect(320, 360, 80, 80), ui.theme.accent);
        ui.font(24)->drawCenter(c, "Searching for networks...", Rect(0, 480, 720, 40),
                                ui.theme.textSecondary);
        ui.font(18)->drawCenter(c, "All discovered networks are simulated",
                                Rect(0, 530, 720, 30), ui.theme.textSecondary);
        return;
    }
    ui.sectionHeader("Available networks", 32, 170);
    auto networks = sys.network.availableOperators();
    float y = 220;
    for (auto& n : networks) {
        Rect row(0, y, 720, 104);
        bool connected = n.find(sys.network.state().operatorName) != std::string::npos;
        if (connected) c.fillRect(row, ui.theme.rowSelected);
        drawIcon(c, Icon::Signal, Rect(28, y + 26, 48, 48), ui.theme.accent, 2);
        ui.font(34)->draw(c, n, 100, y + 50, ui.theme.textPrimary);
        ui.font(27)->draw(c, connected ? "Connected · simulated LTE" : "Available · simulated",
                          100, y + 84, ui.theme.textSecondary);
        if (connected) drawIcon(c, Icon::Check, Rect(650, y + 34, 36, 36), ui.theme.accent, 3);
        c.fillRect(Rect(28, y + 103, 664, 1), ui.theme.divider);
        if (!connected && ui.tap(UI::id("settings.operator.") + (int)(y), row)) {
            std::string name = n;
            auto pos = name.find(" (simulated)");
            if (pos != std::string::npos) name = name.substr(0, pos);
            sys.network.setOperatorName(name);
            sys.network.simulateSignal(4);
            shell().toast("Registered on " + name + " (simulated)");
            scanStarted_ = false;
            back();
            return;
        }
        y += 104;
    }
    Rect again(200, 760, 320, 92);
    if (ui.button(UI::id("settings.operators.scan"), again, "Search again", UI::ButtonStyle::Normal)) {
        scanStarted_ = false;
    }
    ui.font(18)->drawCenter(c, "No real network scan is performed", Rect(0, 880, 720, 30),
                            ui.theme.textSecondary);
}

void SettingsApp::drawApnEditor(UI& ui) {
    Canvas& c = ui.c;
    auto& sys = shell().system();
    if (!apnEditing_) {
        apnName_ = sys.network.state().apn.name;
        apnApn_ = sys.network.state().apn.apn;
        apnMcc_ = sys.network.state().apn.mcc;
        apnMnc_ = sys.network.state().apn.mnc;
        apnEditing_ = true;
    }
    ui.actionBar(Rect(0, 48, 720, 96), "Access Point Names", true,
                 {{Icon::Check, "Save", [this, &sys] {
                     if (apnName_.empty() || apnApn_.empty()) {
                         shell().toast("APN name and address are required");
                         return;
                     }
                     Apn a = sys.network.state().apn;
                     a.name = apnName_;
                     a.apn = apnApn_;
                     a.mcc = apnMcc_.empty() ? "310" : apnMcc_;
                     a.mnc = apnMnc_.empty() ? "990" : apnMnc_;
                     sys.network.setApn(a);
                     apnEditing_ = false;
                     shell().toast("APN saved (simulated)");
                     back();
                 }, true}},
                 [this] { apnEditing_ = false; back(); });
    float y = 180;
    ui.sectionHeader("Access Point Name", 32, y); y += 48;
    ui.textField(UI::id("settings.apn.name"), Rect(32, y, 656, 62), apnName_, "Name");
    y += 110;
    ui.textField(UI::id("settings.apn.apn"), Rect(32, y, 656, 62), apnApn_, "APN");
    y += 110;
    ui.textField(UI::id("settings.apn.mcc"), Rect(32, y, 300, 62), apnMcc_, "MCC", InputType::Number);
    ui.textField(UI::id("settings.apn.mnc"), Rect(388, y, 300, 62), apnMnc_, "MNC", InputType::Number);
    y += 120;
    ui.font(24)->draw(c, "This APN edits flowOS's simulated LTE profile only.",
                      32, y, ui.theme.textSecondary);
    ui.font(24)->draw(c, "No modem or subscription is configured.", 32, y + 38,
                      ui.theme.textSecondary);
}

void SettingsApp::drawDataUsage(UI& ui) {
    Canvas& c = ui.c;
    auto& sys = shell().system();
    actionBar(ui, "Data usage", true);
    auto& net = sys.network.state();
    bool on = net.dataEnabled;
    Rect sw(500, 180, 192, 58);
    if (!drawImageAssetTinted(c, "settings/data_usage", Rect(30, 156, 56, 56),
                              ui.theme.accent, true))
        drawIcon(c, Icon::Data, Rect(32, 158, 52, 52), ui.theme.accent, 2.2f);
    ui.font(34)->draw(c, "Mobile data", 104, 192, ui.theme.textPrimary);
    ui.font(27)->draw(c, "Simulated LTE data", 104, 224, ui.theme.textSecondary);
    bool nv = on;
    if (ui.switchControl(UI::id("settings.usage.data"), sw, nv)) sys.network.setDataEnabled(nv);
    // Chart.
    Rect chart(32, 280, 656, 240);
    c.fillRect(chart, ui.theme.textPrimary.withAlpha(8));
    uint32_t maxVal = 1;
    for (auto v : net.dailyMb) maxVal = std::max(maxVal, v);
    for (int i = 1; i < 4; i++)
        c.fillRect(Rect(chart.x, chart.y + i * chart.h / 4, chart.w, 1), ui.theme.textPrimary.withAlpha(18));
    float bw = chart.w / 30.f;
    for (int i = 0; i < (int)net.dailyMb.size(); i++) {
        float bh = chart.h * net.dailyMb[i] / maxVal;
        Color col = i == (int)net.dailyMb.size() - 1 ? ui.theme.accent : ui.theme.accent.withAlpha(120);
        c.fillRect(Rect(chart.x + i * bw + 2, chart.bottom() - bh, bw - 4, bh), col);
    }
    ui.font(22)->draw(c, "Last 30 days · simulated", 32, 548, ui.theme.textSecondary);
    ui.font(20)->drawRightCenter(c, "peak " + std::to_string(maxVal) + " MB", 688,
                                Rect(0, 524, 720, 30), ui.theme.textSecondary);
    float y = 580;
    auto stat = [&](const std::string& a, const std::string& b) {
        ui.font(28)->draw(c, a, 32, y + 34, ui.theme.textSecondary);
        ui.font(28)->drawRightCenter(c, b, 688, Rect(0, y, 720, 44), ui.theme.textPrimary);
        c.fillRect(Rect(32, y + 56, 656, 1), ui.theme.divider);
        y += 68;
    };
    stat("Data received", fmtBytes(net.dataRx));
    stat("Data sent", fmtBytes(net.dataTx));
    stat("This cycle", fmtBytes(net.cycleRx + net.cycleTx));
    Rect reset(32, y + 20, 300, 88);
    if (ui.button(UI::id("settings.usage.reset"), reset, "Reset counters", UI::ButtonStyle::Normal)) {
        net.dataRx = 0;
        net.dataTx = 0;
        net.cycleRx = 0;
        net.cycleTx = 0;
        if (!net.dailyMb.empty()) net.dailyMb.back() = 0;
        sys.network.save();
        shell().toast("Simulated data counters reset");
    }
    ui.font(22)->draw(c, "Counters describe simulated LTE traffic, not QEMU networking.",
                      32, y + 140, ui.theme.textSecondary);
}

void SettingsApp::drawSound(UI& ui) {
    Canvas& c = ui.c;
    auto& sys = shell().system();
    actionBar(ui, "Sound", true);
    bool enabled = sys.settings.getBool("sound_enabled", true);
    Rect sw(500, 168, 192, 58);
    ui.font(34)->draw(c, "Sound enabled", 32, 202, ui.theme.textPrimary);
    bool nv = enabled;
    if (ui.switchControl(UI::id("settings.sound.enabled"), sw, nv))
        sys.settings.setBool("sound_enabled", nv);
    ui.font(23)->draw(c, "Sound settings apply to the virtual machine's audio device.",
                      32, 240, ui.theme.textSecondary);
    c.fillRect(Rect(0, 270, 720, 1), ui.theme.divider);
    struct Vol { const char* label; const char* setting; Icon icon; };
    Vol vols[] = {{"Music, video & games", "volume_media", Icon::Music},
                  {"Ringtone", "volume_ring", Icon::Phone},
                  {"Notifications", "volume_notification", Icon::Message},
                  {"Alarms", "volume_alarm", Icon::Alarm}};
    float y = ui.beginScroll(UI::id("settings.sound.scroll"), Rect(0, 272, 720, 912), 980, 0);
    for (auto& v : vols) {
        drawIcon(c, v.icon, Rect(28, y + 20, 44, 44), ui.theme.textSecondary);
        ui.font(28)->draw(c, v.label, 84, y + 46, ui.theme.textPrimary);
        int val = sys.settings.getInt(v.setting, 70);
        if (ui.slider(UI::id(v.setting), Rect(84, y + 84, 560, 8), val, 0, 100))
            sys.settings.setInt(v.setting, val);
        ui.font(22)->drawRightCenter(c, std::to_string(val), 690, Rect(0, y + 76, 720, 30),
                                     ui.theme.textSecondary);
        y += 134;
    }
    c.fillRect(Rect(0, y, 720, 1), ui.theme.divider);
    y += 14;
    if (row(ui, y, Icon::Speaker, "Ringtone", sys.settings.get("ringtone", "Flow Signal"), false)) {
        std::vector<std::string> tones = {"Flow Signal", "Holo Ping", "Nexus Tone", "Silent"};
        auto it = std::find(tones.begin(), tones.end(), sys.settings.get("ringtone", "Flow Signal"));
        int idx = it == tones.end() ? 0 : (int)(it - tones.begin());
        sys.settings.set("ringtone", tones[(idx + 1) % tones.size()]);
    }
    y += 100;
    toggleRow(ui, y, Icon::Volume, "Vibrate on ring", "Use simulated haptic feedback",
              "vibrate_ring", true);
    y += 100;
    toggleRow(ui, y, Icon::Mic, "Touch sounds", "Play a click when tapping",
              "touch_sounds", false);
    y += 130;
    ui.font(22)->draw(c, "Ringtone playback is scheduled for a later 1.x update.",
                      32, y, ui.theme.textSecondary);
    ui.endScroll();
}

void SettingsApp::drawDisplay(UI& ui) {
    Canvas& c = ui.c;
    auto& sys = shell().system();
    actionBar(ui, "Display", true);
    float y = 176;
    ui.font(30)->draw(c, "Brightness", 32, y + 26, ui.theme.textPrimary);
    int b = sys.settings.getInt("brightness", 82);
    int nb = b;
    ui.font(26)->drawRightCenter(c, std::to_string(nb) + "%", 690, Rect(0, y, 720, 40),
                                 ui.theme.textSecondary);
    if (ui.slider(UI::id("settings.display.brightness"), Rect(32, y + 54, 656, 8), nb, 20, 100))
        sys.settings.setInt("brightness", nb);
    y += 116;
    std::string theme = sys.settings.themeId() == holo::ThemeId::HoloLight ? "Holo Light" : "Holo Dark";
    if (row(ui, y, Icon::Brightness, "Theme", theme, true)) {
        ui.showDialog("Choose a theme", "flowOS Holo theme", {
            {"Holo Dark", [&sys] { sys.settings.setThemeId(holo::ThemeId::HoloDark); }, true, true},
            {"Holo Light", [&sys] { sys.settings.setThemeId(holo::ThemeId::HoloLight); }, false, true}
        }, true);
    }
    y += 100;
    if (row(ui, y, Icon::Image, "Wallpaper", shell().wallpaperName(), true)) {
        wallpapersLoaded_ = false;
        go(WallpaperPicker);
    }
    y += 100;
    int timeout = sys.settings.getInt("screen_timeout", 60);
    ui.font(34)->draw(c, "Sleep", 100, y + 45, ui.theme.textPrimary);
    settingsGlyph(ui, Icon::Clock, Rect(28, y + 25, 48, 48), ui.theme.textSecondary);
    ui.font(27)->drawRightCenter(c, timeout >= 120 ? "2 minutes" : std::to_string(timeout) + " seconds",
                                 648, Rect(0, y + 28, 720, 40), ui.theme.textSecondary);
    drawIcon(c, Icon::ChevronRight, Rect(672, y + 37, 26, 26), ui.theme.textSecondary, 2);
    c.fillRect(Rect(28, y + 99, 664, 1), ui.theme.divider);
    if (ui.tap(UI::id("settings.display.sleep"), Rect(0, y, 550, 100))) {
        int vals[] = {15, 30, 60, 120};
        int idx = 0;
        for (int i = 0; i < 4; i++) if (vals[i] == timeout) idx = i;
        sys.settings.setInt("screen_timeout", vals[(idx + 1) % 4]);
    }
    y += 100;
    toggleRow(ui, y, Icon::Refresh, "Auto-rotate screen", "Rotate when the virtual display turns",
              "auto_rotate", true);
    y += 100;
    toggleRow(ui, y, Icon::Info, "Show touches", "Developer visualization of touch points",
              "developer_touches", false);
    y += 120;
    ui.font(18)->draw(c, "Screen sleep is currently informational in this VM build.",
                      32, y, ui.theme.textSecondary);
}

void SettingsApp::drawWallpaperPicker(UI& ui) {
    Canvas& c = ui.c;
    auto& sys = shell().system();
    actionBar(ui, "Wallpaper", true);
    if (!wallpapersLoaded_) {
        wallpaperNames_ = {"phase-beam", "holo-dusk", "holo-grid"};
        wallpaperImages_.clear();
        for (auto& n : wallpaperNames_) {
            holo::Image im;
            if (!holo::loadImage(shell().assetPath("wallpapers/" + n + ".png"), im))
                im = holo::makePlaceholderImage(720, 1280, 0xff11202c);
            wallpaperImages_.push_back(std::move(im));
        }
        wallpapersLoaded_ = true;
    }
    ui.font(24)->drawCenter(c, "Choose an original flowOS Holo wallpaper",
                            Rect(0, 156, 720, 32), ui.theme.textSecondary);
    for (int i = 0; i < (int)wallpaperImages_.size() && i < 3; i++) {
        float x = 30 + i * 225;
        Rect thumb(x, 220, 210, 374);
        auto& im = wallpaperImages_[i];
        if (im.ok()) c.blitScaled(im.pixels.data(), im.width, im.height, thumb);
        bool selected = shell().wallpaperName() == wallpaperNames_[i];
        c.strokeRoundRect(thumb, 4, selected ? ui.theme.accent : ui.theme.textPrimary.withAlpha(45),
                          selected ? 4 : 1);
        ui.font(24)->drawCenter(c, wallpaperNames_[i] == "phase-beam" ? "Phase Beam" :
                                wallpaperNames_[i] == "holo-dusk" ? "Holo Dusk" : "Holo Grid",
                                Rect(x, 612, 210, 34), ui.theme.textPrimary);
        if (ui.tap(UI::id("settings.wallpaper.") + i, thumb)) {
            shell().setWallpaper(wallpaperNames_[i]);
            sys.settings.set("wallpaper", wallpaperNames_[i]);
            shell().toast("Wallpaper applied");
        }
    }
    ui.font(22)->drawCenter(c, "All wallpapers are original flowOS assets.",
                            Rect(0, 684, 720, 30), ui.theme.textSecondary);
}

void SettingsApp::drawStorage(UI& ui) {
    Canvas& c = ui.c;
    auto& sys = shell().system();
    actionBar(ui, "Storage", true);
    int64_t total = sys.store.diskTotal();
    int64_t free = sys.store.diskFree();
    int64_t used = std::max<int64_t>(0, total - free);
    float ratio = total > 0 ? (float)used / total : 0.f;
    ui.font(32)->draw(c, "Internal storage", 32, 194, ui.theme.textPrimary);
    ui.font(48)->draw(c, fmtBytes(used) + " used", 32, 256, ui.theme.accent);
    ui.font(26)->drawRightCenter(c, "of " + fmtBytes(total), 688, Rect(0, 222, 720, 36),
                                 ui.theme.textSecondary);
    Rect bar(32, 280, 656, 22);
    c.fillRect(bar, ui.theme.textPrimary.withAlpha(22));
    c.fillRect(Rect(bar.x, bar.y, bar.w * ratio, bar.h), ui.theme.accent);
    float y = 340;
    auto line = [&](const std::string& a, const std::string& b) {
        ui.font(28)->draw(c, a, 32, y + 34, ui.theme.textSecondary);
        ui.font(28)->drawRightCenter(c, b, 688, Rect(0, y, 720, 44), ui.theme.textPrimary);
        c.fillRect(Rect(32, y + 56, 656, 1), ui.theme.divider);
        y += 68;
    };
    line("Applications", fmtBytes(std::max<int64_t>(0, used / 5)));
    line("Pictures & media", fmtBytes(std::max<int64_t>(0, used / 3)));
    line("Messages & contacts", fmtBytes(16384));
    line("Free space", fmtBytes(free));
    y += 24;
    Rect erase(32, y, 380, 92);
    if (ui.button(UI::id("settings.storage.erase"), erase, "Erase simulated phone data",
                  UI::ButtonStyle::Danger)) {
        ui.confirm("Erase all data", "Delete contacts, messages, call history and settings? "
                  "The VM will reboot and seed fresh data.", "Erase",
                  [this] {
                      shell().system().resetAllData();
                      shell().toast("Simulated data erased. Rebooting...");
                      shell().requestReboot();
                  });
    }
    ui.font(22)->draw(c, "Storage is a persistent ext4 disk attached to the VM.",
                      32, y + 132, ui.theme.textSecondary);
}

void SettingsApp::drawBattery(UI& ui) {
    Canvas& c = ui.c;
    auto& sys = shell().system();
    actionBar(ui, "Battery", true);
    auto& b = sys.battery.state;
    ui.light(84)->draw(c, std::to_string(b.level) + "%", 32, 240,
                       b.level <= 15 ? Color::hex(0xff4444) : ui.theme.textPrimary);
    ui.font(28)->draw(c, b.status + " · simulated battery", 36, 288, ui.theme.textSecondary);
    Rect bar(32, 320, 656, 22);
    c.fillRect(bar, ui.theme.textPrimary.withAlpha(22));
    c.fillRect(Rect(bar.x, bar.y, bar.w * b.level / 100.f, bar.h), ui.theme.accent);
    // History graph.
    Rect chart(32, 400, 656, 220);
    c.fillRect(chart, ui.theme.textPrimary.withAlpha(8));
    for (int i = 1; i < 4; i++)
        c.fillRect(Rect(chart.x, chart.y + i * chart.h / 4, chart.w, 1), ui.theme.textPrimary.withAlpha(18));
    for (int i = 0; i < (int)b.history.size(); i++) {
        float bh = chart.h * b.history[i] / 100.f;
        float x = chart.x + i * chart.w / std::max<size_t>(1, b.history.size());
        c.fillRect(Rect(x, chart.bottom() - bh, chart.w / std::max<size_t>(1, b.history.size()) - 2, bh),
                   ui.theme.accent.withAlpha(150));
    }
    ui.font(22)->draw(c, "Recent charge level · simulated", 32, 650, ui.theme.textSecondary);
    float y = 690;
    auto line = [&](const std::string& a, const std::string& b) {
        ui.font(28)->draw(c, a, 32, y + 34, ui.theme.textSecondary);
        ui.font(28)->drawRightCenter(c, b, 688, Rect(0, y, 720, 44), ui.theme.textPrimary);
        c.fillRect(Rect(32, y + 56, 656, 1), ui.theme.divider);
        y += 68;
    };
    line("Status", b.status);
    line("Health", b.health);
    line("Temperature", std::to_string(b.temperatureC) + "°C");
    line("Voltage", std::to_string(b.voltageMv) + " mV");
    line("Technology", "Simulated lithium-ion");
    ui.font(22)->draw(c, "There is no physical battery on the virtual device.", 32, y + 24,
                      ui.theme.textSecondary);
}

void SettingsApp::drawApps(UI& ui) {
    Canvas& c = ui.c;
    auto& sys = shell().system();
    actionBar(ui, "Apps", true);
    float y = 160;
    y = ui.beginScroll(UI::id("settings.apps.scroll"), Rect(0, 144, 720, 1040), 2200, 0);
    ui.sectionHeader("Built-in applications", 32, y);
    y += 54;
    auto cat = appCatalog();
    std::sort(cat.begin(), cat.end(), [](const AppMeta& a, const AppMeta& b) {
        return lower(a.title) < lower(b.title);
    });
    for (auto& meta : cat) {
        Rect row(0, y, 720, 100);
        bool down = ui.pointer.down && row.contains(ui.pointer.x, ui.pointer.y);
        if (down) c.fillRect(row, ui.theme.rowPressed);
        drawAppIcon(c, meta.id, Rect(28, y + 18, 64, 64));
        ui.font(32)->draw(c, meta.title, 110, y + 46, ui.theme.textPrimary);
        ui.font(24)->draw(c, "Built-in · flowOS 1.0", 110, y + 82, ui.theme.textSecondary);
        drawIcon(c, Icon::ChevronRight, Rect(672, y + 37, 26, 26), ui.theme.textSecondary, 2);
        c.fillRect(Rect(28, y + 99, 664, 1), ui.theme.divider);
        if (ui.tap(UI::id("settings.apps.app.") + (int)(y), row)) {
            selectedApk_ = meta.id;
            apkSelected_ = false;
            go(AppInfo);
        }
        y += 100;
    }
    y += 24;
    ui.sectionHeader("Installed APK packages", 32, y);
    y += 54;
    auto installed = apk::listInstalled("/data/apps");
    if (installed.empty()) {
        ui.font(28)->draw(c, "No APK packages installed.", 32, y + 32, ui.theme.textSecondary);
        ui.font(23)->draw(c, "Use the APK Installer in the app drawer to inspect an APK.",
                          32, y + 70, ui.theme.textSecondary);
    } else {
        for (auto& p : installed) {
            Rect row(0, y, 720, 100);
            if (ui.pointer.down && row.contains(ui.pointer.x, ui.pointer.y))
                c.fillRect(row, ui.theme.rowPressed);
            drawAppIcon(c, "apk", Rect(28, y + 18, 64, 64));
            ui.font(30)->draw(c, p.label.empty() ? p.package : p.label, 110, y + 44,
                              ui.theme.textPrimary);
            ui.font(23)->draw(c, p.package + " · " + std::to_string(p.dexClasses) + " classes",
                              110, y + 80, ui.theme.textSecondary);
            c.fillRect(Rect(28, y + 99, 664, 1), ui.theme.divider);
            if (ui.tap(UI::id("settings.apps.apk.") + (int)(y), row)) {
                selectedApk_ = p.package;
                apkSelected_ = true;
                go(AppInfo);
            }
            y += 100;
        }
        Rect openInstaller(32, y + 18, 300, 88);
        if (ui.button(UI::id("settings.apps.installer"), openInstaller, "APK Installer",
                      UI::ButtonStyle::Primary))
            shell().openApkInstaller("");
    }
    ui.endScroll();
}

void SettingsApp::drawAppInfo(UI& ui) {
    Canvas& c = ui.c;
    auto& sys = shell().system();
    std::string title = selectedApk_.empty() ? "App info" : appTitleFor(selectedApk_);
    actionBar(ui, "App info", true);
    float y = 180;
    if (!apkSelected_) {
        drawAppIcon(c, selectedApk_, Rect(48, y - 16, 140, 140));
        ui.light(36)->draw(c, title, 220, y + 52, ui.theme.textPrimary);
        ui.font(26)->draw(c, "Built-in flowOS application", 220, y + 90, ui.theme.textSecondary);
        ui.font(26)->draw(c, "Version 1.0", 220, y + 126, ui.theme.textSecondary);
        y += 200;
        Rect open(32, y, 280, 92), stop(340, y, 280, 92);
        if (ui.button(UI::id("settings.appinfo.open"), open, "Open", UI::ButtonStyle::Primary))
            shell().launchApp(selectedApk_);
        if (ui.button(UI::id("settings.appinfo.stop"), stop, "Close app",
                      UI::ButtonStyle::Normal)) {
            shell().goHome();
            shell().toast("Application closed");
        }
        y += 120;
        ui.sectionHeader("Permissions", 32, y);
        y += 52;
        ui.font(26)->draw(c, "Built-in system access", 32, y + 30, ui.theme.textSecondary);
        ui.font(23)->draw(c, "This application is part of the flowOS system image.",
                          32, y + 68, ui.theme.textSecondary);
        y += 120;
        if (ui.button(UI::id("settings.appinfo.back"), Rect(32, y, 200, 70), "Done",
                      UI::ButtonStyle::Normal)) back();
    } else {
        auto list = apk::listInstalled("/data/apps");
        for (auto& p : list) {
            if (p.package != selectedApk_) continue;
            drawAppIcon(c, "apk", Rect(48, y - 16, 140, 140));
            ui.light(32)->draw(c, p.label.empty() ? p.package : p.label, 220, y + 52,
                               ui.theme.textPrimary);
            ui.font(24)->draw(c, p.package, 220, y + 88, ui.theme.textSecondary);
            ui.font(24)->draw(c, p.dexSummary, 48, y + 180, ui.theme.textSecondary);
            ui.drawWrapped(ui.font(23),
                           "Installed Android package. flowOS 1.0 parses and stores this APK; "
                           "the Android Activity/View runtime is not complete, so it is not "
                           "launched.", 48, y + 210, 624, ui.theme.textSecondary, 28);
            Rect un(48, y + 340, 280, 92);
            if (ui.button(UI::id("settings.appinfo.uninstall"), un, "Uninstall",
                          UI::ButtonStyle::Danger)) {
                apk::Package pkg = p;
                uninstall_ = {};
                uninstall_.pkg = pkg;
                uninstall_.step = 1;
                ui.clearFocus();
                ui.hideKeyboard();
            }
            break;
        }
    }
    (void)sys;
}

void SettingsApp::drawSecurity(UI& ui) {
    auto& sys = shell().system();
    actionBar(ui, "Security", true);
    float y = 160;
    std::string lock = sys.settings.get("screen_lock", "slide");
    if (row(ui, y, Icon::Lock, "Screen lock",
            lock == "none" ? "None" : "Swipe right to unlock", true)) {
        std::string current = lock;
        ui.showDialog("Screen lock", "Choose lock screen behavior", {
            {"Slide", [&sys] { sys.settings.set("screen_lock", "slide"); }, current == "slide", true},
            {"None", [&sys] { sys.settings.set("screen_lock", "none"); }, current == "none", true}
        }, true);
    }
    y += 100;
    if (row(ui, y, Icon::Person, "Owner info",
            sys.settings.get("owner_name", "flowOS User"), true)) {
        ownerEdit_ = false;
        go(OwnerInfo);
    }
    y += 100;
    toggleRow(ui, y, Icon::Download, "Unknown sources",
              "Allow APK installation from the file manager", "unknown_sources", true);
    y += 100;
    row(ui, y, Icon::Shield, "SIM card lock",
        "Unavailable · no physical SIM (simulated)", false);
    y += 100;
    toggleRow(ui, y, Icon::Info, "Make passwords visible",
              "Show characters briefly while typing", "show_passwords", false);
    y += 120;
    ui.font(22)->draw(ui.c, "PATTERN · PIN · PASSWORD are not implemented in flowOS 1.0.",
                      32, y, ui.theme.textSecondary);
}

void SettingsApp::drawOwnerInfo(UI& ui) {
    auto& sys = shell().system();
    if (!ownerEdit_) {
        editField_ = sys.settings.get("owner_name", "flowOS User");
        ownerEdit_ = true;
    }
    ui.actionBar(Rect(0, 48, 720, 96), "Owner info", true,
                 {{Icon::Check, "Save", [this, &sys] {
                     sys.settings.set("owner_name", trim(editField_).empty() ? "flowOS User" : trim(editField_));
                     ownerEdit_ = false;
                     back();
                 }, true}}, [this] { back(); });
    ui.sectionHeader("OWNER NAME", 32, 180);
    ui.textField(UI::id("settings.owner.name"), Rect(32, 230, 656, 70), editField_, "Owner name");
    ui.font(24)->draw(ui.c, "Shown on the lock screen and in the notification shade.",
                      32, 340, ui.theme.textSecondary);
}

void SettingsApp::drawLanguage(UI& ui) {
    auto& sys = shell().system();
    actionBar(ui, "Language & input", true);
    float y = 160;
    if (row(ui, y, Icon::Language, "Language", "English (United States)", true)) {
        shell().toast("Only English is bundled with flowOS 1.0");
    }
    y += 100;
    if (row(ui, y, Icon::Keypad, "Current keyboard", "flowOS Holo Keyboard", false)) {}
    y += 100;
    toggleRow(ui, y, Icon::Mic, "Spell checker", "Underline unrecognized words",
              "spell_checker", false);
    y += 100;
    toggleRow(ui, y, Icon::Volume, "Keyboard sounds", "Play a click for each key",
              "touch_sounds", false);
    y += 100;
    toggleRow(ui, y, Icon::Edit, "Auto-capitalization", "Capitalize sentence starts",
              "auto_caps", true);
    y += 130;
    ui.font(22)->draw(ui.c, "The flowOS Holo keyboard supports Latin text and symbols.",
                      32, y, ui.theme.textSecondary);
}

void SettingsApp::drawBackup(UI& ui) {
    auto& sys = shell().system();
    actionBar(ui, "Backup & reset", true);
    toggleRow(ui, 160, Icon::Backup, "Back up my data", "Local VM backup (simulated)",
              "backup_enabled", true);
    float y = 280;
    Rect backup(32, y, 320, 92);
    if (ui.button(UI::id("settings.backup.now"), backup, "Back up now", UI::ButtonStyle::Normal)) {
        std::string s;
        sys.store.mkdirs("backup");
        if (sys.store.read("system/settings.txt", s))
            sys.store.write("backup/settings.txt", s);
        sys.store.write("backup/backup_info.txt", "flowOS local backup\n" +
                          std::to_string((long long)(sys.epochMs() / 1000)) + "\n");
        shell().toast("Settings backed up to /data/backup");
    }
    y += 120;
    ui.sectionHeader("Personal data", 32, y);
    y += 52;
    Rect reset(32, y, 380, 92);
    if (ui.button(UI::id("settings.backup.factory"), reset, "Factory data reset",
                  UI::ButtonStyle::Danger)) {
        ui.confirm("Factory data reset", "Erase contacts, messages, call log, settings and "
                  "APK data? The VM will reboot.", "Reset", [this] {
                      shell().system().resetAllData();
                      shell().requestReboot();
                  });
    }
    ui.font(24)->draw(ui.c, "Contacts, SMS, call history and settings are stored in /data.",
                      32, y + 140, ui.theme.textSecondary);
    ui.font(24)->draw(ui.c, "Factory reset removes flowOS's simulated phone data.",
                      32, y + 178, ui.theme.textSecondary);
}

void SettingsApp::drawDateTime(UI& ui) {
    auto& sys = shell().system();
    actionBar(ui, "Date & time", true);
    toggleRow(ui, 160, Icon::Clock, "Automatic date & time", "Use the virtual machine clock",
              "auto_time", true);
    toggleRow(ui, 260, Icon::Clock, "Use 24-hour format",
              sys.settings.getBool("use_24h", false) ? "On" : "Off", "use_24h", false);
    float y = 400;
    ui.sectionHeader("Current time", 32, y);
    y += 60;
    ui.light(64)->draw(ui.c, ui.clockText(false), 32, y + 64, ui.theme.textPrimary);
    ui.font(26)->draw(ui.c, ui.dateText(), 36, y + 112, ui.theme.textSecondary);
    y += 164;
    ui.font(24)->draw(ui.c, "Timezone", 32, y + 34, ui.theme.textSecondary);
    char tz[8] = "UTC";
    time_t now = time(nullptr);
    struct tm tm {};
    localtime_r(&now, &tm);
    strftime(tz, sizeof(tz), "%Z", &tm);
    ui.font(24)->drawRightCenter(ui.c, tz, 688, Rect(0, y, 720, 44), ui.theme.textPrimary);
    ui.c.fillRect(Rect(32, y + 54, 656, 1), ui.theme.divider);
    y += 88;
    ui.font(22)->draw(ui.c, "flowOS uses the host VM's clock. Manual time setting is not supported.",
                      32, y, ui.theme.textSecondary);
}

void SettingsApp::drawSimulation(UI& ui) {
    auto& sys = shell().system();
    actionBar(ui, "Simulation", true);
    float y = 150;
    ui.sectionHeader("FlowOS telephony simulation · not a real carrier", 32, 160);
    y = 250;
    bool autoSmsPrev = sys.settings.getBool("sim_incoming_sms", false);
    toggleRow(ui, y, Icon::Message, "Automatic incoming SMS",
              "Receive a simulated message every few minutes", "sim_incoming_sms", false);
    if (sys.settings.getBool("sim_incoming_sms", false) != autoSmsPrev)
        sys.simulation.setAutoSms(!autoSmsPrev);
    y += 100;
    bool autoCallPrev = sys.settings.getBool("sim_incoming_calls", false);
    toggleRow(ui, y, Icon::Phone, "Automatic incoming calls",
              "Ring with a simulated call periodically", "sim_incoming_calls", false);
    if (sys.settings.getBool("sim_incoming_calls", false) != autoCallPrev)
        sys.simulation.setAutoCalls(!autoCallPrev);
    y += 100;
    toggleRow(ui, y, Icon::Signal, "Signal variation", "Vary simulated LTE signal strength",
              "sim_signal", true);
    y += 100;
    toggleRow(ui, y, Icon::Data, "Data counter traffic", "Increment simulated usage counters",
              "sim_usage", true);
    y += 120;
    ui.sectionHeader("Trigger events", 32, y);
    y += 54;
    Rect sms(32, y, 330, 80), call(360, y, 330, 80);
    if (ui.button(UI::id("settings.sim.sms"), sms, "Incoming SMS (5s)", UI::ButtonStyle::Normal)) {
        sys.simulation.triggerSmsIn(5000);
        shell().toast("Simulated SMS scheduled");
    }
    if (ui.button(UI::id("settings.sim.call"), call, "Incoming call (5s)", UI::ButtonStyle::Normal)) {
        sys.simulation.triggerCallIn(5000);
        shell().toast("Simulated call scheduled");
    }
    y += 110;
    Rect loss(32, y, 330, 80), restore(360, y, 330, 80);
    if (ui.button(UI::id("settings.sim.loss"), loss, "Drop signal", UI::ButtonStyle::Danger)) {
        sys.network.simulateLoss(true);
        shell().toast("Simulated LTE signal lost");
    }
    if (ui.button(UI::id("settings.sim.restore"), restore, "Restore signal",
                  UI::ButtonStyle::Normal)) {
        sys.network.simulateLoss(false);
        sys.network.simulateSignal(4);
        shell().toast("Simulated LTE restored");
    }
    y += 120;
    if (row(ui, y, Icon::Phone, "Test phone numbers",
            sys.settings.get("sim_call_number", "(555) 010-4477") + " · " +
            sys.settings.get("sim_sms_number", "(555) 010-5520"), true)) {
        simNumbersLoaded_ = false;
        go(SimNumbers);
    }
    y += 120;
    ui.font(18)->draw(ui.c, "Calls, SMS and LTE are simulated inside flowOS. The VM's QEMU "
                      "network remains separate.", 32, y, ui.theme.textSecondary);
}

void SettingsApp::drawSimNumbers(UI& ui) {
    auto& sys = shell().system();
    if (!simNumbersLoaded_) {
        simCallNumber_ = sys.settings.get("sim_call_number", "(555) 010-4477");
        simSmsNumber_ = sys.settings.get("sim_sms_number", "(555) 010-5520");
        simNumbersLoaded_ = true;
    }
    ui.actionBar(Rect(0, 48, 720, 96), "Test numbers", true,
                 {{Icon::Check, "Save", [this, &sys] {
                     if (normalizeNumber(simCallNumber_).empty() ||
                         normalizeNumber(simSmsNumber_).empty()) {
                         shell().toast("Enter valid test phone numbers");
                         return;
                     }
                     sys.settings.set("sim_call_number", prettyNumber(simCallNumber_));
                     sys.settings.set("sim_sms_number", prettyNumber(simSmsNumber_));
                     sys.telephony.setNextIncomingNumber(prettyNumber(simCallNumber_));
                     simNumbersLoaded_ = false;
                     shell().toast("Test numbers saved");
                     back();
                 }, true}}, [this] { back(); });
    ui.sectionHeader("INCOMING CALL NUMBER", 32, 170);
    ui.textField(UI::id("settings.sim.callnum"), Rect(32, 210, 656, 64), simCallNumber_,
                 "Phone number", InputType::Phone);
    ui.sectionHeader("INCOMING SMS NUMBER", 32, 320);
    ui.textField(UI::id("settings.sim.smsnum"), Rect(32, 360, 656, 64), simSmsNumber_,
                 "Phone number", InputType::Phone);
    ui.font(23)->draw(ui.c, "Incoming events use these numbers. Add matching contacts in People "
                      "to see names.", 32, 476, ui.theme.textSecondary);
    ui.font(22)->draw(ui.c, "All numbers are fictional and no real telephony occurs.",
                      32, 516, ui.theme.textSecondary);
}

void SettingsApp::drawAbout(UI& ui) {
    auto& sys = shell().system();
    actionBar(ui, "About phone", true);
    drawFlowLogo(ui.c, Rect(310, 165, 100, 100), Color::hex(0xf4fbff), ui.theme.accent, true);
    ui.light(34)->drawCenter(ui.c, "flowOS", Rect(0, 275, 720, 46), ui.theme.textPrimary);
    ui.font(20)->drawCenter(ui.c, "Version 1.0 · Holo", Rect(0, 318, 720, 30), ui.theme.accent);
    ui.font(18)->drawCenter(ui.c, "Independent operating system · Android 4.0 inspired",
                            Rect(0, 348, 720, 28), ui.theme.textSecondary);
    float y = 400;
    auto line = [&](const std::string& a, const std::string& b) {
        ui.font(21)->draw(ui.c, a, 32, y + 30, ui.theme.textSecondary);
        ui.font(21)->drawRightCenter(ui.c, b, 688, Rect(0, y, 720, 40), ui.theme.textPrimary);
        ui.c.fillRect(Rect(32, y + 46, 656, 1), ui.theme.divider);
        y += 58;
    };
    struct utsname un {};
    uname(&un);
    line("Model", "Galaxy Nexus (virtual reference)");
    line("flowOS version", "1.0 (Holo)");
    line("Android compatibility", "4.0.4 · partial APK layer");
    line("Kernel", un.release);
    line("Build number", "flowOS-1.0-x86_64");
    line("Baseband", "flowLTE-SIM");
    line("SIM state", "Simulated");
    line("Operator", sys.network.state().operatorName);
    line("Network", sys.network.carrierBanner());
    line("Battery", std::to_string(sys.battery.state.level) + "%");
    y += 12;
    ui.sectionHeader("SIMULATION NOTICE", 32, y);
    y += 50;
    ui.drawWrapped(ui.font(20),
                   "flowOS is an independent operating system. Calls, SMS and LTE connectivity "
                   "in this build are simulated in software. No SIM card, modem, subscription or "
                   "carrier is present. QEMU networking is separate from the simulated cellular UI. "
                   "Android application compatibility is partial and only tested packages are listed.",
                   32, y, 656, ui.theme.textSecondary, 32);
}

void SettingsApp::drawPower(UI& ui) {
    auto& sys = shell().system();
    actionBar(ui, "Power", true);
    ui.font(24)->drawCenter(ui.c, "Hold the Home button to open the power menu",
                            Rect(0, 158, 720, 34), ui.theme.textSecondary);
    float y = 230;
    Rect off(32, y, 656, 88), reboot(32, y + 110, 656, 88), lock(32, y + 220, 656, 88);
    if (ui.button(UI::id("settings.power.off"), off, "Power off", UI::ButtonStyle::Danger))
        shell().requestPowerOff();
    if (ui.button(UI::id("settings.power.reboot"), reboot, "Reboot", UI::ButtonStyle::Normal))
        shell().requestReboot();
    if (ui.button(UI::id("settings.power.lock"), lock, "Lock screen", UI::ButtonStyle::Normal)) {
        shell().lock();
        shell().goHome();
    }
    y += 350;
    ui.sectionHeader("SIMULATED CELLULAR", 32, y);
    y += 54;
    ui.font(30)->draw(ui.c, "Airplane mode", 32, y + 34, ui.theme.textPrimary);
    bool air = sys.network.state().airplane;
    if (ui.switchControl(UI::id("settings.power.airplane"), Rect(500, y + 6, 192, 58), air))
        sys.network.setAirplane(air);
    y += 80;
    ui.font(22)->draw(ui.c, "Power actions shut down or reboot the QEMU virtual machine.",
                      32, y + 24, ui.theme.textSecondary);
}

}  // namespace flowos
