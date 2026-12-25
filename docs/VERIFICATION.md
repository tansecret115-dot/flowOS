# Holo / Android 4.0 screen verification matrix

Validation date: 2026-12-25. Build: final v1.0.12 audit (`build/flowd`,
`build/flowos-installer`, `build/initramfs.img.gz`, `dist/flowOS-1.0-x86_64.iso`).

Captures are direct QEMU framebuffer dumps. Full-resolution examples live in
`docs/screenshots/`; labelled contact sheets of the final-build captures are in
`docs/screenshots/verify/`:

| Sheet | Contents |
|---|---|
| `720p-dark-system.png` | Lock screen initial / camera target / unlock target, home, widgets page, app drawer Apps/Widgets, search, shade, device-options power menu, theme dialog, recents |
| `720p-dark-settings-1.png` | Settings main, Wi-Fi, Wired, Mobile, dropdown, Operators, APN, Carrier name, Data usage, Sound, Display, Wallpaper, Storage, Battery, Apps, App info |
| `720p-dark-settings-2.png` | Security, Screen-lock dialog, Owner info, Language, Backup, Date & time, Simulation, Test numbers, Power, About phone |
| `720p-dark-apps-1.png` | People list/detail/edit/search, Browser + menu, File Manager browse/context/folder, APK Installer, About flowOS, Calculator main/result/history, Clock alarm editor, Gallery albums |
| `720p-dark-apps-2.png` | Clock alarms/clock/stopwatch/timer, Gallery grid/viewer, Music library/player, Phone keypad/dialed/active call/log/contacts, Messaging list/new/thread |
| `720p-system-themes.png` | Light lock/home/power/shade/recents/theme dialog/display/security dialog/delete dialog and forced-dark Phone/Messaging/Calculator/Clock/Gallery/Music checks |
| `720p-light-settings-1.png` | Light Settings main + all top-level pages (Wi-Fi through App info) |
| `720p-light-settings-2.png` | Light Settings secondary pages (Security through About phone) |
| `720p-light-apps.png` | Light People, Browser, File Manager (browse/menu/properties), APK Installer, About flowOS |
| `480p-dark-1.png`, `480p-dark-2.png` | 480×854 lock, home, overlays, drawer, all app roots, incoming call, recents |
| `480p-dark-settings-lower.png` | 480p dark lower Settings pages: Apps, App info, Security + dialog, Owner, Language, Backup, Date & time, Simulation, Test numbers, Power, About phone |
| `480p-light-settings-1.png` | 480p light Settings main, Display, theme dialog, Wi-Fi, Wired, Mobile, dropdown, Operators, APN, Carrier, Data usage, Sound, Storage, Battery, Wallpaper, Security |
| `480p-light-settings-2.png` | 480p light Security dialog, Owner, Language, Backup, Date & time, Simulation, Test numbers, Power, About phone, Apps, App info |
| `480p-light-apps.png` | 480p light People list/detail, power menu, Browser + menu, File Manager, APK Installer, About flowOS, Messaging keyboard |
| `v104-functional-paths.png` | Timer running/complete/reset, alarm editor/scheduled/ringing/dismissed, File Manager new folder/rename/delete dialog/deleted, APK details/scrolled/uninstall dialog/uninstalled |
| `480p-modals-1.png` | 480p long-tail modals: launcher widgets/search, File Manager context/new folder/rename/properties/text viewer/delete dialog, People edit/delete/search, Clock editor/analog/stopwatch, Gallery grid/viewer |
| `480p-modals-2.png` | 480p long-tail modals: Messaging new/context menu/details dialog/keyboard, Browser address edit, active call, demo-disk APK list/details/scrolled/uninstall dialog/uninstalled |
| `v105-functional-paths.png` | Automatic SMS timer, automatic incoming-call timer, alarm Snooze 5-minute re-fire/dismissal, factory reset with user marker folder wiped and fresh seeded data after reboot |
| `v105-custom-panels.png` | Final-build alignment of flowOS-only apps/widgets/menus: Music/People/carrier widgets, About flowOS, File Manager, APK Installer, Browser overflow menu and 480p long-tail panels |
| `v106-phone-calculator-messaging.png` | AOSP 4.0.4 Phone dialer/digits/call log/contacts/active call/answered call/MultiWave incoming call, Calculator simple/advanced, Messaging list/new message/thread/attach dialog/attachment editor/sent MMS/details dialog (720p) |
| `v106-apk-install-flow.png` | Demo test disk: APK details, `install_confirm` with permission list, Installing…, Application installed, Open disclosure dialog, installed details |
| `v106-480p-phone-calculator.png` | 480p Phone dialer/digits/call log/contacts/active call/incoming MultiWave/answered call/respond-via-SMS thread and Calculator simple/result/overflow/advanced |
| `v106-480p-messaging.png` | 480p Messaging list/new recipients/thread/attach dialog/editor/sent MMS/context menu/MMS details/respond-via-SMS |
| `v106-480p-apk-install.png` | 480p APK details, install_confirm, Installing…, Application installed, Open dialog, installed details |
| `v106-snapshot-restore.png` | Offline snapshot: `snap` created, `two` added, restored disk shows only `snap` |
| `v107-clock-gallery-music.png` | 720p AOSP 4.0.4 Clock/Gallery/Music ports: DeskClock, Alarms + overflow + context menu + delete dialog, Set alarm editor, Set time/Repeat/Ringtone dialogs, Clock Settings, ringing alert; GalleryPicker album grid, ImageGallery grid, ViewImage viewer/arrows/slideshow/Details; Music tabs, Artists expanded, Albums/Songs/filter, now-playing bar, player, shuffle/repeat, seek, next track |
| `v107-480p-clock-gallery-music.png` | 480p Clock/Gallery/Music surfaces plus alarm ringing and dismiss cycle |
| `v107-480p-rare-paths.png` | 480p Unknown sources on/off, Install blocked + Settings hand-off, install confirm, corrupt-APK Parse error dialog, Clock Label keyboard scroll, refreshed Timer complete, MMS video/audio attachment editor/send/details |
| `v107-snooze5.png` | Snooze duration set to 5 minutes, alarm rings, Snooze confirmation, re-fire after five minutes, Dismiss disables one-shot alarm |
| `v108-clock-wheels-settings.png` | 720p Clock Settings with Alarm volume row, compact Holo SeekBar dialog at levels 5/7/0, AOSP TimePicker NumberPicker wheels (initial 7:00 AM, hour/minute drag+adjacent tap, AM/PM clamp, 11 AM → 12 PM flip → 1 PM) |
| `v108-480p-clock-wheels-24h.png` | 480p Clock Settings + alarm-volume dialog, AOSP wheels, and 24-hour mode (two 00–23 wheels, 07→09, minutes→09, hour 09→04→00→23 wrap, saved 23:09 in editor and Alarms) |
| `v108-apk-uninstall-install.png` | 720p PackageInstaller: Settings App info Uninstall → uninstall_confirm → Uninstalling… → Uninstall finished → Apps list empty; install_confirm, installing (indeterminate bar, hidden buttons), Application not installed + reason, Application installed + Done/Open, Open disclosure, details after failed install |
| `v108-480p-apk-flows.png` | 480p install_confirm/installing/failure result flow, APK Installer details → uninstall_confirm → Uninstalling… → Uninstall finished → empty list, successful reinstall details with Uninstall action |
| `v109-clock-numberpicker-ime.png` | 720p AOSP NumberPicker SMALL input controls (initial 7:00 AM EditText + chevrons + dividers + dim neighbour rows), centre-tap hour/minute edit with select-all highlight and numeric keypad, typed 9, invalid digit rejection (9 then 4 stays 9), Enter commit, minute 45, chevron inc/dec 46/45, AM/PM chevron PM/AM, LARGE wheel during drag (hour 9→11), settled SMALL 11:45, hour chevron 11→12 flipping AM/PM, typing 8 with keyboard open then tapping minute chevron (commits 8 and steps 45→46, dismisses keyboard), Cancel discarding typed 5 (editor stays 7:00 AM), typing 8 then Set while keyboard open → editor 8:00 AM → Alarms saved 8:00 AM |
| `v109-480p-clock-numberpicker.png` | 480p SMALL initial, hour edit keypad, typed 9, minute 45, 9:45 AM small, editor 9:45 AM, hour 8 edit, Set while keyboard open → editor 8:45 AM, Alarms saved 8:45 AM |
| `v109-480p-clock-24h.png` | 480p 24-hour mode: editor 07:00, SMALL two-wheel picker, numeric keypad typing 23, SMALL 23:00, typing minute 59, SMALL 23:59, hour chevron wraps 23→00→23, editor 23:59, Alarms saved 23:59 |
| `v110-installer.png` | 720p and 480p Android-x86-style flowOS installer: Welcome disk card + numbered options, Confirm destructive plan, Installing progress with checked steps, Installation complete with Reboot/Power off; installed-disk boot to lock screen and unlocked launcher (no ISO attached) |
| `v110-keyboard-input.png` | Physical keyboard text entry in Clock Label after the evdev mapping fix: `zebra`, `zebra boxing`, shifted `FLOW` + `z` (`zebraFLOWZ`) and shifted symbols `!@#` (`zebraFLOWZ!@#`) |
| `v111-boot-animation.png` | AOSP 4.0.4-style boot animation at 720p and 480p: black screen, gray flowOS wordmark (original mask over unmodified AOSP shine texture), left-to-right shine highlight turning part of the wordmark white, and lock screen after the 3s boot |
| `v111-holo-ics-polish.png` | Flat Holo Light APK Installer app-info header (no rounded card), Android 4.0 blue edge glow at top and bottom of dark/light Settings over-scroll, scrollbar fading after release and hidden after ~1s |

