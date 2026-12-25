# flowOS 1.0

flowOS is an independent, Holo-first operating system for the x86_64 virtual
machine. It recreates the Android 4.0 Ice Cream Sandwich / Galaxy Nexus
experience with a custom compositor, a from-scratch Holo design system, and a
complete software-simulated cellular environment.

It is **not Android**, does not boot on a physical Galaxy Nexus, and never uses
real cellular hardware. Calls, SMS, signal strength, LTE registration and
carrier data are simulated by flowOS itself. QEMU user networking remains a
separate, ordinary internet link.

Source and release downloads: <https://github.com/tansecret115-dot/flowOS>

![Lock screen](docs/screenshots/01-lock-screen.png)

| | |
|---|---|
| ![Home](docs/screenshots/02-home.png) | ![App drawer](docs/screenshots/03-app-drawer.png) |
| ![Holo Dark Settings](docs/screenshots/04-settings-holo-dark.png) | ![Holo Light Settings](docs/screenshots/05-settings-holo-light.png) |
| ![Messaging](docs/screenshots/06-messaging-keyboard.png) | ![Incoming/active call](docs/screenshots/07-active-call.png) |
| ![Simulated LTE loss](docs/screenshots/08-simulated-lte-loss.png) | ![APK Installer](docs/screenshots/09-apk-inspector.png) |
| ![480p lock screen](docs/screenshots/19-480p-lock-screen.png) | ![480p home](docs/screenshots/20-480p-home.png) |
| ![Wired network](docs/screenshots/21-wired-network.png) | ![HTTP browser](docs/screenshots/22-http-browser.png) |
| ![Mouse cursor](docs/screenshots/23-mouse-cursor.png) | ![480p wired network](docs/screenshots/24-480p-wired-network.png) |
| ![Holo Light browser](docs/screenshots/25-browser-holo-light.png) | ![Holo theme dialog](docs/screenshots/26-holo-theme-dialog.png) |
| ![Launcher widgets](docs/screenshots/37-launcher-widgets.png) | ![Factory reset dialog](docs/screenshots/38-factory-reset-dialog.png) |
| ![Alarm snooze re-fire](docs/screenshots/39-alarm-snooze-rering.png) | ![Automatic incoming call](docs/screenshots/40-auto-incoming-call.png) |
| ![AOSP Phone dialer](docs/screenshots/42-phone-dialer.png) | ![Phone call log](docs/screenshots/43-phone-call-log.png) |
| ![AOSP Calculator](docs/screenshots/44-calculator.png) | ![Messaging thread](docs/screenshots/45-messaging-thread.png) |
| ![MMS attach chooser](docs/screenshots/46-mms-attach.png) | ![Sent MMS](docs/screenshots/47-mms-sent.png) |
| ![Calculator advanced pad](docs/screenshots/48-calculator-advanced.png) | ![APK install confirm](docs/screenshots/49-apk-install-confirm.png) |
| ![DeskClock](docs/screenshots/50-clock-desk.png) | ![Alarms](docs/screenshots/51-clock-alarms.png) |
| ![Set time picker](docs/screenshots/52-clock-time-picker.png) | ![Alarm alert](docs/screenshots/53-clock-ringing.png) |
| ![Gallery album picker](docs/screenshots/54-gallery-albums.png) | ![Gallery viewer](docs/screenshots/55-gallery-viewer.png) |
| ![Music artists](docs/screenshots/56-music-artists.png) | ![Music songs](docs/screenshots/57-music-songs.png) |
| ![Clock settings](docs/screenshots/58-clock-settings.png) | ![Install blocked](docs/screenshots/59-apk-install-blocked-480p.png) |
| ![MMS video attachment](docs/screenshots/60-mms-video-attachment-480p.png) | ![Parse error](docs/screenshots/61-apk-parse-error-480p.png) |
| ![Clock alarm volume](docs/screenshots/62-clock-alarm-volume.png) | ![APK install failed](docs/screenshots/63-apk-install-failed.png) |
| ![24-hour time picker](docs/screenshots/64-time-picker-24h-480p.png) | ![APK uninstall finished](docs/screenshots/65-apk-uninstall-480p.png) |
| ![Time picker keyboard](docs/screenshots/66-clock-time-keyboard.png) | ![Time picker wheel drag](docs/screenshots/67-clock-time-large-drag.png) |
| ![flowOS installer](docs/screenshots/68-installer-welcome.png) | ![Installer confirmation](docs/screenshots/69-installer-confirm.png) |
| ![Installer progress](docs/screenshots/70-installer-progress.png) | ![Installer complete](docs/screenshots/71-installer-complete.png) |
| ![480p installer](docs/screenshots/72-installer-480p.png) | ![Hardware keyboard input](docs/screenshots/73-keyboard-input.png) |
| ![Android boot animation gray](docs/screenshots/74-boot-android-gray.png) | ![Android boot animation shine](docs/screenshots/75-boot-android-shine.png) |
| ![ICS edge glow dark](docs/screenshots/76-overscroll-glow-dark.png) | ![ICS edge glow light](docs/screenshots/77-overscroll-glow-light.png) |

