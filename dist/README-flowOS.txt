flowOS 1.0.6 - release assets
=============================

flowOS is an independent, Holo-first x86_64 VM operating system inspired by
Android 4.0 and the Galaxy Nexus. Cellular service is simulated.

What's new in 1.0.6
-------------------

- AOSP Android 4.0.4 app layout ports:
  - Phone/Dialtacts: 48dp icon tab strip, dialpad 20:65:15 weights, real
    180x125 AOSP dial_num_*_wht keypad images, search/call/overflow strip
    with green pressed overlay, AOSP call-log rows/photos/icons; in-call
    screen uses picture_unknown, 80dp banner with timer, #8033b5e5 state
    strip, red 74dp end-call row and five-button dialpad/audio/mute/hold/
    add-call row; incoming call uses a black MultiWave panel with real AOSP
    answer/decline/respond-via-SMS target drawables and handle.
  - Messaging (Mms): Theme.Holo.Light.DarkActionBar; white unread/#eeeeee
    read conversation list with 64dp avatars, bold unread senders and
    attachment indicator; #f1f1f1 thread with white #cccccc-bordered blocks,
    AOSP msg_bubble_left/right divots, 16sp black body, 14sp #cccccc dates,
    delivered/details icons and white composer with ic_send_holo_light.
  - Calculator: Theme.Holo.NoActionBar black 3:1.5:10 layout, right-aligned
    30sp display, overflow menu (Clear history / Advanced or Basic), wide
    function strip + DELETE/CLR key, 4x4 simple pad and 3x4 advanced pad on
    real AOSP 9-patch light/dark keys, extended parser (sin/cos/tan/ln/log/
    !/pi/e/^/sqrt/parentheses).
  - APK Installer: AOSP PackageInstaller install_confirm flow (app snippet,
    question, scrollable AOSP-labelled permission list, Cancel/Install bar)
    followed by Installing..., Application installed, Done and Open (which
    honestly explains that flowOS lacks a third-party Activity runtime);
    Unknown-sources Install blocked dialog wired to Security settings.
- Simulated MMS attachments: Attach chooser AlertDialog with 7 AOSP
  attachment types, image preview editor strip (View/Replace/Remove) above
  the white composer, attachment thumbnails/metadata below the message date
  row, multimedia Message details dialog, and TSV persistence. Picture
  attachments use bundled media; audio/video/slideshow are simulated.
- Incoming-call respond-via-SMS target declines the call and sends the reply
  SMS into the caller's thread.
- Verified on the final build: MMS compose/send/details at 720p and 480p,
  APK install-source flow at 720p and 480p on a demo+F-Droid test disk,
  snapshot/restore byte-identical sha256 and boot check, MultiWave incoming
  answer/decline/SMS, and all prior Snooze/auto-timer/factory-reset flows.
- Refreshed screenshots 01-49 and added verification sheets
  v106-phone-calculator-messaging.png, v106-apk-install-flow.png,
  v106-480p-phone-calculator.png, v106-480p-messaging.png,
  v106-480p-apk-install.png and v106-snapshot-restore.png.
- All 1.0.5 features (AOSP drawables, Holo-aligned custom panels, 480p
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

Existing 1.0 through 1.0.5 data disks are compatible.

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
