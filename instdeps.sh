#!/bin/bash
mount --bind /dev /home/zanphar/ZanOS/work/rootfs/dev
mount -t proc proc /home/zanphar/ZanOS/work/rootfs/proc
mount -t sysfs sysfs /home/zanphar/ZanOS/work/rootfs/sys
chroot /home/zanphar/ZanOS/work/rootfs /bin/bash -c '
export DEBIAN_FRONTEND=noninteractive
apt-get -o Acquire::Retries=3 update
apt-get install -y --no-install-recommends debhelper dh-exec
echo DEPS_OK
'
