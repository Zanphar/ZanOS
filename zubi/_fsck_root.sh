#!/bin/bash
set -euo pipefail
IMG=/root/wi/test-ntfs.img
MNT=/mnt/zubi-ntfs
rm -rf "$MNT"; mkdir -p "$MNT"
LOOP=$(losetup -f --show -P "$IMG"); sleep 1
PART="${LOOP}p1"
ntfs-3g "$PART" "$MNT"
echo "=== e2fsck"
e2fsck -f -y "$MNT/ZanOS/disks/root.disk" || true
echo "=== done"
umount "$MNT"; losetup -d "$LOOP"
