# Screenshot gallery

All screenshots are direct QEMU framebuffer captures of a running flowOS 1.0 VM
at native 720 × 1280, except 19, 20, 24, 33–36, 41, 59, 60, 61, 64, 65 and 72
which show 480 × 854 captures (the same Holo canvas rendered at 2/3 scale). The
gallery was refreshed on 2026-12-25 after the flowOS boot wordmark and Holo
ICS polish pass (release v1.0.12); app captures from v1.0.10 remain current.

| File | Screen |
|---|---|
| `01-lock-screen.png` | AOSP 4.0.4 lock screen: right-aligned clock/date/owner, MultiWave outer ring, real AOSP glowing handle drawable, camera/unlock target drawables, status-bar drawables and phase-beam wallpaper |
| `02-home.png` | Holo launcher with AOSP 4.0.4 app icons, Launcher2 search/voice icons, thin clock, carrier widget with Holo 14sp/11sp text, dock and traced ICS nav icons |
| `03-app-drawer.png` | All-apps drawer with APPS/WIDGETS tabs, 96px AOSP launcher icons and 24px labels |
| `04-settings-holo-dark.png` | Settings in Holo Dark: AOSP Settings preference glyphs, 18sp titles, 14sp summaries, blue categories and Holo slanted switches |
| `05-settings-holo-light.png` | Settings in Holo Light: `ab_solid_light_holo` `#dddddd` action bar, `#f3f3f3` window, tinted AOSP Settings glyphs |
| `06-messaging-keyboard.png` | Messaging conversation (Holo Light thread, dark `#222222` action bar, 16sp black body, white bordered blocks with AOSP divots/avatars) with the Holo keyboard open |
| `07-active-call.png` | Simulated LTE call: AOSP `picture_unknown` photo, 80dp `#A0000000` banner with elapsed timer, 74dp red end-call row and 5-button dialpad/audio/mute/hold/add-call row |
| `08-simulated-lte-loss.png` | Holo notification shade with AOSP app icons, real AOSP quick-settings/clear-all icons and LTE-loss notice |
| `09-apk-inspector.png` | APK Installer on the demo disk in Holo Light with flat Holo app-info header, 17sp/12sp typography, manifest rows and permissions |
| `10-about-flowos.png` | About flowOS in Holo Light with original logo, 24sp heading, 13sp body/rows, 11sp disclosure and standard buttons |
| `11-music.png` | AOSP 4.0.4 Music playback screen: 220dp `album_border_large` art, current-playlist/shuffle/repeat column, artist/album/song info rows, `#ff5a5a5a` transport bar with AOSP media buttons and old-Music green-gradient seekbar |
| `12-browser.png` | Browser local `flow://start` page in Holo Dark with AOSP action-bar icons |
| `13-gallery.png` | ImageGallery-style 3-column grid: 92dp square cells, 8dp spacing, 68px side padding on black |
| `14-recents.png` | ICS recent-apps card stack without extra header chrome |
| `15-simulation.png` | Telephony simulation settings in Holo Light with AOSP PreferenceCategory header |
| `16-file-manager.png` | File Manager in Holo Light with final 17sp/13sp rows, AOSP action icons and persistent internal storage |
| `17-network-dropdown.png` | Mobile network page in Holo Light with AOSP-style spinner/dropdown |
| `18-dropdown-open.png` | Holo dropdown popup open with 18sp/48dp rows and blue check mark |
| `19-480p-lock-screen.png` | 480p boot: AOSP lock screen on a 480 × 854 panel |
| `20-480p-home.png` | 480p boot: scaled Holo launcher with AOSP icons after unlock |
| `21-wired-network.png` | Wired network page in Holo Light with AOSP PreferenceCategory header and real QEMU NAT details |
| `22-http-browser.png` | Browser loading a real HTTP page through QEMU NAT; server logged the Galaxy Nexus Android 4.0.4 user agent |
| `23-mouse-cursor.png` | Compositor cursor over the launcher on the final BIOS ISO boot (720p) |
| `24-480p-wired-network.png` | 480p render of the wired-network page in Holo Light |
| `25-browser-holo-light.png` | Browser local page in Holo Light with theme-aware readable text |
| `26-holo-theme-dialog.png` | Holo AlertDialog (dark): 64dp title area, blue 22sp title, blue divider, 18sp message, 48dp equal-width borderless buttons |
| `27-lock-screen-camera-target.png` | Lock screen dragging: real AOSP activated camera target drawable |
| `28-lock-screen-unlock-target.png` | Lock screen dragging: real AOSP activated unlock target drawable |
| `29-clock-alarm-editor.png` | AOSP Set alarm screen: Turn alarm on, Time, Repeat, Ringtone, Vibrate preferences, Label EditText and Cancel/OK borderless bar |
| `30-people-delete-dialog-light.png` | Holo Light confirmation dialog with blue title divider and equal-width Cancel/Delete buttons |
| `31-security-lock-dialog-light.png` | Holo Light screen-lock chooser dialog |
| `32-incoming-call.png` | Simulated incoming call: banner + `#8033b5e5` INCOMING CALL strip and black MultiWave panel with AOSP answer/decline/respond-via-SMS targets and call handle |
| `33-timer-complete.png` | Clock Timer (flowOS extra via Alarms overflow) at 00:00 with `Timer complete` state and Reset (480p) |
| `34-alarm-ringing.png` | AOSP `AlarmAlertFullScreen`: wallpaper + centered `alarm_alert_fullscreen_bg` 9-patch panel, 80dp 4:42 AM clock, Snooze and Dismiss (480p) |
| `35-apk-uninstall-dialog.png` | AOSP PackageInstaller `UninstallerActivity` confirmation: app snippet, "This application will be uninstalled." and Cancel/OK bar (Holo Light demo disk; progress/result in `v108-*`) |
| `36-file-delete-dialog.png` | File Manager delete confirmation on a newly created folder (480p) |
| `37-launcher-widgets.png` | Launcher widgets page: People widget and ICS-style 4x1 Music widget with AOSP previous/play/next icons |
| `38-factory-reset-dialog.png` | Factory data reset confirmation dialog (720p) |
| `39-alarm-snooze-rering.png` | AOSP alarm alert re-firing five minutes after Snooze with the configured 5-minute snooze duration (720p) |
| `40-auto-incoming-call.png` | Incoming call produced by the automatic simulation timer (720p) |
| `41-apk-details-480p.png` | APK Installer details on the demo disk at 480×854 |
| `42-phone-dialer.png` | AOSP 4.0.4 Dialtacts dialer: stacked icon tabs, sparse dark texture, 180×125 cyan digit images, search/call/overflow strip |
| `43-phone-call-log.png` | Call log with day headers, 64dp default contact photos, 18sp names, 14sp numbers/dates, coloured call-type icons and call button |
| `44-calculator.png` | AOSP 4.0.4 Calculator simple pad after 12 + 3 = 15: NoActionBar black layout, 30sp display, DELETE/CLR key, 9-patch light/dark keys and overflow dots |
| `45-messaging-thread.png` | Messaging thread (Alex Chen): incoming/outgoing white blocks with AOSP divot tails, 64dp avatars, delivered icon, action-bar subtitle and white composer |
| `46-mms-attach.png` | MMS Attach chooser: Holo light AlertDialog with `ic_dialog_attach` and the seven AOSP attachment-type icons/labels |
| `47-mms-sent.png` | Sent MMS with bundled `nebula.png` preview below the date row, details indicator and auto-reply in the conversation |
| `48-calculator-advanced.png` | Calculator advanced pad: `sin cos tan / ln log ! / π e ^ / ( ) √` on AOSP dark function keys |
| `49-apk-install-confirm.png` | AOSP PackageInstaller `install_confirm` screen: app_details icon/22sp-label snippet with thin rule, 16sp question, scrollable permission list with AOSP labels, Cancel/Install borderless bar |
| `50-clock-desk.png` | AOSP DeskClock full-screen clock: dimmed wallpaper, right-aligned 92dp thin time/20dp AM-PM, 15sp date, `Alarm set: 7:30 AM` line with `ic_lock_idle_alarm` |
| `51-clock-alarms.png` | AOSP Alarms screen: action bar "Alarms" + overflow, Add alarm row with `ic_menu_add`, 68dp alarm rows with Holo checkboxes, 18sp times/AM-PM and 14sp bold labels |
| `52-clock-time-picker.png` | AOSP TimePickerDialog on Holo Dark in NumberPicker's initial SMALL input-controls state: 18sp EditText values (7 : 00 AM) between real `numberpicker_selection_divider` 9-patches, `numberpicker_up/down_*_holo_dark` chevrons, dim clipped ±1 rows and Cancel/Set |
| `53-clock-ringing.png` | 720p AOSP full-screen alarm alert panel (4:37 AM) over the dimmed wallpaper |
| `54-gallery-albums.png` | AOSP GalleryPicker two-column album grid: 142dp center-cropped covers with `frame_gallery_preview_album` overlay and 14sp white titles |
| `55-gallery-viewer.png` | ViewImage viewer: fit image on black, AOSP prev/next camera arrow overlays, action bar with Details icon and Slideshow |
| `56-music-artists.png` | AOSP 4.0.4 Music browser: 64dp Artists/Albums/Songs/Playlists TabWidget with AOSP tab icons and buttonbar 9-patches; Artists list with expand chevrons |
| `57-music-songs.png` | Music Songs tab playing Phase Beam: active row highlighted with `indicator_ic_mp_playing_list`, 64dp `music_bottom_playback_bg` now-playing bar with equalizer icon |
| `58-clock-settings.png` | AOSP Clock Settings screen: Alarm in silent mode, Alarm volume, Snooze duration (10 minutes default), Auto-silence, Volume buttons, Set default ringtone |
| `59-apk-install-blocked-480p.png` | AOSP "Install blocked" dialog when Unknown sources is disabled (480p) |
| `60-mms-video-attachment-480p.png` | MMS video attachment Message details (`Type: Multimedia message`, video metadata) with the video bubble in the thread (480p) |
| `61-apk-parse-error-480p.png` | AOSP Parse error dialog ("There is a problem parsing the package.") for corrupt `broken.apk` (480p) |
| `62-clock-alarm-volume.png` | AOSP `VolumePreference` alarm volume dialog (`seekbar_dialog.xml`): compact Holo dark panel, single SeekBar on STREAM_ALARM level 0–7, Cancel/OK |
| `63-apk-install-failed.png` | AOSP `InstallAppProgress` failure result: `ic_fail` (ic_result_status level 1), "Application not installed", centered reason and Done |
| `64-time-picker-24h-480p.png` | 480p 24-hour TimePickerDialog in SMALL input-controls state: two EditText/chevron NumberPickers (07 : 00), no AM/PM wheel |
| `65-apk-uninstall-480p.png` | 480p AOSP `UninstallAppProgress`: app snippet, "Uninstall finished" and full-width OK (480p) |
| `66-clock-time-keyboard.png` | NumberPicker centre-tap text entry: select-all highlight on the hour EditText, dialog shifted above the AOSP LatinIME 4-column numeric keypad (`Number keypad` strip) |
| `67-clock-time-large-drag.png` | NumberPicker LARGE selector wheel (five fading rows, blue dividers, 10/11/12) shown while dragging the hour wheel before it settles back to SMALL |
| `68-installer-welcome.png` | Android-x86-style flowOS installer Welcome: Holo Dark action bar, detected `/dev/vda · 128 MB` card, numbered Install/Reboot/Power off rows |
| `69-installer-confirm.png` | Installer destructive confirmation: warning banner "All data on /dev/vda will be erased." and installation plan card |
| `70-installer-progress.png` | Installer progress: 29% Holo blue bar, current step, checked ISO mount/MBR rows and pending GRUB/format/mount/copy/sync rows |
| `71-installer-complete.png` | Installer Done: blue check disc, installed-to summary card (GRUB/system/data/boot menu) and Power off / Reboot buttons |
| `72-installer-480p.png` | 480p render of the installer Welcome screen |
| `73-keyboard-input.png` | Physical keyboard input after the evdev mapping fix: Clock Label shows `zebraFLOWZ` with Shift held for `FLOWZ` |
| `74-boot-android-gray.png` | Android 4.0.4-style boot animation: black screen with gray centered flowOS wordmark over the AOSP shine texture (720p) |
| `75-boot-android-shine.png` | Boot animation shine highlight passing left-to-right and turning part of the flowOS wordmark white (720p, ~2.1s) |
| `76-overscroll-glow-dark.png` | Android 4.0 Holo blue edge glow at the top of Holo Dark Settings during overscroll |
| `77-overscroll-glow-light.png` | Android 4.0 Holo blue edge glow at the top of Holo Light Settings during overscroll |

