flowOS 1.0.2 - release assets
=============================

flowOS is an independent, Holo-first x86_64 VM operating system inspired by
Android 4.0 and the Galaxy Nexus. Cellular service is simulated.

What's new in 1.0.2
-------------------

- Holo / Android 4.0.4 fidelity pass aligned with AOSP android-4.0.4_r2.1
  resources: exact Holo Dark/Light palettes, 18sp Settings rows, Holo switches
  with slanted thumbs, Holo buttons/checkboxes/radios, blue list press states,
  Holo dialogs/spinners/text fields/menus/tabs, 52dp notification-shade header
  with sliders and clear-X, 65dp notification rows, vertical battery,
  triangular signal wedge, blue status clock, curved ICS nav icons and AOSP
  navigation button spacing.
- Action-bar callbacks fixed for overflow, search, add, save, reload and delete.
- Browser defaults to a Samsung Galaxy Nexus Android 4.0.4 (IMM76I) user agent;
  overflow menu toggles back to the flowOS Browser user agent.
- Holo Light contrast fixed for Settings, People, Browser, APK Installer, File
  Manager and About; Phone, Messaging, Calculator, Clock, Gallery and Music keep
  the Holo Dark surfaces of their ICS counterparts.
- Real QEMU NAT networking, 720p/480p boot modes, mouse cursor and soft-keyboard
  period key remain included.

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

Existing 1.0 and 1.0.1 data disks are compatible.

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