## Current release status

Validated in QEMU/KVM:

- Boot from the direct development kernel/initramfs path **and** from the
  bootable BIOS ISO.
- Galaxy Nexus 720 × 1280 portrait display **and** a 480 × 854 boot mode that
  scales the same Holo layout; lock screen, launcher, app drawer, status bar,
  notification shade, software navigation bar, recents and power menu in both.
- Persistent ext4 data disk across clean shutdown and reboot.
- Simulated outgoing/incoming/missed calls, active call timer and persistent
  call log.
- Simulated SMS send/delivery, contact auto-reply, incoming notifications and
  persistent message history; AOSP Mms 4.0.4 conversation UI and simulated
  MMS attachments (picture preview, editor strip, details, persistence).
- Simulated LTE signal loss, status-bar loss, and network-state notification.
- Real QEMU NAT networking: DHCP lease, live `eth0`/IP/gateway/DNS state in
  **Settings → Wired network**, an on-demand DNS+HTTP probe, and real HTTP page
  loading in the Browser (`http://example.com` tested).
- Detected mouse/tablet devices get a compositor-drawn pointer; touch and
  virtual-touch input remain cursor-free.
- **Holo / Android 4.0.4 fidelity pass** aligned with AOSP Holo resources:
  exact Holo Dark/Light color tokens (including the real `ab_solid_light_holo`
  light action bar and the `Theme.Holo.Light.DarkActionBar` variant used by
  Messaging), Holo switches with slanted thumbs, Holo
  buttons/checkboxes/radios/seekbars, blue list press/selection states, 18sp
  Setting rows, AOSP-proportioned AlertDialogs (64dp title area, 22sp blue
  title, 2dp divider, 48dp equal-width button bar), 18sp/48dp popup menus,
  48dp AOSP action-bar tabs, 52dp shade header with sliders/clear-X icons,
  real AOSP xhdpi app/status/action/Settings/lock/MMS/Phone/Calculator
  drawables (Apache 2.0), blue status-bar clock, nav glyphs traced from
  SystemUI bitmaps, and an AOSP MultiWave lock screen with right-aligned clock
  and camera/unlock drag targets.
- **AOSP 4.0.4 app layout ports:** Phone Dialtacts icon-tab dialer with
  180×125 keypad digit assets, call log and `call_card`/`incall_touch_ui`
  in-call screen with real `picture_unknown` photo, red end-call row and
  MultiWave answer/decline/SMS incoming targets; Messaging
  `Theme.Holo.Light.DarkActionBar` white list/thread with AOSP divot tails,
  avatars, 16sp body, attachments and Holo Attach chooser; Calculator
  `Theme.Holo.NoActionBar` 3:1.5:10 layout with real 9-patch keys,
  DELETE/CLR, overflow and advanced pad; AOSP PackageInstaller
  `install_confirm` → Installing… → Application installed flow.
