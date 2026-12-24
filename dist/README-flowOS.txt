flowOS 1.0.4 - release assets
=============================

flowOS is an independent, Holo-first x86_64 VM operating system inspired by
Android 4.0 and the Galaxy Nexus. Cellular service is simulated.

What's new in 1.0.4
-------------------

- Bundled unmodified AOSP Android 4.0.4 xhdpi drawables (Apache 2.0):
  launcher icons for Phone, People, Messaging, Browser, Calculator, Clock,
  Gallery, Music, Settings and Camera; status-bar signal/battery frames;
  notification icons; quick-settings/clear-all icons; action-bar and launcher
  search/voice icons; Settings preference glyphs; and real lock-screen handle,
  unlock and camera target drawables.
- Custom tinted notice bands in Wired network, Mobile network, Simulation and
  APK Installer replaced with AOSP PreferenceCategory headers.
- Fixed modal overlay activation: popup-menu items and dialog buttons act on
  release via UI::overlayTap, so confirmation dialogs opened from long-press
  menus (e.g. File Manager Delete) stay open and work.
- Captured every Settings page at 480p in both Holo Dark and Holo Light, plus
  all 480p app roots and core overlays; refreshed the full 720p dark/light
  screenshot matrices and docs/VERIFICATION.md.
- Exercised remaining paths on the final build: alarm firing/dismissal,
  1-minute timer expiry/reset, File Manager create/rename/delete, APK uninstall
  on the demo disk, incoming call, LTE drop/restore and HTTP Galaxy Nexus UA
  probe + toggle.
- All 1.0.3 fidelity features remain: AOSP MultiWave lock screen, traced nav
  glyphs, real Holo Light action bar, AOSP-proportioned AlertDialogs, 18sp/48dp
  menus, 48dp tabs, scrubber seekbars, Gallery/APK scrolling, 720p/480p boot
  modes, real QEMU NAT networking and Galaxy Nexus Android 4.0.4 user agent.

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

Existing 1.0, 1.0.1, 1.0.2 and 1.0.3 data disks are compatible.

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
