# flowOS development status

Last validation: 2026-12-24.

## Completed and validated

- Project-local build workspace and reproducible static `flowd`.
- Bootable BIOS ISO, direct-kernel VM boot, and persistent ext4 data disk.
- Real QEMU NAT networking: DHCP lease script + static fallback, `eth0` state,
  Wired network Settings page, DNS+HTTP probe, and Browser HTTP loading.
- Detected mouse/tablet cursor drawn by the compositor; touch/virtual input
  remains cursor-free.
- Soft keyboard period key alongside comma; Holo keyboard action key uses
  Holo blue with white label.
- Holo / Android 4.0.4 fidelity pass aligned with AOSP resources: exact
  Holo Dark/Light tokens, 18sp/14sp Settings rows, Holo switch/checkbox/radio,
  Holo buttons/dialogs/spinners/text fields/menus/tabs, 52dp shade header with
  sliders and clear-X, 65dp notification rows, vertical battery, triangular
  signal wedge, blue status clock, curved ICS nav icons and 80dp nav spacing.
- Action-bar callbacks fixed for overflow, search, add, save, reload and delete.
- Browser defaults to Samsung Galaxy Nexus Android 4.0.4 (IMM76I) user agent,
  with persistent overflow-menu toggle back to flowOS Browser UA; verified with
  a local HTTP probe server.
- Holo Light contrast fixed for Settings, People, Browser, APK Installer, File
  Manager and About; Phone, Messaging, Calculator, Clock, Gallery and Music keep
  the Holo Dark palette of their ICS counterparts.
- Custom 720 × 1280 bochs DRM framebuffer, evdev keyboard/tablet input, USB HID.
- Boot-time 720p/480p display selection with a 2/3 aspect-fit presentation path
  and inverse pointer mapping into the fixed 720 × 1280 Holo canvas.
- Virtual touch control channel for automated UI tests.
- Holo software renderer, Roboto cache, components and themes.
- Boot splash, lock ring/shortcuts, launcher, widget pages, app drawer,
  status bar, notification shade, recents, power menu, soft keyboard.
- Holo Dark / Holo Light switching.
- Phone app + global in-call UI; outgoing, incoming, answer, decline, timer,
  missed calls, persistent call log.
- Messaging app; persistent threads, unread state, notifications, delivery
  states, on-screen keyboard composition, simulated auto-replies, persistence.
- Contacts, add/edit/delete/search, favorites.
- Simulated LTE NetworkService: registration, operator, editable name/APN,
  signal, airplane mode, data state, roaming controls, data counters and graph,
  network operator scan, signal drop, network notification.
- Simulation settings: test call, test SMS, drops/restores, configurable test
  numbers.
- Settings pages: Wi-Fi, Mobile network, APN, data usage, sound, display/theme,
  wallpaper picker, storage, battery, apps + APK list, security, owner info,
  language, backup/reset, date/time, simulation, power, About. Holo dropdown
  selectors are implemented and used for preferred network mode.
- Gallery albums/viewer; Music library/player; Browser local HTML subset;
  File Manager; Calculator; Clock/alarms/stopwatch/timer; APK Installer.
- Real APK parsing (ZIP/AXML/DEX metadata), installation, persistence and
  inspection. F-Droid 2.0.3 tested.
- Power off and reboot from the UI; data persisted after both.
- Offline snapshot creation; demo snapshot preserved.

## Known gaps / limitations

- No Android Activity/View/Dalvik runtime. APK launch is explicitly unsupported;
  installation and inspection are real and tested.
- No application PCM audio. HDA/ALSA hardware is present; Music UI is simulated.
- Holo Light is applied to system UI, Settings, People, Browser, APK Installer,
  File Manager and About. Phone, Messaging, Calculator, Clock, Gallery and Music
  intentionally retain Holo Dark surfaces.
- Screen timeout setting is stored but automatic sleep isn't enforced.
- Only slide/none lock screen; no PIN/pattern/password.
- Notification shade shows six items; no swipe-to-dismiss.
- Browser has no TLS/JavaScript; HTTP is basic. MMS attachments absent.
- Services are in-process modules rather than daemons.
- ISO is BIOS-only.
- Headless QMP/VNC absolute mouse injection is unreliable for UI taps; the
  virtual-touch serial channel is used for deterministic tests. Absolute QMP
  events do validate the cursor overlay at 720p. Desktop pointer interaction and
  the 480p cursor overlay are not exhaustively tested.
- 480p is a software-scaled 720 × 1280 layout, not a separate density bucket;
  small text is softer.
- Some custom flowOS-only panels/icons remain original interpretations rather
  than pixel copies of AOSP assets; secondary screens were not all re-captured
  in light theme and 480p after the Holo pass.
- Automatic simulation timers and several secondary screens (wallpaper apply,
  APK uninstall, file rename/delete) are untested end-to-end.

## Release artifacts

- `dist/flowOS-1.0-x86_64.iso` (22 MiB, BIOS bootable)
- `dist/flowOS-1.0-data-blank.img.gz` (compressed blank 128 MiB disk)
- `dist/flowOS-1.0-demo-holo-light-apk.raw.gz` (compressed tested demo state)
- `dist/SHA256SUMS`
- `build/flowd`, `build/initramfs.img.gz`, `build/apk-probe`

`vm/disks/data.raw` is the local working disk and may contain development
state; it is not treated as a release asset.

## Next milestones

1. HTTPS/TLS via a vendored TLS stack and CA bundle; improve the HTML subset.
2. ALSA PCM service for music, ringtone and notification tones.
3. DEX bytecode interpreter subset + fixture test; incremental Android
   Activity/View runtime feasibility.
4. Service daemonization + local IPC.
5. Shade individual dismissal/scrolling; screenshot capture to Gallery.
6. Desktop pointer validation; UEFI ISO when mtools is available.
7. Extend Holo Light to any remaining custom panels and validate every
   secondary screen at 480p.
