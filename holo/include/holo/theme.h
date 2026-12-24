#pragma once
#include "holo/types.h"

namespace holo {

enum class ThemeId { HoloDark, HoloLight };

struct Theme {
    ThemeId id = ThemeId::HoloDark;
    bool dark = true;
    // AOSP Theme.Holo.Light.DarkActionBar (used by Messaging/Contacts): light
    // windows, dialogs and menus with a dark action bar.
    bool darkActionBar = false;
    Color window;        // app content background
    Color windowElevated;// menus, panels
    Color actionBar;
    Color actionBarText;
    Color actionBarTextSecondary;
    Color actionBarTop;
    Color actionBarBottom;
    Color actionBarBorder;
    Color statusBar;
    Color navigationBar;
    Color textPrimary;
    Color textSecondary;
    Color textDisabled;
    Color textInverse;
    Color divider;
    Color accent;
    Color accentDark;
    Color accentPressed;
    Color rowPressed;
    Color rowSelected;
    Color listBackground;
    Color dialogBackground;
    Color dialogBorder;
    Color buttonTop;
    Color buttonBottom;
    Color buttonBorder;
    Color buttonPressedTop;
    Color buttonPressedBottom;
    Color buttonPressedBorder;
    Color buttonText;
    Color buttonDisabled;
    Color inputLine;
    Color inputLineFocused;
    Color inputHint;
    Color toastBackground;
    Color shadeBackground;
    Color white = Color::hex(0xffffff);
    Color black = Color::hex(0x000000);

    static Theme holoDark();
    static Theme holoLight();
    static Theme holoLightDarkActionBar();
    static Theme get(ThemeId id) { return id == ThemeId::HoloLight ? holoLight() : holoDark(); }
};

struct Metrics {
    static constexpr float statusBar = 48;
    static constexpr float actionBar = 96;
    static constexpr float navBar = 96;
    static constexpr float tabBar = 72;
    static constexpr float listItem = 96;
    static constexpr float listItemTwoLine = 120;
    static constexpr float divider = 2;
    static constexpr float gutter = 32;
    static constexpr float dialogRadius = 4;
    static constexpr float buttonHeight = 84;
};

}  // namespace holo
