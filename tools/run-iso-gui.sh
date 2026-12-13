#!/bin/bash
# Boot the BIOS ISO interactively with the persistent data disk. The disk is
# copied into an in-project RAM workspace because this host's bucket mount does
# not support QEMU's random read/write open. Changes are written back on exit.
#
# Usage: bash tools/run-iso-gui.sh [720p|480p]
# With a terminal attached, an unset mode shows the boot display menu. Set
# FLOWOS_MODE=480p (or pass it as an argument) to skip the menu.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
source "$ROOT/vm/config/flowos.conf"
source "$ROOT/tools/display_mode.sh"
if [ $# -gt 1 ]; then
  echo "usage: bash tools/run-iso-gui.sh [720p|480p]" >&2
  exit 2
fi
if [ $# -eq 1 ]; then
  case "$1" in
    -h|--help|help)
      echo "usage: bash tools/run-iso-gui.sh [720p|480p]"
      echo "  720p  720 x 1280 native Galaxy Nexus profile (default)"
      echo "  480p  480 x 854 scaled Holo profile"
      exit 0
      ;;
    *) export FLOWOS_MODE="$1" ;;
  esac
fi
flowos_choose_mode
DISPLAY_OPT="${FLOWOS_DISPLAY:-gtk,show-cursor=off}"
[ -f "$ROOT/dist/flowOS-1.0-x86_64.iso" ] || {
  echo "ISO missing; run bash tools/mkiso.sh" >&2; exit 1; }
echo "flowOS: booting ISO at ${FLOWOS_MODE} (${FLOWOS_WIDTH}x${FLOWOS_HEIGHT})"
unshare -Ur -m bash -c '
set -euo pipefail
ROOT="$1"; DISPLAY_OPT="$2"; MODE="$3"; W="$4"; H="$5"
source "$ROOT/vm/config/flowos.conf"
WORK="$ROOT/build/vmwork-iso"
rm -rf "$WORK"; mkdir -p "$WORK"
mount -t tmpfs -o size=700M,mode=0755 tmpfs "$WORK"
trap "true" EXIT
if [ -f "$ROOT/$FLOWOS_DATA_DISK" ]; then
  dd if="$ROOT/$FLOWOS_DATA_DISK" of="$WORK/data.raw" bs=1M status=none
else
  truncate -s 128M "$WORK/data.raw"
  mke2fs -q -F -t ext4 -L flowos-data -m 1 "$WORK/data.raw"
fi
qemu-system-x86_64 \
  -name "flowOS 1.0 ($MODE ISO)" \
  -machine "$FLOWOS_MACHINE,accel=kvm" -cpu host \
  -m "${FLOWOS_RAM_MB}M" -smp "$FLOWOS_CPUS" \
  -cdrom "$ROOT/dist/flowOS-1.0-x86_64.iso" -boot d \
  -drive "file=$WORK/data.raw,format=raw,if=virtio,cache=unsafe,aio=threads" \
  -device "VGA,xres=$W,yres=$H" \
  -device qemu-xhci,id=xhci -device usb-tablet,bus=xhci.0 \
  -netdev user,id=net0 -device e1000,netdev=net0 \
  -audiodev "$FLOWOS_AUDIO_DRIVER,id=$FLOWOS_AUDIO_ID" \
  -device ich9-intel-hda -device "hda-duplex,audiodev=$FLOWOS_AUDIO_ID" \
  -display "$DISPLAY_OPT"
if [ -f "$WORK/data.raw" ]; then
  rm -f "$ROOT/$FLOWOS_DATA_DISK.new"
  dd if="$WORK/data.raw" of="$ROOT/$FLOWOS_DATA_DISK.new" bs=1M status=none
  mv -f "$ROOT/$FLOWOS_DATA_DISK.new" "$ROOT/$FLOWOS_DATA_DISK"
fi
' _ "$ROOT" "$DISPLAY_OPT" "$FLOWOS_MODE" "$FLOWOS_WIDTH" "$FLOWOS_HEIGHT"
