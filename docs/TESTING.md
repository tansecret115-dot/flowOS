# Testing and observed results

Run date: 2026-12-24. Host: Manjaro Linux x86_64 with KVM; QEMU 11.1.3;
guest boot kernel 6.12.117. Guest displays 720 × 1280 and 480 × 854 XRGB8888;
the 480p panel presents the same 720 × 1280 logical UI at 2/3 scale.

## Build artifacts

| Artifact | Result |
|---|---|
| `build/flowd` static system server | built, 4.3 MiB (v1.0.4 audit build) |
| `build/initramfs.img.gz` | built, 7.1 MiB, executable bits verified inside archive |
| `dist/flowOS-1.0-x86_64.iso` | rebuilt, 22 MiB, ISO-9660 bootable |
| `dist/flowOS-1.0-data-blank.img.gz` | 137 KiB gzip; blank 128 MiB ext4 disk |
| `dist/flowOS-1.0-demo-holo-light-apk.raw.gz` | 21 MiB gzip; tested demo snapshot |

Source and docs are committed; the ISO and data images are GitHub release assets.

## Holo fidelity audit (this run)

Every app and system screen was captured on the final build. The full screen
checklist with coverage per mode is in [`VERIFICATION.md`](VERIFICATION.md);
contact sheets are in `docs/screenshots/verify/`.

| Test | Observed |
|---|---|
| AOSP source alignment | Rechecked `android-4.0.4_r2.1` `colors.xml`, `themes.xml`, `styles.xml`, `dimens.xml`, `alert_dialog_holo.xml`, `screen_action_bar.xml`, `keyguard_screen_tab_unlock.xml`, `MultiWaveView.java`, `LockScreen.java`, SystemUI xhdpi bitmaps |
| Holo Light action bar | Settings → Display → Theme → Holo Light renders `ab_solid_light_holo` `#dddddd` bar, black title, 40% black action icons, `#d2d2d2` bottom rows and drop shadow (verified 720p/480p) |
| AlertDialog | 64dp (128px) title area, 22sp blue title, 2dp blue divider, 18sp message, 48dp full-width equal-weight borderless button bar; verified theme, screen-lock and contact-delete dialogs in dark and light |
| Popup/overflow menu | 18sp labels, 48dp (96px) rows, 250dp panel, blue check; verified Browser overflow dark/light at 720p and 480p |
| SeekBar | Holo scrubber thumb: 60% `#33b5e5` halo with solid cyan centre; pressed rim style; verified in Settings Display/Sound and Music player |
| Action-bar tabs | 48dp (96px) stacked row, `#111111` surface, full-width blue selected indicator, vertical dividers; verified Phone (3 tabs) and Clock (4 tabs) |
| Navigation glyphs | Traced from SystemUI 160×96 xhdpi bitmaps: U-turn Back arrow, closed pentagon Home (no eaves), overlapping-sheet Recents; verified at 720p and 480p |
| AOSP drawables | Bundled unmodified AOSP 4.0.4 xhdpi PNGs: app launcher icons, `stat_sys_signal_*`, `stat_sys_battery_*`, notification icons, quick-settings/clear, action-bar, QSB, Settings preference glyphs and `ic_lockscreen_*` handle/targets; used on final build and visible in refreshed captures |
| Lock screen layout | AOSP right-aligned thin clock/date/owner; MultiWave outer ring radius 270px at (360, 1098); real 216×216 AOSP handle and camera/unlock normal/activated target drawables; carrier bottom; verified initial, camera-active and unlock-active states |
| Lock screen gestures | Drag handle right to unlock target → launcher; drag handle left to camera target → unlocks and opens Gallery; target snaps and glows while dragged; verified 720p and 480p |
| Gallery albums scroll | Third ("Screenshots") album scrolls into view instead of being clipped under the nav bar; verified |
| Clock alarm editor | AM/PM toggle, HOUR/MINUTE labels and steppers no longer overlap; selected AM/PM shows blue underline; verified 720p and 480p |
| APK details layout | Details screen scrolls; Uninstall moved to end of scroll content so it no longer overlaps the permissions list; verified on the F-Droid demo disk |
| Holo Dark vs Light audit | All theme-aware screens captured in both themes: every Settings page, People list/detail/edit/search/dialogs, Browser page/menu, File Manager browse/menu/properties, APK Installer, About flowOS; Phone, Messaging, Calculator, Clock, Gallery and Music confirmed to retain Holo Dark |
| 480p matrix | All app roots plus Settings main/Wi-Fi/Wired/Mobile/Display, dropdown, theme dialog, shade, recents, power menu, OCR-free readable labels verified at 480×854; light and dark theme pages captured |
| 480p lower Settings | All lower secondary Settings pages captured at 480×854 in dark and light: Apps, App info, Security + dialog, Owner, Language, Backup, Date & time, Simulation, Test numbers, Power, About phone; all top Settings pages also captured at 480p light |
| Modal overlay tap fix | Menu and dialog items now activate on release via `UI::overlayTap`; fixes confirmation dialogs opened from long-press menus being immediately dismissed by the still-pressed pointer (verified with File Manager Delete) |
| DPI scaling regression | 480p screenshots are 480×854 with the same logical layout; input coordinates stay logical (virtual-touch) and QMP pointer events were also validated at 480p (ISO drag-unlock + cursor) |
| Existing regression checks | Direct kernel/initramfs and BIOS ISO boot to the lock screen at 720p and 480p; lock ring unlock; launcher; drawer; shade; recents; power menu; Phone call log/contacts; calculation 7+5=12 and history; Messaging keyboard; Gallery viewer; Music player; File Manager; APK details |

