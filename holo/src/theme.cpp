#include "holo/theme.h"

namespace holo {

Theme Theme::holoDark() {
    Theme t;
    t.id = ThemeId::HoloDark;
    t.dark = true;
    t.window = Color::hex(0x000000);
    t.windowElevated = Color::hex(0x1a1a1a);
    t.actionBar = Color::hex(0x1a1a1a);
    t.actionBarText = Color::hex(0xf2f2f2);
    t.actionBarTextSecondary = Color::hex(0xa8a8a8);
    t.actionBarTop = Color::hex(0x212121);
    t.actionBarBottom = Color::hex(0x161616);
    t.actionBarBorder = Color::hex(0x33b5e5);
    t.statusBar = Color::hex(0x000000);
    t.navigationBar = Color::hex(0x000000);
    t.textPrimary = Color::hex(0xffffff);
    t.textSecondary = Color::hex(0xb0b0b0);
    t.textDisabled = Color::hex(0x666666);
    t.textInverse = Color::hex(0x111111);
    t.divider = Color::hex(0x333333);
    t.accent = Color::hex(0x33b5e5);
    t.accentDark = Color::hex(0x0099cc);
    t.accentPressed = Color::hex(0x1f8fb8);
    t.rowPressed = Color::hex(0x2a2a2a);
    t.rowSelected = Color::hex(0x33b5e5, 46);
    t.listBackground = Color::hex(0x000000);
    t.dialogBackground = Color::hex(0x1c1c1c);
    t.dialogBorder = Color::hex(0x4a4a4a);
    t.buttonTop = Color::hex(0x444444);
    t.buttonBottom = Color::hex(0x282828);
    t.buttonBorder = Color::hex(0x5a5a5a);
    t.buttonText = Color::hex(0xffffff);
    t.buttonDisabled = Color::hex(0x2a2a2a);
    t.inputLine = Color::hex(0x4d4d4d);
    t.inputLineFocused = Color::hex(0x33b5e5);
    t.inputHint = Color::hex(0x777777);
    t.toastBackground = Color::hex(0x232323, 240);
    t.shadeBackground = Color::hex(0x111111, 252);
    return t;
}

Theme Theme::holoLight() {
    Theme t;
    t.id = ThemeId::HoloLight;
    t.dark = false;
    t.window = Color::hex(0xf2f2f2);
    t.windowElevated = Color::hex(0xffffff);
    t.actionBar = Color::hex(0x1a1a1a);
    t.actionBarText = Color::hex(0xf2f2f2);
    t.actionBarTextSecondary = Color::hex(0xa8a8a8);
    t.actionBarTop = Color::hex(0x212121);
    t.actionBarBottom = Color::hex(0x161616);
    t.actionBarBorder = Color::hex(0x33b5e5);
    t.statusBar = Color::hex(0x000000);
    t.navigationBar = Color::hex(0x000000);
    t.textPrimary = Color::hex(0x111111);
    t.textSecondary = Color::hex(0x666666);
    t.textDisabled = Color::hex(0xaaaaaa);
    t.textInverse = Color::hex(0xffffff);
    t.divider = Color::hex(0xd4d4d4);
    t.accent = Color::hex(0x0099cc);
    t.accentDark = Color::hex(0x007aa3);
    t.accentPressed = Color::hex(0x33b5e5);
    t.rowPressed = Color::hex(0xdcdcdc);
    t.rowSelected = Color::hex(0x33b5e5, 46);
    t.listBackground = Color::hex(0xf7f7f7);
    t.dialogBackground = Color::hex(0xffffff);
    t.dialogBorder = Color::hex(0xbbbbbb);
    t.buttonTop = Color::hex(0xfefefe);
    t.buttonBottom = Color::hex(0xd8d8d8);
    t.buttonBorder = Color::hex(0x9a9a9a);
    t.buttonText = Color::hex(0x222222);
    t.buttonDisabled = Color::hex(0xe4e4e4);
    t.inputLine = Color::hex(0xbbbbbb);
    t.inputLineFocused = Color::hex(0x0099cc);
    t.inputHint = Color::hex(0x999999);
    t.toastBackground = Color::hex(0x232323, 240);
    t.shadeBackground = Color::hex(0x111111, 252);
    return t;
}

}  // namespace holo
