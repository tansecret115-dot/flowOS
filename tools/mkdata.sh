#!/bin/bash
# Create a persistent flowOS data filesystem. The image is built inside the
# in-project RAM workspace (because the bucket mount rejects mkfs syscalls),
# then materialized sequentially into vm/disks/data.raw.
#
# Set OUT=path (relative to the project) to write somewhere else without
# touching the working data disk, e.g. OUT=dist/flowOS-1.0-data-blank.img.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SIZE="${SIZE:-128M}"
OUT="${OUT:-vm/disks/data.raw}"
DEST="$ROOT/$OUT"
mkdir -p "$(dirname "$DEST")"
unshare -Ur -m bash -c '
set -euo pipefail
ROOT="$1"; SIZE="$2"; DEST="$3"
WORK="$ROOT/build/.work/data"
mkdir -p "$WORK"
mount -t tmpfs -o size=600M tmpfs "$WORK" 2>/dev/null || true
IMG="$WORK/data.raw"
rm -f "$IMG"
truncate -s "$SIZE" "$IMG"
mke2fs -q -F -t ext4 -L flowos-data -m 1 "$IMG"
# Seed the empty filesystem with the top-level directory layout.
debugfs -w -R "mkdir /system" "$IMG" >/dev/null 2>&1 || true
debugfs -w -R "mkdir /apps" "$IMG" >/dev/null 2>&1 || true
debugfs -w -R "mkdir /media" "$IMG" >/dev/null 2>&1 || true
debugfs -w -R "mkdir /media/screenshots" "$IMG" >/dev/null 2>&1 || true
debugfs -w -R "mkdir /contacts" "$IMG" >/dev/null 2>&1 || true
debugfs -w -R "mkdir /messages" "$IMG" >/dev/null 2>&1 || true
debugfs -w -R "mkdir /calllog" "$IMG" >/dev/null 2>&1 || true
rm -f "$DEST"
dd if="$IMG" of="$DEST" bs=1M status=none
' _ "$ROOT" "$SIZE" "$DEST"
ls -lh "$DEST"
