flowOS 1.0.3 - release assets
=============================

flowOS is an independent, Holo-first x86_64 VM operating system inspired by
Android 4.0 and the Galaxy Nexus. Cellular service is simulated.

What's new in 1.0.3
-------------------

- AOSP Android 4.0.4 lock screen: right-aligned thin clock/date/owner,
  MultiWave outer ring and centre lock handle, camera (left) and unlock (right)
  drag targets with snap/glow states. Swipe right to unlock; swipe left to
  unlock and open Gallery.
- Navigation glyphs traced from the SystemUI 160x96 xhdpi bitmaps (U-turn Back,
  closed pentagon Home, overlapping-sheet Recents) at AOSP 80dp spacing.
- Holo Light now uses the real Theme.Holo.Light solid action bar
  (ab_solid_light_holo #dddddd, black title/icons, drop shadow).
- AlertDialogs match AOSP metrics: 64dp title area, 22sp Holo-blue title, 2dp
  divider, 18sp message, 48dp full-width equal-weight borderless buttons.
- Popup/overflow menus: 18sp labels, 48dp rows, 250dp panels (#303030/#ffffff).
- 48dp stacked action-bar tabs with full-width blue selected indicator and
  vertical dividers; Holo scrubber-halo SeekBars; 50%-white/40%-black action
  bar icon alpha.
- Fixed Clock alarm-editor overlap, Gallery albums clipping (now scrollable),
  and APK details/Uninstall overlap (details now scroll).
- Refreshed 720p/480p screenshots and added full screen verification sheets in
  docs/screenshots/verify/ plus docs/VERIFICATION.md (720p dark, 720p light,
  480p matrix).
- Real QEMU NAT networking, HTTP+Galaxy Nexus UA verification, 720p/480p boot
  modes, mouse cursor at 720p/480p, and soft-keyboard symbol layers remain
  included.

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

Existing 1.0, 1.0.1 and 1.0.2 data disks are compatible.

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
