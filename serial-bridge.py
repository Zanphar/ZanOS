#!/usr/bin/env python3
"""Keep one connection to the QEMU serial socket.

Guest output goes to /tmp/serial.log.
Lines written to /tmp/serial.in are sent to the guest.
"""
import os
import select
import socket
import time

SOCK = "/tmp/serial.sock"
LOG = "/tmp/serial.log"
FIFO = "/tmp/serial.in"

if not os.path.exists(FIFO):
    os.mkfifo(FIFO)

s = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
s.connect(SOCK)
s.setblocking(False)

log = open(LOG, "ab", buffering=0)
fin = os.open(FIFO, os.O_RDONLY | os.O_NONBLOCK)

while True:
    try:
        r, _, _ = select.select([s, fin], [], [], 0.5)
    except InterruptedError:
        continue
    if s in r:
        try:
            data = s.recv(65536)
        except BlockingIOError:
            data = b""
        if data:
            log.write(data)
    if fin in r:
        try:
            data = os.read(fin, 4096)
        except BlockingIOError:
            data = b""
        if data:
            s.sendall(data)
