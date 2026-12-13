#!/bin/bash
# Launch flowOS with a visible QEMU window. The working copy of the data disk is
# kept on an in-project RAM filesystem; changes are materialized back to
# vm/disks/data.raw when QEMU exits. Set FLOWOS_EPHEMERAL=1 for a throwaway boot.
#
# Usage: bash tools/run-gui.sh [720p|480p]
# With a terminal attached, an unset mode shows the boot display menu. Set
# FLOWOS_MODE=480p (or pass it as an argument) to skip the menu.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
source "$ROOT/vm/config/flowos.conf"
source "$ROOT/tools/display_mode.sh"
if [ $# -gt 1 ]; then
  echo "usage: bash tools/run-gui.sh [720p|480p]" >&2
  exit 2
fi
if [ $# -eq 1 ]; then
  case "$1" in
    -h|--help|help)
      echo "usage: bash tools/run-gui.sh [720p|480p]"
      echo "  720p  720 x 1280 native Galaxy Nexus profile (default)"
      echo "  480p  480 x 854 scaled Holo profile"
      exit 0
      ;;
    *) export FLOWOS_MODE="$1" ;;
  esac
fi
flowos_choose_mode
EPHEMERAL="${FLOWOS_EPHEMERAL:-0}"
DISPLAY_OPT="${FLOWOS_DISPLAY:-gtk,show-cursor=off}"
echo "flowOS: booting ${FLOWOS_MODE} (${FLOWOS_WIDTH}x${FLOWOS_HEIGHT})"
unshare -Ur -m bash -c '
set -euo pipefail
ROOT="$1"; EPHEMERAL="$2"; DISPLAY_OPT="$3"; MODE="$4"; W="$5"; H="$6"
source "$ROOT/vm/config/flowos.conf"
WORK="$ROOT/build/vmwork-gui"
mkdir -p "$WORK"
mount -t tmpfs -o size=640M,mode=0755 tmpfs "$WORK"
trap "true" EXIT
if [ "$EPHEMERAL" != "1" ]; then
  if [ -f "$ROOT/$FLOWOS_DATA_DISK" ]; then
    dd if="$ROOT/$FLOWOS_DATA_DISK" of="$WORK/data.raw" bs=1M status=none
  else
    truncate -s 128M "$WORK/data.raw"
    mke2fs -q -F -t ext4 -L flowos-data -m 1 "$WORK/data.raw"
  fi
fi
DRIVE=""
[ "$EPHEMERAL" = "1" ] || DRIVE="-drive file=$WORK/data.raw,format=raw,if=virtio,cache=unsafe,aio=threads"
qemu-system-x86_64 \
  -name "flowOS 1.0 ($MODE)" \
  -machine "$FLOWOS_MACHINE,accel=kvm" -cpu host \
  -m "${FLOWOS_RAM_MB}M" -smp "$FLOWOS_CPUS" \
  -kernel "$ROOT/kernel/flowos-kernel-x86_64" \
  -initrd "$ROOT/build/initramfs.img.gz" \
  -append "console=ttyS0 loglevel=3 rdinit=/init panic=1" \
  -device "VGA,xres=$W,yres=$H" \
  -device qemu-xhci,id=xhci -device usb-tablet,bus=xhci.0 \
  -netdev user,id=net0 -device e1000,netdev=net0 \
  $DRIVE \
  -audiodev "$FLOWOS_AUDIO_DRIVER,id=$FLOWOS_AUDIO_ID" \
  -device ich9-intel-hda -device "hda-duplex,audiodev=$FLOWOS_AUDIO_ID" \
  -display "$DISPLAY_OPT"
if [ "$EPHEMERAL" != "1" ] && [ -f "$WORK/data.raw" ]; then
  rm -f "$ROOT/$FLOWOS_DATA_DISK.new"
  dd if="$WORK/data.raw" of="$ROOT/$FLOWOS_DATA_DISK.new" bs=1M status=none
  mv -f "$ROOT/$FLOWOS_DATA_DISK.new" "$ROOT/$FLOWOS_DATA_DISK"
fi
' _ "$ROOT" "$EPHEMERAL" "$DISPLAY_OPT" "$FLOWOS_MODE" "$FLOWOS_WIDTH" "$FLOWOS_HEIGHT"
