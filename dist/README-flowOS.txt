flowOS 1.0.12 - release assets
==============================

flowOS is an independent, Holo-first x86_64 VM operating system inspired by
Android 4.0 and the Galaxy Nexus. Cellular service is simulated.

What's new in 1.0.12
--------------------

- Boot animation wordmark now says flowOS instead of ANDROID:
  - Added an original flowos-logo-mask.png wordmark mask (Roboto Medium,
    cyan-alpha mask matching the AOSP boot logo technique) under assets/boot/
    and kept the unmodified AOSP 4.0.4 android-logo-shine.png texture and
    BootAnimation::android() offset formula. The gray flowOS wordmark gets the
    same left-to-right shine highlight that turns it white (3s boot; verified
    at 720p and 480p).
- Previous 1.0.11 Holo polish remains: edge glow, fading scrollbars, flat
  APK Installer header.

Previous 1.0.11 highlights
---------------------------
- More Holo ICS UI polish:
  - Android 4.0 edge glow: dragging scrollable lists past top/bottom shows a
    fading Holo blue gradient strip at the edge, decaying after release.
  - Scrollbars now appear while touching/scrolling and fade out over ~1s.
  - APK Installer app-info header flattened to a divider-only Holo layout
    (removed rounded translucent card).
- Added screenshots 74-77 (boot gray/shine, edge glow dark/light), refreshed
  09-apk-inspector, and verify sheets v111-boot-animation.png and
  v111-holo-ics-polish.png.

Previous 1.0.10 highlights
---------------------------

- Desktop hardware keyboard mapping fixed:
  - platform_fb.cpp now maps Linux evdev key codes with an explicit US QWERTY
    table instead of a broken contiguous KEY_A..KEY_Z range check (pressing z
    produced o and many letters were unmapped). All letters, digits, shifted
    symbols, Caps Lock, keypad digits and Delete work.
  - Verified with physical QMP key events in Clock Label: zebra, zebra boxing,
    shifted zebraFLOWZ and shifted !@#.
- Android-x86-style flowOS installer on the boot ISO:
  - GRUB menu now offers "flowOS 1.0 (Holo) - Live" and "Install flowOS to
    hard disk (Android-x86 style)" (flowos.installer=1). The installer is a
    Holo Dark 720x1280 wizard (scaled at 480p) with Welcome/disk detection,
    destructive Confirm plan, Installing progress list, Error and Done
    screens.
  - It creates an MBR partition table with one bootable Linux partition
    (/dev/vda1 at LBA 2048), writes GRUB 2 BIOS boot.img in the MBR + embedded
    disk-core.img in the MBR gap (prefix (hd0,msdos1)/boot/grub), formats
    /dev/vda1 with BusyBox mke2fs label flowOS (ext2 format mounted by the
    ext4 driver), copies /boot/flowos-kernel-x86_64, /boot/initramfs.img.gz
    and /boot/grub/grub.cfg, seeds /system /apps /media /contacts /messages
    /calllog, and offers Reboot or Power off.
  - boot/init skips mounting the target in installer mode, prefers /dev/vda1
    (or /dev/sda1) on installed disks, and falls back to bare /dev/vda for
    live/blank data disks. The initramfs now includes the installer, ISO 9660/
    CD-ROM modules and busybox mke2fs/cp/rm/mv/mknod/blockdev/partprobe links.
  - Verified 720p and 480p; installed disk boots GRUB -> flowOS without the
    ISO and logs "mounted data disk /dev/vda1"; Reboot ("Restarting system")
    and Power off tested.
  - Installer is whole-disk MBR/BIOS only (no UEFI/dual-boot, erases target
    disk, BusyBox ext2 format mounted by ext4).
- Added screenshots 68-73 (installer screens, 480p installer, keyboard input)
  and verify sheets v110-installer.png and v110-keyboard-input.png.

Previous 1.0.9 highlights
--------------------------

