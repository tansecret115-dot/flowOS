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

| Token | Value | AOSP source / use |
|---|---|---|
| window / list | `#f3f3f3` | `background_holo_light` |
| action bar | `#222222` with `#f3f3f3` text | dark action bar in light theme |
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
- Action bar: 48 dp = 96 px, title 18 sp Roboto Medium (36 px)
- Action-bar up indicator: plain chevron (`ic_ab_back_holo`, no shaft)
- Action-bar overflow: three stacked squares
- Action-bar tabs: 12 sp bold all caps (24 px), `#ffffff` selected, `#808080`
  unselected, 3 px `holo_blue_light` indicator
- Software navigation bar: 48 dp = 96 px; 80 dp buttons centered at x = 160,
  360, 560 with 40 dp outer margins
- Nav icons: curved back arrow, door-less house outline, two overlapping
  rectangles (`ic_sysbar_back/home/recent`)
- Notification shade header: 52 dp = 104 px, 16 sp blue date, quick-settings
  sliders icon, clear-all X, 2 dp `status_bar_hr` blue divider
- Notification row: 65 dp = 130 px; large app icon; title 14 sp bold (28 px);
  body 14 sp (28 px)
- Settings preference row: min height 48 dp, title 18 sp (36 px), summary 14 sp
  (28 px) secondary text
- Standard button: min height 48 dp; alert-dialog buttons 14 sp (28 px)
- Dialog: 22 sp Holo-blue title (44 px), 2 dp blue title divider, 18 sp message,
  light/dark `dialog_full_holo_*` panel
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
- Dialogs: dim backdrop, `#282828`/`#f5f5f5` panel, 22 sp Holo blue title, blue
  divider under title, 18 sp message and 14 sp borderless button bar
- Popup/overflow menus with icons, checked state and blue pressed rows
- Notification shade matching SystemUI's 52 dp header, blue date, sliders and
  clear-X actions, 2 dp blue hr, 65 dp rows and large icons
- Vertical status-bar battery, triangular signal wedge, muted 18 dp notification
  icons, blue 16 dp clock
- Holo Dark and Holo Light preference lists with 18 sp/14 sp typography and
  blue category headers
- Holo keyboard with dark keys, blue Enter action key (white label), period key
- Handset silhouette phone icon, incoming/outgoing/missed call glyphs and
  end-call handset
- Distinctive ICS navigation icons and spacing
- Lock ring, Phone/Camera shortcuts, recents card stack, power menu, toasts

## App theming

Stock ICS used Holo Dark for several core phone apps even when the system
launcher or Settings used a lighter surface. flowOS follows that split:

- **Follows the active Holo Dark/Light theme:** system UI, Settings, People,
  Browser pages, APK Installer, File Manager, About.
- **Maintains the Holo Dark palette in both themes:** Phone dialer/call log,
  Messaging, Calculator, Clock, Gallery and Music. This also keeps their legacy
  dark panels readable and matches the ICS phone-app convention.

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

- Lock screen ring follows a vertical drag and fades with distance.
- App launch uses a dark fade transition.
- Notification shade tracks the finger before snapping open/closed.
- Tab indicator and list presses are immediate, as in ICS.
- Spinner rotates in segmented blue steps.
- No Material ripples, elevation cards, FABs, or rounded squircles.

## Reuse rules

Applications do not reimplement action bars, switches, text fields or dialogs.
They call `UI` methods and read `holo::Theme`. The same tokens drive every app,
so changing the theme updates every compliant screen immediately.
