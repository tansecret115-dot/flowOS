# Screenshot gallery

All screenshots are direct QEMU framebuffer captures of a running flowOS 1.0 VM
at native 720 × 1280, except 19, 20, 24, 33–36 and 41 which show 480 × 854
captures (the same Holo canvas rendered at 2/3 scale). The gallery was refreshed
on 2026-12-24 after the AOSP 4.0.4 app-layout / installer-flow / MMS / snapshot
audit (release v1.0.6).

| File | Screen |
|---|---|
| `01-lock-screen.png` | AOSP 4.0.4 lock screen: right-aligned clock/date/owner, MultiWave outer ring, real AOSP glowing handle drawable, camera/unlock target drawables, status-bar drawables and phase-beam wallpaper |
| `02-home.png` | Holo launcher with AOSP 4.0.4 app icons, Launcher2 search/voice icons, thin clock, carrier widget with Holo 14sp/11sp text, dock and traced ICS nav icons |
| `03-app-drawer.png` | All-apps drawer with APPS/WIDGETS tabs, 96px AOSP launcher icons and 24px labels |
| `04-settings-holo-dark.png` | Settings in Holo Dark: AOSP Settings preference glyphs, 18sp titles, 14sp summaries, blue categories and Holo slanted switches |
| `05-settings-holo-light.png` | Settings in Holo Light: `ab_solid_light_holo` `#dddddd` action bar, `#f3f3f3` window, tinted AOSP Settings glyphs |
| `06-messaging-keyboard.png` | Messaging conversation (Holo Light thread, dark `#222222` action bar, 16sp black body, white bordered blocks with AOSP divots/avatars) with the Holo keyboard open |
| `07-active-call.png` | Simulated LTE call: AOSP `picture_unknown` photo, 80dp `#A0000000` banner with elapsed timer, 74dp red end-call row and 5-button dialpad/audio/mute/hold/add-call row |
| `08-simulated-lte-loss.png` | Holo notification shade with AOSP app icons, real AOSP quick-settings/clear-all icons and LTE-loss notice |
| `09-apk-inspector.png` | APK Installer on the demo disk in Holo Light with final 17sp/12sp typography, manifest rows and permissions |
| `10-about-flowos.png` | About flowOS in Holo Light with original logo, 24sp heading, 13sp body/rows, 11sp disclosure and standard buttons |
| `11-music.png` | Music player with Holo scrubber seekbar |
| `12-browser.png` | Browser local `flow://start` page in Holo Dark with AOSP action-bar icons |
| `13-gallery.png` | Gallery grid in its Holo Dark surface |
| `14-recents.png` | ICS recent-apps card stack without extra header chrome |
| `15-simulation.png` | Telephony simulation settings in Holo Light with AOSP PreferenceCategory header |
| `16-file-manager.png` | File Manager in Holo Light with final 17sp/13sp rows, AOSP action icons and persistent internal storage |
| `17-network-dropdown.png` | Mobile network page in Holo Light with AOSP-style spinner/dropdown |
| `18-dropdown-open.png` | Holo dropdown popup open with 18sp/48dp rows and blue check mark |
| `19-480p-lock-screen.png` | 480p boot: AOSP lock screen on a 480 × 854 panel |
| `20-480p-home.png` | 480p boot: scaled Holo launcher with AOSP icons after unlock |
| `21-wired-network.png` | Wired network page in Holo Light with AOSP PreferenceCategory header and real QEMU NAT details |
| `22-http-browser.png` | Browser loading a real HTTP page through QEMU NAT; server logged the Galaxy Nexus Android 4.0.4 user agent |
| `23-mouse-cursor.png` | Compositor cursor over the launcher on the final BIOS ISO boot (720p) |
| `24-480p-wired-network.png` | 480p render of the wired-network page in Holo Light |
| `25-browser-holo-light.png` | Browser local page in Holo Light with theme-aware readable text |
| `26-holo-theme-dialog.png` | Holo AlertDialog (dark): 64dp title area, blue 22sp title, blue divider, 18sp message, 48dp equal-width borderless buttons |
| `27-lock-screen-camera-target.png` | Lock screen dragging: real AOSP activated camera target drawable |
| `28-lock-screen-unlock-target.png` | Lock screen dragging: real AOSP activated unlock target drawable |
| `29-clock-alarm-editor.png` | Clock alarm editor with non-overlapping AM/PM toggle, HOUR/MINUTE labels and steppers |
| `30-people-delete-dialog-light.png` | Holo Light confirmation dialog with blue title divider and equal-width Cancel/Delete buttons |
| `31-security-lock-dialog-light.png` | Holo Light screen-lock chooser dialog |
| `32-incoming-call.png` | Simulated incoming call: banner + `#8033b5e5` INCOMING CALL strip and black MultiWave panel with AOSP answer/decline/respond-via-SMS targets and call handle |
| `33-timer-complete.png` | Clock timer at 00:00 with `Timer complete` state on the final build (480p) |
| `34-alarm-ringing.png` | Simulated alarm ringing screen produced by a scheduled alarm (480p) |
| `35-apk-uninstall-dialog.png` | APK uninstall confirmation dialog on the demo disk (720p capture; shown at 480p in the functional sheet) |
| `36-file-delete-dialog.png` | File Manager delete confirmation on a newly created folder (480p) |
| `37-launcher-widgets.png` | Launcher widgets page: People widget and ICS-style 4x1 Music widget with AOSP previous/play/next icons |
| `38-factory-reset-dialog.png` | Factory data reset confirmation dialog (720p) |
| `39-alarm-snooze-rering.png` | Alarm re-firing five minutes after Snooze (720p) |
| `40-auto-incoming-call.png` | Incoming call produced by the automatic simulation timer (720p) |
| `41-apk-details-480p.png` | APK Installer details on the demo disk at 480×854 |
| `42-phone-dialer.png` | AOSP 4.0.4 Dialtacts dialer: stacked icon tabs, sparse dark texture, 180×125 cyan digit images, search/call/overflow strip |
| `43-phone-call-log.png` | Call log with day headers, 64dp default contact photos, 18sp names, 14sp numbers/dates, coloured call-type icons and call button |
| `44-calculator.png` | AOSP 4.0.4 Calculator simple pad after 12 + 3 = 15: NoActionBar black layout, 30sp display, DELETE/CLR key, 9-patch light/dark keys and overflow dots |
| `45-messaging-thread.png` | Messaging thread (Alex Chen): incoming/outgoing white blocks with AOSP divot tails, 64dp avatars, delivered icon, action-bar subtitle and white composer |
| `46-mms-attach.png` | MMS Attach chooser: Holo light AlertDialog with `ic_dialog_attach` and the seven AOSP attachment-type icons/labels |
| `47-mms-sent.png` | Sent MMS with bundled `nebula.png` preview below the date row, details indicator and auto-reply in the conversation |
| `48-calculator-advanced.png` | Calculator advanced pad: `sin cos tan / ln log ! / π e ^ / ( ) √` on AOSP dark function keys |
| `49-apk-install-confirm.png` | AOSP PackageInstaller `install_confirm` screen: app snippet, question, scrollable permission list with AOSP labels, Cancel/Install borderless bar |

