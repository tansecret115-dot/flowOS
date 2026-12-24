# Holo / Android 4.0 screen verification matrix

Validation date: 2026-12-24. Build: final Holo fidelity audit (`build/flowd`,
`build/initramfs.img.gz`, `dist/flowOS-1.0-x86_64.iso`).

Captures are direct QEMU framebuffer dumps. Full-resolution examples live in
`docs/screenshots/`; labelled contact sheets of every capture are in
`docs/screenshots/verify/`:

| Sheet | Contents |
|---|---|
| `720p-dark-system.png` | Lock screen (initial, camera target, unlock target), home, widgets page, app drawer, search, shade, power menu, theme dialog, recents |
| `720p-dark-settings-1.png` | Settings main, Wi-Fi, Wired, Mobile, dropdown, Operators, APN, Carrier, Data usage, Sound, Display, Wallpaper, Storage, Battery, Apps, App info |
| `720p-dark-settings-2.png` | Security, Screen-lock dialog, Owner info, Language, Backup, Date & time, Simulation, Test numbers, Power, About phone |
| `720p-dark-apps-1.png` | People list/detail/edit/search, Browser + menu, File Manager browse/context/folder, APK Installer, About flowOS, Calculator main/result/history, Clock alarm editor, Gallery albums |
| `720p-dark-apps-2.png` | Clock alarms/clock/stopwatch/timer, Gallery grid/viewer, Music library/player, Phone keypad/dialed/call log/contacts, Messaging list/new/thread |
| `720p-system-themes.png` | Light lock/home/power/shade/recents/theme dialog/display/security dialog/delete dialog, Messaging keyboard, active and incoming calls, simulated LTE-loss shade |
| `720p-light-settings-1.png` | Light Settings main + all top-level Settings pages (Wi-Fi through App info) |
| `720p-light-settings-2.png` | Light Settings secondary pages (Security through About phone) |
| `720p-light-apps.png` | Light People, Browser, File Manager (browse/menu/properties), APK Installer, About flowOS |
| `720p-light-forced-dark.png` | Phone, Messaging, Calculator, Clock, Gallery and Music retaining Holo Dark while Holo Light is active |
| `480p-dark-1.png`, `480p-dark-2.png` | 480×854 lock, home, overlays, Settings, and every app root (dark) |
| `480p-light.png` | 480×854 light Display/theme dialog/Settings/Wi-Fi/Wired/Mobile/People/Browser/File Manager/APK/About/power menu/Messaging keyboard |

## Screen checklist

Legend: ✓ = captured on the final build; `HD` = intentionally Holo Dark;
`same` = system surface unaffected by app theme; `—` = not separately captured
because the logical layout is identical at 2/3 scale (all such screens are
captured at 720p dark and light).

