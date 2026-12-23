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
    "systemctl status zanos-zubi-shutdown --no-pager 2>&1 | head -20",
    "systemctl show -p ActiveState,SubState,ExecStop,Conflicts,Before zanos-zubi-shutdown",
    "echo testpass123 | sudo -S systemctl stop zanos-zubi-shutdown 2>&1; echo STOP_RC=$?",
    "mount | grep ' / '",
    "echo testpass123 | sudo -S poweroff 2>&1",
]
for i, cmd in enumerate(cmds):
    marker = "__END_%d__" % i
    send(cmd + "; echo " + marker)
    out = wait_for(marker, 30)
    print("=== CMD: %s ===" % cmd)
    print(out[-3000:])
    if "poweroff" in cmd:
        break
time.sleep(8)
print("=== POWEROFF TAIL ===")
print(drain(1.0)[-1500:])
s.close()
