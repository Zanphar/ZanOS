#!/usr/bin/env python3
"""Talk to the guest serial console over a unix socket.

Usage:
  python3 serial.py read            print new output and exit
  python3 serial.py send "command"  send a line, then print output for 3 s
"""
import os
import socket
import sys
import time

SOCK = "/tmp/serial.sock"
LOG = "/tmp/serial.log"


def connect():
    s = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
    s.settimeout(2)
    s.connect(SOCK)
    return s


def drain(s, seconds=1.0):
    end = time.time() + seconds
    out = b""
    while time.time() < end:
        try:
            chunk = s.recv(65536)
            if not chunk:
                break
            out += chunk
        except socket.timeout:
            pass
    return out.decode(errors="replace")


def main():
    mode = sys.argv[1] if len(sys.argv) > 1 else "read"
    if mode == "read":
        if os.path.exists(LOG):
            with open(LOG, "rb") as f:
                data = f.read()
            sys.stdout.write(data[-20000:].decode(errors="replace"))
        return
    if mode == "send":
        text = sys.argv[2] if len(sys.argv) > 2 else ""
        s = connect()
        s.sendall((text + "\n").encode())
        time.sleep(0.4)
        sys.stdout.write(drain(s, 3.0))
        s.close()
        return


if __name__ == "__main__":
    main()
