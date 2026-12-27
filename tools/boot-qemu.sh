#!/bin/bash
# Boot the ZanOS ISO in QEMU with hardware acceleration and a monitor socket.
# Usage: bash tools/boot-qemu.sh [iso] [memory-mb]
set -euo pipefail

HERE="$(cd "$(dirname "$0")/.." && pwd)"
ISO="${1:-$HERE/ZanOS-1.2-amd64-workstation-server.iso}"
MEM="${2:-4096}"
SOCK=/tmp/qmon.sock
PIDFILE=/tmp/qemu.pid

[ -f "$ISO" ] || { echo "no ISO at $ISO" >&2; exit 1; }

if [ -f "$PIDFILE" ] && kill -0 "$(cat "$PIDFILE")" 2>/dev/null; then
  echo "QEMU already running as $(cat "$PIDFILE"); stop it first" >&2
  exit 1
fi

rm -f "$SOCK" "$PIDFILE"

ACCEL=()
if [ -w /dev/kvm ]; then ACCEL=(-enable-kvm -cpu host); fi

qemu-system-x86_64 \
  -name ZanOS \
  -m "$MEM" -smp 2 \
  "${ACCEL[@]}" \
  -cdrom "$ISO" -boot d \
  -vga std -display none \
  -monitor "unix:$SOCK,server,nowait" \
  -vnc 127.0.0.1:1 \
  -daemonize -pidfile "$PIDFILE"

echo "QEMU started, pid $(cat "$PIDFILE"), VNC on 127.0.0.1:5901"
