flowOS 1.0.7 - release assets
=============================

flowOS is an independent, Holo-first x86_64 VM operating system inspired by
Android 4.0 and the Galaxy Nexus. Cellular service is simulated.

What's new in 1.0.7
-------------------

- AOSP Android 4.0.4 Clock/Gallery/Music layout ports:
  - Clock/DeskClock: launcher opens the full-screen DeskClock over dimmed
    wallpaper (92dp thin right-aligned clock/20dp AM-PM, 15sp date, clickable
    "Alarm set: ..." line with ic_lock_idle_alarm); Alarms screen with
    ic_menu_add Add alarm row, 68dp checkbox/time/AM-PM/label/repeat-days rows,
    overflow (Desk clock, Add alarm, Settings, Stopwatch, Timer) and long-press
    Turn alarm on/off / Edit alarm / Delete alarm with AOSP delete dialog;
    Set alarm preference editor (Turn alarm on, Time, Repeat, Ringtone,
    Vibrate, Label, Cancel/Delete/OK); Holo Set time / 7-day Repeat /
    Ringtone dialogs; Clock Settings (silent mode, Snooze duration 5-30 min,
    Auto-silence, volume button, default ringtone); AOSP
    alarm_alert_fullscreen_bg ringing panel (80dp clock, Snooze, Dismiss).
    Alarms persist repeatDays (Mon..Sun); one-shot alarms disable on Dismiss;
    Snooze uses the configured duration (default 10, verified at 5 minutes).
  - Gallery: GalleryPicker 2-column 148dp album cards (142dp center-cropped
    covers + frame_gallery_preview_album + 14sp white titles), ImageGallery
    3-column 92dp cells with 8dp spacing, ViewImage viewer with AOSP
    prev/next arrow overlays, swipe, Slideshow and Details dialog.
  - Music: Theme.NoTitleBar 64dp top TabWidget (Artists/Albums/Songs/
    Playlists) with AOSP buttonbar 9-patches and tab icons; expandable
    Artists/Albums; 64dp rows with album art, 18sp/14sp/12sp typography,
    playing indicator and album filter header; 64dp now-playing bar;
    audio_player.xml player with 220dp album border art, playlist/shuffle/
    repeat column, icon info rows, #5a5a5a transport bar, AOSP media buttons
    and old-Music green-gradient seekbar/handle.
- Rare 480p paths captured and verified: Unknown sources off -> Install
  blocked dialog -> Settings opens Security -> re-enable -> install_confirm;
  corrupt APK -> AOSP Parse error dialog; MMS Videos/Audio attachment editor,
  simulated playback toast, sent card and Multimedia details.
- Refreshed screenshots 01-60 plus new verification sheets
  v107-clock-gallery-music.png, v107-480p-clock-gallery-music.png,
  v107-480p-rare-paths.png and v107-snooze5.png.
- All 1.0.6 features (AOSP Phone/Mms/Calculator ports, MMS picture
  attachments, APK install flow, snapshot restore, MultiWave incoming call,
  480p Settings/modals, Galaxy Nexus UA) remain.
All 1.0.5 features (AOSP drawables, Holo-aligned custom panels, 480p
  modal coverage, lock screen/dialog/menu/seekbar fidelity, Galaxy Nexus UA,
  720p/480p boot) remain.
All 1.0.4 AOSP drawable bundling, 480p Settings coverage, lock-screen,
  dialog/menu/tab/seekbar, 720p/480p boot and Galaxy Nexus UA features remain.

Assets
------

  flowOS-1.0-x86_64.iso
      Bootable BIOS El Torito ISO (GRUB + Linux kernel + initramfs + flowOS).

  flowOS-1.0-data-blank.img.gz
      Compressed blank 128 MiB ext4 data disk. First boot seeds flowOS data.

  flowOS-1.0-demo-holo-light-apk.raw.gz
      Compressed tested demo disk: Holo Light, demo calls/messages/contacts,
      and one installed F-Droid APK.

  SHA256SUMS
      Checksums for the files above.

Verify and unpack
-----------------

  sha256sum -c SHA256SUMS
  gzip -dk flowOS-1.0-data-blank.img.gz
  gzip -dk flowOS-1.0-demo-holo-light-apk.raw.gz

Existing 1.0 through 1.0.6 data disks are compatible (alarms.tsv gains an optional repeatDays field with backward-compatible load).

Display modes
-------------

  720p   720 x 1280   native Holo layout (recommended)
  480p   480 x 854    same layout rendered at 2/3 scale

The source launchers show a 720p/480p boot menu. Standalone QEMU commands must
choose the VGA panel before the guest starts; a guest kernel video= argument
cannot resize QEMU's std VGA device.

Boot the ISO
------------

Replace DATA_DISK with flowOS-1.0-data-blank.img or the decompressed demo
snapshot. Use -device VGA,xres=720,yres=1280 for native 720p or
-device VGA,xres=480,yres=854 for 480p.

  qemu-system-x86_64 \
    -machine q35,accel=kvm -m 512 -smp 2 \
    -cdrom flowOS-1.0-x86_64.iso \
    -drive file=DATA_DISK,format=raw,if=virtio \
    -device VGA,xres=720,yres=1280 \
    -device qemu-xhci -device usb-tablet \
    -netdev user,id=net0 -device e1000,netdev=net0 \
    -display gtk,show-cursor=off

Real networking vs simulated LTE
--------------------------------

QEMU user-mode networking provides a real NAT link (normally 10.0.2.15 with
gateway 10.0.2.2 and DNS 10.0.2.3). Settings > Wired network shows this link
and can test DNS + HTTP to example.com. Browser loads HTTP pages and sends a
Galaxy Nexus Android 4.0.4 user agent by default (toggleable in its overflow
menu).

The status-bar LTE, calls, SMS, Wi-Fi scan and mobile-data counters remain
simulations. HTTPS/TLS is not implemented.

Notes
-----

- 480p is a scaled presentation of the 720 x 1280 UI, not a separate density
  bucket. Small text is softer than at native 720p.
- APKs can be parsed, inspected, installed and persisted, but Android
  Activity/Dalvik execution is not implemented.
- Music playback is simulated; application PCM routing is not wired yet.
- All cellular connectivity is simulated. No SIM or modem is used.
- KVM is strongly recommended; the ISO is BIOS-only, and TCG is slow.

Source, documentation and full test records:
https://github.com/tansecret115-dot/flowOS
