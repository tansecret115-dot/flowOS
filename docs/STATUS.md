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
- AOSP 4.0.4 app-layout ports added in v1.0.6:
  - **Phone/Dialtacts:** 48dp icon tab strip, Dialtacts dialpad weights and
    AOSP 180×125 `dial_num_*_wht` keypad assets, search/call/overflow strip
    with `#8bc53f` pressed overlay; call log uses AOSP contact photos,
    18sp/14sp typography, day headers and coloured call-type icons.
  - **In-call screen:** AOSP `picture_unknown` photo, 80dp `#A0000000`
    banner with timer, `#8033b5e5` state strip, red 74dp end-call row with
    `ic_end_call`, five-button dialpad/audio/mute/hold/add-call row, and a
    MultiWave-style incoming panel with real AOSP answer/decline/SMS targets.
  - **Messaging (Mms):** `Theme.Holo.Light.DarkActionBar`; white unread /
    `#eeeeee` read list with 64dp avatars, bold unread senders and attachment
    indicator; `#f1f1f1` thread with white `#cccccc`-bordered blocks, AOSP
    divot wedges, 16sp black body, 14sp dates and delivered/details icons;
    white composer with `ic_send_holo_light`.
  - **MMS attachments:** AOSP Attach AlertDialog with 7 attachment types,
    picture preview editor (View/Replace/Remove), image/metadata bubble,
    auto-reply and Multimedia message details; persisted in message TSV.
  - **Calculator:** `Theme.Holo.NoActionBar` black 3:1.5:10 layout,
    right-aligned 30sp display, overflow menu (Clear history / Advanced or
    Basic), wide function strip + DELETE/CLR key, 4×4 simple pad and 3×4
    advanced pad on real AOSP 9-patch keys, extended expression parser
    (sin/cos/tan/ln/log/!/π/e/^/√/parentheses).
  - **APK PackageInstaller:** install_confirm screen with snippet, question,
    scrollable AOSP-labelled permissions and Cancel/Install bar, followed by
    Installing…, Application installed, Done and Open (runtime disclosure);
    Unknown-sources Install blocked dialog wired to Security settings.
- Remaining audit paths exercised on the final build: MMS attachment compose
  and send at 720p/480p, incoming-call respond-via-SMS, APK install-source
  flow at 720p/480p on a demo+F-Droid test disk, and offline disk
  snapshot/restore with sha256 verification and boot check.
- AOSP 4.0.4 Clock/Gallery/Music layout ports added in v1.0.7:
  - **Clock (DeskClock):** full-screen dimmed-wallpaper DeskClock with
    92dp right-aligned clock/20dp AM-PM, 15sp date and clickable
    `Alarm set: ...` line (`ic_lock_idle_alarm`); Alarms screen
    (`alarm_clock.xml`) with `ic_menu_add` Add alarm row, 68dp rows
    (Holo checkbox column, 18sp time/AM-PM, bold 14sp label, repeat days),
    overflow (Desk clock, Add alarm, Settings, Stopwatch, Timer), context
    menu (Turn alarm on/off, Edit alarm, Delete alarm); `set_alarm.xml`
    preference editor (Turn alarm on, Time, Repeat, Ringtone, Vibrate,
    Label, Cancel/Delete/OK); dark Holo Set time/repeat/ringtone dialogs;
    Clock Settings (silent mode, Snooze duration 5–30 min, Auto-silence,
    volume button, default ringtone); AOSP `alarm_alert_fullscreen_bg`
    ringing screen with 80dp clock, Snooze and Dismiss; `repeatDays`
    bitmask persisted and enforced; one-shot alarms disable on Dismiss.
  - **Gallery:** GalleryPicker 2-column 148dp album cards with
    142dp center-crop + `frame_gallery_preview_album` + 14sp titles;
    ImageGallery 3-column 92dp/8dp grid; ViewImage viewer with AOSP
    prev/next camera arrows, swipe, slideshow toggle and
    `ic_menu_view_details` Details dialog.
  - **Music:** 64dp top TabWidget (Artists/Albums/Songs/Playlists) with
    AOSP buttonbar 9-patches and tab icons; expandable Artists
    groups/albums; 64dp list rows with album art, 18sp/14sp/12sp type,
    playing indicator, album-filter header; 64dp now-playing bar; full
    `audio_player.xml` player with album border, playlist/shuffle/repeat
    buttons, icon info rows, transport bar, media buttons and old-Music
    green seekbar/handle.
- Rare paths captured at 480p: Unknown-sources disabled → Install blocked
  dialog → Settings hand-off → re-enabled install_confirm; corrupt APK
  Parse error dialog; MMS video/audio attachment editor, playback toast,
  sent card and Multimedia details. Snooze duration set to 5 minutes and
  verified re-fire after 5 minutes plus one-shot disable on Dismiss.
