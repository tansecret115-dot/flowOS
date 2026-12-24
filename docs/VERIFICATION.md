# Holo / Android 4.0 screen verification matrix

Validation date: 2026-12-24. Build: final v1.0.5 audit (`build/flowd`,
`build/initramfs.img.gz`, `dist/flowOS-1.0-x86_64.iso`).

Captures are direct QEMU framebuffer dumps. Full-resolution examples live in
`docs/screenshots/`; labelled contact sheets of the final-build captures are in
`docs/screenshots/verify/`:

| Sheet | Contents |
|---|---|
| `720p-dark-system.png` | Lock screen initial / camera target / unlock target, home, widgets page, app drawer Apps/Widgets, search, shade, device-options power menu, theme dialog, recents |
| `720p-dark-settings-1.png` | Settings main, Wi-Fi, Wired, Mobile, dropdown, Operators, APN, Carrier name, Data usage, Sound, Display, Wallpaper, Storage, Battery, Apps, App info |
| `720p-dark-settings-2.png` | Security, Screen-lock dialog, Owner info, Language, Backup, Date & time, Simulation, Test numbers, Power, About phone |
| `720p-dark-apps-1.png` | People list/detail/edit/search, Browser + menu, File Manager browse/context/folder, APK Installer, About flowOS, Calculator main/result/history, Clock alarm editor, Gallery albums |
| `720p-dark-apps-2.png` | Clock alarms/clock/stopwatch/timer, Gallery grid/viewer, Music library/player, Phone keypad/dialed/active call/log/contacts, Messaging list/new/thread |
| `720p-system-themes.png` | Light lock/home/power/shade/recents/theme dialog/display/security dialog/delete dialog and forced-dark Phone/Messaging/Calculator/Clock/Gallery/Music checks |
| `720p-light-settings-1.png` | Light Settings main + all top-level pages (Wi-Fi through App info) |
| `720p-light-settings-2.png` | Light Settings secondary pages (Security through About phone) |
| `720p-light-apps.png` | Light People, Browser, File Manager (browse/menu/properties), APK Installer, About flowOS |
| `480p-dark-1.png`, `480p-dark-2.png` | 480×854 lock, home, overlays, drawer, all app roots, incoming call, recents |
| `480p-dark-settings-lower.png` | 480p dark lower Settings pages: Apps, App info, Security + dialog, Owner, Language, Backup, Date & time, Simulation, Test numbers, Power, About phone |
| `480p-light-settings-1.png` | 480p light Settings main, Display, theme dialog, Wi-Fi, Wired, Mobile, dropdown, Operators, APN, Carrier, Data usage, Sound, Storage, Battery, Wallpaper, Security |
| `480p-light-settings-2.png` | 480p light Security dialog, Owner, Language, Backup, Date & time, Simulation, Test numbers, Power, About phone, Apps, App info |
| `480p-light-apps.png` | 480p light People list/detail, power menu, Browser + menu, File Manager, APK Installer, About flowOS, Messaging keyboard |
| `v104-functional-paths.png` | Timer running/complete/reset, alarm editor/scheduled/ringing/dismissed, File Manager new folder/rename/delete dialog/deleted, APK details/scrolled/uninstall dialog/uninstalled |
| `480p-modals-1.png` | 480p long-tail modals: launcher widgets/search, File Manager context/new folder/rename/properties/text viewer/delete dialog, People edit/delete/search, Clock editor/analog/stopwatch, Gallery grid/viewer |
| `480p-modals-2.png` | 480p long-tail modals: Messaging new/context menu/details dialog/keyboard, Browser address edit, active call, demo-disk APK list/details/scrolled/uninstall dialog/uninstalled |
| `v105-functional-paths.png` | Automatic SMS timer, automatic incoming-call timer, alarm Snooze 5-minute re-fire/dismissal, factory reset with user marker folder wiped and fresh seeded data after reboot |
| `v105-custom-panels.png` | Final-build alignment of flowOS-only apps/widgets/menus: Music/People/carrier widgets, About flowOS, File Manager, APK Installer, Browser overflow menu and 480p long-tail panels |

