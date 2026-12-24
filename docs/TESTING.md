# Testing and observed results

Run date: 2026-12-13. Host: Manjaro Linux x86_64 with KVM; QEMU 11.1.3;
guest boot kernel 6.12.117. Guest displays 720 × 1280 and 480 × 854 XRGB8888;
the 480p panel presents the same 720 × 1280 logical UI at 2/3 scale. All test
artifacts were kept inside `~/hfsync/flowOS`.

## Build artifacts

| Artifact | Result |
|---|---|
| `build/flowd` static system server | built, 4.3 MiB (real network, cursor, Holo pass) |
| `build/initramfs.img.gz` | built, 6.9 MiB, executable bits verified inside archive |
| `build/apk-probe` | built, 2.7 MiB |
| `dist/flowOS-1.0-x86_64.iso` | rebuilt, 21 MiB, ISO-9660 bootable |
| `dist/flowOS-1.0-data-blank.img.gz` | 137 KiB gzip; blank 128 MiB ext4 disk |
| `dist/flowOS-1.0-demo-holo-light-apk.raw.gz` | 21 MiB gzip; tested demo snapshot |
| `vm/disks/data.raw` | local working disk, preserved (not overwritten for release) |
| `vm/snapshots/demo-holo-light-apk.raw` | 128 MiB tested demo snapshot source |

## Passed

| Test | Observed |
|---|---|
| Direct kernel + initramfs boot | Reached flowOS lock screen at 720×1280 |
| BIOS ISO boot | Final release ISO boots GRUB → kernel → flowOS lock screen at 720×1280 |
| 480p direct boot | QEMU VGA 480×854; serial logged `480p display 480x854, logical 720x1280 (scaled)`; lock screen rendered correctly |
| 480p ISO boot | Rebuilt ISO booted 480×854 panel to the scaled lock screen |
| 480p virtual-touch input | Logical ring drag 360,900 → 360,650 unlocked to the scaled launcher |
| 480p screenshot capture | QMP produced 480×854 PPM; saved as documentation screenshots 19 and 20 |
| Real QEMU DHCP | `eth0` up, lease 10.0.2.15, gateway 10.0.2.2, DNS 10.0.2.3 after the udhcpc lease script fix |
| Wired network Settings | Link, IPv4, gateway, DNS, MAC, traffic counters and test button rendered at 720p |
| Internet probe | `Test internet` logged `HTTP 200 from example.com in 94 ms` |
| Browser HTTP | Address `example.com` auto-prefixed `http://`; page title `Example Domain` rendered |
| Browser UA spoof default | Local HTTP probe server logged `UA=Mozilla/5.0 (Linux; U; Android 4.0.4; en-us; Galaxy Nexus Build/IMM76I) AppleWebKit/534.30 (KHTML, like Gecko) Version/4.0 Mobile Safari/534.30` |
| Browser UA toggle | Overflow menu showed `Galaxy Nexus UA` checked; toggling off and Reload logged `UA=flowOSBrowser/1.0 (Holo)` |
| Action-bar callbacks | Overflow opened menu, Reload refetched page, Delete/Search/Add callbacks active after fixing ignored return value |
| Holo tokens audit | Theme values checked against AOSP 4.0.4 `colors.xml`, `styles.xml`, `themes.xml` and `drawable-xhdpi/*_holo_*` assets |
| Holo widgets | Holo switches (slanted thumb, blue on state), spinner/dropdown, AlertDialog (blue 22sp title/divider), text fields, tabs, buttons and list press colors verified in screenshots |
| Holo Light contrast | Settings, People, Browser, APK Installer, File Manager and About readable in light theme; Phone, Messaging, Calculator, Clock, Gallery and Music retain Holo Dark |
| System UI Holo layout | 52dp shade header with sliders/clear X, 65dp notification rows, vertical battery, triangular signal wedge, blue 16dp status clock, curved back/home/recents nav icons at 160/360/560 |
| Lock screen Holo | Handset Phone shortcut + Camera shortcut, owner line, Holo ring; slide-up text/chevron removed |
| Holo pass 480p boot | 480×854 boot after pass renders scaled home, Settings and Wired network page correctly |
| Mouse cursor | Absolute QMP pointer event produced the compositor arrow at 720p; touch input showed no cursor |
| Soft keyboard period | After adding the missing `.` key, `example.com` could be typed on-screen |
| 480p wired page | 480×854 render of the real-link page with the same IP/gateway/DNS data |
| Lock ring drag | Unlocks to launcher |
| Lock screen Phone shortcut | Unlocks and opens Phone |
| Launcher icons / all apps | Open Calculator, Settings, Gallery, Music etc. |
| App drawer | APPS and WIDGETS tabs, 12 apps, scrolling labels |
| Notification shade | Pull-down gesture; SIMULATED NETWORK label; tappable notifications; carrier/date/clock |
| Software navigation | Back, Home, Recents all operate |
| Recents | Thumbnail capture with close affordance and 1/5 navigation |
| Long-press Home | “Device options” power menu |
| Power off | flowOS exits QEMU and runner persists the data disk |
| Reboot | QEMU reboots into flowOS lock screen |
| Calculator | 7 + 5 = 12; error/backspace/history code paths |
| Clock | Alarms list, analog clock, stopwatch start/stop/lap |
| Phone keypad and call | Dialed, outgoing active-call timer, end call |
| Incoming call | Simulation triggered a ring screen; Answer produced active-call timer |
| Missed call | Unanswered ring timed out and generated a Missed call notification |
| Call history | New call appeared in Call log with duration and readable relative time |
| SMS send | On-screen keyboard composed “hello”; outgoing bubble marked Delivered |
| SMS auto-reply | Simulated contact reply arrived and was shown |
| Conversation notification | Tapping SMS notification opened the correct thread and cleared its icon |
| Persistent SMS | Message “test” survived VM quit/reboot and showed again |
| APK manifest parse | F-Droid 2.0.3: `org.fdroid.fdroid`, version 2.0.3 (2000053), minSdk 24, target 37, launchable activity found, 30 permissions |
| APK DEX metadata | 973 ZIP entries, classes.dex verified (Adler-32), 11,168 classes, 65,003 methods, 62,734 strings |
| APK install | Installed to `/data/apps/org.fdroid.fdroid`; 12.7 MB base.apk + info.txt |
| APK persistence | Installed package listed after clean reboot in APK Installer and Settings → Apps |
| File Manager | `/data` browsing; media/F-Droid.apk launch; 128 MiB ext4 statistics |
| Holo Light | Live switch; Settings light background, dark action bar with white title |
| Simulated LTE drop | Status bars/ LTE disappeared, “No service” shade header, network notification and toast |
| Reboot data disk | SMS thread, APK install and settings survived reboot |
| Browser local pages | flow://start → Welcome page, links, headings, URL bar, scroll |
| Gallery | Albums, grid, full-screen image fit, swipe navigation |
| Music | Library, playing/paused state, next/previous/play/pause controls, progress |
| Settings scrolled pages | Main, Apps, Mobile network, Storage, Display, Simulation, Power, About |
| Holo dropdown selector | Preferred network menu LTE/3G/2G opened; selecting 3G updated the field and status-bar technology |
| VM snapshot creation | `tools/vm-snapshot.sh` produced a raw demo disk + metadata |
| Roboto rasterization | Crisp Regular/Medium/Light/Thin text in screenshots |
| Input harness | Second QEMU serial channel drives deterministic taps/drags through the normal UI path |