## Full verification matrices

`docs/screenshots/verify/` contains labelled contact sheets from the final
build:

- `720p-dark-system.png`, `720p-dark-settings-1.png`,
  `720p-dark-settings-2.png`, `720p-dark-apps-1.png`,
  `720p-dark-apps-2.png` — all 720p Holo Dark screens.
- `720p-system-themes.png`, `720p-light-settings-1.png`,
  `720p-light-settings-2.png`, `720p-light-apps.png` — 720p Holo Light,
  forced-dark checks and system overlays.
- `480p-dark-1.png`, `480p-dark-2.png`, `480p-dark-settings-lower.png`,
  `480p-light-settings-1.png`, `480p-light-settings-2.png`,
  `480p-light-apps.png` — 480×854 app roots, full Settings coverage (all top
  and lower pages in both themes) and light theme-aware screens.
- `v104-functional-paths.png` — timer completion/reset, alarm scheduling/ringing/
  dismissal, File Manager create/rename/delete, and APK details/uninstall.
- `480p-modals-1.png`, `480p-modals-2.png` — long-tail modal subscreens at
  480×854: launcher widgets/search, File Manager context/new/rename/properties/
  text viewer/delete, People edit/delete/search, Clock editor/analog/stopwatch,
  Gallery grid/viewer, Messaging new/menu/details/keyboard, Browser address
  edit, active call, and demo-disk APK details/uninstall.
