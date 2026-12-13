#!/bin/bash
# Publish the flowOS source tree to GitHub from an in-project RAM workspace.
#
# The bucket mount cannot host .git safely: even `git init`/`git add` can hang
# because the filesystem rejects the random writes Git performs. This script
# snapshots the publishable tree onto a tmpfs mounted inside the project, makes
# the commit there, and pushes it. No data leaves ~/hfsync/flowOS except the
# intended GitHub upload.
#
# Usage: bash tools/publish-github.sh ["commit message"]
# Requires: gh authenticated with repo scope.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
REPO="${FLOWOS_REPO:-tansecret115-dot/flowOS}"
BRANCH="${FLOWOS_BRANCH:-main}"
MESSAGE="${1:-Publish flowOS 1.0}"
unshare -Ur -m bash -c '
set -euo pipefail
ROOT="$1"; REPO="$2"; BRANCH="$3"; MESSAGE="$4"
WORK="$ROOT/build/publish"
rm -rf "$WORK"
mkdir -p "$WORK"
mount -t tmpfs -o size=384M,mode=0755 tmpfs "$WORK"
SRC="$WORK/src"
mkdir -p "$SRC"
cd "$ROOT"
tar -cf - \
  --exclude="./build" \
  --exclude="./.tmp" \
  --exclude="./.git" \
  --exclude="./dist/*.iso" \
  --exclude="./dist/*.img" \
  --exclude="./dist/*.img.gz" \
  --exclude="./dist/*.raw" \
  --exclude="./dist/*.raw.gz" \
  --exclude="./dist/*.gz" \
  --exclude="./dist/*.zip" \
  --exclude="./dist/*.xz" \
  --exclude="./dist/*.bundle" \
  --exclude="./vm/disks" \
  --exclude="./vm/logs" \
  --exclude="./vm/snapshots/*.raw" \
  --exclude="./vm/snapshots/*.img" \
  --exclude="./tests/apks" \
  --exclude="./tools/__pycache__" \
  . | (cd "$SRC" && tar -xf -)
cd "$SRC"
# The bucket mount can silently drop executable bits; normalize them on the
# RAM copy so the published tree is directly runnable after a normal clone.
chmod 755 boot/init boot/busybox tools/*.sh tools/*.py
git init -b "$BRANCH" -q
git config user.name "flowOS release"
git config user.email "flowos@localhost"
git config credential.helper "!gh auth git-credential"
if ! gh repo view "$REPO" >/dev/null 2>&1; then
  gh repo create "$REPO" --public \
    --description "flowOS 1.0 - independent Holo/Android 4.0-inspired x86_64 VM OS with simulated LTE"
fi
git remote add origin "https://github.com/$REPO.git"
# Build each publish commit on top of the existing branch instead of creating
# an unrelated root commit. --soft keeps the freshly copied tree in the index.
if git fetch origin "$BRANCH" 2>/dev/null; then
  git reset --soft "origin/$BRANCH"
fi
git add -A
git commit -q -m "$MESSAGE"
git push -u origin "$BRANCH"
git log --oneline -1
' _ "$ROOT" "$REPO" "$BRANCH" "$MESSAGE"