## Screen checklist

Legend: ✓ = captured on the final build; `HD` = intentionally Holo Dark;
`same` = system surface unaffected by app theme; `—` = not separately captured
because the shared logical layout is verified at 720p and in the 480p captures
listed above.

| Screen | 720p Dark | 720p Light | 480p |
|---|---|---|---|
| Boot animation (gray flowOS wordmark + moving AOSP shine) | ✓ | same | ✓ 480p |
| List overscroll edge glow (top/bottom) + fading scrollbar | ✓ | ✓ | — |
| Lock screen (initial) | ✓ | ✓ | ✓ dark |
| Lock screen camera target active | ✓ | same | — |
| Lock screen unlock target active | ✓ | same | — |
| Home page 1 (widgets) | ✓ | same | ✓ 480p modals |
| Home page 0 | ✓ | ✓ | ✓ dark |
| App drawer (Apps) | ✓ | same | ✓ dark |
| App drawer (Widgets) | ✓ | same | — |
| Launcher search | ✓ | same | ✓ 480p modals |
| Notification shade | ✓ | ✓ | ✓ dark |
| Simulated LTE loss shade | ✓ | same | — |
| Recents | ✓ | ✓ | ✓ dark |
| Power menu (device options) | ✓ | ✓ | ✓ dark + light |
| Holo theme dialog | ✓ | ✓ | ✓ dark + light |
| Soft keyboard (Messaging thread) | ✓ | Holo Light DarkActionBar | ✓ 480p |
| Active call screen (AOSP call_card/incall_touch_ui) | ✓ | HD | ✓ 480p |
| Incoming call screen (MultiWave 3-way targets) | ✓ | HD | ✓ 480p |
| Incoming call answered / active timer | ✓ | HD | ✓ 480p |
| Incoming call respond-via-SMS | ✓ | HD | ✓ 480p |
| Settings main | ✓ | ✓ | ✓ dark + light |
| Settings → Wi-Fi | ✓ | ✓ | ✓ dark + light |
| Settings → Wired network | ✓ | ✓ | ✓ dark + light |
| Settings → Mobile network | ✓ | ✓ | ✓ dark + light |
| Settings → Mobile preferred-network dropdown | ✓ | ✓ | ✓ light |
| Settings → Network operators | ✓ | ✓ | ✓ light |
| Settings → Access Point Names | ✓ | ✓ | ✓ light |
| Settings → Carrier name | ✓ | ✓ | ✓ light |
| Settings → Data usage | ✓ | ✓ | ✓ dark + light |
| Settings → Sound | ✓ | ✓ | ✓ dark + light |
| Settings → Display | ✓ | ✓ | ✓ dark + light |
| Settings → Wallpaper picker | ✓ | ✓ | ✓ light |
| Settings → Storage | ✓ | ✓ | ✓ dark + light |
| Settings → Battery | ✓ | ✓ | ✓ dark + light |
| Settings → Apps | ✓ | ✓ | ✓ dark + light |
| Settings → App info | ✓ | ✓ | ✓ dark + light |
| Settings → Security | ✓ | ✓ | ✓ dark + light |
| Settings → Screen-lock dialog | ✓ | ✓ | ✓ dark + light |
| Settings → Owner info | ✓ | ✓ | ✓ dark + light |
| Settings → Language & input | ✓ | ✓ | ✓ dark + light |
| Settings → Backup & reset | ✓ | ✓ | ✓ dark + light |
| Settings → Date & time | ✓ | ✓ | ✓ dark + light |
| Settings → Simulation | ✓ | ✓ | ✓ dark + light |
| Settings → Test numbers | ✓ | ✓ | ✓ dark + light |
| Settings → Power | ✓ | ✓ | ✓ dark + light |
| Settings → About phone | ✓ | ✓ | ✓ dark + light |
| People list | ✓ | ✓ | ✓ dark + light |
| People detail | ✓ | ✓ | ✓ dark + light |
| People edit | ✓ | ✓ | ✓ 480p modals |
| People edit + delete dialog + search (480p) | ✓ | ✓ | ✓ 480p modals |
| People search (keyboard) | ✓ | ✓ | — |
| People delete dialog | ✓ (shared dialog) | ✓ | — |
| Browser `flow://start` / page | ✓ | ✓ | ✓ dark + light |
| Browser overflow menu | ✓ | ✓ | ✓ dark + light |
| Browser real HTTP probe + UA | ✓ (`22-http-browser.png`) | ✓ (`25-browser-holo-light.png`) | — |
| Browser address edit + keyboard | ✓ | ✓ | ✓ 480p modals |
| File Manager browse | ✓ | ✓ | ✓ dark + light |
| File Manager context menu | ✓ | ✓ | — |
| File Manager folder | ✓ | — | — |
| File Manager properties | — | ✓ | — |
| File Manager create/rename/delete | ✓ (480p final run) | ✓ | ✓ light |
| File Manager context menu / new folder / rename / properties / text viewer (480p) | ✓ | ✓ | ✓ 480p modals |
| File Manager delete dialog (480p) | ✓ | ✓ | ✓ 480p modals |
| APK Installer (empty) | ✓ | ✓ | ✓ dark + light |
| APK Installer package details | ✓ (demo disk) | ✓ (demo disk) | ✓ demo disk 480p |
| APK Install blocked dialog (Unknown sources off) | ✓ | ✓ | ✓ 480p rare paths |
| APK Parse error dialog (corrupt package) | ✓ | ✓ | ✓ 480p rare paths |
| APK uninstall confirm + Uninstalling… + Uninstall finished/failed | ✓ (Settings + APK Installer) | ✓ (demo disk) | ✓ 480p walkthrough |
| APK install_confirm + Installing… + result screen (success/failure) | ✓ (F-Droid on test disk) | ✓ | ✓ 480p |
| APK Open disclosure dialog | ✓ | ✓ | ✓ 480p |
| About flowOS | ✓ | ✓ | ✓ dark + light |
| Calculator simple pad (NoActionBar) | ✓ | HD | ✓ 480p |
| Calculator result + DELETE/CLR switch | ✓ | HD | ✓ 480p |
| Calculator overflow menu / NoActionBar display | ✓ | HD | ✓ 480p |
| Calculator advanced pad | ✓ | HD | ✓ 480p |
| Clock DeskClock (wallpaper-dim, 92dp time, Set alarm line) | ✓ | HD | ✓ 480p |
| Clock Alarms list (Add alarm row, 68dp rows, checkboxes) | ✓ | HD | ✓ 480p |
| Clock Alarms overflow menu + context menu + delete dialog | ✓ | HD | ✓ 480p ringing/list |
| Clock Set alarm editor (preference list + Label + bottom bar) | ✓ | HD | ✓ 480p |
| Clock Set time NumberPicker SMALL EditText/chevrons + centre-tap IME + keypad + drag wheel (12h/24h) | ✓ | HD | ✓ 480p + 24h |
| Clock Settings → Alarm volume SeekBar dialog (0–7) | ✓ | HD | ✓ 480p |
| Clock Repeat 7-day dialog | ✓ | HD | ✓ 480p |
| Clock Ringtone chooser + default ringtone | ✓ | HD | ✓ 480p |
| flowOS installer Welcome/Confirm/Installing/Done | ✓ installer | — | ✓ 480p |
| Installed hard disk boot (GRUB + /dev/vda1 data) | ✓ | — | — |
| Physical keyboard (US QWERTY, z→z, shift, symbols) | ✓ | — | — |
| Clock Settings screen + Snooze duration list | ✓ | HD | ✓ 480p |
| Clock alarm ringing (AOSP alarm_alert_fullscreen) | ✓ (`53`) | HD | ✓ 480p |
| Clock alarm Snooze re-fire + one-shot dismiss | ✓ | — | — |
| Clock repeat-days filter / repeat summary | ✓ (Mon,Wed did not fire on Friday) | HD | — |
| Clock Stopwatch (flowOS extra via overflow) | ✓ | HD | — |
| Clock Timer (flowOS extra via overflow) | ✓ | HD | ✓ dark |
| Gallery album picker (2-col 148dp cards + frame overlay) | ✓ | HD | ✓ 480p |
| Gallery ImageGallery grid (92dp cells / 8dp spacing) | ✓ | HD | ✓ 480p |
| Gallery viewer (ViewImage + arrows + slideshow + Details) | ✓ | HD | ✓ 480p |
| Music Artists tab (expandable artists/albums) | ✓ | HD | ✓ 480p |
| Music Albums/Songs/Playlists tabs + album filter header | ✓ | HD | ✓ 480p |
| Music now-playing bar + Songs playing indicator | ✓ | HD | ✓ 480p |
| Music player (audio_player.xml/common, seek, shuffle/repeat, next) | ✓ | HD | ✓ 480p |

