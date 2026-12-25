# Testing and observed results

Run date: 2026-12-24. Host: Manjaro Linux x86_64 with KVM; QEMU 11.1.3;
guest boot kernel 6.12.117. Guest displays 720 × 1280 and 480 × 854 XRGB8888;
the 480p panel presents the same 720 × 1280 logical UI at 2/3 scale.

## Build artifacts

| Artifact | Result |
|---|---|
| `build/flowd` static system server | built, 4.6 MiB (v1.0.12 audit build) |
| `build/flowos-installer` | built, 2.9 MiB static Holo Dark installer |
| `build/initramfs.img.gz` | built, 8.8 MiB (adds installer + ISO 9660/CD-ROM modules), executable bits verified |
| `dist/flowOS-1.0-x86_64.iso` | rebuilt, 22 MiB, ISO-9660 bootable |
| `dist/flowOS-1.0-data-blank.img.gz` | 137 KiB gzip; blank 128 MiB ext4 disk |
| `dist/flowOS-1.0-demo-holo-light-apk.raw.gz` | 21 MiB gzip; tested demo snapshot |

Source and docs are committed; the ISO and data images are GitHub release assets.

## Holo fidelity audit (this run)

Every app and system screen was captured on the final build. The full screen
checklist with coverage per mode is in [`VERIFICATION.md`](VERIFICATION.md);
contact sheets are in `docs/screenshots/verify/`.