- `v105-functional-paths.png` — automatic SMS + automatic call timers, alarm
  Snooze 5-minute re-fire and dismissal, factory data reset wiping a user marker
  folder and rebooting to fresh seeded data.
- `v105-custom-panels.png` — final-build alignment of flowOS-only apps/widgets/
  menus: launcher People/Music/carrier widgets, About flowOS, File Manager,
  APK Installer, Browser overflow menu, and 480p long-tail screens.
- `v106-phone-calculator-messaging.png` — 720p final-build audit of the AOSP
  4.0.4 ported apps: Phone dialer/digits/call log/contacts/active call/answered
  call/incoming MultiWave call, Calculator simple + advanced, Messaging list,
  new message, thread, attach chooser, attachment editor, sent MMS and MMS
  details dialog.
- `v106-apk-install-flow.png` — 720p PackageInstaller flow on the demo+F-Droid
  test disk: APK details, install_confirm, Installing…, Application installed,
  Open disclosure dialog and installed details.
- `v106-480p-phone-calculator.png` — 480×854 Phone/Calculator screens including
  MultiWave incoming call, answered call, respond-via-SMS thread and advanced
  pad.
- `v106-480p-messaging.png` — 480×854 Messaging screens: list, new-message
  recipients editor, threads, attach dialog, attachment editor, sent MMS,
  MMS context menu/details and respond-via-SMS thread.
