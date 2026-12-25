# Holo design system in flowOS

flowOS reimplements the Android 4.0.4 Ice Cream Sandwich Holo language from
scratch. The UI is not a skin over another toolkit and contains no Material
components. All rendering is software rasterization onto a 720 × 1280 surface at
Galaxy Nexus xhdpi density (1 dp = 2 physical pixels).

The palette, metrics, widget states and system-bar layout below were taken from
the AOSP `android-4.0.4_r2.1` resources:

- `frameworks/base/core/res/res/values/colors.xml`, `themes.xml`, `styles.xml`,
  `dimens.xml`
- `frameworks/base/core/res/res/drawable-xhdpi/*_holo_*.9.png`
- `frameworks/base/packages/SystemUI/res/layout/status_bar*.xml` and `styles.xml`
- `frameworks/base/packages/SystemUI/res/drawable-xhdpi/ic_sysbar_*.png`
- `frameworks/base/packages/apps/Settings/res/layout/preference.xml`

## Tokens

### Holo Dark (default)

| Token | Value | AOSP source / use |
|---|---|---|
| window | `#000000` | `background_holo_dark` |
| action bar | `#222222` with `#2d2d2d` top highlight | `ab_solid_dark_holo` |
| action bar divider | `#33b5e5`, 3 px | `ab_transparent_dark_holo` |
| Holo blue light | `#33b5e5` | `holo_blue_light`; accent, tab indicator, focus |
| Holo blue dark | `#0099cc` | `holo_blue_dark`; pressed/focused controls |
| primary text | `#f3f3f3` | `primary_text_holo_dark` |
| secondary text | `#bebebe` | `dim_foreground_holo_dark` |
| hint / tertiary text | `#808080` | `hint_foreground_holo_dark` |
| disabled text | `#4c4c4c` | `bright_foreground_disabled_holo_dark` |
| divider | `#ffffff` alpha 38 | `list_divider_holo_dark` |
| row pressed | `#33b5e5` alpha 153 | `list_pressed_holo_dark` |
| row selected | `#0099cc` alpha 102 | `list_selected_holo_dark` |
| popup menu | `#303030` | `menu_dropdown_panel_holo_dark` |
| dialog | `#282828` | `dialog_full_holo_dark` |
| button normal | `#3d3d3d` → `#363636` | composited `btn_default_normal_holo_dark` |
| button pressed | `#61b6d7` → `#2582a5` | `btn_default_pressed_holo_dark` |
| edit text rule | white alpha 77 | `textfield_default_holo_dark` |
| edit text focused rule | `#0099cc` | `textfield_activated_holo_dark` |

### Holo Light

flowOS Holo Light follows the default AOSP `Theme.Holo.Light` solid light
action bar (`Widget.Holo.Light.ActionBar.Solid`), not the optional
`Theme.Holo.Light.DarkActionBar` variant.

| Token | Value | AOSP source / use |
|---|---|---|
| window / list | `#f3f3f3` | `background_holo_light` |
| action bar | `#dddddd`; top row `#e0e0e0`, bottom rows `#d2d2d2`; black title | `ab_solid_light_holo` |
| action bar actions/up | black ~40% alpha | `ic_menu_moreoverflow_normal_holo_light`, `ic_ab_back_holo_light` |
| action bar shadow | 6 px black gradient below bar | `ab_solid_shadow_holo` |
| primary text | `#000000` | `primary_text_holo_light` |
| secondary text | `#323232` | `dim_foreground_holo_light` |
| disabled text | `#b2b2b2` | `bright_foreground_disabled_holo_light` |
| divider | `#000000` alpha 38 | `list_divider_holo_light` |
| menu popup | `#ffffff` | `menu_dropdown_panel_holo_light` |
| dialog | `#f5f5f5` | `dialog_full_holo_light` |
| button normal | `#dedede` → `#b8b8b8` | composited `btn_default_normal_holo_light` |
| button pressed | `#78cdee` → `#3d9abd` | `btn_default_pressed_holo_light` |
| edit text rule | black alpha 77 | `textfield_default_holo_light` |
| edit text focused rule | `#0099cc` | `textfield_activated_holo_light` |

