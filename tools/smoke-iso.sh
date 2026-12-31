#!/bin/bash
# Quick smoke test for a ZanOS ISO, with no full live boot.
#
# 1. Pulls the start images (/live/initrd.img*) from the ISO and checks that
#    each one holds the AMD and the Intel CPU microcode files.
# 2. Starts the live kernel and live start image from the ISO in QEMU twice:
#    once with an AMD CPU model (EPYC) and once with an Intel CPU model
#    (Skylake-Client). It stops in the early start shell and checks that the
#    kernel started and sees the expected CPU vendor. This shows that the
#    kernel and start image start on AMD and Intel CPU models.
#
# Usage: bash tools/smoke-iso.sh [iso]
# Needs: bash, xorriso, lsinitramfs, qemu-system-x86_64 and python3.
# Run it as root in WSL or Linux.
set -u

HERE="$(cd "$(dirname "$0")/.." && pwd)"
ISO="${1:-$HERE/dist/ZanOS-1.3-amd64-workstation-server.iso}"
WORK="$(mktemp -d /tmp/zanos-smoke.XXXXXX)"
FAIL=0
trap 'rm -rf "$WORK"' EXIT

for tool in xorriso lsinitramfs qemu-system-x86_64 python3; do
  if ! command -v "$tool" >/dev/null 2>&1; then
    echo "missing tool: $tool" >&2
    exit 2
  fi
done
if [ ! -f "$ISO" ]; then
  echo "no ISO at $ISO" >&2
  exit 2
fi

pass() { echo "PASS  $*"; }
fail() { echo "FAIL  $*"; FAIL=1; }

echo "ISO: $ISO"

# --- 1. Microcode files in the start images -------------------------------
xorriso -indev "$ISO" -find /live 2>/dev/null |
  sed -n "s/^'\(.*initrd\.img.*\)'\$/\1/p" > "$WORK/initrds.txt"
if [ ! -s "$WORK/initrds.txt" ]; then
  echo "FAIL  no /live/initrd.img* files found in the ISO"
  exit 1
fi

while IFS= read -r img; do
  name="$(basename "$img")"
  xorriso -indev "$ISO" -osirrox on -extract "$img" "$WORK/$name" 2>/dev/null
  if [ ! -s "$WORK/$name" ]; then
    fail "$name: could not extract from the ISO"
    continue
  fi
  list="$(lsinitramfs "$WORK/$name" 2>/dev/null)"
  missing=""
  for want in kernel/x86/microcode/AuthenticAMD.bin \
              kernel/x86/microcode/GenuineIntel.bin; do
    case "$list" in
      *"$want"*) ;;
      *) missing="$missing $want" ;;
    esac
  done
  if [ -n "$missing" ]; then
    fail "$name: missing:$missing"
  else
    pass "$name: has AuthenticAMD.bin and GenuineIntel.bin"
  fi
done < "$WORK/initrds.txt"

# --- 2. QEMU boot with an AMD CPU and an Intel CPU ------------------------
# The live desktop menu entry starts /live/vmlinuz-<ver> with
# /live/initrd.img-<ver>.
kname="$(xorriso -indev "$ISO" -find /live 2>/dev/null |
  sed -n "s/^'\(.*\/vmlinuz-[^']*\)'\$/\1/p" | head -n 1)"
iname=""
if [ -n "$kname" ]; then
  iname="${kname%\/vmlinuz-*}/initrd.img-${kname##*\/vmlinuz-}"
fi
if [ -z "$kname" ] || ! grep -qx "$iname" "$WORK/initrds.txt"; then
  kname=/live/vmlinuz
  iname=/live/initrd.img
fi
if [ ! -s "$WORK/$(basename "$iname")" ]; then
  xorriso -indev "$ISO" -osirrox on -extract "$iname" "$WORK/$(basename "$iname")" 2>/dev/null
fi
xorriso -indev "$ISO" -osirrox on -extract "$kname" "$WORK/vmlinuz" 2>/dev/null
if [ ! -s "$WORK/vmlinuz" ] || [ ! -s "$WORK/$(basename "$iname")" ]; then
  echo "FAIL  could not extract $kname or $iname from the ISO"
  exit 1
fi
echo "Boot kernel: $kname, start image: $iname"

# boot_check <label> <cpu-model> <expected-vendor>
boot_check() {
  label="$1"; cpu="$2"; vendor="$3"
  log="$WORK/boot-$label.log"
  python3 - "$cpu" "$WORK/vmlinuz" "$WORK/$(basename "$iname")" > "$log" 2>&1 <<'PY'
import os
import select
import subprocess
import sys
import time

cpu, kernel, initrd = sys.argv[1:4]
cmd = [
    "qemu-system-x86_64", "-accel", "tcg", "-cpu", cpu,
    "-m", "1024", "-smp", "1", "-display", "none", "-no-reboot",
    "-kernel", kernel, "-initrd", initrd,
    "-append", "console=ttyS0,115200 rdinit=/init break=top",
    "-serial", "stdio",
]
proc = subprocess.Popen(cmd, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                        stderr=subprocess.STDOUT, bufsize=0)
out = b""
deadline = time.time() + 150
sent = False
marker = b"(initramfs)"
while time.time() < deadline and proc.poll() is None:
    ready, _, _ = select.select([proc.stdout], [], [], 0.5)
    if not ready:
        continue
    data = os.read(proc.stdout.fileno(), 65536)
    if not data:
        break
    out += data
    if not sent and marker in out:
        time.sleep(1)
        cmds = (b"\nmount -t proc proc /proc\n"
                b"echo @@VENDOR $(grep -m1 vendor_id /proc/cpuinfo)\n"
                b"echo @@MODEL $(grep -m1 'model name' /proc/cpuinfo)\n"
                b"echo @@END\n"
                b"poweroff -f\n")
        proc.stdin.write(cmds)
        proc.stdin.flush()
        sent = True
    if sent and b"@@END" in out:
        time.sleep(1)
        break
try:
    proc.kill()
except Exception:
    pass
sys.stdout.write(out.decode("utf-8", "replace").replace("\r", ""))
PY
  vendor_line="$(grep -m1 '^@@VENDOR' "$log" || true)"
  model_line="$(grep -m1 '^@@MODEL' "$log" || true)"
  if ! grep -q 'Linux version' "$log"; then
    fail "$label ($cpu): kernel did not start"
    return
  fi
  if [ -z "$vendor_line" ]; then
    fail "$label ($cpu): start image did not reach the break shell"
    return
  fi
  case "$vendor_line" in
    *"$vendor"*) pass "$label ($cpu): kernel started, start image shell opened, vendor $vendor" ;;
    *) fail "$label ($cpu): expected vendor $vendor, got: $vendor_line" ;;
  esac
  echo "      ${model_line#@@MODEL }"
}

boot_check amd EPYC AuthenticAMD
boot_check intel Skylake-Client GenuineIntel

if [ "$FAIL" -ne 0 ]; then
  echo "SMOKE TEST FAILED"
  exit 1
fi
echo "SMOKE TEST PASSED"
exit 0
