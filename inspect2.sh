#!/bin/bash
# Inspect the unpacked root file system with absolute paths only.
set -u
R="$(cd "$(dirname "$0")" && pwd)/work/rootfs"

echo "--- real users (uid 1000+) ---"
awk -F: '$3>=1000 && $3<65534 {print $1" "$3" "$6" "$7}' "$R/etc/passwd"
echo "--- home dirs ---"
ls -a "$R/home"
echo "--- lightdm files ---"
ls "$R/etc/lightdm"
echo "--- autologin lines ---"
grep -ri autologin "$R/etc/lightdm" 2>/dev/null || echo "none"
echo "--- live-config ---"
ls "$R/etc/live" 2>/dev/null
ls "$R/etc/live/config.conf.d" 2>/dev/null || echo "no config.conf.d"
echo "--- live-config units ---"
ls "$R/lib/systemd/system" 2>/dev/null | grep -i live || echo "no live units"
echo "--- skel ---"
find "$R/etc/skel" -maxdepth 4 | head -20
echo "--- greeter theme present? ---"
ls -d "$R/usr/share/themes/WhiteSur-Dark-blue" 2>/dev/null || echo "theme missing"
echo "--- panel binary ---"
ls -l "$R/usr/bin/xfce4-panel" "$R/usr/bin/plank" 2>/dev/null
