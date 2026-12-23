#!/bin/bash
mkdir -p /home/zanphar/ZanOS/work/iso/live
rm -f /home/zanphar/ZanOS/work/iso/live/filesystem.squashfs.tmp /home/zanphar/ZanOS/work/iso/live/filesystem.squashfs
mksquashfs /home/zanphar/ZanOS/work/rootfs /home/zanphar/ZanOS/work/iso/live/filesystem.squashfs.tmp -comp zstd -Xcompression-level 15 -b 1M -noappend -wildcards -e proc/* -e sys/* -e dev/* -e tmp/* -e run/* && mv -f /home/zanphar/ZanOS/work/iso/live/filesystem.squashfs.tmp /home/zanphar/ZanOS/work/iso/live/filesystem.squashfs && echo SQUASH_OK || echo SQUASH_FAIL
