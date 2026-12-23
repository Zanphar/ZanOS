#!/bin/bash
mount --bind /dev /home/zanphar/ZanOS/work/rootfs/dev
mount -t proc proc /home/zanphar/ZanOS/work/rootfs/proc
mount -t sysfs sysfs /home/zanphar/ZanOS/work/rootfs/sys
chroot /home/zanphar/ZanOS/work/rootfs /bin/bash -c '
set -e
cd /usr/src
if [ ! -d linux-source-6.12 ]; then
  mkdir -p linux-source-6.12
  tar -xf linux-source-6.12.tar.xz -C linux-source-6.12 --strip-components=1
fi
cd linux-source-6.12
cp /boot/config-6.12.122+deb13-amd64 .config
scripts/config --enable CONFIG_ANDROID_BINDER_IPC
scripts/config --enable CONFIG_ANDROID_BINDERFS
make olddefconfig >/dev/null 2>&1
grep -E "CONFIG_ANDROID_BINDER" .config
echo "PREP_OK"
'
