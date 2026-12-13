#!/bin/bash
# Restore a previously captured offline data-disk snapshot.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
NAME="${1:-}"
if [ -z "$NAME" ]; then
  echo "usage: $0 <snapshot-name>" >&2
  ls "$ROOT/vm/snapshots"/*.raw 2>/dev/null || true
  exit 2
fi
SRC="$ROOT/vm/snapshots/${NAME}.raw"
[ -f "$SRC" ] || SRC="$ROOT/vm/snapshots/${NAME}"
if [ ! -f "$SRC" ]; then echo "Snapshot not found." >&2; exit 1; fi
if pgrep -f 'qemu-system-x86_64 -name flowOS' >/dev/null 2>&1; then
  echo "Stop the VM before restoring a snapshot." >&2
  exit 1
fi
rm -f "$ROOT/vm/disks/data.raw.restore"
dd if="$SRC" of="$ROOT/vm/disks/data.raw.restore" bs=1M status=none
mv -f "$ROOT/vm/disks/data.raw.restore" "$ROOT/vm/disks/data.raw"
echo "Restored $SRC"