- `v106-480p-apk-install.png` — 480×854 install_confirm, Installing…,
  Application installed and Open disclosure.
- `v106-snapshot-restore.png` — offline snapshot verification: `snap` marker
  folder created, `two` folder added afterwards, and after
  `tools/vm-restore.sh` only `snap` remains on the restored disk.
- `v107-clock-gallery-music.png` — 720p final-build audit of the AOSP 4.0.4
  Clock, Gallery and Music ports: DeskClock, Alarms, context menu, Set alarm,
  time/repeat/ringtone dialogs, Clock Settings, delete confirmation, ringing
  alert, GalleryPicker albums, ImageGallery grid, ViewImage viewer/arrows/
  slideshow, Details dialog, Music Artists/expanded albums/Albums/Songs/filter/
  now-playing bar/player/shuffle+repeat/seek/next-track.
- `v107-480p-clock-gallery-music.png` — the same Clock/Gallery/Music surfaces
  captured at 480×854, including the alarm ringing/dismiss cycle.
- `v107-480p-rare-paths.png` — 480p rare paths: Unknown sources on/off,
  "Install blocked" dialog and Settings hand-off, install confirm, corrupt-APK
  Parse error dialog, Clock Label-field keyboard auto-scroll, refreshed Timer
  complete screen, and MMS video/audio attachment editor/send/details.