| Phone dialer (AOSP tabs/digit images/weights) | ✓ | HD | ✓ 480p |
| Phone dialed number + delete button | ✓ | HD | ✓ 480p |
| Phone Call log (AOSP day headers/icons/call action) | ✓ | HD | ✓ 480p |
| Phone Contacts tab | ✓ | HD | ✓ 480p |
| Phone overflow menu (2-sec pause/wait/Settings) | ✓ | HD | — |
| Messaging list (Holo Light DarkActionBar) | ✓ | fixed light | ✓ 480p |
| Messaging new message recipients editor | ✓ | fixed light | ✓ 480p |
| Messaging thread (white blocks/divots/avatars) | ✓ | fixed light | ✓ 480p |
| Messaging thread + keyboard | ✓ | fixed light | ✓ 480p |
| MMS Attach chooser dialog | ✓ | fixed light | ✓ 480p |
| MMS attachment editor (View/Replace/Remove) | ✓ | fixed light | ✓ 480p |
| MMS sent + image preview + auto-reply | ✓ | fixed light | ✓ 480p |
| MMS context menu + Message details (Multimedia) | ✓ | fixed light | ✓ 480p |
| MMS non-picture attachments (video/audio editor, toast, bubble, details) | ✓ | fixed light | ✓ 480p rare paths |
| Snapshot create/restore | ✓ (scripts + boot) | — | — |

