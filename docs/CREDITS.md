# Credits and licensing

## flowOS original work

- Custom compositor, Holo design system, software renderer, launcher, system UI,
  applications and service code.
- Original flowOS cloud/flow logo, flowOS app tile/launcher icons for custom
  apps (File Manager, APK Installer, About flowOS), wallpapers and bundled
  abstract gallery art (`assets/`).
- Galaxy Nexus is used as a design reference for screen proportions and
  interaction conventions.

## Bundled AOSP Android 4.0.4 artwork

Selected unmodified drawables from AOSP `android-4.0.4_r2.1` are bundled under
`assets/icons/` to match real Android 4.0 ICS/Holo:

- Launcher icons: Phone, People, Messaging, Browser, Calculator, Clock,
  Gallery, Music, Settings, Camera (`packages/apps/*`).
- SystemUI/status icons: signal wedges (`stat_sys_signal_*`), battery frames
  (`stat_sys_battery_*`), airplane/null signal, notification icons, quick-settings
  and clear-all icons (`frameworks/base/packages/SystemUI`, `frameworks/base`).
- Action-bar icons: back/up indicator, overflow, search, add, delete, edit,
  refresh, history, info, call, close and media transport controls
  (`frameworks/base/core/res`).
- Settings preference glyphs (`packages/apps/Settings/res/drawable-xhdpi`).
- Lock-screen and incoming-call drawables: handle normal/pressed, unlock/camera
  normal and activated targets, plus answer/decline/respond-via-SMS targets
  (`core/res/res/drawable-xhdpi/ic_lockscreen_*.png`).
- Launcher Quick Search Bar search/voice icons (`packages/apps/Launcher2`).
- Android 4.0.4 Mms artwork: message bubbles/divots, default contact picture,
  attach-dialog icons, compose/attachment/call/trash action icons, send icon,
  delivery/details/error indicators (`packages/apps/Mms/res/drawable-xhdpi`).
- Android 4.0.4 Phone/Contacts dialer artwork: 180×125 cyan/white keypad
  digits with letters and underlines, action-bar tab icons, call/search/
  delete/overflow/end icons, in-call mute/dialpad/speaker/hold/add-call icons,
  call-log type icons, default dark/light contact pictures, `picture_unknown`
  and `ic_in_call_touch_handle_normal` (`packages/apps/Contacts`,
  `packages/apps/Phone`).
- Android 4.0.4 Calculator artwork: light/dark keyboard-key 9-patch drawables
  and overflow icon (`packages/apps/Calculator/res/drawable-xhdpi`).
- Android 4.0.4 DeskClock artwork: `alarm_alert_fullscreen_bg` 9-patch,
  `ic_lock_idle_alarm`, `ic_menu_add`, `ic_menu_desk_clock`, `ic_menu_alarms`
  (`packages/apps/DeskClock/res/drawable-xhdpi`) and the framework
  `numberpicker_selection_divider` 9-patch plus
  `numberpicker_{up,down}_{normal,pressed}_holo_dark` chevron buttons
  (`frameworks/base/core/res/res/drawable-xhdpi`).
- Android 4.0.4 PackageInstaller result artwork: `ic_success` and `ic_fail`
  for `ic_result_status`
  (`packages/apps/PackageInstaller/res/drawable-xhdpi`).
- Android 4.0.4 generic boot animation shine texture:
  `android-logo-shine.png` (`frameworks/base/core/res/assets/images`), used
  with the original `BootAnimation::android()` shine offset formula over
  black. `assets/boot/flowos-logo-mask.png` is an original flowOS wordmark
  mask rendered with the bundled Roboto Medium font using the same
  semi-transparent cyan mask technique.
- Android 4.0.4 Gallery artwork: `frame_gallery_preview_album` (+ mask),
  `ic_gallery_empty2`, prev/next camera arrows, view-details/globe/multiselect
  menu icons (`packages/apps/Gallery/res/drawable-hdpi`).
- Android 4.0.4 Music artwork: `album_border_large`, unknown album art,
  `music_bottom_playback_bg`, buttonbar active/inactive/pressed, playback
  seek handle/progress background, playing indicators, `ic_mp_*` playback and
  tab button icons, `ic_tab_*` selected/unselected tab icons
  (`packages/apps/Music/res/drawable-hdpi`).

These AOSP drawables are **Copyright Google / The Android Open Source Project,
licensed under Apache License 2.0**. See `assets/icons/README-AOSP.txt` and
`assets/licenses/Apache-2.0.txt`. flowOS remains an independent reimplementation
and is not affiliated with or endorsed by Google or Samsung.

## Third-party software

- **Roboto** — Copyright Google, Apache License 2.0.
  Local copy: `assets/fonts/`, license: `assets/licenses/Roboto-LICENSE.txt`.
- **stb_image.h / stb_truetype.h** — public domain, Sean Barrett / RAD Game
  Tools. Local copies under `third_party/`.
- **miniz** — public domain / MIT-style, Rich Geldreich and contributors.
  Local copies under `third_party/miniz/`; see its `LICENSE`.
- **BusyBox** — GPLv2. Only used as the initramfs userland utility in the VM,
  not linked into flowOS application code.
- **Linux kernel** — GPLv2. The boot kernel is copied from the host development
  system; source availability follows the host distribution.
- **GRUB** — GPLv3. Used to create the BIOS El Torito boot image and the
  installable disk `boot.img`/`disk-core.img` boot images.

## Test fixture

`tests/apks/F-Droid-2.0.3.apk` is a real F-Droid client package used only to
validate flowOS's ZIP/AXML/DEX parser and installer. F-Droid is GPLv3. It is not
included in the flowOS ISO or default data disk; a copy is installed only in the
optional demo snapshot.

## Design-language note

Holo, Android, Ice Cream Sandwich and Galaxy Nexus are the names of reference
designs and products from Google/Samsung. flowOS is an independent reimplementation
and is not affiliated with or endorsed by Google or Samsung.
