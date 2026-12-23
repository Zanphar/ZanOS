#!/usr/bin/env python3
"""Send commands to the running QEMU monitor socket.

Usage: python3 qmon.py "sendkey ret" "info status"
"""
import socket
import sys
import time

sock_path = "/tmp/qmon.sock"
s = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
s.settimeout(5)
s.connect(sock_path)
time.sleep(0.2)
try:
    s.recv(65536)
except Exception:
    pass

for cmd in sys.argv[1:]:
    s.sendall((cmd + "\n").encode())
    time.sleep(0.35)
    try:
        out = s.recv(65536).decode(errors="replace").strip()
        if out:
            print(out)
    except Exception:
        pass

s.close()
