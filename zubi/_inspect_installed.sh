#!/bin/bash
set -euo pipefail
IMG=/root/wi/test-ntfs.img
MNT=/mnt/zubi-ntfs
RMNT=/mnt/zubi-root
rm -rf "$RMNT"; mkdir -p "$MNT" "$RMNT"
LOOP=$(losetup -f --show -P "$IMG")
sleep 1
PART="${LOOP}p1"
if [ ! -b "$PART" ]; then partx -a "$LOOP" || true; sleep 1; fi
ntfs-3g "$PART" "$MNT"
echo "=== NTFS image and folder"
du -h "$IMG"
find "$MNT/ZanOS" -maxdepth 2 -printf '%y %p %s\n' | sort
echo "=== root.disk"
ls -lhs "$MNT/ZanOS/disks/root.disk"
RLOOP=$(losetup -f --show "$MNT/ZanOS/disks/root.disk")
echo "RLOOP=$RLOOP"
mount -t ext4 "$RLOOP" "$RMNT"
echo "=== installed files"
ls -l "$RMNT/etc/zanos-zubi-installed" "$RMNT/etc/default/zanos-zubi" "$RMNT/etc/hostname" "$RMNT/etc/fstab" "$RMNT/usr/local/sbin/zanos-zubi-update-grub" "$RMNT/etc/kernel/postinst.d/zz-zanos-zubi"
echo "--- passwd"
grep -E '^(zanos|tester):' "$RMNT/etc/passwd" || true
echo "--- shadow tester"
grep -E '^tester:' "$RMNT/etc/shadow" | cut -d: -f1,2 | cut -c1-40
echo "--- hostname/hosts"
cat "$RMNT/etc/hostname"
cat "$RMNT/etc/hosts"
echo "--- zanos-zubi"
cat "$RMNT/etc/default/zanos-zubi"
echo "--- fstab"
cat "$RMNT/etc/fstab"
echo "--- home"
ls -la "$RMNT/home" "$RMNT/home/tester" | head -25
echo "--- host dir"
ls -ld "$RMNT/host" 2>&1 || true
echo "--- grub.cfg"
cat "$RMNT/boot/grub/grub.cfg"
echo "--- initrd check"
lsinitramfs "$RMNT/boot/initrd.img-6.12.122+deb13-amd64" | grep -E 'scripts/local-top/zz-zubi|scripts/init-bottom/zz-zubi|zanos-zubi-mke2fs' || true
echo "--- host UUID"
/usr/sbin/blkid -o value -s UUID "$PART"
# Add a serial console to the installed menu for the second boot test only.
sed -i 's/quiet splash/quiet splash console=tty0 console=ttyS0,115200n8/' "$RMNT/boot/grub/grub.cfg"
echo "--- grub.cfg after test edit"
grep -n "linux /boot" "$RMNT/boot/grub/grub.cfg"
sync
umount "$RMNT"
losetup -d "$RLOOP"
umount "$MNT"
losetup -d "$LOOP"
echo "INSPECT DONE"
