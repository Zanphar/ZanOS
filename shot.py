#!/usr/bin/env python3
"""Take a screenshot of the running QEMU guest through its monitor socket."""
import os
import socket
import sys
import time

from PIL import Image

sock_path = sys.argv[1] if len(sys.argv) > 1 else "/tmp/qmon.sock"
out_path = sys.argv[2] if len(sys.argv) > 2 else "/tmp/zanos-shot.png"
ppm_path = "/tmp/zanos-shot.ppm"

if os.path.exists(ppm_path):
    os.remove(ppm_path)

s = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
s.settimeout(20)
s.connect(sock_path)
time.sleep(0.3)
try:
    s.recv(65536)
except Exception:
    pass

s.sendall(("screendump %s\n" % ppm_path).encode())
time.sleep(0.6)
try:
    s.recv(65536)
except Exception:
    pass
s.close()

for _ in range(60):
    if os.path.exists(ppm_path) and os.path.getsize(ppm_path) > 1000:
        break
    time.sleep(0.25)

if not os.path.exists(ppm_path):
    print("no screenshot: QEMU did not write %s" % ppm_path, file=sys.stderr)
    sys.exit(1)

img = Image.open(ppm_path).convert("RGB")
img.save(out_path)
print("%s %dx%d" % (out_path, img.width, img.height))