| Test | Observed |
|---|---|
| AOSP source alignment | Rechecked `android-4.0.4_r2.1` `colors.xml`, `themes.xml`, `styles.xml`, `dimens.xml`, `alert_dialog_holo.xml`, `screen_action_bar.xml`, `keyguard_screen_tab_unlock.xml`, `MultiWaveView.java`, `LockScreen.java`, SystemUI xhdpi bitmaps |
| Holo Light action bar | Settings → Display → Theme → Holo Light renders `ab_solid_light_holo` `#dddddd` bar, black title, 40% black action icons, `#d2d2d2` bottom rows and drop shadow (verified 720p/480p) |
| AlertDialog | 64dp (128px) title area, 22sp blue title, 2dp blue divider, 18sp message, 48dp full-width equal-weight borderless button bar; verified theme, screen-lock and contact-delete dialogs in dark and light |
| Popup/overflow menu | 18sp labels, 48dp (96px) rows, 250dp panel, blue check; verified Browser overflow dark/light at 720p and 480p |
| SeekBar | Holo scrubber thumb: 60% `#33b5e5` halo with solid cyan centre; pressed rim style; verified in Settings Display/Sound and Music player |
| Action-bar tabs | 48dp (96px) stacked row, `#111111` surface, full-width blue selected indicator, vertical dividers; verified Phone (3 tabs) and Clock (4 tabs) |
| Navigation glyphs | Traced from SystemUI 160×96 xhdpi bitmaps: U-turn Back arrow, closed pentagon Home (no eaves), overlapping-sheet Recents; verified at 720p and 480p |
| AOSP drawables | Bundled unmodified AOSP 4.0.4 xhdpi PNGs: app launcher icons, `stat_sys_signal_*`, `stat_sys_battery_*`, notification icons, quick-settings/clear, action-bar, QSB, Settings preference glyphs and `ic_lockscreen_*` handle/targets; used on final build and visible in refreshed captures |
| Lock screen layout | AOSP right-aligned thin clock/date/owner; MultiWave outer ring radius 270px at (360, 1098); real 216×216 AOSP handle and camera/unlock normal/activated target drawables; carrier bottom; verified initial, camera-active and unlock-active states |
| Lock screen gestures | Drag handle right to unlock target → launcher; drag handle left to camera target → unlocks and opens Gallery; target snaps and glows while dragged; verified 720p and 480p |
| Gallery albums scroll | Third ("Screenshots") album scrolls into view instead of being clipped under the nav bar; verified |
| Clock alarm editor | AM/PM toggle, HOUR/MINUTE labels and steppers no longer overlap; selected AM/PM shows blue underline; verified 720p and 480p |
| APK details layout | Details screen scrolls; Uninstall moved to end of scroll content so it no longer overlaps the permissions list; verified on the F-Droid demo disk |
| Holo Dark vs Light audit | All theme-aware screens captured in both themes: every Settings page, People list/detail/edit/search/dialogs, Browser page/menu, File Manager browse/menu/properties, APK Installer, About flowOS; Phone, Calculator, Clock, Gallery and Music retain Holo Dark; Messaging uses the fixed `Theme.Holo.Light.DarkActionBar` of AOSP Mms (`#222222` bar over white/light content) |
| 480p matrix | All app roots plus Settings main/Wi-Fi/Wired/Mobile/Display, dropdown, theme dialog, shade, recents, power menu, OCR-free readable labels verified at 480×854; light and dark theme pages captured |
| 480p lower Settings | All lower secondary Settings pages captured at 480×854 in dark and light: Apps, App info, Security + dialog, Owner, Language, Backup, Date & time, Simulation, Test numbers, Power, About phone; all top Settings pages also captured at 480p light |
| 480p long-tail modals | 480p captures added for launcher widgets/search, File Manager context menu/new folder/rename/properties/text viewer/delete dialog, People edit/delete/search, Clock editor/analog/stopwatch, Gallery grid/viewer, Messaging new/context/details/keyboard, Browser address edit, active call, and demo-disk APK details/uninstall dialog (`480p-modals-1/2.png`) |
| Custom flowOS-only panels | Launcher Music 4x1 widget (AOSP media transport icons, 14sp/11sp text), People/carrier widgets, About flowOS (24sp heading, 13sp body/rows, 11sp disclosure), File Manager (17sp/13sp rows, 26px properties), APK Installer (17sp title, 12sp metadata/rows), popup menus (AOSP glyphs, primary-text labels, no red menu text) aligned to Holo metrics (`v105-custom-panels.png`) |
| AOSP 4.0.4 Phone/Dialtacts port | Rewritten around AOSP resources/layouts: 48dp icon tab strip (dialer/history/contacts 64×64 assets), 20:65:15 dialpad weights, 35sp digits field + 56dp delete button, 180×125 AOSP `dial_num_*_wht` keypad images, 90×90 call icon with `#8bc53f` pressed overlay, search/overflow strip; call log uses 64dp `ic_contact_picture_holo_dark`, 18sp name, 14sp number/date, coloured call-type icons; verified 720p/480p (`42`, `43`, `v106-phone-calculator-messaging.png`) |
| AOSP 4.0.4 call screen | `picture_unknown` full-bleed photo, 80dp `#A0000000` banner (18sp name, 14sp number, elapsed timer), `#8033b5e5` state strip, 74dp `#a30e0e` end-call row with `ic_end_call`, 5-button dialpad/audio/mute/hold/add-call row; verified Dialing and Active (`07`, `v106-*`) |
| AOSP 4.0.4 incoming call | Black MultiWave-style panel with real 216×216 `ic_lockscreen_answer/decline/text` target drawables and `ic_in_call_touch_handle_normal`: drag right answers, left declines, up declines and sends SMS; verified 720p/480p (`32`, `v106-480p-phone-calculator.png`) |
| AOSP 4.0.4 Mms port | `Theme.Holo.Light.DarkActionBar` added (`darkActionBar` theme flag); white list (#fff unread/#eee read, 64dp rows, default contact avatars, bold unread, count suffix, date/attachment icon), `#f1f1f1` thread with white `#ccc`-bordered blocks, AOSP divot wedges, 64dp avatars, 16sp black body, 14sp `#ccc` date, delivered/details icons; verified 720p/480p (`45`, `47`, `v106-*`) |
| AOSP 4.0.4 Mms attachments | Attach action opens Holo AlertDialog with `ic_dialog_attach` + 7 AOSP attachment types; Pictures/Capture picture attach bundled images, Video/Audio/Slideshow attach simulated metadata; editor strip with preview + View/Replace/Remove buttons above white composer; Send creates MMS bubble with image preview, details icon, timestamp, auto-reply; long-press → View details shows `Type: Multimedia message`, priority, size, attachment (`v106-*`) |
| AOSP 4.0.4 Calculator port | `Theme.Holo.NoActionBar`, black background, display/function/keypad 3:1.5:10 weights, right-aligned 30sp white display, 48dp overflow button with Clear history/Advanced/Basic popup, function strip + quarter-width DELETE/CLR key (15dp), 4×4 simple pad and 3×4 advanced pad on real AOSP 9-patch light/dark keys at 40sp/30sp; 12+3=15; advanced parser handles sin/cos/tan/ln/log/!/π/e/^/√/parentheses (`44`, `48`, `v106-*`) |
| AOSP PackageInstaller flow | `app_details.xml` snippet (icon + 22sp label + 4dp progress area), 16sp `install_confirm` question/security copy, scrollable permissions, Cancel/Install bar; Installing… shows the indeterminate bar with the button panel hidden; result uses `ic_result_status` `ic_success`/`ic_fail` + "Application installed"/"Application not installed" (failure keeps the reason centered and shows Done); Open shows runtime disclosure. Verified 720p/480p, including the failure screen on a disk whose `/apps` path is a file (`49`, `63`, `v108-*`) |
| AOSP Uninstaller flow | Settings → Apps → App info **Uninstall** and APK Installer details **Uninstall** share `uninstall_confirm` ("This application will be uninstalled.", Cancel/OK) → `Uninstalling…` indeterminate progress → `Uninstall finished` + full-width OK → returns to Apps list empty; Cancel returned to details; Back ignored while uninstalling. Verified 720p and 480p (`35`, `65`, `v108-apk-uninstall-install.png`, `v108-480p-apk-flows.png`) |
| Snapshot create / restore | Created `snap` via File Manager; `tools/vm-snapshot.sh v106test`; created `two`; `tools/vm-restore.sh v106test`; restored disk sha256 == snapshot; reboot showed `snap` only (`v106-snapshot-restore.png`) |
| AOSP 4.0.4 Clock / DeskClock port | Launcher opens full-screen DeskClock over dimmed wallpaper (92dp thin clock/20dp AM-PM, 15sp date, `Alarm set:` line with `ic_lock_idle_alarm`); tapping opens Alarms (`alarm_clock.xml` fixed Add alarm row with `ic_menu_add`, 68dp rows with Holo checkbox column, 18sp time/AM-PM, bold 14sp label, repeat-days line, overflow + long-press context menu/delete dialog). Set alarm is a `set_alarm.xml` preference list with Turn alarm on, Time, Repeat, Ringtone, Vibrate, Label EditText and Cancel/Delete/OK bar; Time opens the AOSP TimePickerDialog SMALL EditText/chevron controls with centre-tap IME and wheel, Repeat a 7-day multi-choice dialog, Ringtone a Holo list. Clock Settings includes Alarm volume SeekBar dialog, Snooze duration (5–30 min), Auto-silence, Volume buttons and Default ringtone. Verified 720p/480p (`50`–`53`, `58`, `62`, `66`, `67`, `v109-*`) |
| AOSP TimePicker SMALL/IME/wheel | NumberPicker opens in AOSP SMALL input-controls state (EditText between blue dividers, 40×24 `numberpicker_up/down_*_holo_dark` chevrons, dim clipped ±1 rows). Centre-tap opens edit with select-all highlight and 4-column LatinIME number keypad; typed 9 + rejected 4 stays 9; Backspace clears; Enter commits 9:00 AM; minute 45; chevrons 45→46→45; AM/PM chevrons toggle PM/AM; drag expands LARGE wheel (9→11) and settles SMALL 11:45 AM; hour chevron 11→12 flips to PM; typing 8 then tapping minute chevron commits 8, steps 45→46 and dismisses keyboard; Cancel discards typed 5; Set while keyboard open saves 8:00 AM; 480p repeats initial/edit/9:45/8:45. `use_24h=1` 480p: two SMALL wheels 07:00, typed 23/59, chevron wrap 23→00→23, saved 23:59 (`52`, `64`, `66`, `67`, `v109-clock-numberpicker-ime.png`, `v109-480p-clock-numberpicker.png`, `v109-480p-clock-24h.png`) |
| Clock Settings alarm volume | `VolumePreference` dialog (`seekbar_dialog.xml`): compact Holo dark panel, one 20dp-padded SeekBar at STREAM_ALARM level 0–7, Cancel/OK, no percent text; 720p/480p verified level 5 → 7 persisted on OK, Cancel preserved previous value (`58`, `62`, `v108-*`) |
| AOSP alarm alert + Snooze duration + repeat days | `alarm_alert_fullscreen_bg` 9-patch panel over wallpaper with 80dp clock, Snooze and Dismiss; Snooze duration set to 5 minutes in Clock Settings, one-shot alarm rang, Snoozed, re-fired after 5 min, Dismissed (checkbox unchecked). Mon/Wed repeating alarm did not fire on Friday and showed `Mon, Wed`; repeatDays persisted in `alarms.tsv` (`53`, `34`, `v107-snooze5.png`) |
| AOSP 4.0.4 Gallery port | GalleryPicker 2-column 148dp album cards (142dp center-crop + `frame_gallery_preview_album` + 14sp white titles, black background); ImageGallery 3-column 92dp/8dp-spaced grid; ViewImage black viewer with AOSP prev/next arrow overlays, swipe, Slideshow toggle and `ic_menu_view_details` Details dialog; verified 720p/480p (`54`, `55`, `13`, `v107-*`) |
| AOSP 4.0.4 Music port | Theme.NoTitleBar 64dp top TabWidget with AOSP buttonbar 9-patches and selected/unselected tab icons; expandable Artists group/album rows; Albums/Songs/Playlists lists (64dp rows, 64dp art slot, 18sp/14sp/12sp type, playing indicator, album-filter header); 64dp now-playing bar; `audio_player.xml` player with 220dp album border art, playlist/shuffle/repeat column, icon info rows, #5a5a5a transport bar, AOSP media buttons, green seekbar + handle; shuffle on, repeat-all/once, seek, next track, now-playing bar return verified 720p/480p (`11`, `56`, `57`, `v107-*`) |
| Rare 480p paths | 480p Unknown sources OFF → APK Install package → AOSP Install blocked dialog → Settings opens Security; re-enable → install_confirm; corrupt `broken.apk` opens AOSP Parse error dialog; MMS Videos/Audio attachment editor, simulated playback toast, sent card and Multimedia details (`59`, `60`, `v107-480p-rare-paths.png`) |
| AOSP 4.0.4-style boot animation | 720p/480p boot frames captured from the final build: black screen with gray flowOS wordmark (original mask over unmodified AOSP shine texture); `android-logo-shine.png` highlight passed left-to-right and turned part of the mask white (t≈2.1s); lock screen followed after 3s boot (`74`, `75`, `v111-boot-animation.png`) |
| Holo ICS polish | Settings overscroll produced Holo-blue top/bottom edge glow in dark and light; scrollbar faded after release and hid after ~1s; APK Installer details flat Holo header verified in Holo Light (`09`, `76`, `77`, `v111-holo-ics-polish.png`) |
| Physical keyboard mapping | `platform_fb.cpp` explicit US QWERTY evdev table; QMP key events into Clock Label produced `zebra`, `zebra boxing`, shifted `zebraFLOWZ`, and shifted `!@#`; old range check (z→o, many letters unmapped) fixed (`73-keyboard-input.png`, `v110-keyboard-input.png`) |
| Android-x86-style installer | ISO GRUB menu entry "Install flowOS to hard disk (Android-x86 style)" boots with `flowos.installer=1`; Welcome detects `/dev/vda` 128 MB; Confirm plan; Installing steps mount ISO → MBR partition → GRUB boot.img/core.img → mke2fs label flowOS → mount → copy kernel/initramfs/grub.cfg + seed dirs → sync/unmount; Done screen Reboot (`reboot: Restarting system`) and Power off (QEMU exit) verified at 720p/480p (`68`–`72`, `v110-installer.png`); target partition verified via MBR bytes and debugfs |
| Installed disk boot | Booted the installed disk without ISO: GRUB loaded kernel/initramfs from `/dev/vda1`; serial logged `flowOS: mounted data disk /dev/vda1`, 720p display, DHCP and system server; drag-unlocked to launcher (`v110-installer.png` tiles 09–10) |
| Modal overlay tap fix | Menu and dialog items now activate on release via `UI::overlayTap`; fixes confirmation dialogs opened from long-press menus being immediately dismissed by the still-pressed pointer (verified with File Manager Delete) |
| DPI scaling regression | 480p screenshots are 480×854 with the same logical layout; input coordinates stay logical (virtual-touch) and QMP pointer events were also validated at 480p (ISO drag-unlock + cursor) |
| Existing regression checks | Direct kernel/initramfs and BIOS ISO boot to the lock screen at 720p and 480p; lock ring unlock; launcher; drawer; shade; recents; power menu; Phone call log/contacts; calculation 7+5=12 and history; Messaging keyboard; Gallery viewer; Music player; File Manager; APK details |

## Functional verification (carried forward and rechecked)

| Test | Observed |
|---|---|
| Direct kernel + initramfs boot | Reached flowOS lock screen at 720×1280 |
| BIOS ISO boot (720p) | Final ISO GRUB → kernel → flowOS lock screen; unlocked to launcher via QMP pointer drag; compositor cursor visible |
| BIOS ISO boot (480p) | Final ISO booted 480×854; serial logged `480p display 480x854, logical 720x1280 (scaled)`; lock screen and QMP drag unlock to launcher verified |
| 480p virtual-touch input | Logical virtual-touch coordinates drive the scaled panel; lock drag `360,1098 → 600,1098` unlocked |
| Real QEMU DHCP | `eth0` up, lease 10.0.2.15, gateway 10.0.2.2, DNS 10.0.2.3 |
| Wired network Settings | Link, IPv4, gateway, DNS, MAC, traffic counters and test button rendered at 720p and 480p |
| Browser HTTP | Browser loaded `http://10.0.2.2:8000/` through QEMU NAT; title `UA Probe` rendered |
| Browser UA spoof default | Probe server logged `GET / UA=Mozilla/5.0 (Linux; U; Android 4.0.4; en-us; Galaxy Nexus Build/IMM76I) AppleWebKit/534.30 (KHTML, like Gecko) Version/4.0 Mobile Safari/534.30` |
| Browser UA toggle | Overflow menu's checked **Galaxy Nexus UA** item toggled off; Reload logged `GET / UA=flowOSBrowser/1.0 (Holo)` |
| Action-bar callbacks | Overflow, Reload, Search, Add, Save and Delete callbacks active |
| Lock screen camera target | Drag to left target showed glowing white camera disc; release unlocked and opened Gallery |
| Call flow | Dialer keypad digits via AOSP assets → dial → 1.9 s Dialing state (`DIALING...` strip) → Active screen with banner timer, red end-call row and 5-button row; ended call appears in Call log |
| Incoming call | Triggered via Settings → Simulation; AOSP banner + INCOMING CALL strip + black MultiWave panel with answer/decline/respond-via-SMS target drawables; drag right answered and showed running timer; drag up declined and sent the reply SMS; verified 720p/480p |
| Messaging keyboard | Thread compose field opens the Holo keyboard above the white composer (attachment editor stays above it); verified on final build |
| Calculator | `12 + 3 =` shows `15` and switches DELETE → CLR; overflow shows Clear history / Advanced; Advanced renders the AOSP 3×4 pad; simple pad key geometry verified 720p/480p |
| File Manager create/rename/delete | Created `zztest` via on-screen keyboard, renamed to `zzrenamed`, deleted through long-press menu → confirmation dialog; toast `Deleted zzrenamed` and row removed (720p and 480p) |
| Clock timer expiry | 1-minute timer started, reached 00:00 with `Timer complete` + `Timer finished` toast, Reset returned to 05:00 |
| Alarm firing | Alarm scheduled for next UTC minute rang on the AOSP `alarm_alert_fullscreen_bg` panel; Dismiss returned to Clock → Alarms (`34`, `53`, `v107-*`) |
| Alarm Snooze 5-minute re-fire | Snooze duration set to 5 minutes in Clock Settings; alarm rang at 04:49 → Snooze → re-fired at 04:54 → Dismiss returned to Alarms with the one-shot alarm unchecked (`39`, `v107-snooze5.png`) |
| Automatic simulation timers | Settings Simulation switches ON call `setAutoSms/setAutoCalls`; automatic SMS arrived after ~61 s (shade notification from Taylor Brooks); automatic incoming call rang after ~122 s and declined back to Simulation |
| Factory data reset | On a fresh persistent disk, marker folder `/data/resetme` existed before reset; Reset dialog → reboot (`system server started` count 2) → `/data/resetme` gone, fresh seeded data restored, Holo Dark default restored |
| APK inspector | Demo disk: F-Droid installed package opens scrollable details; manifest, permissions, DEX metadata and Uninstall button render |
| APK uninstall | Uninstall from APK details → confirmation dialog → `APK uninstalled` toast; `/data/apps` verified empty in File Manager |
| APK install-source flow | File Manager → Download → F-Droid.apk → APK details → Install package → install_confirm (app snippet/question/permissions/Cancel/Install) → Install → Installing… → Application installed → Open shows runtime disclosure → Done returns to details marked Installed; verified 720p and 480p |
| MMS attachment | Thread → Attach → Pictures → editor shows nebula.png preview + View/Replace/Remove above composer → Send → MMS bubble with image preview + details icon + timestamp; auto-reply; long-press → View details shows Multimedia message, size and attachment; verified 720p and 480p |
| Snapshot restore | `snap` created, offline snapshot taken, `two` created, `tools/vm-restore.sh` restored byte-identical disk; boot showed `snap` only; sha256 matched snapshot |
| Persistent data | Demo disk (installed APK, messages, contacts) booted on final build without data migration issues |
| Browser local pages | `flow://start` and links render, scroll and navigate |
| Theme persistence | Holo Light selection persists in `/data/system/settings.txt`; lock/unlock retains it |
| Simulated LTE drop | "Drop signal" produced no-service status icons, header-free signal loss and notifications; 08 screenshot refreshed |

## Known limitations / unverified in this run

- Audible audio. HDA/ALSA modules load and QEMU provides Intel HDA, but Music
  and ringtone PCM output is not wired in 1.0. Host backend is `none`.
- Android application execution. APKs are parsed, confirmed and installed; the
  Activity/View/Dalvik runtime is absent, and the result screen's Open button
  shows an explanatory dialog. See `docs/APK_COMPAT.md`.
- Clock's AOSP NumberPicker implements SMALL EditText/chevron input controls,
  centre-tap/double-tap text entry with the soft numeric keypad, select-all
  highlight, input filtering, Enter/focus-loss commit, Cancel discard, Set
  commit, drag-expanded LARGE wheel with settle-back, wrapping, 11↔12 AM/PM
  flip and 24-hour mode. Wheel drags snap directly without fling momentum and
  chevron steps update without the 300ms spin animation. Alarm volume is
  persisted (0–7 level) but not routed to PCM audio. Stopwatch/Timer are
  flowOS extras via the Alarms overflow (not in 4.0.4).
- Gallery uses virtual bundled albums rather than a MediaStore scanner; video
  playback, crop, multiselect footer and camera capture are absent; image
  Details shows size/resolution/date instead of EXIF fields.
- Music is a simulated five-track library with no PCM output; playlist
  creation/editing, party-shuffle queue management and ringtone setting are not
  ported.
- MMS attachments are simulated from bundled media/metadata; there is no real
  carrier MMS PDU encode/decode or network send. Audio/video/slideshow
  attachment playback is simulated.
- APK install copy/storage failure is exercised on a disk whose `/apps` path is
  a file: `Application not installed` + `ic_fail` + reason + Done at 720p and
  480p. Arbitrary APK label/icon resolution from `resources.arsc` remains
  unimplemented (flowOS APK tile used); corrupt-APK Parse error and
  Unknown-sources Install blocked are also captured at 480p.
- HTTPS/TLS and JavaScript are not implemented in Browser; the HTTP probe is
  plain HTTP.
- UEFI boot is not supported by the ISO or the installed disk. The ISO is BIOS
  El Torito only because `mtools` is absent; the installer writes MBR/GRUB BIOS
  images only and is single-disk whole-disk (no partition preservation or
  dual-boot).
- Headless VNC pointer events were unreliable for deterministic taps; the
  second-serial virtual-touch channel is used for UI automation. QMP absolute
  pointer events do route and produce the compositor cursor at both 720p and
  480p; the ISO tests used them for drag-unlock.
- The 480p mode is a software-scaled 720 × 1280 layout; small text is softer.
- flowOS-only apps/widgets with no AOSP counterpart (File Manager, APK
  Installer, About flowOS, simulation/carrier panel, People/Music widgets,
  generated media art) remain original Holo-styled artwork aligned to Holo
  metrics, not pixel copies of nonexistent AOSP screens.
- 480p covers every Settings page in both themes, all app roots, the AOSP
  Phone/Messaging/Calculator/Clock/Gallery/Music screens, install_confirm,
  Install blocked, Parse error, MMS picture/video/audio attachments and the
  long-tail modal set listed above; remaining rare shared-dialog subscreens are
  verified via shared Holo dialog code at 720p.

## Useful commands

```bash
bash tools/build.sh
bash tools/mkinitramfs.sh
bash tools/build.sh probe
bash tools/mkiso.sh
FLOWOS_EPHEMERAL=1 python3 tools/vmctl.py start
FLOWOS_EPHEMERAL=1 python3 tools/vmctl.py start 480p
python3 tools/vmctl.py drag 360 1098 600 1098   # unlock target
python3 tools/vmctl.py drag 360 1098 120 1098   # camera target
python3 tools/vmctl.py shot .tmp/shot.ppm
python3 tools/vmctl.py quit
bash tools/run-gui.sh 480p
bash tools/run-iso-gui.sh 480p
```

## Screenshots

Direct QEMU framebuffer captures are in `docs/screenshots/`. Files `01`–`77`
are refreshed from the final build, and `docs/screenshots/verify/` holds
labelled contact sheets of the 720p dark/light matrices, full 480p Settings and
app roots, 480p long-tail modals, AOSP Phone/Messaging/Calculator/Clock/
Gallery/Music ports, time-picker SMALL/IME/keypad/chevrons/wheel/24h and
alarm-volume checks, AOSP install/uninstall/failure flows, the Android-x86-style
installer and installed-disk boot, physical keyboard input, AOSP boot
animation, Holo edge-glow/scrollbar/APK polish, MMS attachments, snapshot
restore and functional-path checks. See [`SCREENSHOTS.md`](SCREENSHOTS.md) and
[`VERIFICATION.md`](VERIFICATION.md).
