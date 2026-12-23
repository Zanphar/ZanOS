#!/bin/bash
cd /home/zanphar/ZanOS
CHROOT=/home/zanphar/ZanOS/work/rootfs
ISO_DIR=/home/zanphar/ZanOS/work/iso
rm -f "$ISO_DIR/live/testusr.sqsh"
mksquashfs "$CHROOT/usr" "$ISO_DIR/live/testusr.sqsh" \
  -comp zstd -Xcompression-level 1 -b 1M -noappend \
  > /home/zanphar/sq5.log 2>&1
echo "SQ_EXIT=$?" >> /home/zanphar/sq5.log
