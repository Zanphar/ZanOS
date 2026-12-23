#!/bin/bash
# Add packages under their new names, then check the important programs.
# Run inside the build host: bash postinstall.sh
set -u

cd "$(dirname "$0")" || exit 1
R=work/rootfs
[ -d "$R" ] || { echo "no rootfs at $R"; exit 1; }

mountpoint -q "$R/dev"  || mount --bind /dev "$R/dev"
mountpoint -q "$R/proc" || mount -t proc proc "$R/proc"
mountpoint -q "$R/sys"  || mount -t sysfs sysfs "$R/sys"
cp -Lf /etc/resolv.conf "$R/etc/resolv.conf"

chroot "$R" /bin/bash -c '
export DEBIAN_FRONTEND=noninteractive
apt-get update -qq
apt-get install -y --no-install-recommends polkitd pkexec || echo "POLKIT FAILED"
apt-get install -y --no-install-recommends sassc || echo "NO_SASSC"
'

umount -lf "$R/dev" 2>/dev/null
umount -lf "$R/proc" 2>/dev/null
umount -lf "$R/sys" 2>/dev/null

echo "--- programs ---"
for p in /usr/bin/firefox-esr /usr/bin/thunderbird /usr/bin/vlc /usr/bin/libreoffice \
         /usr/bin/plank /usr/sbin/lightdm /usr/sbin/apache2 /usr/sbin/mariadbd \
         /usr/sbin/pure-ftpd /usr/sbin/sendmail /usr/sbin/named /usr/bin/calamares \
         /usr/bin/pkexec /usr/bin/xfce4-panel /usr/bin/thunar /usr/bin/catfish; do
  if [ -e "$R$p" ]; then echo "ok      $p"; else echo "MISSING $p"; fi
done

echo "--- theme ---"
ls -d "$R"/usr/share/themes/WhiteSur* 2>/dev/null || echo "no WhiteSur theme"
echo "--- identity ---"
head -3 "$R/etc/os-release"
echo "--- size ---"
du -sh "$R"