Section headers and links use `holo_blue_light` `#33b5e5` in both themes, as in
AOSP `title_color` and `textColorLink`. Pressed/selected list rows use the same
translucent Holo blue selectors in both themes.

## Metrics from the Galaxy Nexus xhdpi profile

- Status bar: 25 dp = 50 px (flowOS draws 48 px)
- Status-bar clock: 16 dp, `holo_blue_light`
- Status-bar notification icons: 18 dp drawing size (36 px), 55% alpha
- Signal: 4-bar triangular wedge, `#2789af` when data-active, `#999999` otherwise
- Battery: vertical 12 × 18 dp icon, `#3792b4` fill, `#404040` outline
- Action bar: 48 dp = 96 px, title 18 sp Roboto Medium (36 px), dark bar
  action icons at 50% white (`#80ffffff`) over `#222222`
- Action-bar up indicator: plain chevron (`ic_ab_back_holo`, no shaft)
- Action-bar overflow: three vertically stacked squares from
  `ic_menu_moreoverflow_normal_holo_*` (10×10 px squares, 4 px gaps)
- Action-bar tabs: 48 dp = 96 px stacked row (`ab_stacked_solid_dark_holo`
  `#111111` with `#1d1d1d` top highlight), 12 sp bold all caps (24 px),
  `#ffffff` selected / `#808080` unselected (`tab_indicator_text`), full-width
  3 dp (6 px) `holo_blue_light` selected indicator, 1 px tab dividers inset
  10 dp vertically
- Popup/overflow menu: `menu_dropdown_panel_holo_*` (`#303030` / `#ffffff`),
  18 sp items (36 px), 48 dp = 96 px rows, ~250 dp (500 px) panel, blue check
  mark for checked items
- Software navigation bar: 48 dp = 96 px; 80 dp buttons centered at x = 160,
  360, 560 with 40 dp outer margins
- Nav icons: traced directly from the 160×96 px Android 4.0.4 xhdpi SystemUI
  bitmaps `ic_sysbar_back/home/recent` — U-turn back arrow, closed pentagon
  house with no door or eaves, and a lower-left outlined sheet in front of an
  open back sheet
- Notification shade header: 52 dp = 104 px, 16 sp blue date, quick-settings
  sliders icon, clear-all X, 2 dp `status_bar_hr` blue divider
- Notification row: 65 dp = 130 px; large app icon; title 14 sp bold (28 px);
  body 14 sp (28 px)
- Settings preference row: min height 48 dp, title 18 sp (36 px), summary 14 sp
  (28 px) secondary text, category 14 sp bold all caps
- Standard button: min height 48 dp; alert-dialog buttons 14 sp (28 px)
- AlertDialog: 64 dp (128 px) title area with 22 sp (44 px) Holo-blue title,
  2 dp (4 px) blue title divider, 18 sp (36 px) message with 16 dp side padding
  and 8 dp vertical padding, 48 dp (96 px) button bar separated by the theme
  list divider and split into equal-width borderless buttons
- SeekBar: `scrubber_control_*_holo` thumb (30 px translucent `#33b5e5` halo
  with 10 px solid centre; pressed rim 28 px) on a 3 dp blue progress line over
  a 2 px translucent track
- Lock screen (AOSP `keyguard_screen_tab_unlock.xml` + `MultiWaveView`):
  80 dp-class right-aligned thin clock (152 px), 14 sp right-aligned date and
  owner lines with a 42 dp (84 px) right margin; 302 dp lower panel with 60 dp
  vertical offset → wave centre (360, 1098) on 720×1280; 270 dp (540 px)
  diameter outer ring with 2 dp `#1affffff` stroke; target placement radius
  135 dp (270 px), hit radius 60 dp (120 px); camera target on the left,
  unlock target on the right; real AOSP 216×216 px `ic_lockscreen_handle_*`
  and `ic_lockscreen_{unlock,camera}_{normal,activated}` drawables; carrier
  name at the bottom
- Standard gutter: 32 px
- Roboto weights: Regular, Medium, Bold, Light, Thin; all rasterized internally

## Components implemented

- Flat `#222222` Holo action bars with top highlight, blue divider, chevron up
  affordance and functional overflow/search/add/save actions
