#!/bin/bash
cd /home/zanphar/ZanOS
CHROOT=/home/zanphar/ZanOS/work/rootfs
ISO_DIR=/home/zanphar/ZanOS/work/iso
mkdir -p "$ISO_DIR/live"
rm -f "$ISO_DIR/live/filesystem.squashfs.tmp" "$ISO_DIR/live/filesystem.squashfs"
mksquashfs "$CHROOT" "$ISO_DIR/live/filesystem.squashfs.tmp" \
  -comp zstd -Xcompression-level 1 -b 1M -processors 8 -noappend -wildcards \
  -e 'proc/*' -e 'sys/*' -e 'dev/*' -e 'tmp/*' -e 'run/*' \
  > /home/zanphar/sq6.log 2>&1
echo "SQ_EXIT=$?" >> /home/zanphar/sq6.log
if [ -f "$ISO_DIR/live/filesystem.squashfs.tmp" ]; then
  mv -f "$ISO_DIR/live/filesystem.squashfs.tmp" "$ISO_DIR/live/filesystem.squashfs"
  echo "moved" >> /home/zanphar/sq6.log
fi
