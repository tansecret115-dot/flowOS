#!/bin/bash
# flowOS build wrapper.
#
# The project directory lives on a FUSE bucket mount which does not support the
# random-extension/ftruncate semantics needed by compilers and linkers.  We run
# the build in a private mount namespace with a RAM-backed scratch filesystem
# mounted *inside the project* (build/.work), then copy final artifacts into
# the project.  No persistent file is ever written outside ~/hfsync/flowOS and
# no system temporary directory is used.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
JOBS="${JOBS:-2}"
WORK="$ROOT/build/.work"
mkdir -p "$ROOT/build" "$WORK" "$ROOT/.tmp"

unshare -Ur -m bash -c '
set -euo pipefail
ROOT="$1"; WORK="$2"; JOBS="$3"; shift 3
mount -t tmpfs -o size=900M,mode=0755 tmpfs "$WORK"
export TMPDIR="$WORK/tmp" XDG_CACHE_HOME="$WORK/cache"
mkdir -p "$TMPDIR" "$XDG_CACHE_HOME"
# Snapshot sources into RAM first. The network-backed project mount is far too
# slow to serve thousands of compiler header reads.
SRC="$WORK/src"
rm -rf "$SRC"
mkdir -p "$SRC"
(cd "$ROOT" && tar -cf - Makefile holo system-ui framework services apps compatibility installer third_party tools/apk_probe.cpp) | (cd "$SRC" && tar -xf -)
cd "$SRC"
make -j"$JOBS" -f Makefile OBJDIR="$WORK/obj" OUTDIR="$WORK/out" "$@"
# Copy final artifacts back to the persistent project filesystem sequentially.
mkdir -p "$ROOT/build"
if [ -d "$WORK/out" ]; then
  for f in "$WORK"/out/*; do
    [ -f "$f" ] || continue
    dest="$ROOT/build/$(basename "$f")"
    rm -f "$dest.new" "$dest"
    dd if="$f" of="$dest.new" bs=1M status=none
    mv -f "$dest.new" "$dest"
  done
fi
' _ "$ROOT" "$WORK" "$JOBS" "$@"
