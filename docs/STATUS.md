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
  Holo Dark/Light tokens including the real `ab_solid_light_holo` light action
  bar, 18sp/14sp Settings rows, Holo switch/checkbox/radio/seekbar, 18sp/48dp
  popup menus, 64dp-title/48dp-button-bar AlertDialogs, 48dp action-bar tabs,
  AOSP MultiWave lock screen (right-aligned clock, camera/unlock drag targets
  with real AOSP drawables), 52dp shade header with sliders and clear-X, 65dp
  notification rows, AOSP status/battery/signal/notification drawables, nav
  glyphs traced from SystemUI xhdpi bitmaps and 80dp nav spacing.
- Bundled AOSP 4.0.4 xhdpi drawables under Apache 2.0: launcher icons for
  Phone, People, Messaging, Browser, Calculator, Clock, Gallery, Music,
  Settings, Camera; status/notification icons; action-bar/QSB icons; Settings
  preference glyphs; lock-screen handle and target drawables. Tinted custom
  advisory bands replaced with AOSP PreferenceCategory headers.
- Action-bar callbacks fixed for overflow, search, add, save, reload and delete;
  modal overlay tap handling (`UI::overlayTap`) fixed confirmation dialogs from
  long-press menus being dismissed on the opening press.
- Browser defaults to Samsung Galaxy Nexus Android 4.0.4 (IMM76I) user agent,
  with persistent overflow-menu toggle back to flowOS Browser UA; verified with
  a local HTTP probe server on the final build.
- Functional paths verified on the final build: alarm firing/dismissal and
  Snooze 5-minute re-fire, 1-minute timer completion/reset, File Manager
  create/rename/delete, APK uninstall on the demo disk, automatic simulation
  SMS/call timers, factory data reset with full /data wipe and reboot,
  incoming/active calls, LTE drop/restore.
- Complete screen verification matrix in 720p Holo Dark, 720p Holo Light and
  480p (every Settings page in both themes, all app roots, overlays,
  long-tail modal subscreens and functional paths).
- Custom flowOS-only apps/widgets aligned to Holo metrics: Music 4x1 widget
  with AOSP media icons, People/carrier widget typography, About flowOS
  24sp/13sp typography, File Manager 17sp/13sp rows, APK Installer 12sp
  metadata rows and AOSP-icon popup menus without non-AOSP red menu text.
- Fixed automatic simulation toggles to reschedule timers immediately
  (`setAutoSms`/`setAutoCalls`), and factory reset now wipes all user entries
  under `/data` (including File Manager-created folders) before reboot.
- Holo Light contrast fixed for Settings, People, Browser, APK Installer, File
  Manager and About; Phone, Messaging, Calculator, Clock, Gallery and Music keep
  the Holo Dark palette of their ICS counterparts.
- Custom 720 × 1280 bochs DRM framebuffer, evdev keyboard/tablet input, USB HID.
- Boot-time 720p/480p display selection with a 2/3 aspect-fit presentation path
  and inverse pointer mapping into the fixed 720 × 1280 Holo canvas.
- Virtual touch control channel for automated UI tests.
- Holo software renderer, Roboto cache, components and themes.
- Boot splash, AOSP MultiWave lock screen with real AOSP handle/targets,
  launcher, widget pages, app drawer,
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
- Headless VNC pointer events are unreliable for UI taps; the virtual-touch
  serial channel is used for deterministic tests. QMP absolute pointer events
  validate the compositor cursor and drag-unlock at both 720p and 480p on the
  ISO boot, but desktop pointer interaction is only lightly tested.
- 480p is a software-scaled 720 × 1280 layout, not a separate density bucket;
  small text is softer.
- flowOS-only apps/widgets with no AOSP counterpart (File Manager, APK
  Installer, About flowOS, simulation/carrier panel, People/Music widgets,
  generated media art) remain original Holo-styled artwork aligned to Holo
  metrics, not pixel copies of nonexistent AOSP screens.
- Screen-by-screen verification captures are recorded in
  `docs/VERIFICATION.md` and `docs/screenshots/verify/`: every app/system screen
  in 720p Holo Dark, all theme-aware screens in 720p Holo Light, every Settings
  page in 480p dark/light, all 480p app roots, long-tail modal subscreens and
  functional-path captures including Snooze, automatic timers and factory reset.
- APK installation from File Manager (source install dialog flow) and snapshot
  restore are not separately exercised in the final matrix; uninstall, reset,
  Snooze re-fire and automatic simulation timers are.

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
7. Extend pixel-level 480p captures to long-tail modal subscreens beyond the
   complete Settings/app-root coverage; keep custom flowOS-only artwork aligned
   with the Holo palette as new panels are added.