| Screen | 720p Dark | 720p Light | 480p |
|---|---|---|---|
| Lock screen (initial) | ✓ | ✓ | ✓ dark |
| Lock screen camera target active | ✓ | same | — |
| Lock screen unlock target active | ✓ | same | — |
| Home page 1 (widgets) | ✓ | same | — |
| Home page 0 | ✓ | ✓ | ✓ dark |
| App drawer (Apps) | ✓ | same | ✓ dark |
| App drawer (Widgets) | ✓ | same | — |
| Launcher search | ✓ | same | — |
| Notification shade | ✓ | ✓ | ✓ dark |
| Simulated LTE loss shade | ✓ | same | — |
| Recents | ✓ | ✓ | ✓ dark |
| Power menu (device options) | ✓ | ✓ | ✓ dark + light |
| Holo theme dialog | ✓ | ✓ | ✓ dark + light |
| Soft keyboard (Messaging thread) | ✓ | HD | ✓ light |
| Active call screen | ✓ | HD | — |
| Incoming call screen | ✓ | HD | — |
| Settings main | ✓ | ✓ | ✓ dark + light |
| Settings → Wi-Fi | ✓ | ✓ | ✓ dark + light |
| Settings → Wired network | ✓ | ✓ | ✓ dark + light |
| Settings → Mobile network | ✓ | ✓ | ✓ dark + light |
| Settings → Mobile preferred-network dropdown | ✓ | ✓ | ✓ light |
| Settings → Network operators | ✓ | ✓ | — |
| Settings → Access Point Names | ✓ | ✓ | — |
| Settings → Carrier name | ✓ | ✓ | — |
| Settings → Data usage | ✓ | ✓ | — |
| Settings → Sound | ✓ | ✓ | — |
| Settings → Display | ✓ | ✓ | ✓ dark + light |
| Settings → Wallpaper picker | ✓ | ✓ | — |
| Settings → Storage | ✓ | ✓ | — |
| Settings → Battery | ✓ | ✓ | — |
| Settings → Apps | ✓ | ✓ | — |
| Settings → App info | ✓ | ✓ | — |
| Settings → Security | ✓ | ✓ | — |
| Settings → Screen-lock dialog | ✓ | ✓ | — |
| Settings → Owner info | ✓ | ✓ | — |
| Settings → Language & input | ✓ | ✓ | — |
| Settings → Backup & reset | ✓ | ✓ | — |
| Settings → Date & time | ✓ | ✓ | — |
| Settings → Simulation | ✓ | ✓ | — |
| Settings → Test numbers | ✓ | ✓ | — |
| Settings → Power | ✓ | ✓ | — |
| Settings → About phone | ✓ | ✓ | — |
| People list | ✓ | ✓ | ✓ dark + light |
| People detail | ✓ | ✓ | ✓ dark + light |
| People edit | ✓ | ✓ | — |
| People search (keyboard) | ✓ | ✓ | — |
| People delete dialog | ✓ (shared dialog) | ✓ | — |
| Browser `flow://start` / page | ✓ | ✓ | ✓ dark + light |
| Browser overflow menu | ✓ | ✓ | ✓ dark + light |
| Browser real HTTP probe + UA | ✓ (`22-http-browser.png`) | ✓ (`25-browser-holo-light.png`) | — |
| File Manager browse | ✓ | ✓ | ✓ dark + light |
| File Manager context menu | ✓ | ✓ | — |
| File Manager folder | ✓ | — | — |
| File Manager properties | — | ✓ | — |
| APK Installer (empty) | ✓ | ✓ | ✓ dark + light |
| APK Installer package details | ✓ (demo disk) | ✓ (demo disk) | — |
| About flowOS | ✓ | ✓ | ✓ dark + light |
| Calculator | ✓ | HD | ✓ dark |
| Calculator result | ✓ | HD | — |
| Calculator history | ✓ | HD | — |
| Clock Alarms | ✓ | HD | ✓ dark |
| Clock analog | ✓ | HD | — |
| Clock Stopwatch | ✓ | HD | — |
| Clock Timer | ✓ | HD | — |
| Clock Alarm editor | ✓ | HD | — |
| Gallery albums | ✓ | HD | ✓ dark |
| Gallery albums scrolled | ✓ (interactive scroll check) | HD | — |
| Gallery grid | ✓ | HD | — |
| Gallery viewer | ✓ | HD | — |
| Music library | ✓ | HD | ✓ dark |
| Music player | ✓ | HD | ✓ dark |
| Phone keypad | ✓ | HD | ✓ dark |
| Phone dialed number | ✓ | HD | — |
| Phone Call log | ✓ | HD | — |
| Phone Contacts tab | ✓ | HD | — |
| Messaging list | ✓ | HD | ✓ dark |
| Messaging new message | ✓ | HD | — |
| Messaging thread | ✓ | HD | ✓ dark |
| Messaging thread + keyboard | ✓ | HD | ✓ light |

## Behaviour checks on the final build

- AOSP source references were fetched from `android-4.0.4_r2.1` while auditing:
  `themes.xml`, `styles.xml`, `colors.xml`, `dimens.xml`, `arrays.xml`,
  `alert_dialog_holo.xml`, `popup_menu_item_layout.xml`,
  `screen_action_bar.xml`, `keyguard_screen_tab_unlock.xml`,
  `MultiWaveView.java`, `LockScreen.java`, and the xhdpi nav/lock/overflow/
  switch/seekbar bitmaps.
- Navigation glyphs were traced from `ic_sysbar_back/home/recent.png` (160×96
  xhdpi) and rendered at the same 160×96 button size on the 96px nav bar.
- Lock drag right unlocks; lock drag left activates the camera target, unlocks
  and opens Gallery. The handle hides and the target turns into a glowing white
  disc while snapped.
- Browser HTTP probe (`http://10.0.2.2:8000/` via QEMU NAT) logged the Galaxy
  Nexus 4.0.4 UA by default and `flowOSBrowser/1.0 (Holo)` after toggling
  **Galaxy Nexus UA** off and tapping Reload.
- BIOS ISO booted at 720×1280 and 480×854; both reached the lock screen, serial
  reported DHCP `10.0.2.15`, and QMP pointer drag unlocked each resolution with
  the compositor cursor visible.
- Demo disk from v1.0.2 booted on the final build and opened the installed
  F-Droid package in the new scrollable APK details view.
