#!/bin/bash
set -e
P=/mnt/c/Users/Bored/Desktop/Projects/ZanOS
R=/root/wi/rootfs
echo "=== probe"
uname -r
ls -l /dev/loop* /dev/fuse 2>&1 | head -8 || true
grep -wE 'ntfs3|ntfs|fuse|ext4|squashfs' /proc/filesystems || true
which losetup sfdisk mkntfs mcopy mformat ntfscp 2>&1 || true
losetup -f 2>&1 | head -3 || true
echo "=== overlay"
mkdir -p "$R/etc/initramfs-tools/hooks" "$R/etc/initramfs-tools/scripts/local-top" "$R/etc/initramfs-tools/scripts/init-bottom" "$R/etc/kernel/postinst.d" "$R/usr/local/sbin"
cp "$P/overlay/etc/initramfs-tools/hooks/zz-zubi" "$R/etc/initramfs-tools/hooks/zz-zubi"
cp "$P/overlay/etc/initramfs-tools/scripts/local-top/zz-zubi" "$R/etc/initramfs-tools/scripts/local-top/zz-zubi"
cp "$P/overlay/etc/initramfs-tools/scripts/init-bottom/zz-zubi" "$R/etc/initramfs-tools/scripts/init-bottom/zz-zubi"
cp "$P/overlay/usr/local/sbin/zanos-zubi-update-grub" "$R/usr/local/sbin/zanos-zubi-update-grub"
cp "$P/overlay/etc/kernel/postinst.d/zz-zanos-zubi" "$R/etc/kernel/postinst.d/zz-zanos-zubi"
chmod 755 "$R/etc/initramfs-tools/hooks/zz-zubi" "$R/etc/initramfs-tools/scripts/local-top/zz-zubi" "$R/etc/initramfs-tools/scripts/init-bottom/zz-zubi" "$R/usr/local/sbin/zanos-zubi-update-grub" "$R/etc/kernel/postinst.d/zz-zanos-zubi"
echo "=== build initrd"
mount --bind /dev "$R/dev" 2>/dev/null || true
mount -t proc proc "$R/proc" 2>/dev/null || true
mount -t sysfs sysfs "$R/sys" 2>/dev/null || true
rm -f /root/wi/initrd-build.log
chroot "$R" update-initramfs -u -k 6.12.122+deb13-amd64 > /root/wi/initrd-build.log 2>&1 || { echo "INITRD BUILD FAILED"; tail -40 /root/wi/initrd-build.log; }
tail -20 /root/wi/initrd-build.log
umount -lf "$R/sys" 2>/dev/null || true
umount -lf "$R/proc" 2>/dev/null || true
umount -lf "$R/dev" 2>/dev/null || true
echo "=== initrd content"
ls -l "$R/boot/initrd.img-6.12.122+deb13-amd64"
lsinitramfs "$R/boot/initrd.img-6.12.122+deb13-amd64" > /root/wi/initrd-list.txt
grep -E 'zz-zubi|ntfs3|/mke2fs|/ntfs-3g$|/rsync$|/chroot$|/blkid$' /root/wi/initrd-list.txt | head -30
