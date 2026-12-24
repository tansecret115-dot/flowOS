flowOS 1.0.5 - release assets
=============================

flowOS is an independent, Holo-first x86_64 VM operating system inspired by
Android 4.0 and the Galaxy Nexus. Cellular service is simulated.

What's new in 1.0.5
-------------------

- Aligned remaining flowOS-only apps/widgets/menus to Holo Android 4.0.4
  metrics: File Manager 17sp/13sp rows and 26px properties; APK Installer 17sp
  title / 12sp metadata / 12sp manifest rows / 11sp permission rows; About
  flowOS 24sp heading, 13sp body and rows; launcher Music 4x1 widget with AOSP
  previous/play/next icons, People/carrier widget Holo typography; popup menus
  use AOSP action glyphs and primary-text labels (no non-AOSP red menu text).
- Fixed automatic simulation toggles to call setAutoSms/setAutoCalls so
  enabling Automatic incoming SMS/calls schedules the first event (verified
  automatic SMS ~61s and automatic incoming call ~122s).
- Factory data reset now wipes all user entries under /data (including
  File Manager-created folders) before reboot, then reseeds fresh data;
  verified end-to-end on a persistent disk with reboot.
- Added 480p captures for long-tail modal subscreens: File Manager context/new
  folder/rename/properties/text viewer/delete dialog; People edit/delete/search;
  Clock editor/analog/stopwatch; Gallery grid/viewer; Messaging new/context/
  details/keyboard; Browser address edit; active call; demo-disk APK details and
  uninstall dialog.
- Exercised alarm Snooze 5-minute re-fire and dismissal on the final build.
- Refreshed screenshots 01-41 and verification sheets
  480p-modals-1/2.png, v105-custom-panels.png, v105-functional-paths.png.
- All 1.0.4 AOSP drawable bundling, 480p Settings coverage, lock-screen,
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

Existing 1.0 through 1.0.4 data disks are compatible.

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
