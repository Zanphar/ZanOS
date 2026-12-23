#!/bin/bash
CHROOT=/home/zanphar/ZanOS/work/rootfs
mount --bind /dev "$CHROOT/dev" 2>/dev/null
mount -t devpts devpts "$CHROOT/dev/pts" 2>/dev/null
mount -t proc proc "$CHROOT/proc" 2>/dev/null
mount -t sysfs sysfs "$CHROOT/sys" 2>/dev/null
cp -Lf /etc/resolv.conf "$CHROOT/etc/resolv.conf" 2>/dev/null
echo "=== dpkg configure ==="
chroot "$CHROOT" /bin/bash -c "dpkg --configure -a" 2>&1 | tail -30
echo "=== done ==="