## Known limitations / unverified in this run

- Audible audio. The guest loads the HDA/ALSA modules and QEMU provides the
  virtual Intel HDA card, but Music/ringtone PCM output is not wired in 1.0.
  Host backend is `none` in the automated runner.
- Android application execution. APKs are parsed/installed only; no Activity,
  View or Dalvik runtime. See `docs/APK_COMPAT.md`.
- APK uninstall UI was implemented but not exercised in this run.
- Browser HTTP fetching was not exercised against a live HTTP server; local
  `flow://` rendering is verified. TLS is intentionally unsupported.
- Wallpaper application and Settings wallpaper picker were not screenshot-tested.
- Alarm firing, timer expiry, and file rename/delete context menus were not
  exercised end-to-end.
- Automatic incoming SMS/call timers and Restore signal were not separately
  screenshot-tested; manual incoming call and signal drop were.
- Snapshot restore was not exercised; snapshot creation succeeded.
- UEFI boot is not supported by the ISO. It is BIOS El Torito only because
  `mtools` is absent; no global package was installed.
- Headless QMP/VNC absolute mouse motion does not route reliably enough for
  deterministic UI taps; automated testing uses the optional second-serial
  virtual touch channel. Absolute QMP events did validate the cursor overlay at
  720p. Desktop pointer interaction and the 480p cursor overlay remain open.
- HTTPS/TLS is not implemented; the real-link probe and Browser test use plain
  HTTP. Wi-Fi and LTE remain simulations.
- The 480p mode is a software-scaled 720 × 1280 layout; small text is softer
  than native 720p.
- Holo styling is grounded in AOSP 4.0.4 resources, but custom flowOS-only
  panels (simulation widgets, media surfaces, launcher widgets) remain original
  interpretations. Not every secondary screen was screenshot-tested in light
  theme or at 480p after the pass.

## Useful commands

```bash
bash tools/build.sh
bash tools/mkinitramfs.sh
bash tools/build.sh probe
bash tools/apk-probe-run.sh tests/apks/F-Droid-2.0.3.apk
FLOWOS_EPHEMERAL=1 python3 tools/vmctl.py start
FLOWOS_EPHEMERAL=1 python3 tools/vmctl.py start 480p
python3 tools/vmctl.py tap 360 1050
python3 tools/vmctl.py drag 360 900 360 650
python3 tools/vmctl.py shot .tmp/shot.ppm
python3 tools/vmctl.py quit
bash tools/run-gui.sh 480p
bash tools/run-iso-gui.sh 480p
bash tools/mkiso.sh
```

## Screenshots

Captured directly from QEMU with QMP `screendump`:
`docs/screenshots/01-lock-screen.png` … `18-dropdown-open.png` at 720×1280,
plus `19-480p-lock-screen.png` and `20-480p-home.png` at 480×854. Real-network
and cursor captures are `21-wired-network.png`, `22-http-browser.png`,
`23-mouse-cursor.png` and `24-480p-wired-network.png`. The Holo pass added
`25-browser-holo-light.png` and `26-holo-theme-dialog.png`; 01-18 and 21-23
were refreshed from the updated build.