## Screen checklist

Legend: ✓ = captured on the final build; `HD` = intentionally Holo Dark;
`same` = system surface unaffected by app theme; `—` = not separately captured
because the shared logical layout is verified at 720p and in the 480p captures
listed above.

| Screen | 720p Dark | 720p Light | 480p |
|---|---|---|---|
| Lock screen (initial) | ✓ | ✓ | ✓ dark |
| Lock screen camera target active | ✓ | same | — |
| Lock screen unlock target active | ✓ | same | — |
| Home page 1 (widgets) | ✓ | same | ✓ 480p modals |
| Home page 0 | ✓ | ✓ | ✓ dark |
| App drawer (Apps) | ✓ | same | ✓ dark |
| App drawer (Widgets) | ✓ | same | — |
| Launcher search | ✓ | same | ✓ 480p modals |
| Notification shade | ✓ | ✓ | ✓ dark |
| Simulated LTE loss shade | ✓ | same | — |
| Recents | ✓ | ✓ | ✓ dark |
| Power menu (device options) | ✓ | ✓ | ✓ dark + light |
| Holo theme dialog | ✓ | ✓ | ✓ dark + light |
| Soft keyboard (Messaging thread) | ✓ | HD | ✓ light |
| Active call screen | ✓ | HD | ✓ 480p modals |
| Incoming call screen | ✓ | HD | ✓ dark |
| Settings main | ✓ | ✓ | ✓ dark + light |
| Settings → Wi-Fi | ✓ | ✓ | ✓ dark + light |
| Settings → Wired network | ✓ | ✓ | ✓ dark + light |
| Settings → Mobile network | ✓ | ✓ | ✓ dark + light |
| Settings → Mobile preferred-network dropdown | ✓ | ✓ | ✓ light |
| Settings → Network operators | ✓ | ✓ | ✓ light |
| Settings → Access Point Names | ✓ | ✓ | ✓ light |
| Settings → Carrier name | ✓ | ✓ | ✓ light |
| Settings → Data usage | ✓ | ✓ | ✓ dark + light |
| Settings → Sound | ✓ | ✓ | ✓ dark + light |
| Settings → Display | ✓ | ✓ | ✓ dark + light |
| Settings → Wallpaper picker | ✓ | ✓ | ✓ light |
| Settings → Storage | ✓ | ✓ | ✓ dark + light |
| Settings → Battery | ✓ | ✓ | ✓ dark + light |
| Settings → Apps | ✓ | ✓ | ✓ dark + light |
| Settings → App info | ✓ | ✓ | ✓ dark + light |
| Settings → Security | ✓ | ✓ | ✓ dark + light |
| Settings → Screen-lock dialog | ✓ | ✓ | ✓ dark + light |
| Settings → Owner info | ✓ | ✓ | ✓ dark + light |
| Settings → Language & input | ✓ | ✓ | ✓ dark + light |
| Settings → Backup & reset | ✓ | ✓ | ✓ dark + light |
| Settings → Date & time | ✓ | ✓ | ✓ dark + light |
| Settings → Simulation | ✓ | ✓ | ✓ dark + light |
| Settings → Test numbers | ✓ | ✓ | ✓ dark + light |
| Settings → Power | ✓ | ✓ | ✓ dark + light |
| Settings → About phone | ✓ | ✓ | ✓ dark + light |
| People list | ✓ | ✓ | ✓ dark + light |
| People detail | ✓ | ✓ | ✓ dark + light |
| People edit | ✓ | ✓ | ✓ 480p modals |
| People edit + delete dialog + search (480p) | ✓ | ✓ | ✓ 480p modals |
| People search (keyboard) | ✓ | ✓ | — |
| People delete dialog | ✓ (shared dialog) | ✓ | — |
| Browser `flow://start` / page | ✓ | ✓ | ✓ dark + light |
| Browser overflow menu | ✓ | ✓ | ✓ dark + light |
| Browser real HTTP probe + UA | ✓ (`22-http-browser.png`) | ✓ (`25-browser-holo-light.png`) | — |
| Browser address edit + keyboard | ✓ | ✓ | ✓ 480p modals |
| File Manager browse | ✓ | ✓ | ✓ dark + light |
| File Manager context menu | ✓ | ✓ | — |
| File Manager folder | ✓ | — | — |
| File Manager properties | — | ✓ | — |
| File Manager create/rename/delete | ✓ (480p final run) | ✓ | ✓ light |
| File Manager context menu / new folder / rename / properties / text viewer (480p) | ✓ | ✓ | ✓ 480p modals |
| File Manager delete dialog (480p) | ✓ | ✓ | ✓ 480p modals |
| APK Installer (empty) | ✓ | ✓ | ✓ dark + light |
| APK Installer package details | ✓ (demo disk) | ✓ (demo disk) | ✓ demo disk 480p |
| APK uninstall dialog/uninstalled (480p demo disk) | ✓ | ✓ | ✓ 480p modals |
| APK uninstall | ✓ (demo disk) | ✓ (demo disk) | ✓ demo disk 480p |
| About flowOS | ✓ | ✓ | ✓ dark + light |
| Calculator | ✓ | HD | ✓ dark |
| Calculator result | ✓ | HD | — |
| Calculator history | ✓ | HD | — |
| Clock Alarms | ✓ | HD | ✓ dark |
| Clock analog | ✓ | HD | ✓ 480p modals |
| Clock Alarm editor (480p) | ✓ | HD | ✓ 480p modals |
| Clock stopwatch (480p) | ✓ | HD | ✓ 480p modals |
| Clock alarm Snooze re-fire | ✓ | — | — |
| Clock Stopwatch | ✓ | HD | — |
| Clock Timer | ✓ | HD | ✓ dark + functional light |
| Clock Alarm editor | ✓ | HD | ✓ dark + functional light |
| Clock alarm ringing / dismiss | ✓ | — | ✓ functional light |
| Gallery albums | ✓ | HD | ✓ dark |
| Gallery grid | ✓ | HD | ✓ 480p modals |
| Gallery viewer | ✓ | HD | ✓ 480p modals |
| Music library | ✓ | HD | ✓ dark |
| Music player | ✓ | HD | ✓ dark |
| Phone keypad | ✓ | HD | ✓ dark |
| Phone dialed number | ✓ | HD | — |
| Phone Call log | ✓ | HD | — |
| Phone Contacts tab | ✓ | HD | — |
| Messaging list | ✓ | HD | ✓ dark |
| Messaging new message | ✓ | HD | ✓ dark 480p modals |
| Messaging thread | ✓ | HD | ✓ dark |
| Messaging thread + keyboard | ✓ | HD | ✓ light |

