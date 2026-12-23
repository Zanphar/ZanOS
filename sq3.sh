#!/bin/bash
ISO_DIR=/home/zanphar/ZanOS/work/iso
CHROOT=/home/zanphar/ZanOS/work/rootfs
mkdir -p "$ISO_DIR/live"
rm -f "$ISO_DIR/live/filesystem.squashfs"
mksquashfs "$CHROOT" "$ISO_DIR/live/filesystem.squashfs" -comp xz -b 1048576 -processors 2 -noappend -e "$CHROOT/run" "$CHROOT/tmp" "$CHROOT/dev" "$CHROOT/proc" "$CHROOT/sys" "$CHROOT/mnt" "$CHROOT/media" > /home/zanphar/sq3.log 2>&1
echo "SQ_EXIT=$?" >> /home/zanphar/sq3.log
