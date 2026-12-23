#!/bin/bash
cd /home/zanphar/ZanOS
# unmount chroot just in case
CHROOT=/home/zanphar/ZanOS/work/rootfs
for m in dev/pts dev proc sys; do umount -lf "$CHROOT/$m" 2>/dev/null || true; done
bash build.sh pack > /home/zanphar/pack-rebuild.log 2>&1
echo "PACK_EXIT=$?" >> /home/zanphar/pack-rebuild.log
