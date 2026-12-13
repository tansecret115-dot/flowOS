#!/bin/bash
# Run the host APK probe from a project-internal RAM workspace. The bucket
# mount normalizes file permissions to 0644, so hosted executables cannot be
# launched directly from build/ here; this keeps the test run inside the project.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
[ -x "$ROOT/build/apk-probe" ] || [ -f "$ROOT/build/apk-probe" ] || {
  echo "build/apk-probe missing; run: bash tools/build.sh probe" >&2; exit 1; }
unshare -Ur -m bash -c '
set -euo pipefail
ROOT="$1"; shift
W="$ROOT/build/.probe-run"; mkdir -p "$W"; mount -t tmpfs -o size=64M tmpfs "$W"
cp "$ROOT/build/apk-probe" "$W/apk-probe"; chmod 755 "$W/apk-probe"
exec "$W/apk-probe" "$@"
' _ "$ROOT" "$@"
