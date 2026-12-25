#!/bin/bash
# Boot the ISO that sits in dist and take a screenshot, to see that it stops at
# the login window and starts the desktop on the same screen.
set -u
cd /root/zanos-build || exit 1
ISO=/mnt/c/Users/Bored/Desktop/Projects/ZanOS/dist/ZanOS-1.2-amd64-workstation-server.iso

kill "$(cat /tmp/qemu.pid 2>/dev/null)" 2>/dev/null
sleep 2
rm -f /tmp/serial.sock /tmp/serial.log /tmp/serial.in /tmp/qmon.sock

qemu-system-x86_64 -name ZanOS-DistCheck -m 4096 -smp 2 -enable-kvm -cpu host \
  -cdrom "$ISO" \
  -device qemu-xhci -device usb-tablet \
  -vga std -display none \
  -serial unix:/tmp/serial.sock,server,nowait \
  -monitor unix:/tmp/qmon.sock,server,nowait \
  -daemonize -pidfile /tmp/qemu.pid || exit 1

sleep 2
nohup python3 serial-bridge.py >/tmp/bridge.out 2>&1 &
# The ISO shows a boot menu; press Enter to take the first entry.
sleep 25
python3 qmon.py "sendkey ret" >/dev/null
sleep 25
python3 qmon.py "sendkey ret" >/dev/null
sleep 190

python3 qmon.py "sendkey ctrl-alt-f7" >/dev/null
sleep 4
python3 shot.py /tmp/qmon.sock tools/dist-iso.png >/dev/null
cp -f tools/dist-iso.png /mnt/c/Users/Bored/Desktop/Projects/ZanOS/tools/dist-iso.png

echo "=== serial tail"
tail -c 900 /tmp/serial.log | tr -d '\r'