- AOSP 4.0.4 Clock picker/settings and PackageInstaller completion added in
  v1.0.8:
  - **Clock time wheel:** `TimePickerDialog` uses `time_picker_holo.xml` and
    `Widget.Holo.NumberPicker` geometry (hour/minute/AM-PM columns, 48dp
    minWidth × 200dp maxHeight, 16/14dp margins, 18sp text, 5 fading rows,
    2dp real `numberpicker_selection_divider` 9-patch). Vertical drag and
    adjacent-row tap selection, hour/minute wrap, AM/PM clamp, 11↔12 toggles
    AM/PM, and 24-hour mode hides AM/PM with 00–23 hours. Verified 720p and
    480p including a 24-hour test disk saved at 23:09.
  - **Clock Settings alarm volume:** AOSP `VolumePreference` /
    `SeekBarDialogPreference` (`seekbar_dialog.xml`) compact Holo dialog with
    one SeekBar on STREAM_ALARM level 0–7, Cancel/OK, persisted as
    `clock_alarm_volume` (default 5); verified 720p/480p including cancel.
  - **PackageInstaller install flow:** `app_details.xml` snippet is icon +
    22sp label + progress-bar area; installing shows an indeterminate
    horizontal bar with the button panel hidden; success/failure use the AOSP
    `ic_result_status` `ic_success`/`ic_fail` icons, "Application
    installed"/"Application not installed" and the centered failure reason,
    with Done/Open or Done-only bar. Copy-failure screen exercised at 720p
    and 480p.
  - **AOSP uninstall flow:** `UninstallerActivity` `uninstall_confirm.xml`
    ("This application will be uninstalled.", Cancel/OK) →
    `UninstallAppProgress` `app_details` + indeterminate bar +
    "Uninstalling…" → "Uninstall finished"/"Uninstall not successful" +
    full-width OK; Back ignored during progress. Shared by APK Installer
    details and Settings → Apps → App info, verified 720p/480p including
    cancel, completion back to Apps list, and empty installed list.
- AOSP 4.0.4 NumberPicker input-controls/IME completion added in v1.0.9:
  - The TimePickerDialog now follows NumberPicker's real two-state model:
    it opens in the SMALL input-controls state (clipped/dim centre band,
    18sp EditText value between the blue dividers, real 40×24
    `numberpicker_up/down_{normal,pressed}_holo_dark` chevron ImageButtons
    with their 16/22dp padded 100px targets and AM/PM non-wrap visibility).
    Touching or dragging a wheel switches it to the bright LARGE selector
    wheel, then it settles back to SMALL after release.
  - A centre tap on a value enters text entry with select-all highlight and
    opens the soft keyboard; the dialog shifts above the keyboard using a
    gesture-stable layout so taps on Cancel/Set/chevrons hit the visible
    control even as the keyboard dismisses. Hour/minute edit uses the AOSP
    LatinIME `kbd_rows_number` 4-column numeric keypad (`1 2 3 - / 4 5 6 , /
    7 8 9 delete / space 0 . enter`); AM/PM uses the QWERTY text keyboard.
  - Input follows NumberPicker's InputTextFilter: digits only, values above
    max rejected with the keystroke reverted (e.g. 1 then 3 on a 12-hour
    wheel stays 1; 9 then 4 stays 9), select-all replacement, Backspace to
    empty allowed, AM/PM prefix match, Enter/IME Done commits, focus loss
    validates (empty restores old value), Cancel discards and Set commits.
    Chevron buttons step values respecting 12h/24h wrap, AM/PM clamping and
    11↔12 AM/PM flip; verified at 720p/480p plus a `use_24h=1` disk
    (typed 23:59, chevron wrap 23→00→23 saved 23:59).
- Desktop keyboard mapping fix and Android-x86-style flowOS installer added in
  v1.0.10:
  - **Keyboard:** `platform_fb.cpp` now uses an explicit US QWERTY evdev table
    for `KEY_Q..P`, `KEY_A..L`, `KEY_Z..M` (plus digits, shifted symbols,
    Caps Lock, keypad and Delete) instead of the invalid contiguous range
    check that mapped `z` to `o` and left many letters unmapped. Verified
    with physical QMP key events (`zebra`, `zebra boxing`, `zebraFLOWZ`,
    `!@#`).
  - **Installer:** ISO GRUB menu entry **Install flowOS to hard disk
    (Android-x86 style)** boots with `flowos.installer=1`, skips mounting the
    target, and launches `/sbin/flowos-installer` (Holo Dark wizard with
    Welcome/disk detection, destructive Confirm plan, Installing step
    progress, Error, and Done with Reboot/Power off). It creates an MBR
    partition table (bootable primary partition, LBA 2048), writes GRUB 2
    BIOS `boot.img` + embedded `disk-core.img` (prefix
    `(hd0,msdos1)/boot/grub`), formats with BusyBox mke2fs label `flowOS`
    (ext2 format mounted by ext4), copies kernel/initramfs and
    `/boot/grub/grub.cfg`, and seeds `/system /apps /media /contacts
    /messages /calllog`. Verified 720p/480p; installed disk boots GRUB →
    flowOS with `mounted data disk /dev/vda1` and unlock to launcher. `boot/init`
    prefers `/dev/vda1` (installed disk) and falls back to bare `/dev/vda`
    (live data disk); extra `cdrom sr_mod isofs` modules and busybox
    mke2fs/cp/rm/mv/mknod/blockdev links are included in the initramfs.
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
  Manager and About; Messaging uses fixed Holo Light DarkActionBar; Phone, Calculator,
  Clock, Gallery and Music keep the Holo Dark palette/theme of their ICS
  counterparts.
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
  File Manager and About. Messaging uses fixed Holo Light with a dark action
  bar (`Theme.Holo.Light.DarkActionBar`, as AOSP Mms 4.0.4). Phone, Calculator,
  Clock (DeskClock), Gallery and Music retain the fixed Holo Dark themes of
  their Android 4.0.4 counterparts and now follow their AOSP XML layouts.