- Action-bar tabs with Holo blue underline and AOSP tab text colors
- Holo buttons: grey gradient normal state, blue fill while pressed, red danger,
  borderless flat; `Primary` uses the Holo default (ICS has no static blue
  primary button)
- Holo switch: 2 dp-radius track, 18 dp-class slanted parallelogram thumb,
  `ON`/`OFF` in secondary text, `#0099cc` activated thumb
- Holo checkbox (grey square outline / blue tick) and radio button (grey ring /
  blue ring + centre), 32 dp
- Text fields: bottom rule with short end ticks, blue focused state, blinking
  accent cursor
- Holo spinner/dropdown: label + right wedge indicator + bottom rule; popup menu
  matches the Holo light/dark dropdown panel
- Dialogs: dim backdrop, `#282828`/`#f5f5f5` panel, 64 dp title area with 22 sp
  Holo-blue title, 2 dp blue divider, 18 sp message and a 48 dp equal-width
  borderless button bar above the theme list divider
- Popup/overflow menus: 18 sp labels, 48 dp rows, AOSP action glyphs for
  edit/delete/info/call/add/close/refresh/search/history, primary-text labels
  (no non-AOSP red menu text), checked state and blue pressed rows, 250 dp
  panel on both Holo Dark `#303030` and Holo Light `#ffffff`
- Notification shade matching SystemUI's 52 dp header, blue date, sliders and
  clear-X actions, 2 dp blue hr, 65 dp rows and large icons
- Vertical status-bar battery, triangular signal wedge, muted 18 dp notification
  icons, blue 16 dp clock
- Holo Dark and Holo Light preference lists with 18 sp/14 sp typography and
  blue category headers; Holo Light uses the real `ab_solid_light_holo` action
  bar with black title/actions and drop shadow
- Holo keyboard with dark keys, blue Enter action key (white label), period key
- AOSP Android 4.0.4 launcher icons for Phone, People, Messaging, Browser,
  Calculator, Clock, Gallery, Music, Settings and Camera (bundled unmodified
  AOSP xhdpi drawables, Apache 2.0); original Holo-styled tiles remain for
  flowOS-only File Manager, APK Installer and About flowOS
- AOSP status-bar/notification drawables (`stat_sys_signal_*`,
  `stat_sys_battery_*`, `stat_sys_signal_flightmode/null`, `stat_notify_*`),
  AOSP quick-settings/clear-all icons, action-bar and QSB icons, and AOSP
  Settings preference glyphs for the matching rows
- AOSP lock-screen handle and unlock/camera target drawables (normal and
  activated), with vector fallbacks
- Distinctive ICS navigation icons traced from SystemUI xhdpi bitmaps and
  AOSP 80 dp button spacing
- AOSP ICS lock screen: right-aligned clock/date/owner, MultiWave outer ring,
  centre lock handle, camera and unlock targets with drag-snap activation
  (swipe right to unlock, swipe left for Camera)
- Recents card stack, Holo device-options power menu, toasts

## Bundled AOSP drawables

To make the system surfaces match real Android 4.0.4 rather than approximations,
unmodified AOSP `android-4.0.4_r2.1` xhdpi PNG drawables are bundled under
`assets/icons/`:

- `assets/icons/*.png` — launcher icons from AOSP Phone, Contacts, Mms, Browser,
  Calculator, DeskClock, Gallery, Music, Settings and Camera.
- `assets/icons/action/` — `ic_ab_back_holo_*`, `ic_menu_moreoverflow_*`,
  search/add/delete/edit/refresh/history/info/call/close, AOSP media transport
  icons (`ic_media_play/pause/next/previous`) and Launcher2 QSB search/voice
  icons.
- `assets/icons/status/` — `stat_sys_signal_*` (0–4, fully/non-fully, flight
  mode, null), `stat_sys_battery_*` frames, `stat_notify_*` / `stat_sys_*`
  notification icons, and notification-shade quick-settings/clear-all icons.
