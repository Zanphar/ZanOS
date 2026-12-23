#!/bin/bash
set -euo pipefail
P=/mnt/c/Users/Bored/Desktop/Projects/ZanOS
R=/root/wi/rootfs
cp "$P/overlay/etc/initramfs-tools/hooks/zz-zubi" "$R/etc/initramfs-tools/hooks/zz-zubi"
cp "$P/overlay/etc/initramfs-tools/scripts/local-top/zz-zubi" "$R/etc/initramfs-tools/scripts/local-top/zz-zubi"
cp "$P/overlay/usr/local/sbin/zanos-zubi-update-grub" "$R/usr/local/sbin/zanos-zubi-update-grub"
chmod 755 "$R/etc/initramfs-tools/hooks/zz-zubi" "$R/etc/initramfs-tools/scripts/local-top/zz-zubi" "$R/usr/local/sbin/zanos-zubi-update-grub"
mount --bind /dev "$R/dev" 2>/dev/null || true
mount -t proc proc "$R/proc" 2>/dev/null || true
mount -t sysfs sysfs "$R/sys" 2>/dev/null || true
chroot "$R" update-initramfs -u -k 6.12.122+deb13-amd64 > /root/wi/initrd-build.log 2>&1 || { echo "INITRD BUILD FAILED"; tail -30 /root/wi/initrd-build.log; exit 1; }
umount -lf "$R/sys" 2>/dev/null || true
umount -lf "$R/proc" 2>/dev/null || true
umount -lf "$R/dev" 2>/dev/null || true
ls -l "$R/boot/initrd.img-6.12.122+deb13-amd64"
lsinitramfs "$R/boot/initrd.img-6.12.122+deb13-amd64" | grep -E 'scripts/local-top/zz-zubi|zanos-zubi-mke2fs|zanos-zubi-chroot|zanos-zubi-blkid' || true

IMG=/root/wi/test-ntfs.img
LOOP=$(losetup -f --show -P "$IMG")
sleep 1
PART="${LOOP}p1"
if [ ! -b "$PART" ]; then partx -a "$LOOP" || true; sleep 1; fi
mkdir -p /mnt/zubi-ntfs
ntfs-3g "$PART" /mnt/zubi-ntfs
echo "=== after failed test"
find /mnt/zubi-ntfs/ZanOS -maxdepth 2 -printf '%y %p %s\n' | sort
rm -f /mnt/zubi-ntfs/ZanOS/disks/root.disk
cp "$R/boot/initrd.img-6.12.122+deb13-amd64" /mnt/zubi-ntfs/ZanOS/install/initrd.img
cp "$R/boot/vmlinuz-6.12.122+deb13-amd64" /mnt/zubi-ntfs/ZanOS/install/vmlinuz
# Make sure the test install files and config are there.
if [ ! -f /mnt/zubi-ntfs/ZanOS/install/filesystem.squashfs ] || [ ! -f /mnt/zubi-ntfs/ZanOS/zubi.conf ] || [ ! -f /mnt/zubi-ntfs/ZanOS/winboot/install.cfg ]; then
    echo "MISSING INSTALL FILE"; umount /mnt/zubi-ntfs; losetup -d "$LOOP"; exit 1
fi
sync
umount /mnt/zubi-ntfs
losetup -d "$LOOP"
echo "TEST INITRD UPDATED"
