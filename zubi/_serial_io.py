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
print("=== BOOT TAIL ===")
print(buf[-3000:])
if "login:" not in buf:
    print("NO LOGIN PROMPT")
    sys.exit(2)
send("tester")
buf = wait_for("Password:", 10)
print("=== PASSWORD PROMPT ===")
print(buf[-500:])
send("testpass123")
buf = wait_for("$", 15)
if "$" not in buf:
    buf += wait_for("#", 5)
print("=== SHELL ===")
print(buf[-1500:])

cmds = [
    "id",
    "hostname",
    "cat /etc/hostname",
    "ls -la /host",
    "ls -la /host/ZanOS",
    "touch /host/ZanOS/zubi-test-file && ls -l /host/ZanOS/zubi-test-file && rm /host/ZanOS/zubi-test-file && echo HOST_RW_OK",
    "cat /etc/default/zanos-zubi",
    "mount | grep -E 'host|loop0'",
    "cat /proc/cmdline",
    "ls -l /etc/zanos-zubi-installed",
    "lsinitramfs /boot/initrd.img-6.12.122+deb13-amd64 | grep -E 'zz-zubi|zanos-zubi-mke2fs'",
    "echo testpass123 | sudo -S /etc/kernel/postinst.d/zz-zanos-zubi 2>&1; echo HOOK_RC=$?",
    "stat -c '%y' /boot/grub/grub.cfg",
    "cat /boot/grub/grub.cfg",
]
for i, cmd in enumerate(cmds):
    marker = "__END_%d__" % i
    send(cmd + "; echo " + marker)
    out = wait_for(marker, 20)
    print("=== CMD: %s ===" % cmd)
    print(out[-4000:])

send("echo testpass123 | sudo -S poweroff 2>&1")
time.sleep(8)
print("=== POWEROFF TAIL ===")
print(drain(1.0)[-1500:])
s.close()
