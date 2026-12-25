# VM integration

## Default virtual machine

| Component | Setting |
|---|---|
| Machine | QEMU q35, KVM, 2 vCPU, 512 MiB RAM |
| Display | bochs-compatible VGA, 720 × 1280 or 480 × 854, portrait; boot-time choice |
| Input | qemu-xhci + USB tablet; PS/2/USB keyboard; software nav bar |
| Storage | 128 MiB raw ext4 data disk on virtio-blk |
| Network | e1000 + QEMU user NAT (`10.0.2.0/24`), real DHCP and HTTP |
| Audio | Intel HDA duplex, QEMU audio backend configurable |
| Firmware | direct kernel boot, or BIOS El Torito GRUB ISO (UEFI packaging pending) |
| Config | `vm/config/flowos.conf` |

The VM intentionally does **not** attempt to emulate a Galaxy Nexus baseband,
sensors, cameras, GPS or physical hardware. Cellular behavior comes from the
flowOS simulation service.

## Data disk and persistence

`vm/disks/data.raw` is a real ext4 filesystem. `/init` mounts it at `/data`.
User messages, calls, contacts, settings and installed APKs live there and
survive VM reboots.

On this development host the project directory is a FUSE bucket mount that does
not support QEMU's random-write file semantics. The provided runners therefore
copy the canonical disk image into a RAM filesystem mounted **inside the
project** (`build/vmwork*`) and copy the updated image back via sequential `dd`
after a clean VM quit. No project data leaves `~/hfsync/flowOS`.

For quick UI testing without a persistent disk:

```bash
FLOWOS_EPHEMERAL=1 python3 tools/vmctl.py start
FLOWOS_EPHEMERAL=1 python3 tools/vmctl.py start 480p
```

Automated tests use an optional second QEMU serial channel (`ttyS1`) as a
virtual touch input bridge. This bypasses a QEMU headless quirk where QMP
absolute mouse motion was not delivered correctly to the guest PS/2 path. The
USB tablet device is present and enumerated in the guest; human GUI pointer
testing on a desktop display remains open.

## Snapshots

Offline disk snapshots:

```bash
bash tools/vm-snapshot.sh before-experiment
bash tools/vm-restore.sh before-experiment
```

Snapshots are raw disk copies plus a `.txt` metadata record inside
`vm/snapshots/`. The VM must be stopped first. v1.0.6 verified that a snapshot
restores byte-identically (`sha256sum` match) and that files created after the
snapshot disappear after restore. QEMU internal live snapshots are
not used because the development filesystem cannot support the random metadata
writes safely.

## Display and input

flowOS has two boot-time panel modes. The compositor always renders the same
720 × 1280 logical Holo layout, then presents it to the physical framebuffer.

| `FLOWOS_MODE` | QEMU VGA | Presentation |
|---|---|---|
| `720p` (default) | `xres=720,yres=1280` | native 1:1 |
| `480p` | `xres=480,yres=854` | 2/3 aspect-fit scale, centered, one-pixel letterbox |

`tools/run-gui.sh` and `tools/run-iso-gui.sh` show a ten-second boot menu when
attached to a terminal. Pass `720p`/`480p` as the first argument or set
`FLOWOS_MODE` to skip the menu. `FLOWOS_DEFAULT_MODE` in
`vm/config/flowos.conf` is the non-interactive fallback. `tools/vm_runner.sh`
and `tools/vmctl.py start [720p|480p]` accept the same profile for headless
runs.

QEMU fixes the std VGA panel before the guest starts. A guest `video=` argument
does not resize it, so the launcher must choose the physical panel. Arbitrary
other sizes are accepted by the presentation path with aspect-fit letterboxing,
but are not tuned or tested for 1.0.

- Physical pointer coordinates are inverse-mapped into the logical 720 × 1280
  UI. Automated virtual-touch commands always use logical coordinates, so the
  same test scripts work in both modes.
- Mouse-like pointers (including the USB tablet) receive a compositor-drawn
  arrow after real movement. Touch-like devices and the virtual-touch channel do
  not draw a pointer. QEMU's host cursor can remain hidden.
