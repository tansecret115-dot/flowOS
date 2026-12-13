# Development and build environment

## Directory restriction

Every host-side file for flowOS lives under `~/hfsync/flowOS`. The project uses
no system temporary directory and creates no symlinks outside the project.

## The FUSE bucket mount

The workspace is a FUSE bucket mount (`hf-mount`). It supports normal file reads
and sequential writes but rejects several POSIX operations needed by compilers,
QEMU and mkfs:

- `ftruncate` beyond EOF fails
- `pwrite` beyond EOF fails
- assembler output uses file extension semantics that fail
- appending (`O_APPEND`) is rejected
- some overwrite/rename combinations fail

Using system `/tmp` or a global cache would violate the project’s storage rule.
flowOS therefore uses a **RAM workspace mounted inside the project** for builds:

```
tools/build.sh
  └─ unshare -Ur -m
      ├─ mount tmpfs at build/.work
      ├─ make OBJDIR=build/.work/obj OUTDIR=build/.work/out
      └─ sequential-copy final artifacts to build/
```

No persistent file outside `~/hfsync/flowOS` is produced. Only final compiled
artifacts are copied back, sequentially.

QEMU has the same filesystem problem, so `tools/vm_runner.sh` copies the data
disk to a project-internal RAM mount, boots from there, and materializes the
updated disk after clean shutdown.

## Toolchain

Installed host tools are used; no global installs are performed.

- `g++`/`gcc` (static linking)
- QEMU/KVM
- `cpio`, `gzip`, `zstd`
- `debugfs`, `mke2fs`, `grub-mkrescue`
- `rsvg-convert`, ImageMagick/Pillow for original art
- Python 3 for the QMP test controller and asset generation

## Build commands

```bash
cd ~/hfsync/flowOS
bash tools/build.sh              # build flowd
bash tools/mkinitramfs.sh        # package kernel modules + assets + flowd
bash tools/mkdata.sh             # create 128 MiB persistent ext4 disk
bash tools/mkiso.sh              # GRUB bootable ISO
bash tools/build.sh probe        # host-side APK probe binary
bash tools/apk-probe-run.sh tests/apks/F-Droid-2.0.3.apk
```

`tools/build.sh` accepts make targets, so `bash tools/build.sh probe` builds the
APK inspection test utility.

Display profiles are selected when QEMU starts:

```bash
bash tools/run-gui.sh 720p          # native 720 x 1280
bash tools/run-gui.sh 480p          # scaled 480 x 854 panel
FLOWOS_MODE=480p python3 tools/vmctl.py start
```

The interactive launchers show a ten-second mode menu. `tools/vm_runner.sh`
accepts `720p`/`480p` or `FLOWOS_MODE` for headless runs.

## Publishing

The bucket mount cannot host a Git repository; `git init`/`git add` can hang on
its broken random-write semantics. `tools/publish-github.sh` snapshots the
publishable source tree (excluding build output, VM images/logs, release blobs
and the APK fixture) into a RAM filesystem mounted **inside the project**, makes
the commit there, and pushes it to GitHub with `gh` credentials. Set
`FLOWOS_REPO` to publish to a different repository.

## VM testing

Headless: `FLOWOS_EPHEMERAL=1 python3 tools/vmctl.py start`, then use QMP
`screendump`, pointer/keyboard injection, and quit. Serial and QEMU logs are
copied to `vm/logs/` after shutdown.

GUI: `bash tools/run-gui.sh` (or set `FLOWOS_DISPLAY=vnc=:5`).

## Storage discipline

- Build objects live only in the in-project RAM workspace.
- Final artifacts live in `build/` or `dist/`.
- VM disk images live in `vm/disks/`.
- Snapshots live in `vm/snapshots/`.
- Logs live in `vm/logs/`.
- Test APK fixtures are in `tests/apks/`.
- Release ISO builds use a project-local GRUB El Torito image rather than
  `grub-mkrescue` because mtools is not installed; no global package was added.