- `assets/icons/settings/` — monochrome AOSP `ic_settings_*` preference glyphs
  (tinted to the active theme's secondary text colour).
- `assets/icons/lock/` — `ic_lockscreen_handle_{normal,pressed}`,
  `ic_lockscreen_{unlock,camera}_{normal,activated}` plus the incoming-call
  `ic_lockscreen_{answer,decline,text}_{normal,activated/focused}` targets,
  kept at their native 216×216 px (108 dp) size.
- `assets/icons/mms/` — AOSP 4.0.4 Mms `msg_bubble_left/right` divots,
  `ic_contact_picture`, `ic_dialog_attach`, attachment-type icons
  (`ic_attach_{picture,video,audio,slideshow}_holo_light`), compose/call/
  attachment/trash/search action icons, `ic_send_holo_light` and
  `ic_sms_mms_{delivered,pending,details}` / `ic_list_alert_sms_failed`.
- `assets/icons/phone/` — AOSP 4.0.4 Contacts/Phone `dial_num_*_wht` keypad
  images (180×125 px), stacked-tab icons (`ic_ab_dialer/history`,
  `ic_contacts_holo_dark`), `dialpad_background_texture`/sparse texture,
  `ic_dial_action_{call,delete,search}`, `ic_menu_overflow`,
  `ic_call_{incoming,outgoing,missed}_holo_dark`, endpoint icons
  (`ic_end_call`, dialpad/speakerphone/mute/hold/add-contact), default
  contact pictures, `picture_unknown` and the in-call touch handle.
- `assets/icons/calc/` — AOSP 4.0.4 Calculator 9-patch keys
  (`btn_keyboard_key_{light,dark}_{normal,pressed}_holo`) and overflow icon.
- `assets/icons/clock/`, `assets/icons/gallery/`, `assets/icons/music/`,
  `assets/icons/apk/` — DeskClock alarm-alert 9-patch, menu/alarm icons, the
  framework `numberpicker_selection_divider` 9-patch and
  `numberpicker_{up,down}_{normal,pressed}_holo_dark` chevron buttons;
  GalleryPicker album
  frame, empty-state art, prev/next arrows and menu icons; 4.0.4 Music tab
  icons, buttonbar 9-patches, album border, now-playing bar 9-patch, seek
  handle, playback/tab buttons and indicators; PackageInstaller `ic_success`
  and `ic_fail` (`ic_result_status` level drawables).

## AOSP Android 4.0.4 app layout ports

The Phone, Messaging and Calculator apps follow the real 4.0.4 layouts and
drawables instead of dark-Holo approximations:

- **Messaging (Mms)** uses `Theme.Holo.Light.DarkActionBar`: dark `#222222`
  action bar with white icons over a white conversation list (`#ffffffff`
  unread / `#ffeeeeee` read rows, 64 dp rows, 64 dp default contact avatar,
  18 sp sender, 14 sp snippet/date, attachment indicator) and a `#f1f1f1`
  conversation thread. Message blocks are white with the 1 px `#cccccc`
  border and a gap at the 12 dp / 16 dp divot; the real
  `msg_bubble_left/right` wedge sits on the 64 dp avatar side; body text is
  16 sp black, timestamps 14 sp `#cccccc`, delivered/details icons 16 dp.
  The bottom panel is white with a borderless 16 sp EditText and the grey
  `ic_send_holo_light` arrow; attachments show the AOSP `image_attachment_view`
  strip with View / Replace / Remove buttons. The Attach chooser is a Holo
  AlertDialog with `ic_dialog_attach` and the seven AOSP attachment types.
- **Phone (Dialtacts)** uses a dark textured dialer with the 48 dp stacked
  icon tab strip (Dialer / Call log / Contacts). The dialpad follows
  `dialpad_fragment.xml` weights 20:65:15: a 35 sp digits field with the 56 dp
  delete ImageButton, a 3×4 keypad of centred 180×125 px AOSP digit images,
  and a bottom strip with search, the 90×90 px `ic_dial_action_call` icon
  (with the `#8bc53f` 50% pressed overlay) and the overflow menu. Call log
  uses 64 dp contact photos, 18 sp names, 14 sp numbers/date rows and the
  coloured incoming/outgoing/missed icons; Contacts uses the dark default
  contact photo.
- **In-call screen** follows `call_card.xml` / `incall_touch_ui.xml`: the
  full-bleed AOSP `picture_unknown` photo, 80 dp `#A0000000` banner with
  18 sp name and 14 sp number, `#8033b5e5` all-caps state strip for
  dialing/incoming/ended, a 74 dp `#a30e0e` end-call row with
  `ic_end_call`, and the five-button 76 dp dialpad/audio/mute/hold/add-call
  row. Incoming calls use a MultiWave-style black panel with 3-way
  `ic_lockscreen_answer/decline/text` targets (drag right answer, left
  decline, up respond via SMS) and `ic_in_call_touch_handle_normal`.
- **Calculator** uses `Theme.Holo.NoActionBar` with `#ff000000` background and
  the real `main.xml` weights: display 3, function row 1.5, keypad 10. The
  30 sp white display is right-aligned with 8 dp padding and a 48 dp overflow
  button (Clear history / Advanced or Basic). The function row is a wide
  dark blank key plus a quarter-width DELETE/CLR key (15 dp text) that
  switches to CLR after evaluation. The simple pad is 7 8 9 ÷ / 4 5 6 × /
  1 2 3 − / . 0 = + using the AOSP light digit and dark function 9-patch
  keys at 40 sp; the advanced pad is the 3×4 sin cos tan / ln log ! /
  π e ^ / ( ) √ grid.
- **Clock (DeskClock 4.0.4)** — launcher view is the full-screen `DeskClock`
  activity: current wallpaper dimmed 0.4 (`Theme.Holo.Wallpaper.NoTitleBar`),
  right-aligned thin 92dp (184px) Android clock digits with 20dp bold AM/PM,
  15sp date, and the 15sp `Set alarm` / `Alarm set: 7:30 AM` line with the
  AOSP `ic_lock_idle_alarm` drawable; tapping it opens the `Alarms` screen.
  Alarms uses `alarm_clock.xml`: dark Holo action bar titled "Alarms" with
  overflow (Desk clock, Add alarm, Settings, Stopwatch, Timer), fixed
  "Add alarm" row with `ic_menu_add` in the 68dp left column, divider, and
  68dp alarm rows (`alarm_time.xml`): Holo checkbox column, vertical divider,
  18sp time, bold 18sp AM/PM, 14sp bold right-aligned label and 14sp tertiary
  repeat-days line. Checkbox toggles the alarm; tap opens Set alarm; long-press
  opens Turn alarm on/off / Edit alarm / Delete alarm (AOSP delete dialog).
  `set_alarm.xml` is a full-screen "Set alarm" preference list with Turn alarm
  on, Time, Repeat, Ringtone, Vibrate row and borderless Label EditText,
  plus Cancel / Delete / OK borderless buttons. Time opens the AOSP
  TimePickerDialog on Holo Dark: `time_picker_holo.xml` with three
  NumberPickers (hour, minute, AM/PM) on `Widget.Holo.NumberPicker` metrics —
  minWidth 48dp, maxHeight 200dp, hour margins 16/14dp, minute 14/16dp,
  AM/PM 16/16dp, 18sp input text, 2dp holo-blue selection dividers from the
  unmodified framework `numberpicker_selection_divider` 9-patch, five fading
  selector rows (91px element height on the 720×1280 canvas).
  The picker follows NumberPicker's two states from Android 4.0.4:
  - **SMALL input-controls state** (initial after `onAttachedToWindow` →
    `showInputControls`): each wheel is clipped to its centre band and dimmed
    (alpha 60, outer rows hidden, middle item suppressed), the 18sp
    transparent-background EditText shows the current value between the blue
    dividers, and the `numberpicker_up/down_*_holo_dark` chevron ImageButtons
    sit in their 16/22dp and 22/16dp padded 100px touch targets. For non-wrap
    AM/PM, the increment button is hidden at PM and the decrement button is
    hidden at AM; hour/minute wrap.
  - **LARGE selector state**: touching/dragging a wheel switches it to the
    bright five-row wheel; hour/minute wrap, AM/PM clamps, crossing 11↔12 on
    the 12-hour wheel toggles AM/PM, and releasing settles the wheel back to
    the SMALL input controls (with a short wheel-visible settle).
  - A **centre tap** on the EditText value enters text entry and opens the
    soft keyboard (AOSP's 300ms double-tap path is also accepted); the dialog
    shifts above the keyboard (using a gesture-stable layout) and shows the
    AOSP LatinIME `kbd_rows_number` 4-column numeric keypad
    (`1 2 3 - / 4 5 6 , / 7 8 9 delete / space 0 . enter`) for hour/minute,
    while AM/PM uses the QWERTY text keyboard. Input is filtered like
    NumberPicker's `InputTextFilter` (digits only, values above max rejected
    with the keystroke reverted, select-all on focus, AM/PM prefix matching,
    Backspace to empty allowed); Enter/IME Done commits, focus loss validates
    (empty restores the old value), Cancel discards, Set commits, and chevron
    taps step the value. 24-hour mode hides the AM/PM wheel and formats hours
    00–23. Repeat opens a 7-day multi-choice Holo
  dialog; Ringtone opens a Holo list. Clock Settings (`settings.xml`) exposes
  Alarm in silent mode, Alarm volume (`VolumePreference` →
  `SeekBarDialogPreference` / `seekbar_dialog.xml`: one 20dp-padded SeekBar on
  STREAM_ALARM level 0–7 persisted as `clock_alarm_volume`, no percent
  readout, Cancel/OK), Snooze duration (5–30 min, default 10), Auto-silence,
  Volume buttons ("Button effect" list: None/Snooze/Dismiss) and Set default
  ringtone. Alarms persist an AOSP-style `repeatDays` bitmask
  (Mon..Sun) and one-shot alarms disable themselves on Dismiss.
  `AlarmAlertFullScreen` uses the real AOSP `alarm_alert_fullscreen_bg` 9-patch
  over the wallpaper with centered 80dp clock/20dp AM-PM, full-area "Snooze"
  button, inset divider and 48dp "Dismiss" button; Snooze reads the configured
  snooze duration.
- **Gallery (4.0.4 GalleryPicker / ImageGallery / ViewImage)** —
  `gallerypicker.xml`: Holo action bar "Gallery" over #000 with a two-column
  grid of 148dp album cards: 142dp center-cropped cover with the AOSP
  `frame_gallery_preview_album` rounded frame overlay and centered 14sp white
  title below. Opening an album uses `image_gallery.xml` / `GridViewSpecial`
  geometry: 92dp (184px) square cells, 8dp (16px) inter-cell spacing, three
  columns with 68px side padding. `viewimage.xml` viewer: full black canvas,
  centered fit image, AOSP `btn_camera_arrow_left/right` overlay arrows,
  Holo action bar with AOSP `ic_menu_view_details` Details dialog (file size,
  resolution, date taken) and Slideshow action, plus swipe navigation.
- **Music (4.0.4 Theme.NoTitleBar)** — `buttonbar.xml` 64dp top TabWidget
  with AOSP `buttonbar_active/inactive/pressed` 9-patches and 48dp
  selected/unselected `ic_tab_artists/albums/songs/playlists` icons + 14sp
  labels. Content uses `media_picker_activity*` + `track_list_item*`: 64dp
  rows, 64dp album-art icon slot, 18sp title (textAppearanceMedium), 14sp
  secondary line, 12sp bold tertiary duration right-aligned to the title
  baseline and `indicator_ic_mp_playing_list` on the active track. Artists is
  an expandable list (group rows + album child rows with
  `albumart_mp_unknown_list`); Albums lists albums; Songs lists tracks (with
  an album-filter header and back chevron); Playlists offers Recently added /
  All songs. The 64dp `nowplaying.xml` bar uses the AOSP
  `music_bottom_playback_bg` 9-patch, 18sp title, 14sp artist and the
  `indicator_ic_mp_playing_large` icon. The player is `audio_player.xml` +
  `audio_player_common.xml`: 220dp `album_border_large` art, 85×54dp current
  playlist / shuffle / repeat column with AOSP `ic_mp_*` icons, AOSP
  artist/album/song info icons with 18sp bold artist and 14sp album/track,
  1px white line, `#ff5a5a5a` controls bar with bold 14sp times,
  `ic_media_*` transport buttons, and the old-Music green-gradient SeekBar
  (#85d20f→#466607) with `now_playing_progress_handle_normal`.
- **APK Installer** implements the Android 4.0.4 PackageInstaller flows on
  `Theme.Holo.DialogWhenLarge.NoActionBar`:
  - `app_details.xml` snippet: 24dp top padding, 32dp app icon with 8dp left
    margin, 22sp label, and the 4dp-padded progress-bar area below.
  - Install (`install_confirm.xml` → `op_progress.xml`): Medium 16sp question
    and "Allow this application to:", scrollable permission list, 16dp-padded
    Cancel/Install button bar; while installing, the snippet shows the
    indeterminate horizontal progress bar and the buttons panel is hidden;
    failure stays on the progress screen with the AOSP `ic_result_status`
    level-1 `ic_fail` icon, "Application not installed" and the centered
    reason; success shows `ic_success`, "Application installed", Done and
    Open. `Open` explains that flowOS has no third-party Android Activity
    runtime; the package is genuinely installed to `/data/apps`. If Unknown
    sources is disabled, the AOSP "Install blocked" dialog appears.
  - Uninstall (`UninstallerActivity` / `UninstallAppProgress`):
    `uninstall_confirm.xml` snippet + 16sp "This application will be
    uninstalled." and Cancel/OK bar; progress screen with indeterminate bar,
    "Uninstalling…", then "Uninstall finished" / "Uninstall not successful"
    and a full-width OK button; Back is ignored while uninstalling. The same
    flow is used from APK Installer details and Settings → Apps → App info.

Licensing and provenance are recorded in `assets/icons/README-AOSP.txt`,
`assets/licenses/Apache-2.0.txt` and `docs/CREDITS.md`. The flowOS-only apps
(File Manager, APK Installer, About flowOS) and custom widgets (simulation
carrier panel, People/Music widgets, media artwork) have no AOSP counterpart and
remain original Holo-styled artwork, aligned to Holo metrics:

- File Manager list rows use 17 sp/13 sp text (34/26 px) with 48px rows and
  standard 26 px properties rows; File Manager icons stay original vectors.
- APK Installer details use 17 sp title, 12 sp metadata, 12 sp key/value rows
  (58 px), 11 sp permission rows (32 px) and 11 sp compatibility copy, with the
  standard 32 px gutter and scrollable Uninstall action.
- About flowOS uses 24 sp display heading, 13 sp body copy, 13 sp key/value
  rows (58 px), 11 sp disclosure and standard 84 px Holo buttons.
- The launcher Music 4x1 widget follows the ICS media widget layout (album art
  left, 14 sp title / 11 sp subtitle, AOSP previous/play/next icons right).
  People/carrier widgets use 14 sp/11 sp secondary typography in the standard
  translucent Holo widget panel.
- Custom advisory bands were replaced by AOSP `PreferenceCategory` headers
  (`14 sp` bold all-caps Holo blue, left aligned).

## Boot animation (AOSP 4.0.4 generic fallback)

Boot uses the AOSP 4.0.4 `BootAnimation::android()` fallback technique:
`assets/boot/flowos-logo-mask.png` (256×64 flowOS wordmark mask rendered with
Roboto Medium, cyan-alpha mask) and the unmodified AOSP
`assets/boot/android-logo-shine.png` (512×64) from
`frameworks/base/core/res/assets/images/`, drawn on pure black at the centre
of the 720×1280 canvas (2× integer scale). The shine texture is drawn twice at
`xc - offset` and `xc - offset + width` inside a clip of the logo bounds, with
`frames = elapsed / 16.667ms`, `t = 4 * frames / shineWidth`,
`offset = (1 - frac(t)) * shineWidth`, then the semi-transparent mask is
composited over it. The gray flowOS wordmark turns white as the diagonal
shine passes left→right (period ~2.13s); the boot animation runs for 3s before
the lock screen. 720p and 480p captures are in `v111-boot-animation.png`.

## Hardware keyboard input

Linux evdev key codes are not contiguous in alphabetical order, so
`platform_fb.cpp` maps them through an explicit US QWERTY table: `KEY_Q..P`
(16–25), `KEY_A..L` (30–38), `KEY_Z..M` (44–50) plus digits/ten-key, shifted
symbols, Caps Lock and Delete. This fixes the old range check that turned `z`
(code 44) into `o` and left many letters unmapped. The Holo soft keyboard also
uses an AOSP LatinIME 4-column `kbd_rows_number` layout for
`InputType::Number` (hour/minute NumberPicker fields and Settings numeric
fields).

## flowOS installer (Android-x86 style)

The ISO GRUB menu has a second entry, **Install flowOS to hard disk
(Android-x86 style)**, booting the same kernel/initramfs with
`flowos.installer=1`. `boot/init` then skips mounting the target disk and runs
`/sbin/flowos-installer` (a standalone Holo Dark framebuffer app sharing the
Holo Canvas/Fonts and evdev/virtual-touch input stack). It detects virtio/SCSI
disks, shows a destructive confirmation plan, and executes:
MBR partition table (`/dev/vda1`, bootable, type 0x83) → GRUB 2 BIOS bootloader
(`boot.img` in the MBR + `disk-core.img` embedded in the MBR gap with prefix
`(hd0,msdos1)/boot/grub`) → BusyBox `mke2fs -F -L flowOS /dev/vda1` → mount →
copy `/boot/flowos-kernel-x86_64`, `/boot/initramfs.img.gz` and
`/boot/grub/grub.cfg` → seed `/system /apps /media /contacts /messages
/calllog` → sync/unmount. The UI uses the Holo Dark palette (48dp title bar,
22sp blue headings, Holo buttons, progress bar, step list with checked/active
rows) at 720×1280 with the shared aspect-fit 480×854 presentation. Completion
offers **Reboot** and **Power off**; installed disks boot directly through
GRUB and the initramfs mounts `/dev/vda1` as `/data`.

## App theming

Stock ICS used Holo Dark for several core phone apps even when the system
launcher or Settings used a lighter surface. flowOS follows that split:

- **Follows the active Holo Dark/Light theme:** system UI, Settings, People,
  Browser pages, APK Installer, File Manager, About.
- **Fixed Holo Light with a dark action bar:** Messaging (Mms uses
  `Theme.Holo.Light.DarkActionBar` in Android 4.0.4 regardless of the system
  theme).
- **Fixed Holo Dark:** Phone dialer/call log/in-call, Calculator, Clock
  (DeskClock `Theme.Holo.Wallpaper.NoTitleBar` / `Theme.Holo.DialogWhenLarge`),
  Gallery (4.0.4 picker/grid/viewer) and Music (`Theme.NoTitleBar`) —
  matching their stock ICS themes and layouts.

## Browser user agent

The Browser sends a real Samsung Galaxy Nexus Android 4.0.4 user agent by
default:

```text
Mozilla/5.0 (Linux; U; Android 4.0.4; en-us; Galaxy Nexus Build/IMM76I) AppleWebKit/534.30 (KHTML, like Gecko) Version/4.0 Mobile Safari/534.30
```

It also sends Android Browser-style `Accept`, `Accept-Language`,
`Accept-Charset` and `Connection: close` headers. The Browser overflow menu has a
checked **Galaxy Nexus UA** item to toggle back to
`flowOSBrowser/1.0 (Holo)` without restarting. The preference persists in
`/data/system/settings.txt`.

## Motion

- Lock screen handle follows the finger inside the 270 dp outer ring, snaps to
  the nearest target within the 60 dp hit radius, hides while snapped, and
  activates the target with a white glow disc; release on Unlock unlocks,
  release on Camera unlocks and opens Gallery.
- App launch uses a dark fade transition.
- Notification shade tracks the finger before snapping open/closed.
- Tab indicator and list presses are immediate, as in ICS.
- Android 4.0 edge glow: dragging a list past its top/bottom edge shows a
  fading Holo-blue gradient strip (44px) at that edge, then decays after
  release. Scrollbars fade out over 1 second after the last touch/scroll.
- APK Installer uses a flat Holo app-info header (divider, no rounded card)
  matching ICS Settings app-details styling.
- Spinner rotates in segmented blue steps.
- No Material ripples, elevation cards, FABs, or rounded squircles.

## Reuse rules

Applications do not reimplement action bars, switches, text fields or dialogs.
They call `UI` methods and read `holo::Theme`. The same tokens drive every app,
so changing the theme updates every compliant screen immediately.
