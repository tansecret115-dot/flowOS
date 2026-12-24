#include "holo/theme.h"

// Colors and metrics are aligned with AOSP Android 4.0.4 (ICS) Holo
// resources: core/res/res/values/colors.xml, themes.xml, styles.xml and the
// drawable-xhdpi Holo 9-patch assets.

namespace holo {

Theme Theme::holoDark() {
    Theme t;
    t.id = ThemeId::HoloDark;
    t.dark = true;
    t.window = Color::hex(0x000000);
    t.windowElevated = Color::hex(0x303030);       // menu_dropdown_panel_holo_dark
    t.actionBar = Color::hex(0x222222);            // ab_solid_dark_holo
    t.actionBarText = Color::hex(0xf3f3f3);        // primary_text_holo_dark
    t.actionBarTextSecondary = Color::hex(0xbebebe);
    t.actionBarTop = Color::hex(0x222222);
    t.actionBarBottom = Color::hex(0x222222);
    t.actionBarBorder = Color::hex(0x33b5e5);      // holo_blue_light
    t.statusBar = Color::hex(0x000000);
    t.navigationBar = Color::hex(0x000000);
    t.textPrimary = Color::hex(0xf3f3f3);          // bright_foreground_holo_dark
    t.textSecondary = Color::hex(0xbebebe);        // dim_foreground_holo_dark
    t.textDisabled = Color::hex(0x4c4c4c);         // bright_foreground_disabled_holo_dark
    t.textInverse = Color::hex(0x000000);
    t.divider = Color(255, 255, 255, 38);          // list_divider_holo_dark
    t.accent = Color::hex(0x33b5e5);               // holo_blue_light
    t.accentDark = Color::hex(0x0099cc);           // holo_blue_dark
    t.accentPressed = Color::hex(0x0099cc);
    t.rowPressed = Color(0x33, 0xb5, 0xe5, 153);   // list_pressed_holo_dark
    t.rowSelected = Color(0x00, 0x99, 0xcc, 102);  // list_selected_holo_dark
    t.listBackground = Color::hex(0x000000);
    t.dialogBackground = Color::hex(0x282828);     // dialog_full_holo_dark
    t.dialogBorder = Color::hex(0x141414);
    t.buttonTop = Color::hex(0x3d3d3d);            // composited btn_default_holo_dark
    t.buttonBottom = Color::hex(0x363636);
    t.buttonBorder = Color::hex(0x5a5a5a);
    t.buttonPressedTop = Color::hex(0x61b6d7);     // btn_default_pressed_holo_dark
    t.buttonPressedBottom = Color::hex(0x2582a5);
    t.buttonPressedBorder = Color::hex(0x33b5e5);
    t.buttonText = Color::hex(0xf3f3f3);           // primary_text_holo_dark
    t.buttonDisabled = Color::hex(0x2a2a2a);
    t.inputLine = Color(255, 255, 255, 77);        // textfield_default_holo_dark
    t.inputLineFocused = Color::hex(0x0099cc);     // textfield_activated_holo_dark
    t.inputHint = Color::hex(0x808080);            // hint_foreground_holo_dark
    t.toastBackground = Color::hex(0x1f1f1f, 245);
    t.shadeBackground = Color::hex(0x111111, 252);
    return t;
}

Theme Theme::holoLight() {
    Theme t;
    t.id = ThemeId::HoloLight;
    t.dark = false;
    t.window = Color::hex(0xf3f3f3);               // background_holo_light
    t.windowElevated = Color::hex(0xffffff);
    t.actionBar = Color::hex(0xdddddd);            // ab_solid_light_holo
    t.actionBarText = Color::hex(0x000000);        // primary_text_holo_light
    t.actionBarTextSecondary = Color::hex(0x323232);
    t.actionBarTop = Color::hex(0xe0e0e0);         // ab_solid_light_holo top row
    t.actionBarBottom = Color::hex(0xd2d2d2);      // ab_solid_light_holo bottom rows
    t.actionBarBorder = Color::hex(0xd2d2d2);
    t.statusBar = Color::hex(0x000000);
    t.navigationBar = Color::hex(0x000000);
    t.textPrimary = Color::hex(0x000000);          // primary_text_holo_light
    t.textSecondary = Color::hex(0x323232);        // dim_foreground_holo_light
    t.textDisabled = Color::hex(0xb2b2b2);         // bright_foreground_disabled_holo_light
    t.textInverse = Color::hex(0xf3f3f3);
    t.divider = Color(0, 0, 0, 38);                // list_divider_holo_light
    t.accent = Color::hex(0x33b5e5);               // holo_blue_light (Settings title_color)
    t.accentDark = Color::hex(0x0099cc);           // holo_blue_dark
    t.accentPressed = Color::hex(0x0099cc);
    t.rowPressed = Color(0x33, 0xb5, 0xe5, 153);   // list_pressed_holo_light
    t.rowSelected = Color(0x00, 0x99, 0xcc, 102);  // list_selected_holo_light
    t.listBackground = Color::hex(0xf3f3f3);
    t.dialogBackground = Color::hex(0xf5f5f5);     // dialog_full_holo_light
    t.dialogBorder = Color::hex(0xb0b0b0);
    t.buttonTop = Color::hex(0xdedede);            // composited btn_default_holo_light
    t.buttonBottom = Color::hex(0xb8b8b8);
    t.buttonBorder = Color::hex(0x848484);
    t.buttonPressedTop = Color::hex(0x78cdee);     // btn_default_pressed_holo_light
    t.buttonPressedBottom = Color::hex(0x3d9abd);
    t.buttonPressedBorder = Color::hex(0x33b5e5);
    t.buttonText = Color::hex(0x000000);           // primary_text_holo_light
    t.buttonDisabled = Color::hex(0xe4e4e4);
    t.inputLine = Color(0, 0, 0, 77);              // textfield_default_holo_light
    t.inputLineFocused = Color::hex(0x0099cc);     // textfield_activated_holo_light
    t.inputHint = Color::hex(0x808080);
    t.toastBackground = Color::hex(0x1f1f1f, 245);
    t.shadeBackground = Color::hex(0x111111, 252);
    return t;
}

Theme Theme::holoLightDarkActionBar() {
    // AOSP Theme.Holo.Light.DarkActionBar: Holo Light windows/dialogs/menus
    // with the dark ab_solid_dark_holo action bar and inverse action items.
    Theme t = holoLight();
    t.darkActionBar = true;
    t.actionBar = Color::hex(0x222222);
    t.actionBarText = Color::hex(0xf3f3f3);
    t.actionBarTextSecondary = Color::hex(0xbebebe);
    t.actionBarTop = Color::hex(0x222222);
    t.actionBarBottom = Color::hex(0x222222);
    t.actionBarBorder = Color::hex(0x33b5e5);
    return t;
}

}  // namespace holo
