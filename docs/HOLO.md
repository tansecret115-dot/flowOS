# Holo design system in flowOS

flowOS reimplements the Android 4.0 Holo language from scratch. The UI is not a
skin over another toolkit and contains no Material components. All rendering is
software rasterization onto a 720 × 1280 surface at Galaxy Nexus xhdpi density
(1 dp = 2 physical pixels).

## Tokens

### Holo Dark (default)

| Token | Value | Use |
|---|---|---|
| window | `#000000` | activity background |
| action bar | `#1a1a1a` gradient | 96 px top bar |
| Holo blue | `#33b5e5` | accents, tabs, selection |
| primary text | `#ffffff` | titles and body |
| secondary text | `#b0b0b0` | summaries and metadata |
| divider | `#333333` | 1 px hairlines |
| row pressed | `#2a2a2a` | touch feedback |
| dialog | `#1c1c1c` | alert panels |

### Holo Light

Window `#f2f2f2`, list background `#f7f7f7`, primary text `#111111`, dividers
`#d4d4d4`, selection tinted Holo blue. Action bars remain dark, as in ICS.
The theme is switchable live in **Settings → Display → Theme**. Holo Light is
fully validated in system UI and Settings. A few media surfaces intentionally
remain dark, and some app-specific dark panels are future theme work.

## Metrics used from the Galaxy Nexus profile

- Status bar: 48 px
- Action bar: 96 px, 2 px blue underline
- Software navigation bar: 96 px
- Tab bar: 68–72 px with 4 px blue indicator
- List row: 96–112 px
- Standard gutter: 32 px
- Dialog max width: 620 px
- Roboto weights: Regular 26–29, Medium 22–32, Light 42–84, Thin 96–118

## Typography

Roboto TrueType files are rasterized and cached by the custom glyph cache. Body
text is 14–16 sp, action-bar titles 18 sp, section headers are small blue
letter-spaced capitals, and lock-screen/clock numerals use Roboto Thin/Light.
No system font is required in the VM.

## Components implemented

- Dark action bars with blue hairline and overflow/search actions
- Action-bar tabs with underlined blue selection
- Buttons: normal, primary Holo-blue, danger, flat
- Underlined text fields with blue focus and blinking cursor
- Holo switches, checkboxes, radio buttons
- Horizontal seek sliders, progress bars, segmented spinners
- Lists, settings rows, section headers, scrollbars
- Dialogs (dim backdrop, dark panel, blue top accent, blue actions)
- Popup/overflow menus with icons
- Notification shade items and status-bar icons
- Soft keyboard with dark keys, Holo-blue enter and shift state
- Toasts
- Distinctive ICS navigation icons (back, home, recents)
- Lock ring, notification shade gesture, recents stack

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