## Full verification matrices

`docs/screenshots/verify/` contains labelled contact sheets from the final
build:

- `720p-dark-system.png`, `720p-dark-settings-1.png`,
  `720p-dark-settings-2.png`, `720p-dark-apps-1.png`,
  `720p-dark-apps-2.png` — all 720p Holo Dark screens.
- `720p-system-themes.png`, `720p-light-settings-1.png`,
  `720p-light-settings-2.png`, `720p-light-apps.png` — 720p Holo Light,
  forced-dark checks and system overlays.
- `480p-dark-1.png`, `480p-dark-2.png`, `480p-dark-settings-lower.png`,
  `480p-light-settings-1.png`, `480p-light-settings-2.png`,
  `480p-light-apps.png` — 480×854 app roots, full Settings coverage (all top
  and lower pages in both themes) and light theme-aware screens.
- `v104-functional-paths.png` — timer completion/reset, alarm scheduling/ringing/
  dismissal, File Manager create/rename/delete, and APK details/uninstall.
- `480p-modals-1.png`, `480p-modals-2.png` — long-tail modal subscreens at
  480×854: launcher widgets/search, File Manager context/new/rename/properties/
  text viewer/delete, People edit/delete/search, Clock editor/analog/stopwatch,
  Gallery grid/viewer, Messaging new/menu/details/keyboard, Browser address
  edit, active call, and demo-disk APK details/uninstall.
- `v105-functional-paths.png` — automatic SMS + automatic call timers, alarm
  Snooze 5-minute re-fire and dismissal, factory data reset wiping a user marker
  folder and rebooting to fresh seeded data.
- `v105-custom-panels.png` — final-build alignment of flowOS-only apps/widgets/
  menus: launcher People/Music/carrier widgets, About flowOS, File Manager,
  APK Installer, Browser overflow menu, and 480p long-tail screens.
- `v106-phone-calculator-messaging.png` — 720p final-build audit of the AOSP
  4.0.4 ported apps: Phone dialer/digits/call log/contacts/active call/answered
  call/incoming MultiWave call, Calculator simple + advanced, Messaging list,
  new message, thread, attach chooser, attachment editor, sent MMS and MMS
  details dialog.
- `v106-apk-install-flow.png` — 720p PackageInstaller flow on the demo+F-Droid
  test disk: APK details, install_confirm, Installing…, Application installed,
  Open disclosure dialog and installed details.
- `v106-480p-phone-calculator.png` — 480×854 Phone/Calculator screens including
  MultiWave incoming call, answered call, respond-via-SMS thread and advanced
  pad.
- `v106-480p-messaging.png` — 480×854 Messaging screens: list, new-message
  recipients editor, threads, attach dialog, attachment editor, sent MMS,
  MMS context menu/details and respond-via-SMS thread.
- `v106-480p-apk-install.png` — 480×854 install_confirm, Installing…,
  Application installed and Open disclosure.
- `v106-snapshot-restore.png` — offline snapshot verification: `snap` marker
  folder created, `two` folder added afterwards, and after
  `tools/vm-restore.sh` only `snap` remains on the restored disk.

Per-screen coverage and observed behaviour are in
[`VERIFICATION.md`](VERIFICATION.md). The screenshots show real app state; they
are not mockups. A demo snapshot with the installed APK and messages is
preserved as a release asset.