- **AOSP 4.0.4 Clock/Gallery/Music ports:** full-screen desk clock over dimmed
  wallpaper with 92dp clock/20dp AM-PM and clickable `Alarm set` line;
  Alarms screen with Add alarm row, 68dp checkbox/time/label/repeat rows,
  long-press on/off/edit/delete menu and delete dialog; Set alarm preference
  editor with Time/Repeat/Ringtone/Vibrate/Label and Cancel/Delete/OK bar,
  AOSP TimePickerDialog NumberPicker (hour/minute/AM-PM SMALL EditText +
  real `numberpicker_up/down_*_holo_dark` chevrons + `numberpicker_selection_
  divider` 9-patches, centre-tap text entry with select-all highlight and
  AOSP LatinIME 4-column numeric keypad, input filtering, Enter/focus-loss
  commit, Cancel discard, drag-expanded LARGE five-row wheel settling back
  to SMALL, 11↔12 AM/PM flip, 24-hour two-wheel mode), repeat/ringtone dialogs
  and Clock Settings
  (alarm volume SeekBar 0–7, snooze duration, silence, auto-silence, volume
  buttons, default ringtone); AOSP `alarm_alert_fullscreen_bg` ringing panel
  with 80dp clock, Snooze and Dismiss; `repeatDays` bitmask with one-shot
  disable on dismiss. GalleryPicker
  2-column 148dp album cards, 3-column 92dp ImageGallery grid, ViewImage viewer
  with AOSP arrow overlays/slideshow/Details. Old-Music 4.0.4 64dp top
  TabWidget (Artists/Albums/Songs/Playlists), expandable artists/albums,
  64dp track rows and now-playing bar, and `audio_player.xml` player with
  album border art, shuffle/repeat column, info rows, transport bar and
  green-gradient seekbar.
- Action-bar callbacks work for overflow, search, add, save, reload and delete
  controls.
- Browser defaults to a Samsung Galaxy Nexus Android 4.0.4 user agent, with a
  persistent overflow-menu toggle back to `flowOSBrowser/1.0 (Holo)`.
- Functional path checks on the final build: alarm scheduling/ringing/dismiss
  with 5-minute configurable Snooze re-fire, repeat-days filtering and
  one-shot auto-disable, 1-minute timer expiry/reset, File Manager
  create/rename/delete with confirm dialog, AOSP PackageInstaller
  install_confirm → indeterminate Installing… → Application installed (and
  Application not installed failure result), AOSP
  UninstallerActivity/UninstallAppProgress uninstall flow from Settings App
  info and APK Installer, Install blocked and Parse error dialogs, NumberPicker
  SMALL/EditText/chevron/numeric-keypad text entry, drag wheel, 12h/24h
  selection, alarm volume dialog persistence, MMS
  picture/video/audio attachment compose/send/details, incoming-call MultiWave
  answer and respond-via-SMS, automatic simulated SMS/call timers, factory
  data reset (full `/data` wipe + reboot), offline snapshot/restore with sha256
  match, incoming/active calls, LTE drop/restore and HTTP UA probe.
- **Android-x86-style flowOS installer** on the boot ISO: GRUB menu entry
  **Install flowOS to hard disk** launches a Holo Dark wizard that detects the
  target virtio/SCSI disk, confirms the destructive action, creates an MBR
  partition table with one bootable Linux partition, installs GRUB 2 BIOS boot
  images (boot.img in the MBR + embedded core.img in the MBR gap), formats the
  partition with BusyBox mke2fs (label `flowOS`, ext2 format mounted by the
  ext4 driver), copies the kernel, initramfs and `/boot/grub/grub.cfg`, seeds
  the persistent data layout and reboots. Installed disks boot flowOS directly
  and mount `/dev/vda1` as `/data`. Verified at 720p and 480p, including
  reboot/power-off and booting the installed disk without the ISO.
- **Correct desktop keyboard mapping:** evdev key codes are mapped with an
  explicit US QWERTY table (`KEY_Q..KEY_P`, `KEY_A..KEY_L`, `KEY_Z..KEY_M`),
  fixing `z` producing `o` and restoring all letters, digits, shifted symbols,
  Caps Lock, keypad digits and Delete; verified with physical QEMU key events
  (`zebra`, `zebra boxing`, `zebraFLOWZ`, `!@#`).
