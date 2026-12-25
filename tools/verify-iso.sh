#!/bin/bash
# Compare the checksum of the built ISO with the one written in dist.
set -u
BUILT=/root/zanos-build/ZanOS-1.2-amd64-workstation-server.iso
DIST=/mnt/c/Users/Bored/Desktop/Projects/ZanOS/dist/ZanOS-1.2-amd64-workstation-server.iso
SUM=/mnt/c/Users/Bored/Desktop/Projects/ZanOS/dist/ZanOS-1.2-amd64-workstation-server.iso.sha256

echo "built size: $(stat -c %s "$BUILT")"
echo "dist  size: $(stat -c %s "$DIST")"
built=$(sha256sum "$BUILT" | awk '{print $1}')
want=$(awk '{print $1}' "$SUM")
echo "built hash: $built"
echo "dist  hash: $want"
if [ "$built" = "$want" ]; then echo "MATCH"; else echo "MISMATCH"; fi
