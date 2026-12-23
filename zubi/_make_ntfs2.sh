#!/bin/bash
set -euo pipefail
IMG=/root/wi/test-ntfs2.img
rm -f "$IMG"
truncate -s 4G "$IMG"
printf 'label: dos\n,,7\n' | sfdisk -q "$IMG"
L=$(losetup -f --show -P "$IMG")
sleep 1
ls -l ${L}*
mkntfs -F -Q -L TEST2 "${L}p1"
echo "MKNTFS_RC=$?"
losetup -d "$L"
ls -l "$IMG"