- **Android 4.0.4-style boot animation:** black screen with an original
  `flowos-logo-mask.png` wordmark over the unmodified AOSP
  `android-logo-shine.png` texture and the exact `BootAnimation::android()`
  shine-offset formula — the gray **flowOS** wordmark has a moving highlight
  sliding left to right that turns it white, shown at 720p and 480p before the
  lock screen.
- **Holo ICS polish:** Android 4.0 edge-glow (Holo blue gradient) when
  overscrolling lists past the top/bottom, scrollbars that fade out ~1s after
  scrolling, and a flat Holo app-info header in APK Installer instead of a
  rounded card.
- Holo Dark and Holo Light switching.
- Real APK inspection: F-Droid 2.0.3 container, binary manifest, permissions,
  DEX metadata, install to `/data/apps`, and persistence across reboot.
- BIOS ISO boot to the flowOS lock screen and hard-disk installation.

## Virtual machine profile

- QEMU q35 + KVM, 2 vCPU, 512 MiB RAM
- 720 × 1280 or 480 × 854 portrait VGA/bochs DRM display, selected at boot
- PS/2 + USB keyboard, USB tablet pointer, optional virtual touch serial channel
- virtio-blk persistent 128 MiB ext4 data image
- Intel HDA virtual audio card
- e1000 + QEMU user-mode NAT with DHCP/DNS for real HTTP (separate from the simulated LTE radio)

## Display modes

The UI is authored once at the Galaxy Nexus 720 × 1280 layout and adapted to
the panel selected for the VM:

| Boot choice | Physical panel | Rendering |
|---|---|---|
| `720p` | 720 × 1280 | native 1:1 Holo layout |
| `480p` | 480 × 854 | 2/3 aspect-fit scale with a one-pixel letterbox |

QEMU fixes the VGA panel size before the guest starts, so the mode is selected
when the VM launches rather than inside Android. The interactive launchers show
a ten-second boot menu:

```text
flowOS 1.0 - display mode
  1) 720p  - 720 x 1280  Galaxy Nexus native (recommended)
  2) 480p  - 480 x 854   scaled Holo UI
```

Skip the menu with an argument or environment variable:

```bash
bash tools/run-gui.sh 480p
FLOWOS_MODE=480p bash tools/run-iso-gui.sh
FLOWOS_MODE=480p python3 tools/vmctl.py start
```

`480p` is still a 720 × 1280 logical UI rendered into a 480 × 854 framebuffer;
pointer input is mapped back to logical coordinates. It is not a second
hand-tuned layout, so small text is softer than at native 720p.

## Holo / Android 4.0 fidelity

The Holo implementation is grounded in AOSP `android-4.0.4_r2.1` resources rather
than generic dark-blue styling. See [`docs/HOLO.md`](docs/HOLO.md) for the token
table and source files, and [`docs/VERIFICATION.md`](docs/VERIFICATION.md) for the
screen-by-screen 720p/480p verification matrix. Highlights:

- Dark `#222222` action bars with top highlight, 3px `#33b5e5` divider and AOSP
  action-bar drawables; Holo Light uses the real `#dddddd`
  `ab_solid_light_holo` action bar with black title/icons and drop shadow;
  18sp Roboto Medium titles, AOSP chevron up indicator and three-square
  overflow icon.
- AOSP `#f3f3f3`/`#bebebe` dark-theme text and `#000000`/`#323232` light-theme
  text; `#33b5e5`/`#0099cc` blue accents; translucent blue list press/selection.
- Holo 2dp-radius switch tracks with slanted parallelogram thumbs
  (`#0099cc` when on), grey-outline/blue-tick checkboxes, Holo radios and
  scrubber-halo SeekBars.
- Holo AlertDialogs (`#282828`/`#f5f5f5` panels, 64dp title area, blue 22sp
  title, 2dp blue title divider, 18sp message, 48dp equal-width borderless
  button bar) and 18sp / 48dp-row overflow menus (`#303030` / `#ffffff`).