## Final-build behaviour checks

| Check | Observed evidence |
|---|---|
| AOSP drawables | Launcher, status bar, notification shade, action bar, Settings glyphs and lock-screen handle/targets use unmodified AOSP 4.0.4 xhdpi PNGs (bundled under `assets/icons/`, Apache 2.0); verified in all final captures |
| Lock screen drawables | Normal handle ring/glowing lock, camera and open-padlock targets, plus activated white discs via real `ic_lockscreen_*` assets; drag right unlocks, drag left opens Gallery |
| Menu/dialog interaction fix | Modals now activate items via `UI::overlayTap` on release instead of press; this fixes confirmation dialogs opened from long-press popup menus (previously the dialog was immediately dismissed by the still-pressed pointer). Verified with File Manager Delete from context menu |
| Timer | 1-minute timer set with `- 1 min`, started, expired at 00:00 with `Timer complete` and `Timer finished` toast, reset to 05:00 (`33-timer-complete.png`, `v104-functional-paths.png`) |
| Alarm | Alarm created for the next UTC minute rang on the AOSP `alarm_alert_fullscreen_bg` panel (80dp clock, Snooze, Dismiss); Dismiss returned to Clock → Alarms (`34-alarm-ringing.png`, `53-clock-ringing.png`, `v107-clock-gallery-music.png`) |
| File Manager | Created `zztest` via AOSP Holo soft keyboard, renamed to `zzrenamed`, deleted with confirmation dialog, verified `Deleted zzrenamed` toast and removed row (`36-file-delete-dialog.png`, `v104-functional-paths.png`) |
| APK uninstall (AOSP flow) | From Settings → Apps → App info and from APK Installer details: **Uninstall** opens `uninstall_confirm.xml` ("This application will be uninstalled.", Cancel/OK) → `UninstallAppProgress` shows `app_details` + indeterminate bar + "Uninstalling…" → "Uninstall finished" with full-width **OK** → returns to Apps list showing "No APK packages installed."; Cancel returned to details, Back ignored during progress. Verified at 720p and 480p (`35-apk-uninstall-dialog.png`, `65-apk-uninstall-480p.png`, `v108-apk-uninstall-install.png`, `v108-480p-apk-flows.png`) |
| Incoming call | Simulated call triggered from Settings → Simulation; incoming call screen with Decline/Answer rendered at 720p and 480p (`32-incoming-call.png`) |
| LTE loss / restore | Drop signal produced no-service status icons and `No service · simulated LTE` notification/shade; restore returned LTE (`08-simulated-lte-loss.png`) |
| HTTP + UA spoof | Browser loaded `http://10.0.2.2:8000/` through QEMU NAT; probe logged the Android 4.0.4 Galaxy Nexus UA by default and `flowOSBrowser/1.0 (Holo)` after toggling **Galaxy Nexus UA** off and reloading (`22-http-browser.png`) |
| BIOS ISO 720p | Final ISO booted GRUB → kernel → lock screen, DHCP `10.0.2.15`; QMP absolute pointer drag unlocked to launcher with cursor visible (`23-mouse-cursor.png`) |
| BIOS ISO 480p | Final ISO booted at 480×854 (`480p display 480x854, logical 720x1280 (scaled)`), DHCP `10.0.2.15`, QMP drag unlocked to scaled launcher with cursor visible |
| Demo disk compatibility | v1.0.2 demo disk booted on the final build; F-Droid details and uninstall worked |
| Automatic simulation timers | Enabling **Automatic incoming SMS** and **Automatic incoming calls** now schedules the service timers (`setAutoSms`/`setAutoCalls`); an automatic SMS arrived after ~61 s (shade + notification) and an automatic incoming call rang after ~122 s; declining returned to Simulation with switches ON (`40-auto-incoming-call.png`, `v105-functional-paths.png`) |
| Alarm Snooze 5-minute re-fire | Clock Settings snooze duration set to 5 minutes; alarm rang, **Snooze** stopped the alert and toasted "Snoozing for 5 minutes.", the alarm rang again 5 minutes later, and **Dismiss** returned to Alarms with the one-shot alarm disabled (`39-alarm-snooze-rering.png`, `v107-snooze5.png`) |
| Factory data reset | Created user marker folder `/data/resetme`, ran Settings → Backup & reset → Factory data reset → confirmation dialog → Reset; VM rebooted, `/data/resetme` was gone, `/data` contained freshly seeded apps/calllog/contacts/media/messages/system, and Settings returned to default Holo Dark (`38-factory-reset-dialog.png`, `v105-functional-paths.png`) |
| Final custom-panel alignment | Launcher Music 4x1 widget uses AOSP previous/play/next icons and 14sp/11sp text; People/carrier widgets use Holo 14sp/11sp typography; About flowOS uses 24sp heading/13sp body/13sp rows; File Manager uses 17sp/13sp rows and 26px properties; APK Installer uses 17sp title/12sp metadata/12sp manifest rows; popup menus use AOSP action glyphs and primary-text labels (`v105-custom-panels.png`) |
| AOSP 4.0.4 app layout ports | Phone Dialtacts tab strip/dialpad weights/180×125 digit assets, call_card/incall_touch_ui call screen and MultiWave incoming targets; Mms Theme.Holo.Light.DarkActionBar list/thread with 64dp avatars, white #ccc-bordered blocks, AOSP divots, 16sp black body, 14sp date, delivered/details icons, white composer; Calculator NoActionBar 3/1.5/10 weights, 30sp display, 9-patch keys, DELETE/CLR, advanced 3×4 pad (`42`–`48`, `v106-phone-calculator-messaging.png`) |
| MMS attachment flow | In messaging thread: Attach icon → `Attach` AlertDialog with 7 AOSP attachment types → Pictures attached `nebula.png` (720×960 · 412 KB) → attachment editor with View/Replace/Remove above the white composer → Send → outgoing MMS bubble with image preview, details icon and timestamp; auto-reply arrived; long-press → View details showed `Type: Multimedia message`, `To:`, sent timestamp, priority, size and attachment (`47-mms-sent.png`, `v106-phone-calculator-messaging.png`, `v106-480p-messaging.png`) |
| APK install-source flow | On a clean demo disk + `/Download/F-Droid.apk`: File Manager → Download → F-Droid.apk opens APK Installer details → **Install package** opens the AOSP PackageInstaller `install_confirm` screen (app_details icon+label snippet, 16sp question, scrollable 27-permission list with AOSP English labels, Cancel/Install) → **Install** shows the indeterminate progress bar with the buttons panel hidden → `Application installed` + AOSP `ic_success` with Done/Open → **Open** shows the honest runtime-disclosure dialog; when the app-storage copy fails (test disk with `/apps` as a file), the same progress screen shows `Application not installed` + `ic_fail` and the centered reason, then **Done** returns to details (`49`, `63`, `v108-apk-uninstall-install.png`, `v108-480p-apk-flows.png`, `v106-apk-install-flow.png`, `v106-480p-apk-install.png`) |
| Snapshot restore flow | On a fresh persistent disk, created folder `snap` via File Manager/new folder/on-screen keyboard, stopped VM and ran `tools/vm-snapshot.sh v106test`; rebooted and created `two`; stopped and ran `tools/vm-restore.sh v106test`; restored disk sha256 equals snapshot; rebooted and Files showed `snap` but not `two` (`v106-snapshot-restore.png`) |
| AOSP DeskClock port | Launcher Clock opens full-screen DeskClock (dimmed wallpaper, right-aligned 92dp clock/20dp AM-PM, 15sp date, `Alarm set: ...` with `ic_lock_idle_alarm`); tapping the alarm line opens Alarms. Alarms screen matches `alarm_clock.xml`: action bar "Alarms" + overflow, fixed Add alarm row with `ic_menu_add`, divider, scrolling 68dp alarm rows with Holo checkbox column, vertical divider, 18sp time/AM-PM, bold 14sp label and repeat-days line; long-press opens Turn alarm on/off / Edit alarm / Delete alarm and AOSP delete dialog (`50`–`53`, `58`, `v107-clock-gallery-music.png`) |
| AOSP Set Alarm editor + dialogs | `set_alarm.xml` preference list: Turn alarm on, Time, Repeat, Ringtone, Vibrate, Label footer and Cancel/Delete/OK borderless bar; Time opens the AOSP TimePickerDialog with NumberPicker SMALL input controls, EditText/chevrons, numeric keypad and wheel; Repeat opens 7-day multi-choice dialog (summary "Never"/"Every day"/short days); Ringtone opens dark Holo list; Cancel/Delete/OK behaviors verified, including delete confirmation (`29`, `52`, `66`, `67`, `62`, `v109-*`) |
| AOSP TimePicker NumberPicker IME/chevrons/wheel | 720p: dialog opens in SMALL input-controls state (7:00 AM EditText, chevrons, faint ±1 rows, dividers). Centre-tap hour selects `7` and opens the 4-column numeric keypad; tapping 9 then 4 rejects the invalid 4 (remains `9`); Backspace clears to empty; Enter commits 9:00 AM in SMALL state. Minute centre-tap → 4, 5 → Enter → 9:45 AM. Minute top/bottom chevrons step 45→46→45; AM/PM top/bottom chevrons toggle PM/AM. Holding a drag on the hour wheel expands the LARGE five-row selector (9→11), and release settles back to SMALL 11:45 AM. Hour chevron 11→12 flips AM/PM to PM. Typing `8` in hour EditText then tapping the minute chevron commits hour 8, steps 45→46, dismisses the keyboard, and lands on tapped coordinates despite the dialog shifting back. Typing 5 then Cancel discards it (editor 7:00 AM); typing 8 then Set while the keyboard is open commits to the editor (8:00 AM) and saves an 8:00 AM alarm. 480p flow repeats initial/edit/9:45/8:45 saved; a `use_24h=1` disk shows two SMALL wheels 07:00, accepts typed 23 and 59, chevron wraps 23→00→23, saves 23:59 (`52`, `64`, `66`, `67`, `v109-clock-numberpicker-ime.png`, `v109-480p-clock-numberpicker.png`, `v109-480p-clock-24h.png`) |
| AOSP NumberPicker wheel geometry | Widget.Holo.NumberPicker 48dp minWidth × 200dp maxHeight, hour margins 16/14dp, minute 14/16dp, AM/PM 16/16dp, 18sp edit text, 2dp real `numberpicker_selection_divider` 9-patch, 5 fading rows at 91px element height; LARGE wheel during drag and SMALL settling verified in `v109-clock-numberpicker-ime.png` (`67`) |
| Clock Settings Alarm volume | `settings.xml` `VolumePreference` opens the compact Holo `seekbar_dialog.xml` dialog (title "Alarm volume", single SeekBar 0–7, Cancel/OK, no percent text); 720p level 5 → drag to 7 → OK persisted (`clock_alarm_volume=7`), Cancel after dragging to 0 kept 7; 480p level 5/7 dialogs verified (`58`, `62`, `v108-*`) |
| Alarm alert + Snooze 5 min + one-shot disable | Clock Settings → Snooze duration set to 5 minutes; one-shot alarm scheduled for next UTC minute rang on AOSP `alarm_alert_fullscreen_bg` panel; Snooze dismissed the alert and scheduled the snooze; alarm rang again 5 minutes later; Dismiss returned to Alarms with the one-shot alarm checkbox unchecked (`53`, `34`, `v107-snooze5.png`). A Mon/Wed repeating alarm created before the Friday test did not fire at its scheduled minute, confirming repeat-day filtering and summary display (`v107-clock-gallery-music.png`) |
| AOSP Gallery port | GalleryPicker 2-column 148dp album cards with 142dp center-cropped covers + `frame_gallery_preview_album` overlay + 14sp white titles; ImageGallery 3-column 92dp cells/8dp spacing; ViewImage black canvas with prev/next `btn_camera_arrow_*` overlays, swipe, Slideshow toggle and `ic_menu_view_details` Details dialog (file size, resolution, date) (`54`, `55`, `13`, `v107-*`) |
| AOSP Music port | Theme.NoTitleBar 64dp top TabWidget with AOSP buttonbar 9-patches and selected/unselected tab icons; Artists expandable group/album rows; Albums/Songs/Playlists lists with 64dp rows, 64dp art slot, 18sp/14sp/12sp typography and playing indicator; album filter header with back chevron; 64dp now-playing bar; full player with 220dp album border art, current-playlist/shuffle/repeat column, artist/album/song icon rows, #5a5a5a transport bar, AOSP media buttons, green-gradient seekbar + handle; shuffle on, repeat-all/once cycling, seek drag, next track and back-to-browser verified at 720p/480p (`11`, `56`, `57`, `v107-*`) |
| Rare 480p paths | Unknown sources off → Install package shows AOSP "Install blocked" dialog; Settings button opens Settings → Security; re-enabling sources shows install_confirm; corrupt `broken.apk` opens AOSP "Parse error / There is a problem parsing the package." dialog; MMS Videos/Audio attachment editors, simulated playback toast, sent cards and Multimedia details captured at 480p (`59`, `60`, `v107-480p-rare-paths.png`) |
| Respond via SMS (incoming call) | Triggered simulated incoming call from Settings → Simulation; dragged MultiWave handle up to the SMS target; call declined, outgoing SMS `Can't talk right now. I'll call you back.` appeared in the caller's thread and the simulation toast confirmed (`v106-480p-phone-calculator.png`, `v106-480p-messaging.png`) |
| Android 4.0-style boot animation | Black screen with original `flowos-logo-mask.png` (Roboto Medium cyan-alpha wordmark) over unmodified AOSP 4.0.4 `android-logo-shine.png` and `BootAnimation::android()` offset formula (2× scale at canvas centre). Captured gray flowOS wordmark at 0.9s and white highlight passing across the letters at 2.1s at both 720p and 480p; lock screen followed at ~3.6s (`74`, `75`, `v111-boot-animation.png`) |
| Holo ICS polish | Overscroll edge glow at top (down-drag from top) and bottom (up-drag past end) of Settings in dark and light themes; scrollbar fades after release and disappears after ~1s; APK Installer header flattened from rounded translucent card to divider-only Holo app-info header (`09`, `76`, `77`, `v111-holo-ics-polish.png`) |
| Physical keyboard mapping | On the final build, Clock Label field received real QMP key events: `zebra` (previously z→o and b unmapped), `zebra boxing`, Shift+`FLOW`+`z` → `zebraFLOWZ`, Shift+123 → `!@#`; Caps Lock/keypad/Delete mapped in `platform_fb.cpp` explicit evdev table (`v110-keyboard-input.png`, `73-keyboard-input.png`) |
| Android-x86-style flowOS installer | Booted the ISO and selected the GRUB menu entry "Install flowOS to hard disk (Android-x86 style)" (`flowos.installer=1`, init skips mounting target). Welcome detected `/dev/vda` (128 MB VirtIO); Confirm plan; Installing progressed through ISO mount, MBR partition table, GRUB boot images, mke2fs label `flowOS`, mount, kernel/initramfs/grub.cfg copy, sync/unmount; Done offered Reboot/Power off (both syscalls exercised: `reboot: Restarting system` logged for Reboot, QEMU powered off for Power off). 720p and 480p screens captured (`68`–`72`, `v110-installer.png`). Partition inspected: MBR 0x80/0x83 starting LBA 2048, boot.img `eb 63 90` in MBR, disk-core.img at sector 1, `/boot/flowos-kernel-x86_64`, `/boot/initramfs.img.gz`, `/boot/grub/grub.cfg` and `/system /apps /media /contacts /messages /calllog` on partition 1 |
| Installed disk boot | Booted the installed image with no ISO: GRUB loaded flowOS from `/dev/vda1` (ext2 format via ext4 driver); serial logged `flowOS: mounted data disk /dev/vda1`, 720p display, DHCP `10.0.2.15` and `system server started`; lock screen rendered and virtual-touch drag unlocked to launcher (`v110-installer.png` tiles 09–10) |