- The soft keyboard now includes a period key alongside comma.
- Pointer clicks are treated as touches. The USB tablet uses absolute
  coordinates.
- A hardware keyboard works and augments the on-screen Holo keyboard. Evdev
  codes are mapped through an explicit US QWERTY table (all letters, digits,
  shifted symbols, Caps Lock, keypad digits and Delete); pressing `z` now
  produces `z` instead of `o`.
- The 480p mode is a scaled presentation of the 720p layout, not a separate
  density bucket; small text is visibly softer.

## Audio

The guest sees an Intel HDA card and the kernel sound stack is included in the
initramfs. QEMU is launched with `-audiodev none` by default in the automated
runner so a headless host cannot fail the VM. Change `FLOWOS_AUDIO_DRIVER` to
`alsa`, `pipewire`, `pa`, or another backend supported by the host QEMU build to
route virtual audio to the host. flowOS ringtone/music PCM routing is documented
in STATUS.md; simulated cellular audio itself does not exist.

## Real networking and simulated LTE

The e1000 adapter is a real QEMU user-mode NAT link. `boot/init` brings `eth0`
up and runs BusyBox `udhcpc` with `boot/udhcpc.script`; if DHCP does not apply
an address, it falls back to QEMU's standard `10.0.2.15/24` lease with gateway
`10.0.2.2` and DNS `10.0.2.3`.

`HostNetworkService` reads the real link state from sysfs/procfs and feeds
**Settings → Wired network**: interface state, IPv4 address, gateway, DNS, MAC,
traffic counters, and an asynchronous DNS+HTTP probe to `example.com`. The
Browser uses the same link for `http://` pages, sending a Samsung Galaxy Nexus
Android 4.0.4 (IMM76I) user agent by default with an overflow-menu toggle back
to the flowOS Browser UA. HTTPS is not implemented.

The simulated LTE status, operator, signal bars, APN and data counters are owned
by `NetworkService` and never read `eth0`. Wi-Fi under Settings is also a
simulation. This distinction is displayed in the Wired network banner and the
simulation screens.

## ISO

`tools/mkiso.sh` produces `dist/flowOS-1.0-x86_64.iso` containing a BIOS El
Torito GRUB image, the kernel and initramfs, plus the Android-x86-style
installer payload (`boot.img`, `disk-core.img`, `grub-install.cfg`). The GRUB
menu offers **flowOS 1.0 (Holo) - Live** and **Install flowOS to hard disk
(Android-x86 style)** (kernel argument `flowos.installer=1`). The installer
runs from the initramfs `/sbin/flowos-installer`, formats the attached
virtio/SCSI disk as an MBR disk with one bootable partition (ext2 format
mounted by the ext4 driver), writes GRUB BIOS boot images and copies the
kernel, initramfs and boot config to `/boot`, and creates the persistent data
layout at the partition root. Booting the installed disk without the ISO loads
GRUB and flowOS from `/dev/vda1`; `boot/init` prefers `/dev/vda1`/`/dev/sda1`
when partition nodes exist and otherwise mounts bare `/dev/vda` as the live
data disk. The ISO is **BIOS-only**: the host lacks `mtools`, so the EFI image
used by `grub-mkrescue` could not be generated; a direct EL Torito ISO was
built instead. The release also includes a compressed blank data disk and a
compressed demo snapshot; decompress either with `gzip -dk` before use. A
typical release launch:

```bash
qemu-system-x86_64 \
  -machine q35,accel=kvm -m 512 -smp 2 \
  -cdrom dist/flowOS-1.0-x86_64.iso \
  -drive file=vm/disks/data.raw,format=raw,if=virtio \
  -device VGA,xres=720,yres=1280 \
  -device qemu-xhci -device usb-tablet \
  -display gtk,show-cursor=off
```

Swap the VGA device for `-device VGA,xres=480,yres=854` to boot the scaled
480p panel. The ISO itself is display-mode agnostic.
