#!/bin/bash
# Build a bootable BIOS flowOS ISO without requiring mtools. The El Torito GRUB
# image is generated with grub-mkimage and packaged with xorriso inside the
# in-project RAM workspace; the finished ISO is copied sequentially to dist/.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
mkdir -p "$ROOT/dist"
unshare -Ur -m bash -c '
set -euo pipefail
ROOT="$1"
WORK="$ROOT/build/.work/isobuild"
rm -rf "$WORK"
mkdir -p "$WORK"
mount -t tmpfs -o size=900M,mode=0755 tmpfs "$WORK"
export TMPDIR="$WORK/tmp"; mkdir -p "$TMPDIR"
STAGE="$WORK/isodir"
mkdir -p "$STAGE/boot/grub"
cp "$ROOT/kernel/flowos-kernel-x86_64" "$STAGE/boot/flowos-kernel-x86_64"
cp "$ROOT/build/initramfs.img.gz" "$STAGE/boot/initramfs.img.gz"
cat > "$STAGE/boot/grub/grub.cfg" <<EOF
set timeout=5
set default=0
menuentry "flowOS 1.0 (Holo) - Live" {
    linux /boot/flowos-kernel-x86_64 console=ttyS0 loglevel=3 rdinit=/init panic=1
    initrd /boot/initramfs.img.gz
}
menuentry "Install flowOS to hard disk (Android-x86 style)" {
    linux /boot/flowos-kernel-x86_64 console=ttyS0 loglevel=3 rdinit=/init panic=1 flowos.installer=1
    initrd /boot/initramfs.img.gz
}
EOF
cat > "$STAGE/boot/grub/grub-install.cfg" <<EOF
set timeout=2
set default=0
menuentry "flowOS 1.0 (Holo)" {
    linux /boot/flowos-kernel-x86_64 console=ttyS0 loglevel=3 rdinit=/init panic=1
    initrd /boot/initramfs.img.gz
}
EOF
cp /usr/lib/grub/i386-pc/boot.img "$STAGE/boot/grub/boot.img"
grub-mkimage -O i386-pc -o "$STAGE/boot/grub/disk-core.img" -p "(hd0,msdos1)/boot/grub" \
  biosdisk part_msdos ext2 normal configfile linux search search_fs_file search_label \
  all_video gfxterm font png jpeg
grub-mkimage -O i386-pc-eltorito -o "$STAGE/boot/grub/eltorito.img" -p /boot/grub \
  iso9660 biosdisk normal configfile linux search search_fs_file search_label \
  all_video gfxterm font png jpeg
xorriso -as mkisofs -o "$WORK/flowOS.iso" \
  -b boot/grub/eltorito.img -no-emul-boot -boot-load-size 4 -boot-info-table \
  -V FLOWOS "$STAGE" >/dev/null 2>&1
file "$WORK/flowOS.iso"
rm -f "$ROOT/dist/flowOS-1.0-x86_64.iso"
dd if="$WORK/flowOS.iso" of="$ROOT/dist/flowOS-1.0-x86_64.iso" bs=1M status=none
' _ "$ROOT"
ls -lh "$ROOT/dist/flowOS-1.0-x86_64.iso"