- AOSP Android 4.0.4 NumberPicker input-controls and IME completion:
  - The Set time dialog now opens in NumberPicker's real SMALL state
    (onAttachedToWindow -> showInputControls): 18sp transparent EditText
    values between the holo-blue selection dividers, unmodified 40x24
    numberpicker_up/down_{normal,pressed}_holo_dark chevrons in their
    16/22dp-padded 100px touch targets, and the selector wheel clipped to
    a dim centre band with adjacent values. AM/PM hides the increment
    chevron at PM and the decrement chevron at AM (non-wrapping).
  - Touching/dragging a wheel expands it to the bright LARGE five-row
    selector; release settles it back to SMALL. Hour/minute wrap, AM/PM
    clamps and crossing 11<->12 toggles AM/PM; 24-hour mode has two wheels.
  - Centre-tap on a value enters text entry with select-all highlight and
    opens the soft keyboard; the dialog shifts above the keyboard with a
    gesture-stable layout so Cancel/Set/chevron taps land even as the
    keyboard dismisses. Hour/minute use a new AOSP LatinIME kbd_rows_number
    4-column numeric keypad (1 2 3 - / 4 5 6 , / 7 8 9 delete / space 0 . enter);
    AM/PM uses QWERTY text.
  - Input follows NumberPicker's InputTextFilter: digits only, values > max
    rejected with keystroke reverted, select-all replacement, Backspace to
    empty allowed, AM/PM prefix match; Enter/IME Done commits, focus loss
    validates (empty restores old value), Cancel discards, Set commits and
    chevron taps step values. Verified 720p/480p and on a use_24h=1 disk
    (typed 23:59, chevron wrap 23->00->23, saved 23:59).
- Refreshed 52-clock-time-picker and 64-time-picker-24h-480p; added
  66-clock-time-keyboard, 67-clock-time-large-drag and verify sheets
  v109-clock-numberpicker-ime.png, v109-480p-clock-numberpicker.png,
  v109-480p-clock-24h.png.

Previous 1.0.8 highlights
--------------------------

- AOSP Android 4.0.4 Clock time picker and settings completion:
  - TimePickerDialog now uses time_picker_holo.xml and
    Widget.Holo.NumberPicker geometry: hour/minute/AM-PM columns,
    48dp minWidth x 200dp maxHeight, 16/14dp margins, 18sp text, five
    fading selector rows, and 2dp holo-blue selection dividers drawn from
    the unmodified framework numberpicker_selection_divider 9-patch.
    Vertical drags and taps on adjacent rows select values; hour and
    minute wrap, AM/PM clamps, crossing 11 <-> 12 flips AM/PM, and
    24-hour mode hides AM/PM with 00-23 hours.
  - Clock Settings (settings.xml) now includes Alarm volume:
    VolumePreference / SeekBarDialogPreference (seekbar_dialog.xml), a
    compact Holo dialog with one SeekBar on STREAM_ALARM level 0-7,
    Cancel/OK, no percent readout, persisted as clock_alarm_volume.
- AOSP PackageInstaller install/uninstall flow completion:
  - app_details.xml snippet (24dp top padding, 32dp icon, 22sp label,
    4dp progress-bar area) replaces the old two-line snippet.
  - Installing shows the indeterminate horizontal progress bar and the
    buttons panel is hidden (op_progress.xml). Result screens use the
    AOSP ic_result_status drawables (ic_success / ic_fail, 24dp):
    Application installed + Done/Open, or Application not installed +
    centered reason + Done. Storage/copy failure now stays on the AOSP
    failure screen instead of a dialog.
  - AOSP UninstallerActivity / UninstallAppProgress flow shared by APK
    Installer details and Settings > Apps > App info:
    uninstall_confirm.xml ("This application will be uninstalled.",
    Cancel/OK) -> Uninstalling... progress -> Uninstall finished or
    Uninstall not successful + full-width OK; Back is ignored while
    uninstalling. Verified 720p/480p including cancel and return to the
    refreshed Apps list.
- Verified 720p/480p captures and sheets: refreshed 35/49/52/58, added
  62-clock-alarm-volume, 63-apk-install-failed,
  64-time-picker-24h-480p, 65-apk-uninstall-480p, and new verify sheets
  v108-clock-wheels-settings.png, v108-480p-clock-wheels-24h.png,
  v108-apk-uninstall-install.png, v108-480p-apk-flows.png.

Previous 1.0.7 highlights
-------------------------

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
- Screenshots and verification sheets v107-clock-gallery-music.png,
  v107-480p-clock-gallery-music.png, v107-480p-rare-paths.png and
  v107-snooze5.png remain in docs/screenshots/.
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

Existing 1.0 through 1.0.11 data disks are compatible (alarms.tsv gains an optional repeatDays field with backward-compatible load; clock_alarm_volume is an optional new setting). Installed flowOS disks can be created from the ISO Installer menu.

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
