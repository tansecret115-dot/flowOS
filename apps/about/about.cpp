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
    float y = 160;
    holo::Image logo;
    if (holo::loadImage(shell().assetPath("icons/flowos-logo-512.png"), logo)) {
        c.blitScaled(logo.pixels.data(), logo.width, logo.height, Rect(300, y, 120, 120));
    } else {
        drawFlowLogo(c, Rect(300, y, 120, 120), Color::hex(0xf4fbff), ui.theme.accent, true);
    }
    ui.light(48)->drawCenter(c, "flowOS", Rect(0, y + 126, 720, 60), ui.theme.textPrimary);
    ui.font(24)->drawCenter(c, "1.0 · Holo System", Rect(0, y + 184, 720, 34), ui.theme.accent);
    ui.font(22)->drawCenter(c, "An independent Android 4.0-inspired operating system",
                            Rect(0, y + 218, 720, 32), ui.theme.textSecondary);
    y += 274;

    y = ui.drawWrapped(ui.font(26),
                       "flowOS recreates the Ice Cream Sandwich era through an original Holo "
                       "design system, a custom compositor and Galaxy Nexus proportions. "
                       "It is not Android and does not run on a physical phone.",
                       48, y, 624, ui.theme.textPrimary, 36) + 12;

    struct utsname un {};
    uname(&un);
    auto line = [&](const std::string& a, const std::string& b) {
        ui.font(26)->draw(c, a, 48, y + 30, ui.theme.textSecondary);
        ui.font(26)->drawRightCenter(c, b, 672, Rect(0, y, 720, 40), ui.theme.textPrimary);
        c.fillRect(Rect(48, y + 46, 624, 1), ui.theme.divider);
        y += 58;
    };
    line("Build", "flowOS-1.0-x86_64");
    line("Kernel", un.release);
    line("Design reference", "Android 4.0.4 · Galaxy Nexus");
    line("Cellular", "Simulated LTE · no modem");
    line("Android APK layer", "Partial · parser/installer");

    y += 8;
    y = ui.drawWrapped(ui.font(22),
                       "All calls, SMS, signal strength, LTE registration and carrier data are "
                       "software simulations. QEMU networking is separate. flowOS code is original; "
                       "Roboto and bundled AOSP 4.0.4 drawables are Apache 2.0; stb public domain; "
                       "miniz MIT.",
                       48, y, 624, ui.theme.textSecondary, 30);
    y += 24;
    Rect settingsBtn(48, y, 300, 84), closeBtn(372, y, 300, 84);
    if (ui.button(UI::id("about.settings"), settingsBtn, "Settings", UI::ButtonStyle::Normal))
        shell().openSettings("");
    if (ui.button(UI::id("about.back"), closeBtn, "Close", UI::ButtonStyle::Primary))
        shell().goHome();
    c.fillRect(Rect(0, 1170, 720, 2), ui.theme.accent.withAlpha(140));
}

}  // namespace flowos
