# flowOS architecture

## 1. Boot path

flowOS uses a Linux 6.12 x86_64 kernel as the hardware abstraction layer, with a
from-scratch userspace above it:

```
GRUB ISO or direct QEMU -kernel
        │
        ▼
flowos-kernel-x86_64 + initramfs.img.gz
        │  /init (BusyBox sh)
        │  mounts /proc, /sys, /dev, /run, /tmp
        │  loads bochs DRM, evdev, virtio, ext4, HDA modules
        │  mounts /dev/vda → /data (persistent ext4)
        ▼
/sbin/flowd  (static C++17 system server)
        │  owns /dev/fb0 and evdev input
        │  compositor + Holo framework + apps + service objects
        ▼
Lock screen → Launcher → Applications
```

The kernel and modules are copied into the project at `kernel/` and packed into
the initramfs. The root filesystem is RAM-backed; user state (contacts, SMS,
call history, settings, installed APKs, screenshots) lives on the separate
virtio data disk. The default data image is 128 MiB ext4.

## 2. Userspace layout

- `holo/` — software rendering, Roboto text caching, theme tokens, icons and
  drawing helpers. No SDL, no X11, no GTK, no Material dependencies.
- `system-ui/` — the compositor shell (`flowd`), immediate-mode UI toolkit,
  launcher, status/navigation bars, notification shade, recents, lock screen,
  call and alarm overlays, soft keyboard.
- `framework/` — persistent settings/storage and system service models.
- `services/` — contacts, messaging, telephony, network and simulation services,
  persistent TSV storage.
- `apps/` — Phone, Messaging, People, Browser, Settings, Clock, Calculator,
  Gallery, Music, File Manager, APK Installer.
- `compatibility/apk/` — ZIP/APK, binary Manifest and DEX metadata parsing plus
  install/uninstall storage.
- `assets/` — original flowOS logo, wallpapers, gallery art, Roboto fonts and
  offline browser pages.
- `vm/` — QEMU configuration, persistent disk, snapshots and logs.

## 3. Compositor and UI

`flowd` is a single-threaded event loop at approximately 60 Hz. Each tick:

1. Polls evdev input.
2. Advances services and simulation timers.
3. Renders into a 720 × 1280 ARGB software canvas.
4. Copies the canvas into the KMS framebuffer.

The UI is immediate-mode: widgets are declared while drawing and return whether
they were activated. A small `UI` context owns pointer gestures, text focus,
soft-keyboard state, scrolling, dialogs, menus and toasts. All applications use
this same framework and Holo token set.

Screens are drawn in this order: wallpaper/base activity → application
dialogs/menus → recents → notification shade → soft keyboard → status bar →
navigation bar → power menu/alarm → toasts.

## 4. Application model

Built-in applications implement a small `App` interface:

```cpp
virtual void draw(UI&) = 0;
virtual bool onBack() = 0;
virtual void onResume() = 0;
```

They are all linked into the `flowd` binary and share the Holo toolkit. Cross-app
intents are typed shell methods (`openThread`, `callNumber`, `openSettings`, …).
Apps are kept alive for the process lifetime, which makes switching instant and
gives recents real captures of prior app frames.

## 5. Service architecture

For flowOS 1.0 the service layer is composed of independent C++ service classes
inside the system server rather than separate Unix daemons:

- `ContactsService`
- `MessagingService`
- `TelephonyService`
- `NetworkService` (simulated LTE)
- `HostNetworkService` (real QEMU NAT link)
- `NotificationService`
- `AlarmService`
- `SimulationService`
- `BatteryService`

Each owns a typed API, independent state and its own persistence files. This
keeps the VM userspace tiny and avoids avoidable IPC latency in a single-user
virtual device. The boundary is intentionally daemonizable; a future release
can move the services behind a local `flowd` IPC protocol without changing app
call sites. This is explicitly recorded as a 1.x architectural goal, not hidden
as if separate processes already exist.

## 6. Storage

- Root: read-only initramfs assembled from the build.
- `/data`: persistent 128 MiB ext4 disk mounted RW.
- `system/settings.txt`, `system/network.txt`, `system/alarms.tsv`
- `contacts/contacts.tsv`
- `messages/threads.tsv`, `messages/thread_<id>.tsv`
- `calllog/calls.tsv`
- `apps/<package>/base.apk`, `apps/<package>/info.txt`
- `media/screenshots/`

Writes use a temporary file plus rename. Text records use escaped TSV, so user
messages can contain tabs and newlines.

## 7. Virtual hardware

- Display: bochs DRM framebuffer, 720 × 1280 XRGB8888.
- Input: USB tablet pointer (absolute), USB/PS2 keyboard, software navigation
  buttons and on-screen keyboard for touch-style use. Detected mouse-like
  pointers get a compositor-drawn cursor after motion. An optional second QEMU
  serial channel drives deterministic virtual touches for automated testing.
- Storage: virtio-blk persistent data image.
- Network: e1000 + QEMU user-mode NAT with real DHCP/DNS and HTTP, completely
  separate from the simulated LTE service. `HostNetworkService` exposes the real
  link in Settings; the Browser can load `http://` pages and identifies as a
  Galaxy Nexus on Android 4.0.4 by default (toggleable in its overflow menu).
  Holo tokens/widgets are grounded in AOSP `android-4.0.4_r2.1` resources; see
  `docs/HOLO.md`.
- Audio: Intel HDA (guest-side ALSA-compatible; host silence is possible when
  the QEMU audio backend is `none`).
- Shutdown/reboot: flowOS power menu issues Linux reboot syscalls; the QEMU
  runner persists the data disk on clean exit.

## 8. Compatibility layer

APK support is deliberately layered:

1. ZIP reader (miniz).
2. `AndroidManifest.xml` binary AXML parser.
3. DEX header/metadata inspection.
4. Persistent package installation and uninstallation.
5. UI inspection in the APK Installer.

DEX bytecode execution, the Dalvik VM and the Android view/framework runtime are
not implemented in 1.0. See `docs/APK_COMPAT.md` for exact, tested claims.
