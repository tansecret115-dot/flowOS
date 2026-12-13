#!/bin/bash
# Run flowOS in QEMU using a RAM-backed working copy of the persistent data
# disk. The mount namespace and RAM filesystem live entirely under
# build/vmwork/ (inside the project) and disappear when the VM exits after the
# disk has been copied back to vm/disks/data.raw.
#
# Usage: bash tools/vm_runner.sh [720p|480p]
# FLOWOS_MODE selects the physical display size without an argument.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
source "$ROOT/vm/config/flowos.conf"
source "$ROOT/tools/display_mode.sh"
if [ $# -gt 1 ]; then
  echo "usage: bash tools/vm_runner.sh [720p|480p]" >&2
  exit 2
fi
if [ $# -eq 1 ]; then export FLOWOS_MODE="$1"; fi
flowos_apply_mode "${FLOWOS_MODE:-${FLOWOS_DEFAULT_MODE:-720p}}"
WORK="$ROOT/build/vmwork"
mkdir -p "$WORK"
mount -t tmpfs -o size=512M,mode=0755 tmpfs "$WORK"
trap 'true' EXIT

DISK="$ROOT/vm/disks/data.raw"
EPHEMERAL="${FLOWOS_EPHEMERAL:-0}"
if [ "$EPHEMERAL" != "1" ]; then
  if [ -f "$DISK" ]; then
    dd if="$DISK" of="$WORK/data.raw" bs=1M status=none
  else
    truncate -s 128M "$WORK/data.raw"
    mke2fs -q -F -t ext4 -L flowos-data -m 1 "$WORK/data.raw"
  fi
fi
rm -f "$ROOT/vm/logs/serial.log" "$WORK/qemu.log"

qemu-system-x86_64 \
  -name "flowOS-1.0-$FLOWOS_MODE" \
  -machine q35,accel=kvm \
  -cpu host \
  -m 512M \
  -smp 2 \
  -kernel "$ROOT/kernel/flowos-kernel-x86_64" \
  -initrd "$ROOT/build/initramfs.img.gz" \
  -append "console=ttyS0 loglevel=4 rdinit=/init panic=1" \
  -device "VGA,xres=$FLOWOS_WIDTH,yres=$FLOWOS_HEIGHT" \
  -device qemu-xhci,id=xhci \
  -device usb-tablet,bus=xhci.0 \
  -netdev user,id=net0 \
  -device e1000,netdev=net0 \
  $([ "$EPHEMERAL" = "1" ] || echo "-drive file=$WORK/data.raw,format=raw,if=virtio,cache=unsafe,aio=threads") \
  -audiodev none,id=snd0 \
  -device ich9-intel-hda \
  -device hda-duplex,audiodev=snd0 \
  -display none \
  -vnc 127.0.0.1:9 \
  -serial "file:$ROOT/vm/logs/serial.log" \
  -serial "tcp:127.0.0.1:4488,server=on,wait=off" \
  -monitor none \
  -qmp tcp:127.0.0.1:4477,server=on,wait=off \
  2>"$WORK/qemu.log" &
QPID=$!
python3 "$ROOT/tools/vm_input_bridge.py" 4488 4489 >/dev/null 2>&1 &
BPID=$!
trap 'kill "$BPID" 2>/dev/null || true; kill "$QPID" 2>/dev/null || true' EXIT
wait "$QPID" || true
kill "$BPID" 2>/dev/null || true
wait "$BPID" 2>/dev/null || true

# Materialize logs and the updated persistent disk back into the project.
mkdir -p "$ROOT/vm/logs"
if [ -f "$WORK/qemu.log" ]; then
  rm -f "$ROOT/vm/logs/qemu.log"
  dd if="$WORK/qemu.log" of="$ROOT/vm/logs/qemu.log" bs=64k status=none 2>/dev/null || true
fi
if [ "$EPHEMERAL" != "1" ] && [ -f "$WORK/data.raw" ]; then
  rm -f "$ROOT/vm/disks/data.raw.new"
  dd if="$WORK/data.raw" of="$ROOT/vm/disks/data.raw.new" bs=1M status=none
  mv -f "$ROOT/vm/disks/data.raw.new" "$ROOT/vm/disks/data.raw"
fi
