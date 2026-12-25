#!/bin/bash
set -euo pipefail
IMG=/root/wi/rootdisk.img
MNT=/mnt/newroot
rm -rf "$MNT"; mkdir -p "$MNT"
rm -f "$IMG"
truncate -s 20G "$IMG"
mke2fs -q -t ext4 -F -L ZanOS-Zubi "$IMG"
mount -o loop "$IMG" "$MNT"
echo "=== rsync rootfs"
rsync -aHAX --numeric-ids --exclude=/lost+found --exclude=/home/zanos/* /root/wi/rootfs/ "$MNT/"
echo "=== account setup"
chroot "$MNT" /usr/sbin/userdel -r zanos >/dev/null 2>&1 || true
chroot "$MNT" /usr/sbin/userdel zanos >/dev/null 2>&1 || true
chroot "$MNT" /usr/sbin/useradd -m -s /bin/bash -G sudo,audio,video,plugdev,netdev,cdrom tester
printf 'tester:testpass123\n' | chroot "$MNT" /usr/sbin/chpasswd
chroot "$MNT" /usr/sbin/usermod -aG adm,systemd-journal tester >/dev/null 2>&1 || true
printf 'zanos-test\n' > "$MNT/etc/hostname"
cat > "$MNT/etc/hosts" <<'EOF'
127.0.0.1	localhost
127.0.1.1	zanos-test.local zanos-test
::1	localhost ip6-localhost ip6-loopback
EOF
cat > "$MNT/etc/fstab" <<'EOF'
# ZanOS Zubi: the root file system is in /ZanOS/disks/root.disk on the
# Windows disk. The start image mounts it and moves the Windows disk to /host.
tmpfs	/tmp	tmpfs	defaults,noatime	0	0
EOF
cat > "$MNT/etc/default/zanos-zubi" <<'EOF'
# Written by the ZanOS Zubi first start. Used by zanos-zubi-update-grub.
ZANOS_ZUBI_PATH=/ZanOS/disks/root.disk
ZANOS_WUBI_UUID=2FE58DEF414C49E8
EOF
printf '/ZanOS/disks/root.disk\n' > "$MNT/etc/zanos-zubi-installed"
mkdir -p "$MNT/boot/grub"
cat > "$MNT/boot/grub/grub.cfg" <<'EOF'
# Written by zanos-zubi-update-grub. Do not edit.
insmod part_gpt
insmod part_msdos
insmod ntfs
insmod ext2
set default=0
set timeout=5
set root=(loop0)

menuentry 'ZanOS 1.2 (Northern Lights)' --class zanos {
    set root=(loop0)
    linux /boot/vmlinuz-6.12.122+deb13-amd64 root=/dev/loop0 rootfstype=ext4 rw fastboot zanos.zubi=/ZanOS/disks/root.disk zanos.zubihost=UUID=2FE58DEF414C49E8 quiet splash console=tty0 console=ttyS0,115200n8 $vt_handoff
    initrd /boot/initrd.img-6.12.122+deb13-amd64
}
EOF
# Test shutdown service with logging.
cat > "$MNT/usr/local/sbin/zanos-zubi-shutdown" <<'EOF'
#!/bin/sh
echo "zanos-zubi-shutdown: start" > /dev/kmsg
sync
if mount -o remount,ro / 2>/tmp/remount.err; then
    echo "zanos-zubi-shutdown: root ro ok" > /dev/kmsg
else
    echo "zanos-zubi-shutdown: remount failed: $(cat /tmp/remount.err)" > /dev/kmsg
fi
EOF
chmod 755 "$MNT/usr/local/sbin/zanos-zubi-shutdown"
cat > "$MNT/etc/systemd/system/zanos-zubi-shutdown.service" <<'EOF'
[Unit]
Description=Prepare ZanOS Zubi for shutdown
DefaultDependencies=no
Before=shutdown.target
Conflicts=shutdown.target
After=local-fs.target

[Service]
Type=oneshot
RemainAfterExit=yes
ExecStart=/bin/true
ExecStop=/usr/local/sbin/zanos-zubi-shutdown

[Install]
WantedBy=multi-user.target
EOF
mkdir -p "$MNT/etc/systemd/system/multi-user.target.wants"
ln -sf /etc/systemd/system/zanos-zubi-shutdown.service "$MNT/etc/systemd/system/multi-user.target.wants/zanos-zubi-shutdown.service"
sync
umount "$MNT"
echo "=== rootdisk ready"
ls -lh "$IMG"
du -h "$IMG"
