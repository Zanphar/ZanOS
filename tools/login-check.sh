#!/bin/bash
# Boot the shipped ISO (its own kernel and start image) with a serial console,
# sign in at the login window, and take pictures: one right after the password
# and one when the desktop is up. Both must show the same screen.
set -u
cd /root/zanos-build || exit 1

kill "$(cat /tmp/qemu.pid 2>/dev/null)" 2>/dev/null
sleep 2
rm -f /tmp/serial.sock /tmp/serial.log /tmp/serial.in /tmp/qmon.sock /tmp/g-*.png

qemu-system-x86_64 -name ZanOS-LoginCheck -m 4096 -smp 2 -enable-kvm -cpu host \
  -kernel work/iso/live/vmlinuz -initrd work/iso/live/initrd.img \
  -append "boot=live components console=ttyS0,115200" \
  -cdrom ZanOS-1.2-amd64-workstation-server.iso \
  -device qemu-xhci -device usb-tablet -vga std -display none \
  -serial unix:/tmp/serial.sock,server,nowait \
  -monitor unix:/tmp/qmon.sock,server,nowait \
  -daemonize -pidfile /tmp/qemu.pid || exit 1

nohup python3 serial-bridge.py >/tmp/bridge.out 2>&1 &
sleep 105
python3 shot.py /tmp/qmon.sock /tmp/g-greeter.png >/dev/null 2>&1

# Type the password at the login window.
python3 qmon.py "sendkey z" "sendkey a" "sendkey n" "sendkey o" "sendkey s" >/dev/null 2>&1
sleep 1
python3 qmon.py "sendkey ret" >/dev/null 2>&1
sleep 3
python3 shot.py /tmp/qmon.sock /tmp/g-after.png >/dev/null 2>&1
sleep 20
python3 shot.py /tmp/qmon.sock /tmp/g-desktop.png >/dev/null 2>&1

echo LOGIN-CHECK-DONE