## Remaining limits

- Clock's Holo NumberPicker implements the AOSP 4.0.4 SMALL input-controls
  state (EditText value, chevron ImageButtons, faint clipped wheel band),
  centre-tap/double-tap text entry with the soft numeric keypad, select-all
  highlight, InputTextFilter-style validation, Enter/focus-loss commit,
  Cancel discard, Set commit, drag-expanded LARGE selector with settle-back,
  hour/minute wrap, AM/PM clamp, 11↔12 AM/PM flip and 24-hour two-wheel mode;
  Clock Settings includes the AOSP alarm-volume SeekBar dialog (STREAM_ALARM
  level 0–7 persisted). Wheel drags snap directly without AOSP's fling
  momentum and chevron steps update immediately rather than running the
  300ms scroll animation; alarm volume is not routed to PCM audio. Stopwatch
  and Timer are flowOS extras reachable from the Alarms overflow (Android
  4.0.4 DeskClock shipped only the desk clock and alarms).
- Gallery uses virtual/bundled albums rather than a real MediaStore media
  scanner; video playback, crop, multiselect footer and camera capture are not
  implemented. Gallery image Details uses file size/resolution/date rather than
  EXIF camera metadata.
- Music is a simulated local library (five bundled tracks) with no PCM output;
  the AOSP old-Music layout is ported, but playlist creation/editing, party
  shuffle queue management, ringtone setting and real audio decoding are not.
- APK install storage/copy failure is now exercised and shows the AOSP
  InstallAppProgress failure screen (`ic_fail`, "Application not installed",
  centered reason, Done); the corrupt-APK Parse error dialog and Unknown-sources
  Install blocked dialog are also captured. Arbitrary third-party APK
  label/icon resolution from `resources.arsc` remains unimplemented (the flowOS
  APK tile is used).
- The flowOS installer is a whole-disk MBR/BIOS installer: it erases the
  selected disk, creates one partition formatted ext2 via BusyBox mke2fs
  (mounted by the ext4 driver), installs GRUB BIOS boot images, and does not
  support UEFI, dual-boot partition preservation or a choice of filesystem.
- flowOS-only apps/widgets without AOSP counterparts (File Manager, APK
  Installer, About flowOS, simulation/carrier panel, People/Music launcher
  widgets, generated media art) remain original Holo-styled artwork;
  typography, spacing, icons and controls are aligned to AOSP Holo metrics, but
  they are not pixel copies of nonexistent AOSP screens.
- MMS attachments are simulated (bundled media previews and metadata); no real
  carrier MMS PDU encoding/decoding or network delivery exists. Audio/video
  playback is a simulated toast.
