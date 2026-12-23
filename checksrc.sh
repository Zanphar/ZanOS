#!/bin/bash
mount --bind /dev /home/zanphar/ZanOS/work/rootfs/dev
mount -t proc proc /home/zanphar/ZanOS/work/rootfs/proc
mount -t sysfs sysfs /home/zanphar/ZanOS/work/rootfs/sys
chroot /home/zanphar/ZanOS/work/rootfs /bin/bash -c "apt-cache policy linux-source 2>/dev/null | head -5; echo ===; apt-cache search linux-source 2>/dev/null | head"
