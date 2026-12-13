# Screenshot gallery

Screenshots 01-18 and 21-23 are direct QEMU framebuffer captures of a running
flowOS 1.0 VM at native 720 × 1280. Screenshots 19, 20 and 24 show the
480 × 854 boot mode, which is the same Holo layout rendered at 2/3 scale.

| File | Screen |
|---|---|
| `01-lock-screen.png` | ICS lock ring, shortcuts, Galaxy Nexus status bar, original phase-beam wallpaper |
| `02-home.png` | Holo launcher, clock, search, app grid, carrier simulation widget, dock |
| `03-app-drawer.png` | All-apps drawer with APPS/WIDGETS tabs and original app icons |
| `04-settings-holo-dark.png` | Holo Dark settings |
| `05-settings-holo-light.png` | Holo Light settings with dark action bar and white title |
| `06-messaging-keyboard.png` | Thread view, delivered SMS, Holo soft keyboard |
| `07-active-call.png` | Active simulated LTE call with timer, mute/speaker/end controls |
| `08-simulated-lte-loss.png` | Notification shade during a simulated signal drop: “No service” + notification |
| `09-apk-inspector.png` | Real F-Droid APK parsed with manifest, permissions, DEX metrics |
| `10-about-flowos.png` | Original flowOS cloud logo and independent-OS disclosures |
| `11-music.png` | Music player with generated album art and transport controls |
| `12-browser.png` | Lite flowOS browser rendering a local HTML page |
| `13-gallery.png` | Gallery full-screen image viewer |
| `14-recents.png` | Recents stack with a captured app thumbnail |
| `15-simulation.png` | Telephony simulation controls and clear “not a real carrier” banner |
| `16-file-manager.png` | Persistent internal storage |
| `17-network-dropdown.png` | ICS-style network mode dropdown |
| `18-dropdown-open.png` | Popup selector with LTE/3G/2G and check mark |
| `19-480p-lock-screen.png` | 480p boot: lock screen on a 480 × 854 panel |
| `20-480p-home.png` | 480p boot: scaled launcher after unlock |
| `21-wired-network.png` | Real QEMU NAT link details and successful HTTP probe |
| `22-http-browser.png` | Browser loading the real `http://example.com` page |
| `23-mouse-cursor.png` | Compositor-drawn mouse pointer over the launcher |
| `24-480p-wired-network.png` | 480p render of the real wired-network page |

The screenshots show real app state and persisted test data. They are not
mockups. A demo snapshot with the installed APK and messages is preserved as
`vm/snapshots/demo-holo-light-apk.raw`.