## Functional verification (carried forward and rechecked)

| Test | Observed |
|---|---|
| Direct kernel + initramfs boot | Reached flowOS lock screen at 720×1280 |
| BIOS ISO boot (720p) | Final ISO GRUB → kernel → flowOS lock screen; unlocked to launcher via QMP pointer drag; compositor cursor visible |
| BIOS ISO boot (480p) | Final ISO booted 480×854; serial logged `480p display 480x854, logical 720x1280 (scaled)`; lock screen and QMP drag unlock to launcher verified |
| 480p virtual-touch input | Logical virtual-touch coordinates drive the scaled panel; lock drag `360,1098 → 600,1098` unlocked |
| Real QEMU DHCP | `eth0` up, lease 10.0.2.15, gateway 10.0.2.2, DNS 10.0.2.3 |
| Wired network Settings | Link, IPv4, gateway, DNS, MAC, traffic counters and test button rendered at 720p and 480p |
| Browser HTTP | Browser loaded `http://10.0.2.2:8000/` through QEMU NAT; title `UA Probe` rendered |
| Browser UA spoof default | Probe server logged `GET / UA=Mozilla/5.0 (Linux; U; Android 4.0.4; en-us; Galaxy Nexus Build/IMM76I) AppleWebKit/534.30 (KHTML, like Gecko) Version/4.0 Mobile Safari/534.30` |
| Browser UA toggle | Overflow menu's checked **Galaxy Nexus UA** item toggled off; Reload logged `GET / UA=flowOSBrowser/1.0 (Holo)` |
| Action-bar callbacks | Overflow, Reload, Search, Add, Save and Delete callbacks active |
| Lock screen camera target | Drag to left target showed glowing white camera disc; release unlocked and opened Gallery |
| Call flow | Keypad dial → active simulated call screen with mute/speaker and red end-call control; ended call appears in Call log |
| Incoming call | Triggered via Settings → Simulation in the 720p test session; incoming call UI rendered with decline/answer controls |
| Messaging keyboard | Thread compose field opened on-screen keyboard; period/colon/symbol layers used to type the HTTP probe URL and submit |
| Calculator | 7 + 5 = 12; history screen listed `7+5` and `12` |
| File Manager create/rename/delete | Created `zztest` via on-screen keyboard, renamed to `zzrenamed`, deleted through long-press menu → confirmation dialog; toast `Deleted zzrenamed` and row removed (720p and 480p) |
| Clock timer expiry | 1-minute timer started, reached 00:00 with `Timer complete` + `Timer finished` toast, Reset returned to 05:00 |
| Alarm firing | Alarm scheduled for next UTC minute displayed `SIMULATED ALARM` at 9:41; Dismiss returned to Clock alarm list |
| APK inspector | Demo disk: F-Droid installed package opens scrollable details; manifest, permissions, DEX metadata and Uninstall button render |
| APK uninstall | Uninstall from APK details → confirmation dialog → `APK uninstalled` toast; `/data/apps` verified empty in File Manager |
| Persistent data | Demo disk (installed APK, messages, contacts) booted on final build without data migration issues |
| Browser local pages | `flow://start` and links render, scroll and navigate |
| Theme persistence | Holo Light selection persists in `/data/system/settings.txt`; lock/unlock retains it |
| Simulated LTE drop | "Drop signal" produced no-service status icons, header-free signal loss and notifications; 08 screenshot refreshed |

