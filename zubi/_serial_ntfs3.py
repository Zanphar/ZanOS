#!/usr/bin/env python3
import socket
import sys
import time

SOCK = "/root/wi/ser.sock"
s = None
for _ in range(100):
    try:
        s = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
        s.settimeout(0.5)
        s.connect(SOCK)
        break
    except Exception:
        s = None
        time.sleep(0.1)
if s is None:
    print("NO SERIAL SOCKET", file=sys.stderr)
    sys.exit(1)

def drain(quiet=0.4):
    out = b""
    end = time.time() + quiet
    while time.time() < end:
        try:
            d = s.recv(65536)
            if not d:
                break
            out += d
            end = time.time() + quiet
        except socket.timeout:
            pass
    return out.decode(errors="replace")

def wait_for(token, timeout):
    buf = ""
    end = time.time() + timeout
    while time.time() < end:
        buf += drain(0.3)
        if token in buf:
            return buf
    return buf

def send(line):
    s.sendall((line + "\n").encode())

buf = wait_for("login:", 90)
if "login:" not in buf:
    print("NO LOGIN PROMPT")
    print(buf[-2000:])
    sys.exit(2)
send("tester")
wait_for("Password:", 10)
send("testpass123")
buf = wait_for("$", 15)
if "$" not in buf:
    buf += wait_for("#", 5)
print("LOGGED IN")

cmds = [
    "echo testpass123 | sudo -S mkdir -p /mnt/t 2>&1",
    "echo testpass123 | sudo -S mount -t ntfs3 /dev/vdc1 /mnt/t 2>&1; echo MOUNT_RC=$?",
    "mount | grep /mnt/t",
    "echo testpass123 | sudo -S truncate -s 2G /mnt/t/sparse.img 2>&1; echo TRUNC_RC=$?",
    "du -h /mnt/t/sparse.img; stat -c 'SIZE=%s BLOCKS=%b' /mnt/t/sparse.img",
    "echo testpass123 | sudo -S mke2fs -q -t ext4 -F /mnt/t/sparse.img 2>&1; echo MKE2FS_RC=$?",
    "du -h /mnt/t/sparse.img; stat -c 'SIZE=%s BLOCKS=%b' /mnt/t/sparse.img",
    "echo testpass123 | sudo -S dd if=/dev/zero of=/mnt/t/sparse.img bs=1M count=8 conv=notrunc 2>&1 | tail -2",
    "du -h /mnt/t/sparse.img; stat -c 'SIZE=%s BLOCKS=%b' /mnt/t/sparse.img",
    "echo testpass123 | sudo -S umount /mnt/t 2>&1; echo UMOUNT_RC=$?",
]
for i, cmd in enumerate(cmds):
    marker = "__END_%d__" % i
    send(cmd + "; echo " + marker)
    out = wait_for(marker, 40)
    print("=== CMD: %s ===" % cmd)
    print(out[-3000:])

send("echo testpass123 | sudo -S poweroff 2>&1")
time.sleep(8)
print("=== POWEROFF TAIL ===")
print(drain(1.0)[-1200:])
s.close()
