#!/bin/bash
CHROOT=/home/zanphar/ZanOS/work/rootfs
mount --bind /dev "$CHROOT/dev"
mount -t proc proc "$CHROOT/proc"
mount -t sysfs sysfs "$CHROOT/sys"
cp -Lf /etc/resolv.conf "$CHROOT/etc/resolv.conf"
chroot "$CHROOT" /bin/bash -c "dpkg --configure -a" 2>&1 | tail -40
