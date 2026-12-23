#!/bin/bash
set -euo pipefail
IMG=/root/wi/sparse-test.img
LOOP=/dev/loop8
rm -f "$IMG"
truncate -s 512M "$IMG"
mkntfs -F -Q "$LOOP" 2>/dev/null || true
losetup "$LOOP" "$IMG"
mkntfs -F -Q "$LOOP"
mkdir -p /mnt/sparse-test
ntfs-3g "$LOOP" /mnt/sparse-test
echo "before:"
df -h /mnt/sparse-test | tail -1
du -h "$IMG"
truncate -s 400M /mnt/sparse-test/sparse.bin
sync
echo "after truncate 400M file on ntfs-3g:"
ls -lhs /mnt/sparse-test/sparse.bin
du -h /mnt/sparse-test/sparse.bin
df -h /mnt/sparse-test | tail -1
du -h "$IMG"
echo "write 1MB at start:"
dd if=/dev/zero of=/mnt/sparse-test/sparse.bin bs=1M count=1 conv=notrunc status=none
sync
du -h /mnt/sparse-test/sparse.bin
umount /mnt/sparse-test
losetup -d "$LOOP"
rm -f "$IMG"
echo "SPARSE TEST DONE"
