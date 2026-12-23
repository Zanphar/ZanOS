#!/bin/bash
mount --bind /dev /home/zanphar/ZanOS/work/rootfs/dev
mount -t proc proc /home/zanphar/ZanOS/work/rootfs/proc
mount -t sysfs sysfs /home/zanphar/ZanOS/work/rootfs/sys
chroot /home/zanphar/ZanOS/work/rootfs /bin/bash -c '
export DEBIAN_FRONTEND=noninteractive
apt-get remove --purge -y build-essential debhelper bison flex bc cpio kmod 2>&1 | tail -5
apt-get autoremove --purge -y 2>&1 | tail -5
apt-get clean
echo CLEANED
'
