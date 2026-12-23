#!/bin/bash
# Inspect the unpacked ZanOS root file system.
set -u
R="$(cd "$(dirname "$0")" && pwd)/work/rootfs"

echo "--- users ---"
grep -E ':(1000|1001):' "$R/etc/passwd" || true
echo "--- home ---"
ls -a "$R/home"
echo "--- overlay files present? ---"
for f in /etc/lightdm/lightdm.conf.d/50-zanos.conf \
         /etc/lightdm/lightdm-gtk-greeter.conf.d/50-zanos.conf \
         /usr/local/bin/zanos-server \
         /usr/share/applications/zanos-server.desktop \
         /usr/share/zanos/welcome.html \
         /etc/skel/.config/xfce4/xfconf/xfce-perchannel-xml/xfce4-panel.xml \
         /etc/skel/.config/plank/dock1/settings; do
  if [ -e "$R$f" ]; then echo "ok      $f"; else echo "MISSING $f"; fi
done
echo "--- icon themes ---"
ls "$R/usr/share/icons" | head -20
echo "--- gtk themes ---"
ls "$R/usr/share/themes" | head -20
echo "--- lightdm conf dirs ---"
ls -a "$R/etc/lightdm" 2>/dev/null
echo "--- autologin ---"
grep -rl autologin "$R/etc/lightdm" 2>/dev/null || echo "no autologin file"
echo "--- live boot config ---"
ls "$R/etc/live" 2>/dev/null || true
