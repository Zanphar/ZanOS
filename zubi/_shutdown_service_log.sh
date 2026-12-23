#!/bin/bash
set -euo pipefail
IMG=/root/wi/test-ntfs.img
MNT=/mnt/zubi-ntfs
RMNT=/mnt/zubi-root
rm -rf "$RMNT"; mkdir -p "$MNT" "$RMNT"
LOOP=$(losetup -f --show -P "$IMG"); sleep 1
PART="${LOOP}p1"
ntfs-3g "$PART" "$MNT"
RLOOP=$(losetup -f --show "$MNT/ZanOS/disks/root.disk")
mount -t ext4 "$RLOOP" "$RMNT"
cat > "$RMNT/usr/local/sbin/zanos-zubi-shutdown" <<'EOF'
#!/bin/sh
echo "zanos-zubi-shutdown: start" > /dev/kmsg
sync
if mount -o remount,ro / 2>/tmp/remount.err; then
    echo "zanos-zubi-shutdown: root ro ok" > /dev/kmsg
else
    echo "zanos-zubi-shutdown: remount failed: $(cat /tmp/remount.err)" > /dev/kmsg
fi
EOF
chmod 755 "$RMNT/usr/local/sbin/zanos-zubi-shutdown"
sed -i 's/quiet splash/quiet splash console=tty0 console=ttyS0,115200n8/' "$RMNT/boot/grub/grub.cfg"
sync
umount "$RMNT"; losetup -d "$RLOOP"; umount "$MNT"; losetup -d "$LOOP"
rm -f /root/wi/serial-shut.log /root/wi/qemu-efi.pid /tmp/qmon.sock
cp /usr/share/OVMF/OVMF_VARS_4M.fd /root/wi/OVMF_VARS_test.fd
qemu-system-x86_64 -name ZanOS-EFI-shut3 -machine q35 -accel kvm -cpu host -m 4096 -smp 2 \
  -drive if=pflash,format=raw,readonly=on,file=/usr/share/OVMF/OVMF_CODE_4M.fd \
  -drive if=pflash,format=raw,file=/root/wi/OVMF_VARS_test.fd \
  -drive file=/root/wi/test-efi.img,format=raw,if=virtio \
  -drive file=/root/wi/test-ntfs.img,format=raw,if=virtio \
  -net none -display none -vga std -serial file:/root/wi/serial-shut.log \
  -monitor unix:/tmp/qmon.sock,server,nowait -daemonize -pidfile /root/wi/qemu-efi.pid
sleep 25
printf 'system_powerdown\n' | nc -U /tmp/qmon.sock >/dev/null 2>&1 || true
for i in $(seq 1 30); do
  if ! kill -0 "$(cat /root/wi/qemu-efi.pid 2>/dev/null)" 2>/dev/null; then break; fi
  sleep 1
done
echo "=== shutdown log"
tr '\r' '\n' < /root/wi/serial-shut.log | grep -a -n -E "zanos-zubi|systemd-shutdown|Unmounting host|I/O error|EXT4-fs error|Remounting|sd-remount|sd-umount|Powering off|reboot:" | tail -50