- 48dp stacked action-bar tabs with `#111111` surface, full-width blue selected
  indicator and vertical dividers; 52dp notification-shade header with blue
  date, quick-settings sliders and clear-all X, 2dp blue rule and 65dp
  notification rows with large icons.
- AOSP SystemUI status/nav bar conventions: real AOSP `stat_sys_signal_*`,
  `stat_sys_battery_*` and notification drawables, muted 18dp notification
  icons, 16dp blue clock; 80dp nav buttons at centers 160/360/560 with glyphs
  traced from the AOSP xhdpi bitmaps (curved back arrow, closed pentagon
  house, overlapping sheets).
- AOSP ICS lock screen: right-aligned thin clock/date/owner, MultiWave outer
  ring, real AOSP `ic_lockscreen_handle_*` and unlock/camera target drawables
  (normal and glowing activated discs); swipe right to unlock, swipe left to
  open Gallery.
- Bundled AOSP Android 4.0.4 drawables: launcher icons for Phone, People,
  Messaging, Browser, Calculator, Clock, Gallery, Music, Settings and Camera;
  Settings preference glyphs; action-bar and Quick Search Bar icons; status,
  notification, lock-screen/incoming-call targets; Mms bubbles/avatars/
  attachment icons; Phone dialpad digits/tabs/in-call icons; Calculator
  9-patch keys. All under Apache 2.0 (`assets/icons/README-AOSP.txt`);
  flowOS-only apps/widgets retain original Holo-styled artwork.
- AOSP PreferenceCategory styling replaces flowOS tinted notice bands in
  Wired network, Mobile network, Simulation and APK Installer.
- flowOS-only apps/widgets aligned to Holo metrics: File Manager 17sp/13sp
  rows and 26px properties; APK Installer 17sp title/12sp metadata/12sp rows;
  About flowOS 24sp heading/13sp body/rows; launcher Music 4x1 widget with AOSP
  previous/play/next icons, and People/carrier widget Holo typography; popup
  menus use AOSP action glyphs and primary-text labels.
- Long-tail modal subscreens captured at 480p, and the final audit exercises
  automatic simulation SMS/call timers, alarm Snooze re-fire and factory reset
  (`docs/VERIFICATION.md`).
- Holo spinner/dropdown, underlined text fields with end ticks and blue focus.
- Stock-ICS app theming split: Settings, People, Browser pages, APK Installer,
  File Manager and About follow Holo Dark/Light; Messaging uses the fixed
  Holo Light + dark action-bar theme of AOSP Mms; Phone, Calculator, Clock,
  Gallery and Music retain Holo Dark as their ICS counterparts did.
- Browser HTTP requests identify as a Samsung Galaxy Nexus on Android 4.0.4
  (`Build/IMM76I`) by default; the overflow menu's checked **Galaxy Nexus UA**
  item restores the flowOS Browser UA.

## Real and simulated networking

QEMU's e1000 NIC and user-mode NAT provide a real IPv4 link. The initramfs
obtains a DHCP lease (with a static `10.0.2.15` QEMU fallback), and
**Settings → Wired network** shows the interface, IPv4 address, gateway, DNS,
MAC and traffic counters. Its **Test internet** action resolves `example.com`
and performs an HTTP request through the real link. The Browser uses the same
link for `http://` pages.

The status-bar LTE radio, calls, SMS, Wi-Fi scan and mobile-data counters remain
simulations. HTTPS/TLS is not implemented. The wired link requires QEMU's
user-mode network backend, which the supplied runners enable.

## Quick start

All project files stay inside `~/hfsync/flowOS`.

```bash
cd ~/hfsync/flowOS

# Build the system server.
bash tools/build.sh

# Package kernel modules, system UI, apps and assets.
bash tools/mkinitramfs.sh

# Create a blank persistent data disk (128 MiB ext4).
bash tools/mkdata.sh

# Headless development boot and screenshot (720p default).
FLOWOS_EPHEMERAL=1 python3 tools/vmctl.py start
python3 tools/vmctl.py shot .tmp/flowos.ppm
python3 tools/vmctl.py quit

# Headless 480p boot.
FLOWOS_MODE=480p FLOWOS_EPHEMERAL=1 python3 tools/vmctl.py start 480p

# Interactive QEMU windows; both prompt for 720p or 480p.
bash tools/run-gui.sh       # direct kernel/initramfs boot
bash tools/run-iso-gui.sh   # boot the release ISO with persistent data

# Release ISO (BIOS El Torito).
bash tools/mkiso.sh
```

