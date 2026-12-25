#!/bin/bash
# Boot the ZanOS ISO the way a machine does (from its own boot loader), take
# one picture per second during the start, and copy the frames to the project
# so the boot screen can be checked.
set -u
cd /root/zanos-build || exit 1

kill "$(cat /tmp/qemu.pid 2>/dev/null)" 2>/dev/null
sleep 2
rm -f /tmp/serial.sock /tmp/serial.log /tmp/serial.in /tmp/qmon.sock
rm -f /tmp/frame-*.png

qemu-system-x86_64 -name ZanOS-BootSplash -m 4096 -smp 2 -enable-kvm -cpu host \
  -cdrom ZanOS-1.2-amd64-workstation-server.iso -boot d \
  -device qemu-xhci -device usb-tablet \
  -vga std -display none \
  -serial unix:/tmp/serial.sock,server,nowait \
  -monitor unix:/tmp/qmon.sock,server,nowait \
  -daemonize -pidfile /tmp/qemu.pid || exit 1

nohup python3 serial-bridge.py >/tmp/bridge.out 2>&1 &

# The boot menu waits for a key, so choose the default entry. Send the key
# a few times: the first one can arrive before the menu is ready.
for i in 1 2 3 4; do
  sleep 2
  python3 qmon.py "sendkey ret" >/dev/null 2>&1
done

# One picture every 2 s from the boot menu to the login window. A machine
# reads the big ISO slowly, so the start screen is up for a long time.
start=$(date +%s)
for i in $(seq 1 70); do
  while [ "$(date +%s)" -lt $((start + i * 2)) ]; do sleep 0.2; done
  python3 shot.py /tmp/qmon.sock "/tmp/frame-$((i * 2)).png" >/dev/null 2>&1
done

# Later frame: the boot should end at the login window.
sleep 20
python3 shot.py /tmp/qmon.sock /tmp/frame-late.png >/dev/null 2>&1

echo frames done
