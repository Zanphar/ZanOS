#!/bin/bash
set -euo pipefail
IMG=/root/wi/sparse-mk.img
LOOP=/dev/loop8
rm -f "$IMG"
truncate -s 4G "$IMG"
losetup "$LOOP" "$IMG"
mkntfs -F -Q "$LOOP" >/dev/null
mkdir -p /mnt/sparse-mk
ntfs-3g "$LOOP" /mnt/sparse-mk
echo "empty:"
du -h "$IMG"
truncate -s 2048M /mnt/sparse-mk/root.disk
echo "after truncate:"
du -h /mnt/sparse-mk/root.disk
/usr/sbin/mke2fs -q -t ext4 -F -L ZanOS-Zubi /mnt/sparse-mk/root.disk
sync
echo "after mke2fs:"
ls -lhs /mnt/sparse-mk/root.disk
du -h /mnt/sparse-mk/root.disk
df -h /mnt/sparse-mk | tail -1
umount /mnt/sparse-mk
losetup -d "$LOOP"
rm -f "$IMG"
echo "MKE2FS SPARSE TEST DONE"
