#!/bin/bash
set -euo pipefail
P=/mnt/c/Users/Bored/Desktop/Projects/ZanOS
R=/root/wi/rootfs

# Stop the previous test VM if it is still running.
if [ -f /root/wi/qemu-efi.pid ]; then
    kill "$(cat /root/wi/qemu-efi.pid)" 2>/dev/null || true
    sleep 1
fi

echo "=== copy overlay into test rootfs"
cp "$P/overlay/etc/initramfs-tools/hooks/zz-zubi" "$R/etc/initramfs-tools/hooks/zz-zubi"
cp "$P/overlay/etc/initramfs-tools/scripts/local-top/zz-zubi" "$R/etc/initramfs-tools/scripts/local-top/zz-zubi"
cp "$P/overlay/etc/initramfs-tools/scripts/init-bottom/zz-zubi" "$R/etc/initramfs-tools/scripts/init-bottom/zz-zubi"
cp "$P/overlay/usr/local/sbin/zanos-zubi-update-grub" "$R/usr/local/sbin/zanos-zubi-update-grub"
cp "$P/overlay/etc/kernel/postinst.d/zz-zanos-zubi" "$R/etc/kernel/postinst.d/zz-zanos-zubi"
cp "$P/overlay/usr/share/man/man1/zanos.1" "$R/usr/share/man/man1/zanos.1"
chmod 755 "$R/etc/initramfs-tools/hooks/zz-zubi" \
          "$R/etc/initramfs-tools/scripts/local-top/zz-zubi" \
          "$R/etc/initramfs-tools/scripts/init-bottom/zz-zubi" \
          "$R/usr/local/sbin/zanos-zubi-update-grub" \
          "$R/etc/kernel/postinst.d/zz-zanos-zubi"
chmod 644 "$R/usr/share/man/man1/zanos.1"

echo "=== rebuild test initrd (all kernels)"
mount --bind /dev "$R/dev" 2>/dev/null || true
mount -t proc proc "$R/proc" 2>/dev/null || true
mount -t sysfs sysfs "$R/sys" 2>/dev/null || true
chroot "$R" update-initramfs -u -k all > /root/wi/initrd-build.log 2>&1 || { echo "INITRD BUILD FAILED"; tail -40 /root/wi/initrd-build.log; exit 1; }
umount -lf "$R/sys" 2>/dev/null || true
umount -lf "$R/proc" 2>/dev/null || true
umount -lf "$R/dev" 2>/dev/null || true
tail -8 /root/wi/initrd-build.log
for k in 6.12.117+deb13-amd64 6.12.122+deb13-amd64; do
    echo "--- $k"
    ls -l "$R/boot/initrd.img-$k"
    lsinitramfs "$R/boot/initrd.img-$k" | grep -E 'scripts/local-top/zz-zubi|scripts/init-bottom/zz-zubi|zanos-zubi-mke2fs|zanos-zubi-chroot|zanos-zubi-blkid|ntfs3\.ko' | head -10
done

echo "=== build test squashfs (fast compression)"
rm -f /root/wi/test-filesystem.squashfs
mksquashfs "$R" /root/wi/test-filesystem.squashfs \
    -comp zstd -Xcompression-level 1 -b 1M -noappend -wildcards \
    -e 'proc/*' -e 'sys/*' -e 'dev/*' -e 'tmp/*' -e 'run/*'
ls -l /root/wi/test-filesystem.squashfs
echo "TEST IMAGE READY"