- Screen timeout setting is stored but automatic sleep isn't enforced.
- Only slide/none lock screen; no PIN/pattern/password.
- Notification shade shows six items; no swipe-to-dismiss.
- Browser has no TLS/JavaScript; HTTP is basic. MMS attachments are simulated
  (bundled media previews + metadata); no real carrier MMS PDU/network flow.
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
- Installer limits: whole-disk MBR/BIOS only (erases the selected disk,
  no dual-boot partition preservation, no UEFI), BusyBox mke2fs ext2 format
  mounted by the ext4 driver rather than full ext4, single target partition
  shared by `/boot` and `/data`.
- Android 4.0.4 boot animation and Holo ICS polish added in v1.0.11:
  - Replaced the custom flowOS glowing boot splash with the AOSP 4.0.4
    `BootAnimation::android()` fallback technique: original
    `flowos-logo-mask.png` wordmark and unmodified AOSP
    `android-logo-shine.png` texture under `assets/boot/`, black screen,
    centered 2× flowOS wordmark, shine texture scrolled with the original
    offset formula so the highlight slides left→right and turns the gray
    letters white; 3s boot before lock screen, verified at 720p/480p.
  - Added Holo ICS overscroll edge glow (blue gradient at list top/bottom
    while dragging past bounds) and fading scrollbars (visible during
    touch/scroll, fade out over 1s).
  - Flattened APK Installer app-info header (removed rounded translucent
    card; divider-only Holo Light/Dark layout).
- Boot animation wordmark changed from ANDROID to **flowOS** in v1.0.12:
  original `assets/boot/flowos-logo-mask.png` (Roboto Medium cyan-alpha mask,
  256×64) composited over the unmodified AOSP 4.0.4
  `assets/boot/android-logo-shine.png` texture with the same
  `BootAnimation::android()` shine-offset formula; the gray flowOS wordmark
  turns white as the highlight slides left→right, 3s boot at 720p/480p.
- Remaining fidelity gaps: NumberPicker wheel drags snap directly without
  fling momentum and chevron steps skip the 300ms spin animation; alarm
  volume is not wired to PCM audio; Gallery uses virtual albums (no
  MediaStore scanner/video/crop/multiselect); Music is a simulated five-track
  library with no PCM output or real playlist management; MMS attachments are
  simulated; arbitrary APK label/icon resolution from `resources.arsc` is not
  implemented (install copy failure is exercised and shows the AOSP failure
  screen).
- Stopwatch and Timer remain flowOS extras under Clock's Alarms overflow
  (Android 4.0.4 DeskClock shipped only the desk clock and alarms).
- Screen-by-screen verification captures are recorded in
  `docs/VERIFICATION.md` and `docs/screenshots/verify/`: every app/system screen
  in 720p Holo Dark, all theme-aware screens in 720p Holo Light, every Settings
  page in 480p dark/light, all 480p app roots, long-tail modal subscreens and
  functional-path captures including Snooze, automatic timers and factory reset.
- Rare paths not individually captured at 480p: arbitrary third-party APK
  label/icon resolution from `resources.arsc`. Unknown-sources install-blocked,
  corrupt-APK Parse error, install copy-failure result screen, AOSP
  uninstall confirm/progress/finished flow, MMS picture/video/audio attachment
  flows, Clock/Gallery/Music screens and Snooze re-fire are captured/verified.

## Release artifacts

- `dist/flowOS-1.0-x86_64.iso` (23 MiB, BIOS bootable, includes installer payload)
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
7. Add NumberPicker fling momentum and 300ms chevron spin animation; wire
   alarm volume to PCM output when audio lands; add Gallery MediaStore-like
   scanner/video/crop and Music playlist management/decoding; resolve arbitrary
   APK labels/icons from `resources.arsc`.
