#!/bin/bash
CHROOT=/home/zanphar/ZanOS/work/rootfs
mount --bind /dev "$CHROOT/dev" 2>/dev/null || true
mount -t proc proc "$CHROOT/proc" 2>/dev/null || true
mount -t sysfs sysfs "$CHROOT/sys" 2>/dev/null || true
mount --bind /dev/pts "$CHROOT/dev/pts" 2>/dev/null || true

cat > "$CHROOT/tmp/buildkernel-inner.sh" << 'INNER'
#!/bin/bash
set -e
export DEBIAN_FRONTEND=noninteractive
LOG=/tmp/kernel-build.log
exec > "$LOG" 2>&1
cd /usr/src
if [ ! -d linux-source-6.12 ]; then
  mkdir -p linux-source-6.12
  tar -xf linux-source-6.12.tar.xz -C linux-source-6.12 --strip-components=1
fi
cd linux-source-6.12
cp /boot/config-6.12.122+deb13-amd64 .config
scripts/config --enable CONFIG_ANDROID_BINDER_IPC
scripts/config --enable CONFIG_ANDROID_BINDERFS
make olddefconfig
echo "CONFIG CHECK:"
grep -E "CONFIG_ANDROID_BINDER" .config
echo "BUILD START"
make -j4 bindeb-pkg
echo "BUILD DONE"
INNER
chmod +x "$CHROOT/tmp/buildkernel-inner.sh"
chroot "$CHROOT" /bin/bash /tmp/buildkernel-inner.sh
echo "EXIT_CODE=$?"