Release artifacts (published as GitHub release assets; the images are not
committed to Git):

- `dist/flowOS-1.0-x86_64.iso` – bootable BIOS ISO containing GRUB, kernel and
  initramfs.
- `dist/flowOS-1.0-data-blank.img.gz` – compressed blank 128 MiB ext4 data
  disk. Decompress and attach it for persistence.
- `dist/flowOS-1.0-demo-holo-light-apk.raw.gz` – compressed tested demo state
  (Holo Light, one installed APK, demo messages). Decompress and restore with
  `bash tools/vm-restore.sh demo-holo-light-apk` while the VM is stopped.
- `dist/SHA256SUMS` – checksums for the release assets.

The working disk `vm/disks/data.raw` is intentionally **not** a release asset;
it may contain local VM state.

Run the ISO with persistent data through the project runner:

```bash
bash tools/run-iso-gui.sh 720p   # native
bash tools/run-iso-gui.sh 480p   # scaled panel
```

### Android-x86-style installer

Boot the ISO and choose **Install flowOS to hard disk (Android-x86 style)** in
the GRUB menu, or press Down/Enter quickly during the 5-second menu timeout.
The installer:

1. Detects the attached virtio/SCSI hard disk (for example `/dev/vda`, 128 MB).
2. Shows an installation plan and a destructive confirmation.
3. Creates an MBR partition table with one bootable Linux partition (`/dev/vda1`).
4. Writes GRUB 2 BIOS `boot.img` into the MBR and embeds `disk-core.img` in the
   MBR gap, with prefix `(hd0,msdos1)/boot/grub`.
