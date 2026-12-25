#!/bin/bash
# Build the flowOS initramfs. Staging happens in an in-project RAM workspace so
# Unix executable permissions survive; the finished archive is copied back
# sequentially to build/.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
unshare -Ur -m bash -c '
set -euo pipefail
ROOT="$1"
WORK="$ROOT/build/.initramfs-work"
rm -rf "$WORK"
mkdir -p "$WORK"
mount -t tmpfs -o size=512M,mode=0755 tmpfs "$WORK"
STAGE="$WORK/root"
KVER="$(cat "$ROOT/kernel/kernel-version.txt")"; KVER="${KVER% x64}"
MODDIR="/lib/modules/${KVER}"
[ -d "$ROOT/kernel/modules" ] && MODDIR="$ROOT/kernel/modules"
mkdir -p "$STAGE"/{bin,sbin,etc,proc,sys,dev,lib/modules,data,run,tmp,mnt,usr/share/flowos}
cp "$ROOT/boot/busybox" "$STAGE/bin/busybox"
chmod 755 "$STAGE/bin/busybox"
for a in sh mount umount mkdir sleep chmod insmod ls cat echo dmesg uname poweroff reboot sync date grep sed head tail cut tr udhcpc ip ifconfig route cp rm mv mke2fs blockdev blkid mknod partprobe; do
  ln -s busybox "$STAGE/bin/$a"
done
cp "$ROOT/boot/init" "$STAGE/init"
chmod 755 "$STAGE/init"
mkdir -p "$STAGE/usr/share/udhcpc"
cp "$ROOT/boot/udhcpc.script" "$STAGE/usr/share/udhcpc/default.script"
chmod 755 "$STAGE/usr/share/udhcpc/default.script"
for f in "$ROOT/build/fbtest" "$ROOT/build/flowd" "$ROOT/build/flowos-installer" "$ROOT/build/flow-simd" "$ROOT/build/apk-probe"; do
  if [ -f "$f" ]; then cp "$f" "$STAGE/sbin/"; chmod 755 "$STAGE/sbin/$(basename "$f")"; fi
done
if [ -d "$ROOT/assets" ]; then
  cp -a "$ROOT/assets/." "$STAGE/usr/share/flowos/"
fi
MODS="ttm drm_ttm_helper drm_vram_helper bochs serio libps2 i8042 vivaldi-fmap atkbd psmouse usbhid hid-generic virtio_blk crc16 mbcache jbd2 ext4 e1000 cdrom sr_mod isofs scsi_mod ata_piix libcrc32c crc32c_generic crc32c-intel soundcore snd snd-timer snd-pcm snd-hwdep snd-mixer-oss snd-pcm-oss snd-intel-sdw-acpi snd-intel-dspcfg snd-hda-core snd-hda-codec snd-hda-codec-generic snd-hda-intel"
for m in $MODS; do
  p=$(find "$MODDIR" -name "$m.ko.zst" | head -1 || true)
  if [ -n "$p" ]; then
    zstd -q -d -c "$p" > "$STAGE/lib/modules/$m.ko"
  else
    echo "warning: module $m not found"
  fi
done
chmod 755 "$STAGE"
( cd "$STAGE" && find . -print0 | cpio --null -o --format=newc 2>/dev/null | gzip -9 ) > "$WORK/initramfs.img.gz"
rm -f "$ROOT/build/initramfs.img.gz"
dd if="$WORK/initramfs.img.gz" of="$ROOT/build/initramfs.img.gz" bs=1M status=none
' _ "$ROOT"
ls -lh "$ROOT/build/initramfs.img.gz"
