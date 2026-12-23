#!/bin/bash
# Boot the new ISO and run a macOS program, to prove the command line layer
# still works with the language runtimes left out.
set -u
cd /root/zanos-build || exit 1

kill "$(cat /tmp/qemu.pid 2>/dev/null)" 2>/dev/null
sleep 2
rm -f /tmp/serial.sock /tmp/serial.log /tmp/serial.in /tmp/qmon.sock

qemu-system-x86_64 -name ZanOS-DarwinCLI -m 4096 -smp 2 -enable-kvm -cpu host \
  -kernel work/iso/live/vmlinuz -initrd work/iso/live/initrd.img \
  -append "boot=live components quiet splash console=ttyS0,115200" \
  -cdrom ZanOS-1.1-amd64-workstation-server.iso \
  -device qemu-xhci -device usb-tablet \
  -vga std -display none \
  -serial unix:/tmp/serial.sock,server,nowait \
  -monitor unix:/tmp/qmon.sock,server,nowait \
  -daemonize -pidfile /tmp/qemu.pid || exit 1

sleep 2
nohup python3 serial-bridge.py >/tmp/bridge.out 2>&1 &
sleep 120
printf 'zanos\n' > /tmp/serial.in
sleep 4
printf 'zanos\n' > /tmp/serial.in
sleep 8
printf 'echo --- spaces; ls /usr/libexec/darling/Library | head -8; ls /usr/libexec/darling/Library/Perl 2>&1 | head -2; echo --- run; DPREFIX=/run/zanos/darling darling shell /usr/bin/sw_vers; echo END\n' > /tmp/serial.in
sleep 70
tail -c 1600 /tmp/serial.log | tr -d '\r'