- `v107-snooze5.png` — Clock Settings Snooze duration set to 5 minutes,
  scheduled alarm ringing, Snooze confirmation, re-fire after five minutes and
  Dismiss with one-shot alarm disabled.
- `v108-clock-wheels-settings.png` — 720p Clock Settings with Alarm volume,
  volume SeekBar dialog at levels 5/7/0, NumberPicker wheels with hour/minute
  drag+tap selection, AM/PM clamp and 11 AM→12 PM flip→1 PM cycle.
- `v108-480p-clock-wheels-24h.png` — 480p Clock Settings/alarm volume, wheel
  selection and 24-hour mode (two wheels, 07→09, minutes→09, 09→04→00→23 wrap,
  saved 23:09 in editor and Alarms).
- `v109-clock-numberpicker-ime.png` — 720p NumberPicker SMALL input controls,
  centre-tap edit with select-all and numeric keypad, typed digits, invalid
  key rejection, Enter commit, chevron inc/dec and AM/PM toggles, LARGE wheel
  during drag + settle to SMALL, 11→12 AM/PM flip, typing with keyboard open
  then tapping a chevron, Cancel discard, Set while keyboard open, and saved
  Alarms entry.
- `v109-480p-clock-numberpicker.png` — 480p SMALL controls, edit/keypad, 9:45
  AM flow, hour edit and Set-while-keyboard-open saving 8:45 AM.
- `v109-480p-clock-24h.png` — 480p 24-hour two-wheel SMALL picker, typed
  23:59, chevron wrap 23→00→23, editor and saved 23:59 alarm.
- `v110-installer.png` — 720p/480p flowOS installer Welcome/Confirm/Installing/
  Done plus lock screen and launcher on the installed disk booted without ISO.
- `v110-keyboard-input.png` — physical keyboard entry evidence: `zebra`,
  `zebra boxing`, shifted `zebraFLOWZ` and shifted symbols `!@#`.
- `v111-boot-animation.png` — 720p and 480p boot frames: gray flowOS
  wordmark, shine highlight moving left-to-right and turning letters white,
  and lock screen after boot.
- `v111-holo-ics-polish.png` — flat Holo APK details header, dark/light edge
  glow overscroll and scrollbar fade/hide sequence.
- `v108-*` — previous v1.0.8 capture set: alarm-volume SeekBar dialog
  (`v108-clock-wheels-settings.png`, `v108-480p-clock-wheels-24h.png`) and
  AOSP PackageInstaller install/uninstall flows
  (`v108-apk-uninstall-install.png`, `v108-480p-apk-flows.png`); the Time
  picker sequence is superseded by `v109-*`.
- `v108-apk-uninstall-install.png` — 720p AOSP PackageInstaller screens:
  Settings App info Uninstall → uninstall_confirm → uninstalling → finished →
  Apps empty; install_confirm, installing with hidden buttons, failure result
  with reason, success with ic_success, Open disclosure and details.
- `v108-480p-apk-flows.png` — 480p install confirm/installing/failure result,
  APK Installer details → uninstall confirm → uninstalling → finished → empty
  list, and successful reinstall details with Uninstall action.

Per-screen coverage and observed behaviour are in
[`VERIFICATION.md`](VERIFICATION.md). The screenshots show real app state; they
are not mockups. A demo snapshot with the installed APK and messages is
preserved as a release asset.