## Known limitations / unverified in this run

- Audible audio. HDA/ALSA modules load and QEMU provides Intel HDA, but Music
  and ringtone PCM output is not wired in 1.0. Host backend is `none`.
- Android application execution. APKs are parsed and installed only; no
  Activity, View or Dalvik runtime. See `docs/APK_COMPAT.md`.
- Factory data reset and APK install-from-file UI were not re-exercised after
  the final build; uninstall, file create/rename/delete were.
- HTTPS/TLS and JavaScript are not implemented in Browser; the HTTP probe is
  plain HTTP.
- Alarm firing/dismissal and timer expiry were tested; alarm Snooze 5-minute
  re-fire, automatic simulation timers (incoming SMS/call), and snapshot
  restore were not separately screenshot-tested.
- UEFI boot is not supported by the ISO. It is BIOS El Torito only because
  `mtools` is absent.
- Headless VNC pointer events were unreliable for deterministic taps; the
  second-serial virtual-touch channel is used for UI automation. QMP absolute
  pointer events do route and produce the compositor cursor at both 720p and
  480p; the ISO tests used them for drag-unlock.
- The 480p mode is a software-scaled 720 × 1280 layout; small text is softer.
- flowOS-only apps/widgets with no AOSP counterpart (File Manager, APK
  Installer, About flowOS, simulation/carrier panel, People/Music widgets,
  generated media art) remain original Holo-styled interpretations.
- 480p now covers every Settings page in both themes plus all app roots and
  core system overlays; long-tail modal sub-screens are verified at 720p.

## Useful commands

```bash
bash tools/build.sh
bash tools/mkinitramfs.sh
bash tools/build.sh probe
bash tools/mkiso.sh
FLOWOS_EPHEMERAL=1 python3 tools/vmctl.py start
FLOWOS_EPHEMERAL=1 python3 tools/vmctl.py start 480p
python3 tools/vmctl.py drag 360 1098 600 1098   # unlock target
python3 tools/vmctl.py drag 360 1098 120 1098   # camera target
python3 tools/vmctl.py shot .tmp/shot.ppm
python3 tools/vmctl.py quit
bash tools/run-gui.sh 480p
bash tools/run-iso-gui.sh 480p
```

## Screenshots

Direct QEMU framebuffer captures are in `docs/screenshots/`. Files `01`–`36`
are refreshed from the final build, and `docs/screenshots/verify/` holds
labelled contact sheets of the complete 720p dark, 720p light, full 480p
Settings/app and functional-path matrices. See [`SCREENSHOTS.md`](SCREENSHOTS.md)
and [`VERIFICATION.md`](VERIFICATION.md).