5. Formats `/dev/vda1` with BusyBox `mke2fs` (label `flowOS`; ext2 format that
   the kernel's ext4 driver mounts via `CONFIG_EXT4_USE_FOR_EXT2`).
6. Copies `/boot/flowos-kernel-x86_64`, `/boot/initramfs.img.gz` and writes
   `/boot/grub/grub.cfg` (menu entry **flowOS 1.0 (Holo)**), and seeds
   `/system /apps /media /contacts /messages /calllog`.
7. Offers **Reboot** or **Power off**. Remove the ISO from the boot order and
   boot the target disk to start flowOS from the hard disk.

The GRUB menu timeout is 5 seconds. The installer is Holo Dark at 720×1280 and
scale-rendered at 480×854. The target disk is not mounted when booting with
`flowos.installer=1`. Installed disks use the same initramfs: `boot/init`
prefers `/dev/vda1` (or `/dev/sda1`) when an MBR partition exists and falls back
to bare `/dev/vda` for live/blank data disks. Use **Power off** or **Reboot**
or close QEMU after the **Installation complete** screen; the installer is
single-disk (whole disk is erased) and BIOS/MBR only (no UEFI, no dual-boot
preservation).

On a normal POSIX filesystem the equivalent raw QEMU command is:

```bash
qemu-system-x86_64 \
  -machine q35,accel=kvm -m 512 -smp 2 \
  -cdrom dist/flowOS-1.0-x86_64.iso \
  -drive file=vm/disks/data.raw,format=raw,if=virtio \
  -device VGA,xres=720,yres=1280 \
  -device qemu-xhci -device usb-tablet \
  -display gtk,show-cursor=off
```

Use `-device VGA,xres=480,yres=854` for the 480p mode. The physical panel must
be chosen in the QEMU command; a guest kernel `video=` override cannot resize
the std VGA device.

The ISO is BIOS-only. EFI packaging requires `mtools`, which is not installed;
nothing was globally installed to work around it.

## Using flowOS

- Drag the lock handle right onto the unlock target to unlock, or left onto the
  camera target to unlock and open Gallery.
- Draw down from the status bar (or tap it) for notifications.
- Back, Home and Recent Apps are the three software navigation buttons.
- Hold Home for the device power menu: Airplane mode, Power off, Reboot.
- **Settings → System → Simulation** triggers incoming calls/SMS, drops or
  restores the simulated LTE signal, and edits test numbers.
- **Settings → Display** changes brightness, Holo Dark/Light theme, wallpaper,
  and developer touch visualization.
- **Settings → Wired network** shows the real QEMU NAT link and can test
  internet reachability; the Wi-Fi and LTE entries remain simulated.
- File Manager → Internal storage → media → F-Droid.apk (on the demo snapshot)
  opens the APK inspector.

## Technical architecture

```
GRUB ISO / QEMU -kernel
        │
        ▼
Linux 6.12 + initramfs /init
  bochs DRM · evdev · virtio · ext4 · USB HID · HDA
        │
        ▼
/sbin/flowd  (static C++17 system server)
  software Holo renderer · compositor · launcher · system UI
  apps + in-process services · persistent /data
```

Major pieces:

- `holo/` – software canvas, Roboto rasterizer/cache, Holo tokens, icons,
  widgets.
- `system-ui/` – Shell, lock screen, launcher, shade, recents, call/alarm
  screens, power menu, soft keyboard.
- `framework/`, `services/` – persistent storage and independent service
  classes for contacts, messaging, telephony, simulated LTE, alarms,
  notifications, battery and simulation.
- `apps/` – Phone, Messaging, People, Browser, Settings, Clock, Calculator,
  Gallery, Music, File Manager, APK Installer, About.
- `compatibility/apk/` – ZIP/APK, AXML manifest and DEX metadata parser plus
  persistent installation.
- `assets/` – original flowOS logo/wallpapers/gallery art, bundled Apache-2.0
  AOSP 4.0.4 icons, Roboto, offline browser pages.
- `vm/` – QEMU configuration, data disk, demo snapshot, logs.
- `docs/` – architecture, Holo, telephony, APK support, VM, tests, status.

## Honest limitations

- Android application launch is **not** implemented. APKs can be parsed,
  inspected, installed and persisted; the Activity/View/Dalvik runtime is absent.
- Music and notification audio are not wired to PCM output. The guest has the
  HDA/ALSA stack and QEMU virtual card, but audible application playback is a
  1.x task.
- Holo Light is applied to system UI, Settings, People, Browser pages, APK
  Installer, File Manager and About. Messaging uses fixed Holo Light with a
  dark action bar (`Theme.Holo.Light.DarkActionBar`, as AOSP Mms 4.0.4).
  Phone, Calculator, Clock (DeskClock), Gallery and Music keep the fixed Holo
  Dark themes of their 4.0.4 counterparts.
- Screen timeout is stored but automatic sleep is not enforced. Lock methods are
  slide/none only.
- The notification shade displays up to six notifications and has no per-item
  swipe dismissal.
- Browser supports local `flow://` pages, a small HTML subset, and basic HTTP
  over the QEMU NAT link; it sends a Galaxy Nexus Android 4.0.4 user agent by
  default (toggleable in the overflow menu). There is no TLS or JavaScript.
- Real networking is limited to QEMU user-mode NAT. There is no physical Wi-Fi
  or cellular passthrough; those UI surfaces remain simulations.
- The mouse cursor appears after real mouse/tablet motion. Touchscreen and the
  automated virtual-touch channel do not show a pointer.
- MMS attachments are simulated with bundled pictures/metadata and a Holo
  attachment editor; there is no real carrier MMS PDU encoding/network send,
  and audio/video/slideshow playback is simulated.
- Clock's Time picker implements AOSP NumberPicker's SMALL input controls
  (EditText value, chevron ImageButtons, clipped dim wheel band), centre-tap
  text entry with select-all highlight and the AOSP 4-column numeric keypad,
  input filtering, Enter/focus-loss commit, Cancel discard, Set commit,
  drag-expanded LARGE wheel settling back to SMALL, wrapping, 11↔12 AM/PM flip
  and 24-hour mode. Wheel drags snap without fling momentum and chevron steps
  skip the 300ms spin animation; Clock Settings includes the AOSP 0–7
  alarm-volume SeekBar dialog, which is not routed to PCM audio. Stopwatch and
  Timer are flowOS extras via the Alarms overflow (not present in 4.0.4
  DeskClock).
- Gallery uses virtual bundled albums (no MediaStore scanner, video playback,
  crop or multiselect footer; Details shows size/resolution/date, not EXIF).
- Music is a simulated five-track library with no PCM output; playlist
  creation/editing, party-shuffle queue management and ringtone setting are not
  implemented.
- APK install storage/copy failure is exercised and shows the AOSP
  InstallAppProgress failure screen (ic_fail, Application not installed,
  reason, Done) at 720p and 480p; arbitrary third-party APK label/icon
  resolution from `resources.arsc` remains unimplemented. Install blocked and
  corrupt-APK Parse error dialogs are also captured at 480p.
- The flowOS installer is a single-disk, whole-disk MBR/BIOS installer: it
  erases the selected target disk, does not preserve existing partitions or
  offer dual-boot, uses BusyBox mke2fs (ext2 format mounted by ext4) rather
  than full ext4, and cannot install on UEFI systems. The installed disk still
  boots via GRUB and the shared initramfs.
- Services are independent classes inside `flowd`, not separate daemons yet.
- The release ISO is BIOS-only.
- The 480p mode software-scales the 720 × 1280 layout; it is not a separately
  tuned density bucket, so very small text is softer than at native 720p.
- The host's bucket filesystem required special in-project RAM build and disk
  runners; see `docs/DEVELOPMENT.md`.

## Simulation disclosure

**Cellular service is simulated.** The status shade labels the network
“SIMULATED NETWORK,” the call screens show the simulated call state, and
Settings’ Mobile network, Simulation and About screens repeat the disclosure.
No SIM, modem, carrier subscription or real cellular connectivity is present.
Test phone numbers use the fictional 555-01xx range.

## Development notes

The project workspace is a FUSE bucket mount that does not support compiler
temporary files, QEMU random writes, or mkfs directly. Builds run in an
unprivileged mount namespace with a RAM workspace mounted **inside the project**
(`build/.work`), then copy final artifacts back. QEMU runs its data disk on a
project-internal RAM copy and materializes the updated image after shutdown. No
project data is stored outside `~/hfsync/flowOS` and no system temporary
directory is used.

## Documentation

- [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md)
- [`docs/HOLO.md`](docs/HOLO.md)
- [`docs/TELEPHONY.md`](docs/TELEPHONY.md)
- [`docs/APK_COMPAT.md`](docs/APK_COMPAT.md)
- [`docs/VM.md`](docs/VM.md)
- [`docs/TESTING.md`](docs/TESTING.md)
- [`docs/STATUS.md`](docs/STATUS.md)
- [`docs/ROADMAP.md`](docs/ROADMAP.md)
- [`docs/DEVELOPMENT.md`](docs/DEVELOPMENT.md)
- [`docs/VERIFICATION.md`](docs/VERIFICATION.md)
- [`docs/SCREENSHOTS.md`](docs/SCREENSHOTS.md)
- [`docs/CREDITS.md`](docs/CREDITS.md)

## Credits and licenses

flowOS source, logo and original artwork were developed for this project.
Bundled AOSP Android 4.0.4 launcher/status/action/Settings/lock/MMS/Phone/
Calculator/Clock/Gallery/Music drawables are
Copyright Google / The Android Open Source Project under Apache 2.0
(`assets/icons/README-AOSP.txt`, `assets/licenses/Apache-2.0.txt`). Roboto is
licensed under Apache 2.0 (`assets/licenses/Roboto-LICENSE.txt`). stb
image/truetype headers are public domain. miniz is public-domain/MIT
(`third_party/miniz/LICENSE`). The F-Droid APK under `tests/apks/` is a GPLv3
test fixture and is not included in the OS image. Android, Galaxy Nexus and Holo
are referenced as design history; no Google or Samsung proprietary binaries are
included.
