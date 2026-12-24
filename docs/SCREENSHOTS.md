# Screenshot gallery

All screenshots are direct QEMU framebuffer captures of a running flowOS 1.0 VM
at native 720 × 1280, except 19, 20 and 24 which show the 480 × 854 boot mode
(the same Holo canvas rendered at 2/3 scale). The gallery was refreshed on
2026-12-24 after the final Android 4.0.4 Holo audit.

| File | Screen |
|---|---|
| `01-lock-screen.png` | AOSP-style ICS lock screen: right-aligned clock/date/owner, MultiWave outer ring, centre lock handle, camera and unlock targets, carrier line, phase-beam wallpaper |
| `02-home.png` | Holo launcher: search widget with voice icon, thin clock, 48dp app grid, simulation widget, 5-icon dock, traced ICS navigation icons |
| `03-app-drawer.png` | All-apps drawer with APPS/WIDGETS tabs, 96px icons, 24px labels and Holo app tiles |
| `04-settings-holo-dark.png` | Settings in Holo Dark: 18sp titles, 14sp summaries, bold 14sp blue categories, Holo slanted switches |
| `05-settings-holo-light.png` | Settings in Holo Light: `ab_solid_light_holo` `#dddddd` action bar with black title, `#f3f3f3` window, black/charcoal text |
| `06-messaging-keyboard.png` | Messaging thread with actions, compose bar and Holo keyboard (symbol layers, period key, blue Enter key) |
| `07-active-call.png` | Simulated LTE call with mute/speaker controls, red end-call handset control and new navigation icons |
| `08-simulated-lte-loss.png` | Holo notification shade with 52dp header, blue date, sliders, clear X, large rows and LTE-loss notice |
| `09-apk-inspector.png` | APK Installer on the demo disk: F-Droid package metadata, manifest rows and permissions, with scrollable details |
| `10-about-flowos.png` | About flowOS in Holo Light with logo, typography and simulation disclosure |
| `11-music.png` | Music player in its Holo Dark media surface with Holo scrubber seekbar |
| `12-browser.png` | Browser local `flow://start` page in Holo Dark |
| `13-gallery.png` | Gallery album grid in its Holo Dark surface |
| `14-recents.png` | ICS recent-apps card stack without extra header chrome |
| `15-simulation.png` | Telephony simulation settings in Holo Light with Holo switches and danger button |
| `16-file-manager.png` | File Manager browsing persistent internal storage in Holo Dark |
| `17-network-dropdown.png` | Mobile network page in Holo Light with the AOSP-style spinner/dropdown |
| `18-dropdown-open.png` | Holo dropdown popup open with 18sp/48dp rows and blue check mark |
| `19-480p-lock-screen.png` | 480p boot: AOSP lock screen on a 480 × 854 panel |
| `20-480p-home.png` | 480p boot: scaled Holo launcher after unlock |
| `21-wired-network.png` | Wired network page in Holo Light showing the real QEMU NAT link details |
| `22-http-browser.png` | Browser loading a real HTTP page through QEMU NAT; server logged the Galaxy Nexus Android 4.0.4 user agent |
| `23-mouse-cursor.png` | Compositor-drawn arrow cursor over the launcher on the BIOS ISO boot (720p) |
| `24-480p-wired-network.png` | 480p render of the real wired-network page in Holo Light |
| `25-browser-holo-light.png` | Browser local page in Holo Light with theme-aware readable text |
| `26-holo-theme-dialog.png` | Holo AlertDialog (dark): 64dp title area, blue 22sp title, blue divider, 18sp message, 48dp equal-width borderless buttons |
| `27-lock-screen-camera-target.png` | Lock screen while dragging: left camera target snapped and glowing |
| `28-lock-screen-unlock-target.png` | Lock screen while dragging: right unlock target snapped and glowing |
| `29-clock-alarm-editor.png` | Clock alarm editor with non-overlapping AM/PM toggle, HOUR/MINUTE labels and steppers |
| `30-people-delete-dialog-light.png` | Holo Light confirmation dialog with blue title divider and equal-width Cancel/Delete buttons |
| `31-security-lock-dialog-light.png` | Holo Light screen-lock chooser dialog |
| `32-incoming-call.png` | Simulated incoming call screen with decline and answer controls |

## Full verification matrices

`docs/screenshots/verify/` contains labelled contact sheets from the complete
final-build audit:

- `720p-dark-system.png`, `720p-dark-settings-1.png`,
  `720p-dark-settings-2.png`, `720p-dark-apps-1.png`,
  `720p-dark-apps-2.png` — all captured 720p Holo Dark screens.
- `720p-system-themes.png`, `720p-light-settings-1.png`,
  `720p-light-settings-2.png`, `720p-light-apps.png`,
  `720p-light-forced-dark.png` — 720p Holo Light and system-state captures.
- `480p-dark-1.png`, `480p-dark-2.png`, `480p-light.png` — 480 × 854 scaled
  panel captures.

The per-screen coverage table and observed behaviour are in
[`VERIFICATION.md`](VERIFICATION.md). The screenshots show real app state; they
are not mockups. A demo snapshot with the installed APK and messages is
preserved as a release asset.
