# Credits and licensing

## flowOS original work

- Custom compositor, Holo design system, software renderer, launcher, system UI,
  applications and service code.
- Original flowOS cloud/flow logo, app icon, wallpapers and bundled abstract
  gallery art (`assets/`). Created specifically for this project; no Samsung or
  Google artwork is included.
- Galaxy Nexus is used only as a design reference for screen proportions and
  interaction conventions.

## Third-party software

- **Roboto** — Copyright Google, Apache License 2.0.
  Local copy: `assets/fonts/`, license: `assets/licenses/Roboto-LICENSE.txt`.
- **stb_image.h / stb_truetype.h** — public domain, Sean Barrett / RAD Game
  Tools. Local copies under `third_party/`.
- **miniz** — public domain / MIT-style, Rich Geldreich and contributors.
  Local copies under `third_party/miniz/`; see its `LICENSE`.
- **BusyBox** — GPLv2. Only used as the initramfs userland utility in the VM,
  not linked into flowOS application code.
- **Linux kernel** — GPLv2. The boot kernel is copied from the host development
  system; source availability follows the host distribution.
- **GRUB** — GPLv3. Used to create the BIOS El Torito boot image.

## Test fixture

`tests/apks/F-Droid-2.0.3.apk` is a real F-Droid client package used only to
validate flowOS's ZIP/AXML/DEX parser and installer. F-Droid is GPLv3. It is not
included in the flowOS ISO or default data disk; a copy is installed only in the
optional demo snapshot.

## Design-language note

Holo, Android, Ice Cream Sandwich and Galaxy Nexus are the names of reference
designs and products from Google/Samsung. flowOS is an independent reimplementation
and is not affiliated with or endorsed by Google or Samsung.
