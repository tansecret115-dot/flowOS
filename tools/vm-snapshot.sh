#!/bin/bash
# Create an offline snapshot of the persistent flowOS data disk.
# The VM must not be running. Snapshots live in vm/snapshots/.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
NAME="${1:-snapshot-$(date +%Y%m%d-%H%M%S)}"
mkdir -p "$ROOT/vm/snapshots"
if pgrep -f 'qemu-system-x86_64 -name flowOS' >/dev/null 2>&1; then
  echo "flowOS VM is running; stop it before taking a disk snapshot." >&2
  exit 1
fi
if [ ! -f "$ROOT/vm/disks/data.raw" ]; then
  echo "No data disk found." >&2
  exit 1
fi
TARGET="$ROOT/vm/snapshots/${NAME}.raw"
rm -f "$TARGET"
dd if="$ROOT/vm/disks/data.raw" of="$TARGET" bs=1M status=none
printf 'flowOS data disk snapshot\nname=%s\ntime=%s\nsource=vm/disks/data.raw\n' \
  "$NAME" "$(date -Is)" > "$ROOT/vm/snapshots/${NAME}.txt"
echo "Snapshot written to $TARGET"