## Final-build behaviour checks

| Check | Observed evidence |
|---|---|
| AOSP drawables | Launcher, status bar, notification shade, action bar, Settings glyphs and lock-screen handle/targets use unmodified AOSP 4.0.4 xhdpi PNGs (bundled under `assets/icons/`, Apache 2.0); verified in all final captures |
| Lock screen drawables | Normal handle ring/glowing lock, camera and open-padlock targets, plus activated white discs via real `ic_lockscreen_*` assets; drag right unlocks, drag left opens Gallery |
| Menu/dialog interaction fix | Modals now activate items via `UI::overlayTap` on release instead of press; this fixes confirmation dialogs opened from long-press popup menus (previously the dialog was immediately dismissed by the still-pressed pointer). Verified with File Manager Delete from context menu |
| Timer | 1-minute timer set with `- 1 min`, started, expired at 00:00 with `Timer complete` and `Timer finished` toast, reset to 05:00 (`33-timer-complete.png`, `v104-functional-paths.png`) |
| Alarm | Alarm created for the next UTC minute; fired at 9:41 with full-screen `SIMULATED ALARM`; Dismiss returned to Clock alarms (`34-alarm-ringing.png`, `v104-functional-paths.png`) |
| File Manager | Created `zztest` via AOSP Holo soft keyboard, renamed to `zzrenamed`, deleted with confirmation dialog, verified `Deleted zzrenamed` toast and removed row (`36-file-delete-dialog.png`, `v104-functional-paths.png`) |
| APK uninstall | Demo disk F-Droid package uninstalled from scrollable details; confirmation dialog accepted; toast `APK uninstalled`; `/data/apps` empty in File Manager (`35-apk-uninstall-dialog.png`, `v104-functional-paths.png`) |
| Incoming call | Simulated call triggered from Settings → Simulation; incoming call screen with Decline/Answer rendered at 720p and 480p (`32-incoming-call.png`) |
| LTE loss / restore | Drop signal produced no-service status icons and `No service · simulated LTE` notification/shade; restore returned LTE (`08-simulated-lte-loss.png`) |
| HTTP + UA spoof | Browser loaded `http://10.0.2.2:8000/` through QEMU NAT; probe logged the Android 4.0.4 Galaxy Nexus UA by default and `flowOSBrowser/1.0 (Holo)` after toggling **Galaxy Nexus UA** off and reloading (`22-http-browser.png`) |
| BIOS ISO 720p | Final ISO booted GRUB → kernel → lock screen, DHCP `10.0.2.15`; QMP absolute pointer drag unlocked to launcher with cursor visible (`23-mouse-cursor.png`) |
| BIOS ISO 480p | Final ISO booted at 480×854 (`480p display 480x854, logical 720x1280 (scaled)`), DHCP `10.0.2.15`, QMP drag unlocked to scaled launcher with cursor visible |
| Demo disk compatibility | v1.0.2 demo disk booted on the final build; F-Droid details and uninstall worked |
| Automatic simulation timers | Enabling **Automatic incoming SMS** and **Automatic incoming calls** now schedules the service timers (`setAutoSms`/`setAutoCalls`); an automatic SMS arrived after ~61 s (shade + notification) and an automatic incoming call rang after ~122 s; declining returned to Simulation with switches ON (`40-auto-incoming-call.png`, `v105-functional-paths.png`) |
| Alarm Snooze 5-minute re-fire | Alarm rang at 10:11; tapping **Snooze 5 min** stopped the alarm and removed its notification; the same alarm rang again at 10:16; **Dismiss** cleared it (`39-alarm-snooze-rering.png`, `v105-functional-paths.png`) |
| Factory data reset | Created user marker folder `/data/resetme`, ran Settings → Backup & reset → Factory data reset → confirmation dialog → Reset; VM rebooted, `/data/resetme` was gone, `/data` contained freshly seeded apps/calllog/contacts/media/messages/system, and Settings returned to default Holo Dark (`38-factory-reset-dialog.png`, `v105-functional-paths.png`) |
| Final custom-panel alignment | Launcher Music 4x1 widget uses AOSP previous/play/next icons and 14sp/11sp text; People/carrier widgets use Holo 14sp/11sp typography; About flowOS uses 24sp heading/13sp body/13sp rows; File Manager uses 17sp/13sp rows and 26px properties; APK Installer uses 17sp title/12sp metadata/12sp manifest rows; popup menus use AOSP action glyphs and primary-text labels (`v105-custom-panels.png`) |

## Remaining limits

- 480p now covers all Settings pages in both themes, all app roots, and the
  long-tail modal set above; a few rare subscreens (e.g. APK install-source
  error alert, MMS attachment toast, confirm dialogs for less-common actions)
  are exercised/validated through shared Holo dialog code at 720p rather than
  each individually captured at 480p.
- flowOS-only apps/widgets without AOSP counterparts (File Manager, APK
  Installer, About flowOS, simulation/carrier panel, People/Music widgets,
  generated media art) remain original Holo-styled artwork; typography,
  spacing, icons and controls are aligned to AOSP Holo metrics, but they are
  not pixel copies of nonexistent AOSP screens.
- APK installation from File Manager (install dialog flow) was not separately
  re-exercised in this run; uninstall, details and persistence were.
