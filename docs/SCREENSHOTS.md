# Screenshot gallery

All screenshots are direct QEMU framebuffer captures of a running flowOS 1.0 VM
at native 720 × 1280, except 19, 20, 24 and 33–36 which show 480 × 854 captures
(the same Holo canvas rendered at 2/3 scale). The gallery was refreshed on
2026-12-24 after the final AOSP drawable / functional-path audit (release
v1.0.4).

| File | Screen |
|---|---|
| `01-lock-screen.png` | AOSP 4.0.4 lock screen: right-aligned clock/date/owner, MultiWave outer ring, real AOSP glowing handle drawable, camera/unlock target drawables, status-bar drawables and phase-beam wallpaper |
| `02-home.png` | Holo launcher with AOSP 4.0.4 app icons, Launcher2 search/voice icons, thin clock, simulation widget, 5-icon dock and traced ICS nav icons |
| `03-app-drawer.png` | All-apps drawer with APPS/WIDGETS tabs, 96px AOSP launcher icons and 24px labels |
| `04-settings-holo-dark.png` | Settings in Holo Dark: AOSP Settings preference glyphs, 18sp titles, 14sp summaries, blue categories and Holo slanted switches |
| `05-settings-holo-light.png` | Settings in Holo Light: `ab_solid_light_holo` `#dddddd` action bar, `#f3f3f3` window, tinted AOSP Settings glyphs |
| `06-messaging-keyboard.png` | Messaging thread with AOSP action-bar icons, compose bar and Holo keyboard (symbol layers, period key, blue Enter key) |
| `07-active-call.png` | Simulated LTE call with mute/speaker controls and red end-call control |
| `08-simulated-lte-loss.png` | Holo notification shade with AOSP app icons, real AOSP quick-settings/clear-all icons and LTE-loss notice |
| `09-apk-inspector.png` | APK Installer on the demo disk: F-Droid package metadata, manifest rows and permissions with scrollable details |
| `10-about-flowos.png` | About flowOS in Holo Light with original logo, typography and disclosure |
| `11-music.png` | Music player with Holo scrubber seekbar |
| `12-browser.png` | Browser local `flow://start` page in Holo Dark with AOSP action-bar icons |
| `13-gallery.png` | Gallery grid in its Holo Dark surface |
| `14-recents.png` | ICS recent-apps card stack without extra header chrome |
| `15-simulation.png` | Telephony simulation settings in Holo Light with AOSP PreferenceCategory header |
| `16-file-manager.png` | File Manager browsing persistent internal storage in Holo Dark |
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
| `32-incoming-call.png` | Simulated incoming call screen with decline and answer controls |
| `33-timer-complete.png` | Clock timer at 00:00 with `Timer complete` state on the final build (480p) |
| `34-alarm-ringing.png` | Simulated alarm ringing screen produced by a scheduled alarm (480p) |
| `35-apk-uninstall-dialog.png` | APK uninstall confirmation dialog on the demo disk (720p capture; shown at 480p in the functional sheet) |
| `36-file-delete-dialog.png` | File Manager delete confirmation on a newly created folder (480p) |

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

Per-screen coverage and observed behaviour are in
[`VERIFICATION.md`](VERIFICATION.md). The screenshots show real app state; they
are not mockups. A demo snapshot with the installed APK and messages is
preserved as a release asset.
