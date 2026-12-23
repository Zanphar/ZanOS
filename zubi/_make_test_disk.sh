#!/bin/bash
set -euo pipefail
IMG=/root/wi/test-ntfs.img
MNT=/mnt/zubi-ntfs
rm -f "$IMG"
truncate -s 32G "$IMG"
printf 'label: dos\n,,7\n' | sfdisk -q "$IMG"
LOOP=$(losetup -f --show -P "$IMG")
echo "LOOP=$LOOP"
sleep 1
ls -l ${LOOP}* || true
PART="${LOOP}p1"
if [ ! -b "$PART" ]; then
    partx -a "$LOOP" || true
    sleep 1
    ls -l ${LOOP}* || true
fi
if [ ! -b "$PART" ]; then
    udevadm settle 2>/dev/null || true
    sleep 2
fi
if [ ! -b "$PART" ]; then
    echo "NO PARTITION NODE"; exit 1
fi
mkntfs -F -Q -L ZANOS "$PART"
mkdir -p "$MNT"
ntfs-3g "$PART" "$MNT"
echo "NTFS mounted:"
df -h "$MNT"
mkdir -p "$MNT/ZanOS/install" "$MNT/ZanOS/disks" "$MNT/ZanOS/winboot"
echo "Copying squashfs to NTFS test disk..."
cp /root/wi/test-filesystem.squashfs "$MNT/ZanOS/install/filesystem.squashfs"
cp /root/wi/rootfs/boot/vmlinuz-6.12.122+deb13-amd64 "$MNT/ZanOS/install/vmlinuz"
cp /root/wi/rootfs/boot/initrd.img-6.12.122+deb13-amd64 "$MNT/ZanOS/install/initrd.img"
cat > "$MNT/ZanOS/winboot/install.cfg" <<'EOF'
set timeout=1
set default=0
set menu_color_normal=white/black
set menu_color_highlight=black/light-gray
menuentry "ZanOS - first start (install inside Windows)" {
    insmod part_gpt
    insmod part_msdos
    insmod ntfs
    insmod search
    search --no-floppy --file --set=root /ZanOS/install/vmlinuz
    linux /ZanOS/install/vmlinuz root=/dev/loop0 rootfstype=ext4 rw fastboot zanos.zubi=/ZanOS/disks/root.disk console=tty0 console=ttyS0,115200n8
    initrd /ZanOS/install/initrd.img
}
EOF
cat > "$MNT/ZanOS/zubi.conf" <<'EOF'
# Test config
username=tester
fullname=Test User
hostname=zanos-test
password=testpass123
size_mb=20480
EOF
sync
echo "Contents:"
find "$MNT/ZanOS" -maxdepth 2 -type f -printf '%p %s\n'
umount "$MNT"
losetup -d "$LOOP"
echo "TEST DISK READY"
