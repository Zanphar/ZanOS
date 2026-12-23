#!/bin/bash
cd /home/zanphar/ZanOS
ISO_DIR=/home/zanphar/ZanOS/work/iso
CHROOT=/home/zanphar/ZanOS/work/rootfs
rm -f "$ISO_DIR/live/filesystem.squashfs"
mksquashfs "$CHROOT" "$ISO_DIR/live/filesystem.squashfs" -comp xz -b 1048576 -processors 2 -noappend 2>&1 | tail -20
echo "SQ_EXIT=${PIPESTATUS[0]}"
