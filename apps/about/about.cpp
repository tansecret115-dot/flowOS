#include "apps.h"

#include <sys/utsname.h>

#include <algorithm>

#include "shell.h"
#include "ui.h"

using namespace holo;

namespace flowos {

void AboutApp::draw(UI& ui) {
    Canvas& c = ui.c;
    auto& sys = shell().system();
    c.clear(ui.theme.window);
    ui.actionBar(Rect(0, 48, 720, 96), "About flowOS", false, {});
    float y = 180;
    holo::Image logo;
    if (holo::loadImage(shell().assetPath("icons/flowos-logo-512.png"), logo)) {
        c.blitScaled(logo.pixels.data(), logo.width, logo.height, Rect(300, y, 120, 120));
    } else {
        drawFlowLogo(c, Rect(300, y, 120, 120), Color::hex(0xf4fbff), ui.theme.accent, true);
    }
    ui.light(46)->drawCenter(c, "flowOS", Rect(0, y + 136, 720, 60), ui.theme.textPrimary);
    ui.font(20)->drawCenter(c, "1.0 · Holo System", Rect(0, y + 190, 720, 30), ui.theme.accent);
    ui.font(18)->drawCenter(c, "An independent Android 4.0-inspired operating system",
                            Rect(0, y + 224, 720, 28), ui.theme.textSecondary);
    y += 292;

    ui.drawWrapped(ui.font(23),
                   "flowOS recreates the Ice Cream Sandwich era through an original Holo "
                   "design system, a custom compositor and Galaxy Nexus proportions. "
                   "It is not Android and does not run on a physical phone.",
                   48, y, 624, ui.theme.textPrimary, 34);
    y += 112;

    struct utsname un {};
    uname(&un);
    auto line = [&](const std::string& a, const std::string& b) {
        ui.font(20)->draw(c, a, 48, y + 27, ui.theme.textSecondary);
        ui.font(20)->drawRightCenter(c, b, 672, Rect(0, y, 720, 36), ui.theme.textPrimary);
        c.fillRect(Rect(48, y + 42, 624, 1), ui.theme.divider);
        y += 52;
    };
    line("Build", "flowOS-1.0-x86_64");
    line("Kernel", un.release);
    line("Design reference", "Android 4.0.4 · Galaxy Nexus");
    line("Cellular", "Simulated LTE · no modem");
    line("Android APK layer", "Partial · parser/installer");

    y += 16;
    ui.drawWrapped(ui.font(19),
                   "All calls, SMS, signal strength, LTE registration and carrier data are "
                   "software simulations. QEMU networking is separate. Original code and assets; "
                   "Roboto under Apache 2.0; stb public domain; miniz MIT.",
                   48, y, 624, ui.theme.textSecondary, 28);
    y += 150;
    Rect settingsBtn(48, y, 280, 76), closeBtn(368, y, 280, 76);
    if (ui.button(UI::id("about.settings"), settingsBtn, "Settings", UI::ButtonStyle::Normal))
        shell().openSettings("");
    if (ui.button(UI::id("about.back"), closeBtn, "Close", UI::ButtonStyle::Primary))
        shell().goHome();
    c.fillRect(Rect(0, 1170, 720, 2), ui.theme.accent.withAlpha(140));
}

}  // namespace flowos
