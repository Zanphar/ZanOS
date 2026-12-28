#!/usr/bin/env bash
# ============================================================
#  ZanOS 1.3 image builder  (resumable)
#
#  Builds a bootable, installable ZanOS ISO on an Ubuntu host
#  (WSL2 Ubuntu works). Base: the live Xfce image (current stable).
#  The result boots on BIOS and UEFI x86-64 machines, runs a live
#  desktop, and installs to disk with the Calamares installer.
#
#  Every step writes a marker in work/.state/ when it succeeds.
#  Run the same command again and finished steps are skipped:
#  the downloaded ISO, the unpacked root file system and the
#  installed packages all stay on disk between runs.
#
#  Usage (as root):
#      ./build.sh all       run every pending step
#      ./build.sh deps      install host build tools
#      ./build.sh fetch     download the base ISO (resumable)
#      ./build.sh unpack    extract the ISO and its root file system
#      ./build.sh rootfs    customise the root file system
#      ./build.sh overlay   copy only the overlay into the root file system (fast)
#      ./build.sh boot      rebuild and sign the Zubi boot files
#      ./build.sh pack      squash the system and write the ISO
#      ./build.sh status    show which steps are done
#      ./build.sh clean     drop the root file system, keep the ISO download
#      ./build.sh distclean drop everything
#
#  Flags:
#      --force              redo the selected step and the steps after it
#                           (a downloaded base ISO is kept)
#
#  Notes
#  - Run inside a Linux filesystem (e.g. ~/zanos-build), not on /mnt/c.
#    chroot, mounts and symlinks fail on the Windows drive.
#  - Needs ~12 GB free and network access.
# ============================================================
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
WORK="${WORK:-$HERE/work}"
OUT="${OUT:-$HERE/ZanOS-1.3-amd64-workstation-server.iso}"
BASE_MIRROR="https://cdimage.debian.org/debian-cd/current-live/amd64/iso-hybrid"
BASE_ISO="${BASE_ISO:-}"
ISO_SHA256="${ISO_SHA256:-}"
PACKAGES="$HERE/packages.list"
OVERLAY="$HERE/overlay"
CHROOT="$WORK/rootfs"
ISO_DIR="$WORK/iso"
STATE="$WORK/.state"
BASE_FILE="$WORK/base.iso"
DL="$WORK/dl"
# Darling: Darwin (macOS) program support. Official release packages.
# The hash is the one GitHub reports for this release file. A different file
# is not unpacked, so a damaged or replaced download cannot reach the image.
DARLING_URL="https://github.com/darlinghq/darling/releases/download/v0.1.20260608/debs_20260608.zip"
DARLING_SHA256="27469ef3932da2e91dd7fb34b70e3628a3e54b7af9fb5480051f44af35eca1fd"
# Language runtimes and the JavaScript engine. Command line programs running
# under Darling do not need them, so they are left out of the image.
DARLING_SKIP="darling-perl darling-ruby darling-python2 darling-cli-python2-common"
# FreeBSD: FreeBSD program support. bsdulator is a user-space translation
# layer for FreeBSD system calls; the FreeBSD 14.4-RELEASE base system gives
# it the FreeBSD programs and libraries. The hashes are pinned, like Darling.
# patches/bsdulator-zanos.patch makes every FreeBSD program start through the
# FreeBSD loader and maps FreeBSD paths into /opt/freebsd, so the layer works
# as a normal user without a chroot.
BSDULATOR_URL="https://github.com/dyber-pqc/bsdulator/archive/5fab5df3511ebcbb2f4abf703129133ad73b637f.tar.gz"
BSDULATOR_SHA256="e145fb0866e0c635c1c5365701fbe64ecaa980338edc54ea673157970ed9fe70"
FREEBSD_BASE_URL="https://download.freebsd.org/releases/amd64/14.4-RELEASE/base.txz"
FREEBSD_BASE_SHA256="769f60a6eea2938ad6b7943cfbcc17dfaf7d1f7ba59a32b869a00349302df853"
# Compilers: tools for Linux, Windows and macOS programs. Linux and Windows use
# Debian packages (gcc, g++ and the MinGW-w64 cross compiler). macOS programs
# use Zig's C/C++ compiler, which carries its own macOS headers and linker, so
# no Apple SDK is needed. The Zig file is pinned by hash, like the others.
ZIG_URL="https://ziglang.org/download/0.17.1/zig-x86_64-linux-0.17.1.tar.xz"
ZIG_SHA256="3581863e3cbcfd0fce0efc682ce7e9e93da96668a977791d356a26d2a7e9b17a"
# Freebuff Desktop: the free coding agent app. Official Linux package for
# 64-bit PCs, pinned by version and hash like the other downloads.
FREEBUFF_URL="https://github.com/CodebuffAI/codebuff-community/releases/download/freebuff-desktop-v0.0.211/Freebuff-0.0.211-linux-amd64.deb"
FREEBUFF_SHA256="3567965d91bcf2a0160cfac603a0c07197316200b11d89f4f569dcaeb8d26f59"
# VSCodium: the free code editor, built from the open-source VS Code sources.
# Official release package from the VSCodium project, pinned by version and hash.
CODIUM_URL="https://github.com/VSCodium/vscodium/releases/download/1.143.17232/codium_1.143.17232_amd64.deb"
CODIUM_SHA256="988330df203f4d2dbfb9ee0052a0356a27af7c0a2a7ff606424c531ae4a7b538"

msg()  { printf '\n\033[1;34m==> %s\033[0m\n' "$*"; }
ok()   { printf '\033[1;32m    ok: %s\033[0m\n' "$*"; }
skip() { printf '\033[1;33m    skipped: %s\033[0m\n' "$*"; }
warn() { printf '\033[1;33mWARNING: %s\033[0m\n' "$*" >&2; }
die()  { printf '\n\033[1;31mERROR: %s\033[0m\n' "$*" >&2; exit 1; }

need_root() { [ "$(id -u)" -eq 0 ] || die "run this step as root: sudo ./build.sh $1"; }

# ------------------------------------------------------------
#  Stage state
# ------------------------------------------------------------
has()     { [ -f "$STATE/$1" ]; }
mark()    { mkdir -p "$STATE"; date -Is > "$STATE/$1"; }
unmark()  { rm -f "$STATE/$1"; }
stage_of() { echo "$STATE/$1 (marked $(cat "$STATE/$1" 2>/dev/null || echo never))"; }

STAGE_NAMES=(deps fetch unpack packages darling freebsd compilers freebuff codium branding squash iso)

iso_present() { [ -f "$BASE_FILE" ] && [ "$(stat -c%s "$BASE_FILE" 2>/dev/null || echo 0)" -gt 1000000000 ]; }

# A marker is only true while the file it stands for is still there.
# If something was deleted, drop that marker and every later one.
check_state() {
  local changed=0
  if has fetch && ! iso_present; then
    invalidate_from fetch; changed=1
  fi
  if has unpack && { [ ! -d "$CHROOT" ] || [ ! -f "$CHROOT/bin/bash" ]; }; then
    invalidate_from packages; changed=1
  fi
  if has packages && ! has unpack; then
    unmark packages; changed=1
  fi
  if has squash && [ ! -f "$ISO_DIR/live/filesystem.squashfs" ]; then
    unmark iso; changed=1
  fi
  if has iso && [ ! -f "$OUT" ]; then
    unmark iso; changed=1
  fi
  if has freebsd && [ ! -f "$CHROOT/opt/freebsd/libexec/ld-elf.so.1" ]; then
    invalidate_from freebsd; changed=1
  fi
  if has compilers && { [ ! -x "$CHROOT/opt/zig/zig" ] || [ ! -x "$CHROOT/usr/bin/x86_64-w64-mingw32-gcc" ]; }; then
    invalidate_from compilers; changed=1
  fi
  if has freebuff && [ ! -x "$CHROOT/opt/Freebuff/freebuff" ]; then
    invalidate_from freebuff; changed=1
  fi
  if has codium && [ ! -x "$CHROOT/usr/bin/codium" ] && [ ! -x "$CHROOT/usr/share/codium/codium" ]; then
    invalidate_from codium; changed=1
  fi
  if [ "$changed" = "1" ]; then
    printf '    state check: files changed since the last run, so affected steps will run again\n'
  fi
}

# Drop a marker and every later marker, so the build cannot use a
# state file that no longer matches the files on disk.
invalidate_from() {
  local want="$1" hit=0 s
  for s in "${STAGE_NAMES[@]}"; do
    [ "$s" = "$want" ] && hit=1
    [ "$hit" -eq 1 ] && unmark "$s"
  done
}

parse_args() {
  FORCE=0
  CMD=""
  local a
  for a in "$@"; do
    case "$a" in
      --force|-f) FORCE=1 ;;
      -*) die "unknown option: $a" ;;
      *) [ -z "$CMD" ] && CMD="$a" ;;
    esac
  done
  CMD="${CMD:-all}"
}

# ------------------------------------------------------------
#  Host tools
# ------------------------------------------------------------
host_tools_present() {
  command -v xorriso >/dev/null && command -v mksquashfs >/dev/null &&
  command -v 7z >/dev/null && command -v wget >/dev/null &&
  command -v unzip >/dev/null &&
  command -v gcc >/dev/null && command -v make >/dev/null &&
  command -v bison >/dev/null && command -v flex >/dev/null &&
  command -v python3 >/dev/null && command -v sbsign >/dev/null &&
  command -v sbverify >/dev/null && command -v openssl >/dev/null &&
  command -v mformat >/dev/null && command -v mcopy >/dev/null
}

host_deps() {
  if has deps && host_tools_present; then
    skip "build tools are installed ($(stage_of deps))"
    return
  fi
  need_root deps
  msg "Installing host build tools"
  export DEBIAN_FRONTEND=noninteractive
  apt-get update
  apt-get install -y --no-install-recommends \
    xorriso squashfs-tools p7zip-full wget ca-certificates \
    isolinux syslinux-common rsync unzip \
    build-essential bison flex gettext pkg-config libdevmapper-dev \
    libfuse3-dev libfreetype-dev libefivar-dev libefiboot-dev liblzma-dev \
    uuid-dev python3 \
    grub-common grub-pc-bin grub-efi-amd64-bin sbsigntool openssl mtools
  mark deps
  ok "build tools ready"
}

# ------------------------------------------------------------
#  Base ISO
# ------------------------------------------------------------
resolve_iso() {
  if [ -n "$BASE_ISO" ] && [ -f "$BASE_ISO" ]; then echo "$BASE_ISO"; return; fi
  msg "Resolving the newest Xfce live base ISO" >&2
  local name
  name="$(curl -fsSL "$BASE_MIRROR/" | grep -oE 'debian-live-[0-9]+[^"]*xfce\.iso' | grep -v '\.contents\|\.log\|\.packages' | sort -uV | tail -n1)"
  [ -n "$name" ] || die "could not find a live Xfce base ISO at $BASE_MIRROR"
  echo "$BASE_MIRROR/$name"
}

iso_looks_complete() {
  [ -f "$BASE_FILE" ] || return 1
  local size
  size="$(stat -c%s "$BASE_FILE" 2>/dev/null || echo 0)"
  [ "$size" -gt 1000000000 ] || return 1
  if [ -n "$ISO_SHA256" ]; then
    printf '    checking base ISO checksum\n'
    echo "$ISO_SHA256  $BASE_FILE" | sha256sum -c - >/dev/null 2>&1 || return 1
  fi
  return 0
}

fetch() {
  need_root fetch
  mkdir -p "$WORK"

  if [ -f "$BASE_FILE.part" ] && [ -s "$BASE_FILE.part" ]; then
    msg "Found a partial download; it will continue where it stopped"
  fi

  if iso_looks_complete; then
    skip "base ISO is already downloaded ($(du -h "$BASE_FILE" | cut -f1))"
    mark fetch
    return
  fi

  local src
  src="$(resolve_iso)"
  msg "Downloading $src"
  # -c continues a partial file, so a dropped connection does not restart it.
  wget -c --progress=dot:giga -O "$BASE_FILE.part" "$src"
  mv -f "$BASE_FILE.part" "$BASE_FILE"
  iso_looks_complete || die "the downloaded ISO looks incomplete: $BASE_FILE"
  mark fetch
  ok "base ISO saved as $BASE_FILE"
}

# ------------------------------------------------------------
#  Unpack
# ------------------------------------------------------------
unpack_iso_dir() {
  if has unpack && [ -f "$ISO_DIR/live/filesystem.squashfs" ]; then
    skip "ISO contents are already extracted"
  else
    msg "Extracting the ISO contents"
    rm -rf "$ISO_DIR"
    mkdir -p "$ISO_DIR"
    7z x -y -o"$ISO_DIR" "$BASE_FILE" >/dev/null
    [ -f "$ISO_DIR/live/filesystem.squashfs" ] || die "no live/filesystem.squashfs in the base ISO"
    ok "ISO contents extracted"
  fi
}

unpack_rootfs() {
  if has unpack && [ -d "$CHROOT" ] && [ -f "$CHROOT/bin/bash" ]; then
    skip "root file system is already unpacked ($(du -sh "$CHROOT" | cut -f1))"
    return
  fi
  need_root unpack
  # A failed earlier run can leave a half-written tree without a marker.
  rm -rf "$CHROOT"
  msg "Expanding the system image (this takes a few minutes)"
  unsquashfs -q -d "$CHROOT" "$ISO_DIR/live/filesystem.squashfs"
  mark unpack
  ok "root file system ready"
}

unpack() {
  unpack_iso_dir
  unpack_rootfs
}

# ------------------------------------------------------------
#  chroot helpers
# ------------------------------------------------------------
leave_chroot() {
  local m
  for m in dev/pts dev proc sys; do umount -lf "$CHROOT/$m" 2>/dev/null || true; done
}

enter_chroot() {
  # Clear mounts from an aborted run before mounting again.
  leave_chroot
  mount --bind /dev "$CHROOT/dev"
  mount -t devpts devpts "$CHROOT/dev/pts" 2>/dev/null || true
  mount -t proc proc "$CHROOT/proc"
  mount -t sysfs sysfs "$CHROOT/sys"
  cp -Lf /etc/resolv.conf "$CHROOT/etc/resolv.conf"
}

# ------------------------------------------------------------
#  Packages
# ------------------------------------------------------------
install_packages() {
  if has packages; then
    skip "packages are already installed ($(stage_of packages))"
    return
  fi
  msg "Installing packages inside the image (20-40 min on first run)"
  # The live image lists its own disc as a package source. That path does not
  # exist inside the chroot, so apt would fail before it reaches the network.
  local f
  for f in "$CHROOT/etc/apt/sources.list" "$CHROOT"/etc/apt/sources.list.d/*; do
    [ -f "$f" ] || continue
    sed -i '/file:\/run\/live\/medium/d' "$f"
  done
  cat > "$CHROOT/tmp/zanos-packages.sh" <<'EOS'
set -e
export DEBIAN_FRONTEND=noninteractive
export APT_LISTCHANGES_FRONTEND=none
# Steam and the 32-bit Mesa drivers need the i386 architecture.
dpkg --add-architecture i386
apt-get -o Acquire::Retries=3 update
pkgs=$(grep -vE '^[[:space:]]*(#|$)' /tmp/zanos-packages.list | tr '\n' ' ')
if ! apt-get install -y --no-install-recommends $pkgs; then
  echo "batch install failed; retrying package by package"
  failed=""
  for p in $pkgs; do
    apt-get install -y --no-install-recommends "$p" || failed="$failed $p"
  done
  echo "PACKAGES NOT INSTALLED:$failed"
fi
apt-get -y dist-upgrade
EOS
  cp -f "$PACKAGES" "$CHROOT/tmp/zanos-packages.list"
  # Stop package scripts from trying to start services inside the chroot.
  printf '#!/bin/sh\nexit 101\n' > "$CHROOT/usr/sbin/policy-rc.d"
  chmod +x "$CHROOT/usr/sbin/policy-rc.d"
  chroot "$CHROOT" /bin/bash /tmp/zanos-packages.sh
  rm -f "$CHROOT/usr/sbin/policy-rc.d"
  rm -f "$CHROOT/tmp/zanos-packages.sh" "$CHROOT/tmp/zanos-packages.list"
  mark packages
  ok "packages installed"
}

# ------------------------------------------------------------
#  Branding and theme
# ------------------------------------------------------------
apply_overlay() {
  msg "Copying the ZanOS overlay"
  # The files come from a Windows drive, so set the owner and mode here.
  # Some services (polkit, for one) ignore files that other users can write.
  rsync -a --chown=root:root "$OVERLAY"/ "$CHROOT"/
  # Files copied from a Windows drive arrive with mode 0777. A world-writable
  # /etc breaks services such as sendmail, so set normal modes here.
  chmod 755 "$CHROOT/etc" "$CHROOT/usr/local/bin" 2>/dev/null || true
  chmod 644 "$CHROOT"/etc/xdg/autostart/zanos-*.desktop 2>/dev/null || true
  # The sound volume is one setting for the whole system. Every normal
  # account is in the audio group, so all accounts can save the level.
  install -d -m 775 "$CHROOT/var/lib/zanos" 2>/dev/null || true
  chown root:audio "$CHROOT/var/lib/zanos" 2>/dev/null || true
  if [ -f "$CHROOT/var/lib/zanos/volume" ]; then
    chown root:audio "$CHROOT/var/lib/zanos/volume" 2>/dev/null || true
    chmod 664 "$CHROOT/var/lib/zanos/volume" 2>/dev/null || true
  fi
  find "$CHROOT/etc/skel" -type d -exec chmod 755 {} + 2>/dev/null || true
  find "$CHROOT/etc/skel" -type f -exec chmod 644 {} + 2>/dev/null || true
  # The login window reads the user picture from ~/.face (and ~/.face.icon).
  # desktop-base installs the Debian swirl there, so replace it with the
  # ZanOS logo for new accounts and for the live account.
  for face_dir in "$CHROOT/etc/skel" "$CHROOT/home/zanos"; do
    [ -d "$face_dir" ] || continue
    rm -f "$face_dir/.face" "$face_dir/.face.icon"
    install -m 644 "$HERE/assets/zanos-logo.png" "$face_dir/.face"
    install -m 644 "$HERE/assets/zanos-logo.png" "$face_dir/.face.icon"
  done
  # A desktop launcher must be executable, or Xfce asks "Untrusted
  # application launcher" the first time the icon is opened.
  chmod 755 "$CHROOT/etc/skel/Desktop/"*.desktop 2>/dev/null || true
  # The install icon belongs to the live desktop only. The installer copies
  # /etc/skel for each new user, so the icon must not be in that folder.
  rm -f "$CHROOT/etc/skel/Desktop/zanos-install.desktop" \
        "$CHROOT/home/zanos/Desktop/zanos-install.desktop" \
        "$CHROOT/etc/skel/Desktop/zanos-upgrade-image.desktop" \
        "$CHROOT/home/zanos/Desktop/zanos-upgrade-image.desktop"
  # The Darwin (macOS) icon is no longer on the desktop. It stays in the menu
  # and the App Drawer. Remove old desktop copies from earlier images.
  rm -f "$CHROOT/etc/skel/Desktop/zanos-darwin.desktop" \
        "$CHROOT/home/zanos/Desktop/zanos-darwin.desktop"
  # The FreeBSD icon is not on the desktop either. It stays in the menu and
  # the App Drawer. Remove old desktop copies from earlier images.
  rm -f "$CHROOT/etc/skel/Desktop/zanos-freebsd.desktop" \
        "$CHROOT/home/zanos/Desktop/zanos-freebsd.desktop"
  chmod -R go-w "$CHROOT/etc/lightdm" "$CHROOT/etc/polkit-1" \
                 "$CHROOT/etc/calamares" "$CHROOT/etc/fail2ban" \
                 "$CHROOT/etc/apt" "$CHROOT/usr/share/zanos" 2>/dev/null || true
  chmod 644 "$CHROOT/etc/apt/sources.list" 2>/dev/null || true
  # The Zubi start scripts and boot helper must be executable, and their
  # folders must not stay world-writable from the Windows drive.
  chmod 755 "$CHROOT/etc/initramfs-tools" \
            "$CHROOT/etc/initramfs-tools/hooks" \
            "$CHROOT/etc/initramfs-tools/scripts" \
            "$CHROOT/etc/initramfs-tools/scripts/local-top" \
            "$CHROOT/etc/initramfs-tools/scripts/init-bottom" \
            "$CHROOT/etc/kernel" "$CHROOT/etc/kernel/postinst.d" \
            "$CHROOT/usr/local/sbin" 2>/dev/null || true
  chmod 755 "$CHROOT/etc/initramfs-tools/hooks/zz-zubi" \
            "$CHROOT/etc/initramfs-tools/hooks/zz-cpu-microcode" \
            "$CHROOT/etc/initramfs-tools/scripts/local-top/zz-zubi" \
            "$CHROOT/etc/initramfs-tools/scripts/init-bottom/zz-zubi" \
            "$CHROOT/usr/local/sbin/zanos-zubi-update-grub" \
            "$CHROOT/usr/local/sbin/zanos-zubi-shutdown" \
            "$CHROOT/usr/local/sbin/zanos-zubi-grow" \
            "$CHROOT/etc/kernel/postinst.d/zz-zanos-zubi" 2>/dev/null || true
  chmod 644 "$CHROOT/etc/systemd/system/zanos-zubi-shutdown.service" \
            "$CHROOT/etc/systemd/system/zanos-zubi-grow.service" 2>/dev/null || true
  # The ZanOS manual page, named on the Welcome page as "man zanos".
  # The files come from a Windows drive, so set normal modes here.
  install -d -m 0755 "$CHROOT/usr/share/man/man1" 2>/dev/null || true
  chmod 755 "$CHROOT/usr/share/man" "$CHROOT/usr/share/man/man1" 2>/dev/null || true
  chmod 644 "$CHROOT/usr/share/man/man1/zanos.1" 2>/dev/null || true
  # The ZanOS brand file names these pictures, and the stock package does not
  # ship them. Calamares stops at once if a named image is missing. The
  # installer pictures come from assets/make-installer.py.
  for pic in zanos-logo.png installer-welcome.png installer-slide-1.png \
             installer-slide-2.png installer-slide-3.png; do
    if [ -f "$HERE/assets/$pic" ]; then
      install -m 644 "$HERE/assets/$pic" \
        "$CHROOT/etc/calamares/branding/zanos/$pic"
    else
      warn "assets/$pic is missing; the installer picture will be blank"
    fi
  done
  # The ZanOS Installer replaces the stock Debian installer entry and brand
  # folder. Remove the old copies from earlier images and the stock package.
  rm -rf "$CHROOT/etc/calamares/branding/debian"
  rm -f "$CHROOT/usr/share/applications/calamares-install-debian.desktop" \
        "$CHROOT/usr/bin/calamares-install-debian" \
        "$CHROOT/usr/share/pixmaps/install-debian.png" \
        "$CHROOT/usr/share/applications/calamares.desktop.orig" \
        "$CHROOT/usr/bin/add-calamares-desktop-icon" \
        "$CHROOT/usr/share/glib-2.0/schemas/96_calamares-settings-debian.gschema.override"
  # The ZanOS logo is the icon of the installer and its window.
  if [ -f "$HERE/assets/zanos-logo.png" ]; then
    install -d -m 755 "$CHROOT/usr/share/icons/hicolor/256x256/apps"
    install -m 644 "$HERE/assets/zanos-logo.png" \
      "$CHROOT/usr/share/icons/hicolor/256x256/apps/zanos-installer.png"
    install -m 644 "$HERE/assets/zanos-logo.png" \
      "$CHROOT/usr/share/pixmaps/zanos-installer.png"
  fi
  # The live account is for the stick only. Remove it from the installed
  # system before the users step, so the account the user made is the one that
  # signs in. The live name and its UID are then free for the new account, and
  # useradd never finds an old zanos account. The settings are in
  # overlay/etc/calamares/modules.
  if [ -f "$CHROOT/etc/calamares/settings.conf" ]; then
    sed -i 's/^branding:.*/branding: zanos/' "$CHROOT/etc/calamares/settings.conf"
    sed -i '/^  - removeuser$/d' "$CHROOT/etc/calamares/settings.conf"
    if grep -q '^  - localecfg$' "$CHROOT/etc/calamares/settings.conf"; then
      sed -i '/^  - localecfg$/a\  - removeuser' "$CHROOT/etc/calamares/settings.conf"
    else
      warn "could not add the removeuser step; zanos stays on the disk"
    fi
  fi
  # The jails run as root, so no one else may write them.
  chmod 755 "$CHROOT/etc/fail2ban/jail.d" 2>/dev/null || true
  chmod 644 "$CHROOT/etc/fail2ban/jail.d/zanos.conf" 2>/dev/null || true
  # Unit files must not be executable, or systemd warns about them.
  chmod 644 "$CHROOT/etc/systemd/system/zanos-fail2ban-status.service" \
            "$CHROOT/etc/systemd/system/zanos-fail2ban-status.timer" 2>/dev/null || true
  install -d "$CHROOT/usr/share/backgrounds/zanos" "$CHROOT/usr/share/zanos"
  cp -f "$HERE/assets/"*.jpg "$CHROOT/usr/share/backgrounds/zanos/" 2>/dev/null || true
  cp -f "$HERE/assets/"*.png "$CHROOT/usr/share/zanos/" 2>/dev/null || true
  # The overlay copy also leaves 0777 on every file, so nothing would be
  # world-writable here. Programs get 755: readable and runnable by all, and
  # written only by root. Menu entries get 644. pkexec refuses a helper that
  # other users can write, so this mode matters for zanos-server-apply.
  find "$CHROOT/usr/local/bin" -maxdepth 1 -type f -exec chmod 755 {} + 2>/dev/null || true
  find "$CHROOT/usr/share/applications" -maxdepth 1 -type f \
    -name 'zanos-*.desktop' -exec chmod 644 {} + 2>/dev/null || true
  chmod -R go-w "$CHROOT/usr/local/bin" "$CHROOT/usr/share/applications" 2>/dev/null || true
  # .dmg files open in DMG Opener. Keep the system default list read-only, and
  # refresh the menu cache so the new launcher is known to the desktop.
  chmod 644 "$CHROOT/etc/xdg/mimeapps.list" 2>/dev/null || true
  chroot "$CHROOT" update-desktop-database /usr/share/applications >/dev/null 2>&1 || true
  # Plank reads its settings and item order from GSettings. Compile the schema
  # override so the Trashcan is last on the dock and the dock stays locked.
  if chroot "$CHROOT" test -x /usr/bin/glib-compile-schemas; then
    chroot "$CHROOT" glib-compile-schemas /usr/share/glib-2.0/schemas \
      || warn "could not compile the Plank dock schema override"
  else
    warn "glib-compile-schemas is missing; the Plank dock order is not set"
  fi
  ok "overlay copied"
}

# ------------------------------------------------------------
#  Darling (Darwin / macOS programs)
# ------------------------------------------------------------
install_darling() {
  if has darling; then
    skip "the Darling layer is already installed ($(stage_of darling))"
    return
  fi
  msg "Installing the Darling layer (runs macOS programs)"
  local dir="$DL/darling"
  mkdir -p "$dir"
  if [ ! -s "$dir/debs.zip" ]; then
    curl -fL --retry 3 --connect-timeout 20 -o "$dir/debs.zip.part" "$DARLING_URL" \
      || { warn "could not download Darling; the image will have no Darwin support"; return; }
    mv -f "$dir/debs.zip.part" "$dir/debs.zip"
  fi
  # Check the file against the known hash before anything is unpacked.
  if ! printf '%s  %s\n' "$DARLING_SHA256" "$dir/debs.zip" | sha256sum -c - >/dev/null 2>&1; then
    rm -f "$dir/debs.zip"
    warn "the Darling file does not match hash $DARLING_SHA256; it was deleted and not unpacked"
    return
  fi
  ok "Darling file matches the known hash"
  # The packages are built for Ubuntu, but their binaries need only libraries
  # that the base image already has. Unpack them instead of running dpkg.
  rm -rf "$dir/x"
  mkdir -p "$dir/x"
  unzip -q -o "$dir/debs.zip" -d "$dir/x" || { warn "Darling archive is not readable"; return; }
  local f base n=0 left=0 s
  for f in "$dir"/x/*/*.deb; do
    [ -f "$f" ] || continue
    base="$(basename "$f")"
    for s in $DARLING_SKIP; do
      case "$base" in
        "$s"_*)
          skip "$base"
          left=$((left + 1))
          # An older build may have unpacked this package; take its files out
          # of the image again, so the left-out list always holds.
          # Files only, and only inside the Darling tree. Removing a directory
          # would take files of other packages with it.
          dpkg-deb -c "$f" 2>/dev/null |
            sed -n 's|^.* \./usr/libexec/darling/|usr/libexec/darling/|p' |
            sed 's| -> .*||' |
          while IFS= read -r p; do
            case "$p" in ""|*/) continue ;; esac
            if [ -f "$CHROOT/$p" ] || [ -L "$CHROOT/$p" ]; then
              rm -f "$CHROOT/$p"
            fi
          done
          continue 2 ;;
      esac
    done
    dpkg-deb -x "$f" "$CHROOT" 2>/dev/null || warn "could not unpack $base"
    n=$((n + 1))
  done
  if [ "$n" -eq 0 ] || [ ! -x "$CHROOT/usr/bin/darling" ]; then
    warn "no Darling launcher in the packages; skipping"
    return
  fi
  # The launcher needs root rights to set up the Darwin prefix and mount it.
  chmod 4755 "$CHROOT/usr/bin/darling"
  mark darling
  ok "Darling installed ($n packages, $left left out)"
}

# ------------------------------------------------------------
#  FreeBSD (FreeBSD programs)
# ------------------------------------------------------------
install_freebsd() {
  if has freebsd && [ -x "$CHROOT/usr/local/bin/bsdulator" ] &&
     [ -f "$CHROOT/opt/freebsd/libexec/ld-elf.so.1" ]; then
    skip "the FreeBSD layer is already installed ($(stage_of freebsd))"
    return
  fi
  msg "Installing the FreeBSD layer (runs FreeBSD programs)"
  local dir="$DL/freebsd"
  mkdir -p "$dir"
  # bsdulator source, pinned commit and hash.
  if [ ! -s "$dir/bsdulator.tar.gz" ]; then
    curl -fL --retry 3 --connect-timeout 20 -o "$dir/bsdulator.tar.gz.part" "$BSDULATOR_URL" \
      || { warn "could not download bsdulator; the image will have no FreeBSD support"; return; }
    mv -f "$dir/bsdulator.tar.gz.part" "$dir/bsdulator.tar.gz"
  fi
  if ! printf '%s  %s\n' "$BSDULATOR_SHA256" "$dir/bsdulator.tar.gz" | sha256sum -c - >/dev/null 2>&1; then
    rm -f "$dir/bsdulator.tar.gz"
    warn "the bsdulator file does not match hash $BSDULATOR_SHA256; it was deleted and not unpacked"
    return
  fi
  ok "bsdulator file matches the known hash"
  # FreeBSD base system, pinned hash.
  if [ ! -s "$dir/base.txz" ]; then
    curl -fL --retry 3 --connect-timeout 20 -o "$dir/base.txz.part" "$FREEBSD_BASE_URL" \
      || { warn "could not download the FreeBSD base system; the image will have no FreeBSD support"; return; }
    mv -f "$dir/base.txz.part" "$dir/base.txz"
  fi
  if ! printf '%s  %s\n' "$FREEBSD_BASE_SHA256" "$dir/base.txz" | sha256sum -c - >/dev/null 2>&1; then
    rm -f "$dir/base.txz"
    warn "the FreeBSD base file does not match hash $FREEBSD_BASE_SHA256; it was deleted and not unpacked"
    return
  fi
  ok "FreeBSD base file matches the known hash"
  # Build the engine with the image compiler. A static build needs no Linux
  # libraries from the image.
  rm -rf "$dir/src"
  mkdir -p "$dir/src"
  tar -xzf "$dir/bsdulator.tar.gz" -C "$dir/src" --strip-components=1 \
    || { warn "bsdulator archive is not readable"; return; }
  ( cd "$dir/src" && patch -p1 -s < "$HERE/patches/bsdulator-zanos.patch" ) \
    || { warn "could not apply the ZanOS bsdulator patch"; return; }
  rm -rf "$CHROOT/tmp/bsdulator-build"
  cp -a "$dir/src" "$CHROOT/tmp/bsdulator-build"
  chroot "$CHROOT" /bin/bash -c '
    cd /tmp/bsdulator-build || exit 1
    gcc -O2 -Wall -Wextra -std=c11 -Iinclude -Isrc -static -o bsdulator \
      src/main.c src/interceptor/interceptor.c src/syscall/syscall_table.c \
      src/syscall/netlink_emul.c src/loader/elf_loader.c src/abi/abi_translate.c \
      src/runtime/freebsd_runtime.c src/jail/jail.c 2>&1 | tail -5' \
    || { rm -rf "$CHROOT/tmp/bsdulator-build"; warn "could not build bsdulator"; return; }
  if [ ! -x "$CHROOT/tmp/bsdulator-build/bsdulator" ]; then
    rm -rf "$CHROOT/tmp/bsdulator-build"
    warn "the bsdulator build produced no program"
    return
  fi
  install -m 755 "$CHROOT/tmp/bsdulator-build/bsdulator" "$CHROOT/usr/local/bin/bsdulator"
  rm -rf "$CHROOT/tmp/bsdulator-build"
  # Unpack the FreeBSD base system into /opt/freebsd.
  rm -rf "$CHROOT/opt/freebsd"
  mkdir -p "$CHROOT/opt/freebsd"
  tar -xJf "$dir/base.txz" -C "$CHROOT/opt/freebsd" --no-same-owner 2>/dev/null \
    || { warn "could not unpack the FreeBSD base system"; return; }
  chown -R root:root "$CHROOT/opt/freebsd"
  # The base system writes /etc/os-release at boot, which never happens here.
  mkdir -p "$CHROOT/opt/freebsd/var/run"
  cat > "$CHROOT/opt/freebsd/var/run/os-release" <<'EOF'
NAME=FreeBSD
VERSION="14.4-RELEASE"
VERSION_ID="14.4"
ID=freebsd
ANSI_COLOR="0;31"
PRETTY_NAME="FreeBSD 14.4-RELEASE"
CPE_NAME="cpe:/o:freebsd:freebsd:14.4"
HOME_URL="https://freebsd.org/"
EOF
  chmod 644 "$CHROOT/opt/freebsd/var/run/os-release"
  # /tmp inside the FreeBSD base stays world-writable, like on FreeBSD.
  chmod 1777 "$CHROOT/opt/freebsd/tmp" 2>/dev/null || true
  mark freebsd
  ok "FreeBSD layer installed"
}

# ------------------------------------------------------------
#  Compilers (Linux, Windows and macOS programs)
# ------------------------------------------------------------
install_compilers() {
  if has compilers && [ -x "$CHROOT/opt/zig/zig" ] &&
     [ -x "$CHROOT/usr/bin/x86_64-w64-mingw32-gcc" ]; then
    skip "the compilers are already installed ($(stage_of compilers))"
    return
  fi
  msg "Installing compilers for Linux, Windows and macOS programs"
  local dir="$DL/compilers"
  mkdir -p "$dir"
  # Zig first: the macOS compiler. It is the only download, so a network
  # problem stops the stage before it changes any packages.
  if [ ! -s "$dir/zig.tar.xz" ]; then
    curl -fL --retry 3 --connect-timeout 20 -o "$dir/zig.tar.xz.part" "$ZIG_URL" \
      || { warn "could not download zig; the image will have no macOS compiler"; return; }
    mv -f "$dir/zig.tar.xz.part" "$dir/zig.tar.xz"
  fi
  if ! printf '%s  %s\n' "$ZIG_SHA256" "$dir/zig.tar.xz" | sha256sum -c - >/dev/null 2>&1; then
    rm -f "$dir/zig.tar.xz"
    warn "the zig file does not match hash $ZIG_SHA256; it was deleted and not unpacked"
    return
  fi
  ok "zig file matches the known hash"
  # Native Linux compiler, build tools and the MinGW-w64 Windows cross compiler.
  cat > "$CHROOT/tmp/zanos-compilers.sh" <<'EOS'
set -e
export DEBIAN_FRONTEND=noninteractive
export APT_LISTCHANGES_FRONTEND=none
apt-get -o Acquire::Retries=3 update
apt-get install -y --no-install-recommends \
  build-essential cmake pkg-config \
  gcc-mingw-w64-x86-64 g++-mingw-w64-x86-64 \
  gcc-mingw-w64-i686 g++-mingw-w64-i686
EOS
  chroot "$CHROOT" /bin/bash /tmp/zanos-compilers.sh \
    || { rm -f "$CHROOT/tmp/zanos-compilers.sh"; warn "could not install the compiler packages"; return; }
  rm -f "$CHROOT/tmp/zanos-compilers.sh"
  # Unpack Zig into /opt/zig and put it on the path.
  rm -rf "$CHROOT/opt/zig"
  mkdir -p "$CHROOT/opt/zig"
  tar -xJf "$dir/zig.tar.xz" -C "$CHROOT/opt/zig" --strip-components=1 --no-same-owner \
    || { warn "could not unpack zig"; return; }
  chown -R root:root "$CHROOT/opt/zig"
  chmod -R go-w "$CHROOT/opt/zig"
  ln -sf /opt/zig/zig "$CHROOT/usr/local/bin/zig"
  mark compilers
  ok "compilers installed"
}

# ------------------------------------------------------------
#  Freebuff Desktop (free coding agent app)
# ------------------------------------------------------------
install_freebuff() {
  if has freebuff && [ -x "$CHROOT/opt/Freebuff/freebuff" ]; then
    skip "Freebuff is already installed ($(stage_of freebuff))"
    return
  fi
  msg "Installing Freebuff Desktop"
  local dir="$DL/freebuff"
  mkdir -p "$dir"
  if [ ! -s "$dir/Freebuff.deb" ]; then
    curl -fL --retry 3 --connect-timeout 20 -o "$dir/Freebuff.deb.part" "$FREEBUFF_URL" \
      || { warn "could not download Freebuff; the image will not have it"; return; }
    mv -f "$dir/Freebuff.deb.part" "$dir/Freebuff.deb"
  fi
  if ! printf '%s  %s\n' "$FREEBUFF_SHA256" "$dir/Freebuff.deb" | sha256sum -c - >/dev/null 2>&1; then
    rm -f "$dir/Freebuff.deb"
    warn "the Freebuff file does not match hash $FREEBUFF_SHA256; it was deleted and not installed"
    return
  fi
  ok "Freebuff file matches the known hash"
  # The package needs GTK 3, NSS, XSS, XTest, AT-SPI, secret and XDG tools.
  # apt-get gets them from Debian and runs the package's own install steps.
  cp -f "$dir/Freebuff.deb" "$CHROOT/tmp/Freebuff.deb"
  cat > "$CHROOT/tmp/zanos-freebuff.sh" <<'EOS'
set -e
export DEBIAN_FRONTEND=noninteractive
export APT_LISTCHANGES_FRONTEND=none
apt-get -o Acquire::Retries=3 update
apt-get install -y --no-install-recommends /tmp/Freebuff.deb
EOS
  if ! chroot "$CHROOT" /bin/bash /tmp/zanos-freebuff.sh; then
    rm -f "$CHROOT/tmp/zanos-freebuff.sh" "$CHROOT/tmp/Freebuff.deb"
    warn "could not install Freebuff"
    return
  fi
  rm -f "$CHROOT/tmp/zanos-freebuff.sh" "$CHROOT/tmp/Freebuff.deb"
  mark freebuff
  ok "Freebuff installed"
}

# ------------------------------------------------------------
#  VSCodium (code editor)
# ------------------------------------------------------------
install_codium() {
  if has codium && { [ -x "$CHROOT/usr/bin/codium" ] || [ -x "$CHROOT/usr/share/codium/codium" ]; }; then
    skip "VSCodium is already installed ($(stage_of codium))"
    return
  fi
  msg "Installing VSCodium"
  local dir="$DL/codium"
  mkdir -p "$dir"
  if [ ! -s "$dir/codium.deb" ]; then
    curl -fL --retry 3 --connect-timeout 20 -o "$dir/codium.deb.part" "$CODIUM_URL" \
      || { warn "could not download VSCodium; the image will not have it"; return; }
    mv -f "$dir/codium.deb.part" "$dir/codium.deb"
  fi
  if ! printf '%s  %s\n' "$CODIUM_SHA256" "$dir/codium.deb" | sha256sum -c - >/dev/null 2>&1; then
    rm -f "$dir/codium.deb"
    warn "the VSCodium file does not match hash $CODIUM_SHA256; it was deleted and not installed"
    return
  fi
  ok "VSCodium file matches the known hash"
  # The package needs GTK 3, NSS, XSS, GBK and XDG tools. apt-get gets them
  # from Debian and runs the package's own install steps.
  cp -f "$dir/codium.deb" "$CHROOT/tmp/codium.deb"
  cat > "$CHROOT/tmp/zanos-codium.sh" <<'EOS'
set -e
export DEBIAN_FRONTEND=noninteractive
export APT_LISTCHANGES_FRONTEND=none
apt-get -o Acquire::Retries=3 update
apt-get install -y --no-install-recommends /tmp/codium.deb
EOS
  if ! chroot "$CHROOT" /bin/bash /tmp/zanos-codium.sh; then
    rm -f "$CHROOT/tmp/zanos-codium.sh" "$CHROOT/tmp/codium.deb"
    warn "could not install VSCodium"
    return
  fi
  rm -f "$CHROOT/tmp/zanos-codium.sh" "$CHROOT/tmp/codium.deb"
  mark codium
  ok "VSCodium installed"
}

install_ui_extras() {
  # The app drawer is a Python GTK 3 window, so it needs the GTK typelib.
  if chroot "$CHROOT" dpkg -s gir1.2-gtk-3.0 >/dev/null 2>&1; then
    skip "the app drawer dependencies are already installed"
    return
  fi
  msg "Installing the app drawer dependencies"
  chroot "$CHROOT" /bin/bash -c '
    export DEBIAN_FRONTEND=noninteractive
    apt-get install -y --no-install-recommends python3-gi gir1.2-gtk-3.0 gir1.2-gdkpixbuf-2.0 2>&1 | tail -3' \
    || warn "the app drawer will not start without these packages"
  ok "app drawer dependencies done"
}

install_theme() {
  if has branding; then
    skip "the macOS-style theme is already installed"
    return
  fi
  msg "Installing the desktop theme (optional; a failure is not fatal)"
  chroot "$CHROOT" /bin/bash -c '
    set +e
    if command -v sassc >/dev/null; then
      cd /tmp
      git clone --depth=1 https://github.com/vinceliuice/WhiteSur-gtk-theme.git 2>/dev/null &&
        cd WhiteSur-gtk-theme && ./install.sh -d /usr/share/themes -c dark -l -t blue >/dev/null 2>&1 &&
        ./install.sh -d /usr/share/themes -c light -t blue >/dev/null 2>&1
      cd /tmp && git clone --depth=1 https://github.com/vinceliuice/WhiteSur-icon-theme.git 2>/dev/null &&
        cd WhiteSur-icon-theme && ./install.sh >/dev/null 2>&1
      cd /tmp && rm -rf WhiteSur-gtk-theme WhiteSur-icon-theme
    else
      echo "sassc is missing; keeping the stock theme"
    fi
    true' || warn "theme install did not finish; the stock theme is kept"
  ok "theme step done"
}

# Make the desktop launchers trusted, so the first click opens the program
# without the "Untrusted application launcher" question. Xfce 4.18 and later
# ask until the file is executable and holds a gvfs checksum of itself. That
# checksum lives in the home folder, in a metadata file named "root" with
# full paths. It is written once here, so the icon works on the first click.
mark_desktop_trusted() {
  local f name app md
  msg "Marking the desktop icons as trusted"
  # The icon is a copy of the menu entry. Both files must be executable.
  for f in "$CHROOT/etc/skel/Desktop/"*.desktop; do
    [ -e "$f" ] || continue
    name="$(basename "$f")"
    app="$CHROOT/usr/share/applications/$name"
    rm -f "$f"
    if [ -f "$app" ]; then cp -f "$app" "$f"; chmod 755 "$app"; fi
    chmod 755 "$f"
  done
  if [ -d "$CHROOT/home/zanos/Desktop" ]; then
    cp -f "$CHROOT/etc/skel/Desktop/"*.desktop "$CHROOT/home/zanos/Desktop/" 2>/dev/null || true
  fi
  # With no file on the desktop there is nothing to mark.
  if [ -z "$(find "$CHROOT/home/zanos/Desktop" -maxdepth 1 -name '*.desktop' -print -quit 2>/dev/null)" ]; then
    ok "no desktop icons need a trust mark"
    return 0
  fi
  if [ ! -x "$CHROOT/usr/bin/gio" ] || [ ! -x "$CHROOT/usr/bin/dbus-run-session" ]; then
    warn "gio or dbus-run-session is missing; the desktop icons may ask for trust"
    return
  fi
  # Write the mark with a different home folder, so the file gets the name and
  # the full paths that the live system reads. Then put it in the real home.
  rm -rf "$CHROOT/root/.local/share/gvfs-metadata"
  install -d -m 700 "$CHROOT/tmp/zanos-gvfs"
  chroot "$CHROOT" env HOME=/root XDG_RUNTIME_DIR=/tmp/zanos-gvfs \
    dbus-run-session -- /bin/sh -c '
      for f in /home/zanos/Desktop/*.desktop; do
        [ -e "$f" ] || continue
        gio set -t string "$f" metadata::xfce-exe-checksum \
          "$(sha256sum "$f" | cut -d" " -f1)" || exit 1
      done' >/dev/null 2>&1
  rm -rf "$CHROOT/tmp/zanos-gvfs"
  md="$CHROOT/home/zanos/.local/share/gvfs-metadata"
  rm -rf "$CHROOT/etc/skel/.local/share/gvfs-metadata"
  # The daemon writes its data file a moment after the command returns. Wait
  # for the entries, or the copied file holds only the header.
  for try in 1 2 3 4 5 6; do
    if [ "$(stat -c%s "$CHROOT/root/.local/share/gvfs-metadata/root" 2>/dev/null || echo 0)" -gt 100 ]; then
      break
    fi
    sleep 2
  done
  if [ -s "$CHROOT/root/.local/share/gvfs-metadata/root" ]; then
    install -d -m 700 "$md"
    cp -f "$CHROOT/root/.local/share/gvfs-metadata/root" "$md/root"
    chmod 600 "$md/root"
    chown -R zanos:zanos "$CHROOT/home/zanos/.local" 2>/dev/null || true
    ok "desktop icons are trusted"
  else
    warn "could not write the trust mark; Xfce will ask once"
  fi
  rm -rf "$CHROOT/root/.local/share/gvfs-metadata"
}

apply_identity() {
  msg "Setting the system identity"
  echo "zanos" > "$CHROOT/etc/hostname"
  grep -q '127.0.1.1' "$CHROOT/etc/hosts" || printf '127.0.1.1\tzanos\n' >> "$CHROOT/etc/hosts"
  cat > "$CHROOT/etc/issue" <<'EOS'
ZanOS 1.3 (Northern Lights) \n \l
Type your user name and password to sign in.
EOS
  printf 'ZanOS 1.3 (Northern Lights)\n' > "$CHROOT/etc/issue.net"
  cat > "$CHROOT/etc/motd" <<'EOS'
Welcome to ZanOS 1.3 (Northern Lights).

The ZanOS manual is on this computer: type "man zanos" in a terminal.
EOS
  # dpkg tools name the vendor. ZanOS derives from Debian, so package
  # scripts that check for Debian still work.
  install -d -m 755 "$CHROOT/etc/dpkg/origins"
  cat > "$CHROOT/etc/dpkg/origins/zanos" <<'EOS'
Vendor: ZanOS
Vendor-URL: https://www.chware.org/ZanOS/
Bugs: https://github.com/ZanPhar/ZanOS/issues
Parent: Debian
EOS
  chmod 644 "$CHROOT/etc/dpkg/origins/zanos"
  ln -sf zanos "$CHROOT/etc/dpkg/origins/default"
  if [ -f "$CHROOT/etc/default/grub" ]; then
    sed -i 's/^GRUB_DISTRIBUTOR=.*/GRUB_DISTRIBUTOR="ZanOS"/' "$CHROOT/etc/default/grub"
    grep -q '^GRUB_DISTRIBUTOR' "$CHROOT/etc/default/grub" || echo 'GRUB_DISTRIBUTOR="ZanOS"' >> "$CHROOT/etc/default/grub"
  fi
  # Point the session at the ZanOS panel, dock and wallpaper for new users.
  install -d "$CHROOT/etc/skel/.config/xfce4/xfconf/xfce-perchannel-xml"
  # A broken panel file would leave the desktop with no menu bar at all.
  if [ -f "$CHROOT/etc/skel/.config/xfce4/xfconf/xfce-perchannel-xml/xfce4-panel.xml" ]; then
    python3 -c "import sys,xml.etree.ElementTree as E; E.parse(sys.argv[1])" \
      "$CHROOT/etc/skel/.config/xfce4/xfconf/xfce-perchannel-xml/xfce4-panel.xml" \
      || { warn "panel layout is not valid XML; using the stock panel"; rm -f "$CHROOT/etc/skel/.config/xfce4/xfconf/xfce-perchannel-xml/xfce4-panel.xml"; }
  fi
  if [ -d "$CHROOT/usr/share/themes/WhiteSur-Dark-blue" ]; then
    install -d "$CHROOT/etc/skel/.config/gtk-3.0"
    printf '[Settings]\ngtk-theme-name=WhiteSur-Dark-blue\ngtk-icon-theme-name=WhiteSur\n' > "$CHROOT/etc/skel/.config/gtk-3.0/settings.ini"
  fi
  # Live session account. The live image has no user of its own, so the
  # login window would have nothing to show.
  if ! grep -q '^zanos:' "$CHROOT/etc/passwd"; then
    chroot "$CHROOT" useradd -m -s /bin/bash -G sudo,audio,video,plugdev,netdev,cdrom zanos || warn "useradd failed"
    echo 'zanos:zanos' | chroot "$CHROOT" chpasswd || warn "chpasswd failed"
  fi
  # Stop live-config from creating a second, passwordless account, and from
  # turning automatic sign-in back on (the login window must be shown).
  rm -f "$CHROOT"/lib/live/config/*user-setup* "$CHROOT"/lib/live/config/0100-lightdm
  # live-config also adds the host name to the 127.0.0.1 line in /etc/hosts.
  # Then "hostname -f" says localhost, and sendmail sleeps 60 seconds on each
  # start before it gives up on a full name. systemd sets the host name from
  # /etc/hostname already, and build.sh writes the right /etc/hosts lines.
  rm -f "$CHROOT"/lib/live/config/0020-hostname
  # live-config also signs the live user in on tty1 and starts a desktop there
  # (hook 0140-xinit). That second desktop takes the first virtual terminal, so
  # after the password the desktop could land on a screen the user cannot see.
  # Only the login window may start a desktop, and it does so on its own screen.
  rm -f "$CHROOT"/lib/live/config/0140-xinit "$CHROOT"/etc/profile.d/zz-live-config_xinit.sh
  # A normal console on tty1, even if live-config adds automatic sign-in there.
  install -d "$CHROOT/etc/systemd/system/getty@tty1.service.d"
  cat > "$CHROOT/etc/systemd/system/getty@tty1.service.d/zz-no-autologin.conf" <<'EOS'
[Service]
ExecStart=
ExecStart=-/sbin/agetty --noclear %I $TERM
EOS
  # sendmail needs a local host name line and a resolvable host name.
  grep -q '^127.0.0.1' "$CHROOT/etc/hosts" || sed -i '1i 127.0.0.1\tlocalhost' "$CHROOT/etc/hosts"
  # sendmail needs a host name with a dot, or it waits for a retry for ever.
  if ! grep -q 'zanos.local' "$CHROOT/etc/hosts"; then
    sed -i 's/^127\.0\.1\.1.*/127.0.1.1\tzanos.local zanos/' "$CHROOT/etc/hosts"
    grep -q '^127.0.1.1' "$CHROOT/etc/hosts" || printf '127.0.1.1\tzanos.local zanos\n' >> "$CHROOT/etc/hosts"
  fi
  [ -f "$CHROOT/etc/mail/local-host-names" ] || : > "$CHROOT/etc/mail/local-host-names"
  grep -q '^zanos$' "$CHROOT/etc/mail/local-host-names" 2>/dev/null || echo zanos >> "$CHROOT/etc/mail/local-host-names"

  # pure-ftpd starts from a SysV script; keep it off until the Server app asks.
  chroot "$CHROOT" update-rc.d -f pure-ftpd remove >/dev/null 2>&1 || true

  # ZanOS boot screen (Plymouth). The theme files come from the overlay; the
  # picture is generated into assets and copied here.
  install -d "$CHROOT/usr/share/plymouth/themes/zanos"
  if [ -f "$HERE/assets/boot-splash.png" ]; then
    cp -f "$HERE/assets/boot-splash.png" \
      "$CHROOT/usr/share/plymouth/themes/zanos/background.png"
  else
    warn "assets/boot-splash.png is missing; the boot screen will be blank"
  fi
  install -d "$CHROOT/etc/plymouth"
  printf '[Daemon]\nTheme=zanos\nShowDelay=0\nDeviceTimeout=8\n' > "$CHROOT/etc/plymouth/plymouthd.conf"
  chroot "$CHROOT" plymouth-set-default-theme zanos >/dev/null 2>&1 \
    || warn "could not set the ZanOS boot theme"
  # Make sure the screen is started even when nothing else pulls it in.
  if [ -f "$CHROOT/lib/systemd/system/plymouth-start.service" ]; then
    install -d "$CHROOT/etc/systemd/system/sysinit.target.wants"
    ln -sf /lib/systemd/system/plymouth-start.service \
      "$CHROOT/etc/systemd/system/sysinit.target.wants/plymouth-start.service"
  fi
  # Plymouth draws the boot screen from the start image (initramfs), not from
  # the system image. Make the start image again now that the theme is in
  # place, or the boot screen shows nothing. write_iso puts this image on the
  # ISO.
  if [ -f "$CHROOT/usr/share/plymouth/themes/zanos/background.png" ]; then
    msg "Making the start image with the ZanOS boot screen"
    # The hooks in update-initramfs want /dev, /proc and /sys.
    mount --bind /dev "$CHROOT/dev" 2>/dev/null || true
    mount -t proc proc "$CHROOT/proc" 2>/dev/null || true
    mount -t sysfs sysfs "$CHROOT/sys" 2>/dev/null || true
    chroot "$CHROOT" update-initramfs -u -k all >"$CHROOT/tmp/zanos-initramfs.log" 2>&1 \
      || warn "update-initramfs failed; the boot screen may stay black"
    umount -lf "$CHROOT/sys" 2>/dev/null || true
    umount -lf "$CHROOT/proc" 2>/dev/null || true
    umount -lf "$CHROOT/dev" 2>/dev/null || true
    kver="$(ls "$CHROOT/lib/modules" 2>/dev/null | sort -V | tail -n1)"
    # The file can be a moment behind the command, so look twice.
    found=""
    for try in 1 2 3; do
      if chroot "$CHROOT" lsinitramfs "/boot/initrd.img-$kver" 2>/dev/null |
           grep -q 'themes/zanos/background.png'; then found=1; break; fi
      sleep 2
    done
    if [ -n "$found" ]; then
      ok "boot screen is in the start image"
    else
      # The check can run before the new image is complete. The boot test is
      # the authority on this.
      skip "could not read the start image back; the boot test shows if it works"
    fi
    # Every start image must hold the CPU microcode for AMD and Intel CPUs.
    # The image is built on an Intel PC. Without the settings in
    # overlay/etc/default, the AMD microcode hook sees the Intel CPU of the
    # build PC and leaves the AMD updates out of the start image.
    for k in "$CHROOT"/boot/initrd.img-*; do
      [ -f "$k" ] || continue
      list="$(chroot "$CHROOT" lsinitramfs "/boot/$(basename "$k")" 2>/dev/null || true)"
      for u in AuthenticAMD.bin GenuineIntel.bin; do
        case "$list" in
          *"kernel/x86/microcode/$u"*)
            ok "$u is in $(basename "$k")" ;;
          *)
            die "$u is missing from $(basename "$k")" ;;
        esac
      done
    done
    rm -f "$CHROOT/tmp/zanos-initramfs.log"
  else
    warn "the ZanOS boot picture is missing; the boot screen will stay black"
  fi

  # Trust must be in place before the skeleton is copied to the home folder.
  mark_desktop_trusted

  # An account made after the build (or a launcher that changed) gets the
  # trust mark again at login.
  cat > "$CHROOT/usr/local/bin/zanos-trust-desktop" <<'EOS'
#!/bin/bash
# Mark the desktop launchers as trusted for this user. Xfce asks "Untrusted
# application launcher" until the file is executable and holds a gvfs checksum
# of itself. The image has the mark for the live account already; this covers
# an account that was made later.
# The install and upgrade icons are for the live session only. /etc/skel is
# what the installer copies for each new user, so the image must not keep the
# icons there, and an installed system must lose copies that are still around.
for name in zanos-install zanos-upgrade-image; do
  icon="/usr/share/applications/$name.desktop"
  dst="$HOME/Desktop/$name.desktop"
  if grep -qw 'boot=live' /proc/cmdline 2>/dev/null; then
    [ -f "$icon" ] && [ ! -f "$dst" ] && cp -f "$icon" "$dst"
  else
    rm -f "$dst"
  fi
done
for f in "$HOME/Desktop/"*.desktop; do
  [ -f "$f" ] || continue
  chmod 755 "$f" 2>/dev/null
  gio set -t string "$f" metadata::xfce-exe-checksum \
    "$(sha256sum "$f" | cut -d' ' -f1)" 2>/dev/null
done
exit 0
EOS
  chmod 755 "$CHROOT/usr/local/bin/zanos-trust-desktop"
  cat > "$CHROOT/etc/xdg/autostart/zanos-trust-desktop.desktop" <<'EOS'
[Desktop Entry]
Type=Application
Name=ZanOS desktop trust
Exec=/usr/local/bin/zanos-trust-desktop
OnlyShowIn=XFCE;
NoDisplay=true
EOS

  # The live account holds an older copy of the desktop files after a rebuild.
  # Copy the current ones over it, or the old panel layout stays in place.
  if [ -d "$CHROOT/home/zanos" ]; then
    cp -a "$CHROOT/etc/skel/." "$CHROOT/home/zanos/" 2>/dev/null || true
    chown -R zanos:zanos "$CHROOT/home/zanos" 2>/dev/null || true
    chmod 755 "$CHROOT/home/zanos/Desktop/"*.desktop 2>/dev/null || true
  fi

  # LightDM keeps greeter data here. Without the directory it warns at every
  # start, and the login window takes longer to come up.
  install -d -m 0755 -o lightdm -g lightdm "$CHROOT/var/lib/lightdm/data" 2>/dev/null || \
    install -d -m 0755 "$CHROOT/var/lib/lightdm/data"
  install -d -m 0750 -o root -g root "$CHROOT/var/log/lightdm"
  # The login window reads its user list straight from /etc/passwd (with
  # /etc/lightdm/users.conf). AccountsService keeps its own list and can hide
  # or delay accounts made by the installer or User Accounts, so mask its
  # daemon. LightDM then lists every normal account as /etc/passwd has it.
  systemctl --root="$CHROOT" mask accounts-daemon.service >/dev/null 2>&1 || \
    ln -sf /dev/null "$CHROOT/etc/systemd/system/accounts-daemon.service"

  # The live session signs in as zanos. Without this, live-config points the
  # automatic login at a user that does not exist and the screen stays blank.
  install -d "$CHROOT/etc/live/config.conf.d"
  cat > "$CHROOT/etc/live/config.conf.d/zanos.conf" <<'EOS'
LIVE_USERNAME="zanos"
LIVE_USERFULLNAME="ZanOS User"
EOS
  # Log reading for the live account (helpful in a virtual machine).
  chroot "$CHROOT" usermod -aG adm,systemd-journal zanos 2>/dev/null || true
  # The account may come from an earlier build, before the desktop files
  # existed, so refresh its home from the skeleton.
  if [ -d "$CHROOT/home/zanos" ]; then
    cp -a "$CHROOT/etc/skel/." "$CHROOT/home/zanos/"
    chroot "$CHROOT" chown -R zanos:zanos /home/zanos 2>/dev/null || true
    chmod 755 "$CHROOT/home/zanos/Desktop/"*.desktop 2>/dev/null || true
  fi

  # Keep the server stack off until the user starts it from Server Setup.
  # --root works without the image running, and it also drops the socket and
  # alias links that openssh and bind add; a plain rm misses those, and the
  # image then started sshd at boot with the known live password.
  systemctl --root="$CHROOT" disable apache2 mariadb named bind9 \
    ssh ssh.socket sshd sendmail pure-ftpd >/dev/null 2>&1 || true
  # Fail2Ban is not part of the server stack: it guards the sign-in in both
  # modes, so it starts at boot whatever the Server Setup mode is.
  systemctl --root="$CHROOT" enable fail2ban.service >/dev/null 2>&1 || true
  # ClamAV is in both modes too: the scan daemon and the virus database
  # updater start at boot in workstation mode and in server mode.
  systemctl --root="$CHROOT" enable clamav-daemon.service clamav-freshclam.service >/dev/null 2>&1 || true
  # Server Setup shows the Fail2Ban state, and fail2ban-client needs root, so
  # this timer writes the state to a file that the window can read.
  systemctl --root="$CHROOT" enable zanos-fail2ban-status.timer >/dev/null 2>&1 || true
  rm -f "$CHROOT"/etc/systemd/system/multi-user.target.wants/apache2.service \
        "$CHROOT"/etc/systemd/system/multi-user.target.wants/mariadb.service \
        "$CHROOT"/etc/systemd/system/multi-user.target.wants/named.service \
        "$CHROOT"/etc/systemd/system/multi-user.target.wants/ssh.service \
        "$CHROOT"/etc/systemd/system/multi-user.target.wants/pure-ftpd.service \
        "$CHROOT"/etc/systemd/system/multi-user.target.wants/sendmail.service

  # Run the ZanOS wallpaper script at login (script comes from the overlay).
  cat > "$CHROOT/etc/xdg/autostart/zanos-wallpaper.desktop" <<'EOS'
[Desktop Entry]
Type=Application
Name=ZanOS wallpaper
Exec=/usr/local/bin/zanos-wallpaper
OnlyShowIn=XFCE;
NoDisplay=true
EOS

  # Autostart the dock once per session. The ZanOS wrapper starts a fresh
  # Plank copy if it crashes or closes, and replaces any old copy.
  install -d "$CHROOT/etc/xdg/autostart"
  # The stock live image drops an installer icon on the desktop.
  rm -f "$CHROOT/etc/xdg/autostart/calamares-desktop-icon.desktop"
  cat > "$CHROOT/etc/xdg/autostart/plank.desktop" <<'EOS'
[Desktop Entry]
Type=Application
Name=Plank
Exec=/usr/local/bin/zanos-plank
OnlyShowIn=XFCE;
NoDisplay=true
X-GNOME-Autostart-enabled=true
EOS
  # Give the panel and dock the ZanOS wallpaper by default. The desktop shows
  # one folder icon: Home, the user's home folder. File System, Trash and
  # every drive, medium and network share stay hidden.
  install -d "$CHROOT/etc/skel/.config/xfce4"
  cat > "$CHROOT/etc/skel/.config/xfce4/xfconf/xfce-perchannel-xml/xfce4-desktop.xml" <<'EOS'
<?xml version="1.0" encoding="UTF-8"?>
<channel name="xfce4-desktop" version="1.0">
  <property name="backdrop" type="empty">
    <property name="screen0" type="empty">
      <property name="monitor0" type="empty">
        <property name="workspace0" type="empty">
          <property name="image-style" type="int" value="5"/>
          <property name="last-image" type="string" value="/usr/share/backgrounds/zanos/wallpaper-light.jpg"/>
        </property>
      </property>
    </property>
  </property>
  <property name="desktop-icons" type="empty">
    <property name="file-icons" type="empty">
      <property name="show-filesystem" type="bool" value="false"/>
      <property name="show-home" type="bool" value="true"/>
      <property name="show-trash" type="bool" value="false"/>
      <property name="show-removable" type="bool" value="false"/>
      <property name="show-network-removable" type="bool" value="false"/>
      <property name="show-device-removable" type="bool" value="false"/>
      <property name="show-device-fixed" type="bool" value="false"/>
      <property name="show-unknown-removable" type="bool" value="false"/>
    </property>
  </property>
</channel>
EOS
  # The live account already exists, so it gets the file from the skeleton
  # only if it is copied after the write above. Installed accounts get it
  # from /etc/skel when the installer makes them.
  install -d "$CHROOT/home/zanos/.config/xfce4/xfconf/xfce-perchannel-xml"
  cp -f "$CHROOT/etc/skel/.config/xfce4/xfconf/xfce-perchannel-xml/xfce4-desktop.xml" \
        "$CHROOT/home/zanos/.config/xfce4/xfconf/xfce-perchannel-xml/xfce4-desktop.xml"
  chown -R zanos:zanos "$CHROOT/home/zanos/.config/xfce4" 2>/dev/null || true
  ok "identity set"
}

clean_image() {
  msg "Cleaning the image"
  chroot "$CHROOT" /bin/bash -c '
    apt-get clean
    rm -rf /var/lib/apt/lists/* /var/cache/apt/* /tmp/* /root/.bash_history
    rm -f /etc/machine-id
    : > /etc/machine-id
    true'
  ok "image cleaned"
}

# Rebuild wubildr (BIOS) and grubx64.efi (UEFI) from zubi/boot/ and sign
# grubx64.efi with the ZanOS Machine Owner Key. The private key is kept out of
# the source tree. Set MOK_KEY to its path; the default is
# /root/zanos-mok/MOK.key. The boot files never come from a manual signing step.
build_boot() {
  need_root boot
  [ -f "$HERE/zubi/build-boot.sh" ] || die "zubi/build-boot.sh is missing"
  msg "Rebuilding and signing the Zubi boot files"
  bash "$HERE/zubi/build-boot.sh" \
    || die "could not build and sign the Zubi boot files; set MOK_KEY to the MOK private key"
  ok "Zubi boot files rebuilt and signed"
}

# Sign the kernels in the root file system with the ZanOS Machine Owner Key.
# A locally built kernel (for example the kernel with Android binderfs) is not
# signed by Debian, so under Secure Boot shim/GRUB must find a key that it
# trusts. The ZanOS MOK is enrolled by the Zubi first start, so signing the
# kernel with the same MOK lets Secure Boot start it. The private key stays
# outside the source tree; set MOK_KEY to its path (default
# /root/zanos-mok/MOK.key).
sign_kernel() {
  need_root pack
  local key="${MOK_KEY:-/root/zanos-mok/MOK.key}"
  local cert="$HERE/zubi/boot/MOK.cer"
  [ -f "$key" ] || die "missing MOK private key: $key (set MOK_KEY)"
  [ -f "$cert" ] || die "missing MOK certificate: $cert"
  command -v sbsign >/dev/null 2>&1 || die "sbsign missing; install sbsigntool"
  command -v sbverify >/dev/null 2>&1 || die "sbverify missing; install sbsigntool"
  local tmp k signed=0
  tmp="$(mktemp -d)"
  if ! openssl x509 -inform DER -in "$cert" -out "$tmp/MOK.pem" 2>/dev/null; then
    rm -rf "$tmp"
    die "could not read the MOK certificate $cert"
  fi
  for k in "$CHROOT"/boot/vmlinuz-*; do
    [ -f "$k" ] || continue
    if sbverify --cert "$tmp/MOK.pem" "$k" >/dev/null 2>&1; then
      skip "$(basename "$k") is already signed with the ZanOS MOK"
      continue
    fi
    msg "Signing $(basename "$k") with the ZanOS MOK"
    if ! sbsign --key "$key" --cert "$tmp/MOK.pem" --output "$k.signed" "$k"; then
      rm -rf "$tmp"
      die "could not sign $(basename "$k"); set MOK_KEY to the MOK private key"
    fi
    mv -f "$k.signed" "$k"
    if ! sbverify --cert "$tmp/MOK.pem" "$k" >/dev/null 2>&1; then
      rm -rf "$tmp"
      die "the signature on $(basename "$k") did not check"
    fi
    ok "$(basename "$k") signed with the ZanOS MOK"
    signed=1
  done
  rm -rf "$tmp"
  if [ "$signed" -eq 1 ]; then
    unmark squash
    unmark iso
  fi
}

# Fast path for small overlay changes: copy the overlay and identity files into
# the root file system again and drop the squash/ISO markers. It skips apt,
# downloads and the install_* layers, so it takes seconds instead of minutes.
# Run ./build.sh pack afterwards to write a new ISO (sign_kernel signs the
# kernel again if needed and update_efi_img runs inside write_iso).
refresh_overlay() {
  need_root overlay
  [ -d "$CHROOT" ] || die "no root file system; run ./build.sh unpack first"
  [ -f "$CHROOT/bin/bash" ] || die "root file system is missing; run ./build.sh unpack"
  apply_overlay
  apply_identity
  clean_image
  unmark squash
  unmark iso
  ok "overlay refreshed; run ./build.sh pack to write the ISO"
}

customise() {
  need_root rootfs
  [ -d "$CHROOT" ] || unpack
  [ -f "$CHROOT/bin/bash" ] || die "root file system is missing; run ./build.sh unpack"

  trap leave_chroot EXIT
  apply_overlay
  enter_chroot
  install_packages
  install_ui_extras
  install_darling
  install_freebsd
  install_compilers
  install_freebuff
  install_codium
  install_theme
  leave_chroot
  trap - EXIT

  apply_identity
  clean_image
  # The system image and the ISO are now out of date.
  unmark squash
  unmark iso
  ok "root file system customised"
}

# ------------------------------------------------------------
#  Squash and ISO
# ------------------------------------------------------------
squash() {
  mkdir -p "$ISO_DIR/live"
  if has squash && [ -f "$ISO_DIR/live/filesystem.squashfs" ]; then
    skip "system image is already compressed ($(du -h "$ISO_DIR/live/filesystem.squashfs" | cut -f1))"
    return
  fi
  need_root pack
  msg "Compressing the system image (slow step, 10-25 min)"
  rm -f "$ISO_DIR/live/filesystem.squashfs.tmp"
  mksquashfs "$CHROOT" "$ISO_DIR/live/filesystem.squashfs.tmp" \
    -comp zstd -Xcompression-level 15 -b 1M -noappend -wildcards \
    -e 'proc/*' -e 'sys/*' -e 'dev/*' -e 'tmp/*' -e 'run/*'
  mv -f "$ISO_DIR/live/filesystem.squashfs.tmp" "$ISO_DIR/live/filesystem.squashfs"
  mark squash
  ok "system image compressed"
}

# The UEFI El Torito image (boot/grub/efi.img) holds shim (bootx64.efi) and
# GRUB (grubx64.efi). Shim starts MokManager (mmx64.efi) from the same folder
# when a Machine Owner Key is pending (MokNew). The image from the base ISO has
# no room for MokManager, so rebuild the image with space for all three files.
update_efi_img() {
  local img="$ISO_DIR/boot/grub/efi.img"
  local dir new
  [ -f "$img" ] || { warn "boot/grub/efi.img is missing; MokManager is not in the UEFI boot image"; return; }
  if mdir -i "$img" -b ::/EFI/boot 2>/dev/null | grep -qi 'mmx64\.efi'; then
    ok "MokManager (mmx64.efi) is in the UEFI boot image"
    return
  fi
  if [ ! -f "$HERE/zubi/boot/mmx64.efi" ]; then
    warn "zubi/boot/mmx64.efi is missing; MokManager is not added to the UEFI boot image"
    return
  fi
  if ! command -v mformat >/dev/null 2>&1 || ! command -v mcopy >/dev/null 2>&1; then
    warn "mtools (mformat, mcopy) is missing; MokManager is not added to the UEFI boot image"
    return
  fi
  dir="$(mktemp -d)"
  new="$img.new"
  rm -f "$new"
  if mcopy -o -s -i "$img" ::/EFI "$dir/" 2>/dev/null &&
     mcopy -o -s -i "$img" ::/boot "$dir/" 2>/dev/null &&
     cp -f "$HERE/zubi/boot/mmx64.efi" "$dir/EFI/boot/mmx64.efi" &&
     mformat -i "$new" -C -T 16384 -h 64 -s 32 -c 8 :: &&
     mcopy -o -s -i "$new" "$dir/EFI" "$dir/boot" ::/; then
    mv -f "$new" "$img"
    ok "MokManager (mmx64.efi) added to the UEFI boot image"
  else
    rm -f "$new"
    warn "could not rebuild boot/grub/efi.img; MokManager is not added to the UEFI boot image"
  fi
  rm -rf "$dir"
}

# Make sure a start image outside the chroot (a live ISO image) holds the CPU
# microcode for AMD and Intel CPUs. The Debian live base start image has only
# the Intel microcode. When a file is missing, add one early start archive in
# front with the missing microcode files; the kernel reads it first.
ensure_microcode() {
  local initrd="$1" list have_amd=0 have_intel=0 tmp
  [ -f "$initrd" ] || return 0
  list="$(lsinitramfs "$initrd" 2>/dev/null || true)"
  case "$list" in *kernel/x86/microcode/AuthenticAMD.bin*) have_amd=1;; esac
  case "$list" in *kernel/x86/microcode/GenuineIntel.bin*) have_intel=1;; esac
  if [ "$have_amd" = 1 ] && [ "$have_intel" = 1 ]; then
    ok "AMD and Intel microcode are in $(basename "$initrd")"
    return 0
  fi
  command -v cpio >/dev/null 2>&1 || die "cpio is missing; cannot add microcode to $(basename "$initrd")"
  tmp="$(mktemp -d)"
  mkdir -p "$tmp/root/kernel/x86/microcode"
  if [ "$have_amd" = 0 ]; then
    if ls "$CHROOT"/usr/lib/firmware/amd-ucode/*.bin >/dev/null 2>&1; then
      find "$CHROOT/usr/lib/firmware/amd-ucode/." -maxdepth 1 -type f -print0 |
        LC_ALL=C sort -z | xargs -0 -r cat > "$tmp/root/kernel/x86/microcode/AuthenticAMD.bin"
    fi
  fi
  if [ "$have_intel" = 0 ]; then
    rm -f "$CHROOT/tmp/zanos-ucode.cpio"
    chroot "$CHROOT" iucode_tool -q --write-earlyfw=/tmp/zanos-ucode.cpio /usr/lib/firmware/intel-ucode >/dev/null 2>&1 || true
    if [ -s "$CHROOT/tmp/zanos-ucode.cpio" ]; then
      mkdir -p "$tmp/intel"
      (cd "$tmp/intel" && cpio -idmu --quiet) < "$CHROOT/tmp/zanos-ucode.cpio" >/dev/null 2>&1 || true
      cp -f "$tmp/intel/kernel/x86/microcode/GenuineIntel.bin" "$tmp/root/kernel/x86/microcode/GenuineIntel.bin" 2>/dev/null || true
    fi
    rm -f "$CHROOT/tmp/zanos-ucode.cpio"
  fi
  if [ ! -s "$tmp/root/kernel/x86/microcode/AuthenticAMD.bin" ] &&
     [ ! -s "$tmp/root/kernel/x86/microcode/GenuineIntel.bin" ]; then
    rm -rf "$tmp"
    die "could not build the microcode archive for $(basename "$initrd")"
  fi
  (cd "$tmp/root" && find . -type f -print0 | LC_ALL=C sort -z |
    cpio --null -R 0:0 -H newc -o --quiet) > "$tmp/early.cpio"
  rm -rf "$tmp/root" "$tmp/intel"
  if [ ! -s "$tmp/early.cpio" ]; then
    rm -rf "$tmp"
    die "could not build the microcode archive for $(basename "$initrd")"
  fi
  cat "$tmp/early.cpio" "$initrd" > "$initrd.tmp" && mv -f "$initrd.tmp" "$initrd"
  rm -rf "$tmp"
  list="$(lsinitramfs "$initrd" 2>/dev/null || true)"
  case "$list" in
    *kernel/x86/microcode/AuthenticAMD.bin*) ;;
    *) die "AuthenticAMD.bin is missing from $(basename "$initrd")" ;;
  esac
  case "$list" in
    *kernel/x86/microcode/GenuineIntel.bin*) ;;
    *) die "GenuineIntel.bin is missing from $(basename "$initrd")" ;;
  esac
  ok "AMD and Intel microcode added to $(basename "$initrd")"
}

write_iso() {
  if has iso && [ -f "$OUT" ]; then
    skip "ISO is already built ($(du -h "$OUT" | cut -f1))"
    return
  fi
  need_root pack
  msg "Applying ISO names and boot titles"
  [ -d "$ISO_DIR/.disk" ] && printf 'ZanOS 1.3 (Northern Lights)\n' > "$ISO_DIR/.disk/info"
  local f
  for f in "$ISO_DIR"/boot/grub/grub.cfg "$ISO_DIR"/isolinux/*.cfg; do
    [ -f "$f" ] || continue
    sed -i \
      -e 's/Live system (amd64 fail-safe mode)/ZanOS 1.3 (Northern Lights) - safe graphics/g' \
      -e 's/Live system (amd64)/ZanOS 1.3 (Northern Lights) - live desktop/g' \
      -e 's/Start \^installer/Install ZanOS 1.3/g' \
      -e 's/Start installer with \^speech synthesis/Install ZanOS 1.3 with speech/g' \
      -e 's/ZanOS 1\.0/ZanOS 1.3/g' \
      -e 's/ZanOS 1\.1/ZanOS 1.3/g' \
      -e 's/ZanOS 1\.2/ZanOS 1.3/g' \
      -e 's/Debian GNU\/Linux/ZanOS 1.3/g' \
      -e 's/debian-live/ZanOS/g' \
      "$f"
  done
  # Replace the stock boot splash with the ZanOS wallpaper.
  if [ -f "$ISO_DIR/isolinux/splash.png" ] && [ -f "$HERE/assets/wallpaper-dark.jpg" ]; then
    python3 - "$HERE/assets/wallpaper-dark.jpg" "$ISO_DIR/isolinux/splash.png" <<'EOS' || warn "could not replace the boot splash"
import sys
from PIL import Image
src, dst = sys.argv[1], sys.argv[2]
img = Image.open(src).convert("RGB").resize((640, 480))
img.save(dst, "PNG")
EOS
  fi

  local mbr="/usr/lib/ISOLINUX/isohdpfx.bin"
  [ -f "$mbr" ] || mbr="/usr/lib/syslinux/mbr/isohdpfx.bin"
  [ -f "$mbr" ] || die "isohdpfx.bin missing; install syslinux-common"

  # Use the kernel and the start image from the root file system, not the
  # ones that came with the base ISO. The base start image has no Plymouth,
  # so the boot screen stays black. The boot menus name both the plain and
  # the versioned files, so write both.
  local kver
  # Prefer a kernel that has Android binderfs (needed by Waydroid). Fall
  # back to the newest version if none is marked.
  kver=""
  for d in "$CHROOT"/lib/modules/*; do
    [ -d "$d" ] || continue
    v="$(basename "$d")"
    if grep -q "^CONFIG_ANDROID_BINDERFS=y" "$CHROOT/boot/config-$v" 2>/dev/null; then
      kver="$v"
      break
    fi
  done
  [ -z "$kver" ] && kver="$(ls "$CHROOT/lib/modules" 2>/dev/null | sort -V | tail -n1)"
  if [ -n "$kver" ] && [ -f "$CHROOT/boot/initrd.img-$kver" ] &&
     [ -f "$CHROOT/boot/vmlinuz-$kver" ]; then
    cp -f "$CHROOT/boot/initrd.img-$kver" "$ISO_DIR/live/initrd.img-$kver"
    cp -f "$CHROOT/boot/vmlinuz-$kver" "$ISO_DIR/live/vmlinuz-$kver"
    ok "kernel and start image copied from the image ($kver) (versioned files only; the generic /live/vmlinuz and /live/initrd.img stay live-capable)"
  fi

  # Every start image on the ISO must carry both CPU microcode updates.
  # The Debian live base start image has only the Intel microcode.
  local img
  for img in "$ISO_DIR"/live/initrd.img-*; do
    [ -f "$img" ] || continue
    ensure_microcode "$img"
  done

  # Keep the generic live-boot files live-capable. A previous build (or the
  # base image) may have left the Zubi kernel there, whose initrd has no
  # live-boot scripts and panics in initramfs. Restore them from a kernel that
  # is not the Zubi one.
  live_kver=""
  for f in "$ISO_DIR"/live/vmlinuz-*; do
    [ -f "$f" ] || continue
    cand="$(basename "$f")"
    cand="${cand#vmlinuz-}"
    [ "$cand" = "$kver" ] && continue
    live_kver="$cand"
  done
  if [ -n "$live_kver" ] && [ -f "$ISO_DIR/live/vmlinuz-$live_kver" ] && \
     [ -f "$ISO_DIR/live/initrd.img-$live_kver" ]; then
    cp -f "$ISO_DIR/live/vmlinuz-$live_kver" "$ISO_DIR/live/vmlinuz"
    cp -f "$ISO_DIR/live/initrd.img-$live_kver" "$ISO_DIR/live/initrd.img"
    ok "generic live files restored from $live_kver"
  else
    warn "no live kernel found; the generic /live files are left unchanged"
  fi
  [ -f "$ISO_DIR/live/initrd.img" ] && ensure_microcode "$ISO_DIR/live/initrd.img"

  # The license file ships at the top of the ISO and in the Zubi folder.
  if [ -f "$HERE/LICENSE.md" ]; then
    cp -f "$HERE/LICENSE.md" "$ISO_DIR/LICENSE.md"
    ok "LICENSE.md added to the ISO"
  else
    warn "LICENSE.md is missing; the ISO will not include the license file"
  fi

  # Place the Secure Boot (MOK) public certificate in the root of the ISO so it
  # can be found and enrolled into the firmware key store. The private key is
  # not shipped.
  if [ -f "$HERE/zubi/boot/MOK.cer" ]; then
    cp -f "$HERE/zubi/boot/MOK.cer" "$ISO_DIR/MOK.cer"
    ok "MOK.cer added to the ISO root"
  fi
  if [ -f /root/zanos-mok/MOK.crt ]; then
    cp -f /root/zanos-mok/MOK.crt "$ISO_DIR/MOK.crt"
    ok "MOK.crt added to the ISO root"
  fi
  # Never ship the private signing key, even if an old build left it there.
  rm -f "$ISO_DIR/MOK.key" "$ISO_DIR/MOK.pem"

  # The Zubi programs and boot files ship on the ISO in the folder /zubi, so
  # a Windows user can install, remove and resize ZanOS from the ISO itself.
  if [ -f "$HERE/zubi/Install-ZanOS.exe" ] && [ -f "$HERE/zubi/Uninstall-ZanOS.exe" ] &&
     [ -f "$HERE/zubi/Resize-ZanOS.exe" ]; then
    msg "Adding the Zubi programs to the ISO (zubi/)"
    rm -rf "$ISO_DIR/zubi"
    mkdir -p "$ISO_DIR/zubi/boot"
    cp -f "$HERE/zubi/Install-ZanOS.exe" "$HERE/zubi/Uninstall-ZanOS.exe" \
          "$HERE/zubi/Resize-ZanOS.exe" \
          "$HERE/zubi/README.txt" "$HERE/zubi/build-boot.sh" "$ISO_DIR/zubi/"
    if [ -f "$HERE/LICENSE.md" ]; then
      cp -f "$HERE/LICENSE.md" "$ISO_DIR/zubi/LICENSE.md"
    fi
    cp -f "$HERE/zubi/boot/SOURCES.txt" "$HERE/zubi/boot/grubx64.efi" \
          "$HERE/zubi/boot/install.cfg" "$HERE/zubi/boot/wubildr" \
          "$HERE/zubi/boot/wubildr-bootstrap.cfg" "$HERE/zubi/boot/wubildr.cfg" \
          "$HERE/zubi/boot/wubildr.mbr" "$HERE/zubi/boot/shimx64.efi" \
          "$HERE/zubi/boot/mmx64.efi" "$HERE/zubi/boot/MOK.cer" \
          "$HERE/zubi/boot/sbat.csv" "$HERE/zubi/boot/grub-2.14-ntfs-lockdown.patch" \
          "$ISO_DIR/zubi/boot/"
    ok "Zubi programs added to the ISO in zubi/"
  else
    warn "zubi/Install-ZanOS.exe, Uninstall-ZanOS.exe or Resize-ZanOS.exe is missing; run zubi/build-zubi.sh; the ISO will not include Zubi"
  fi

  # Shim looks for MokManager in the UEFI boot image; add it so Secure Boot
  # can show MokManager when a key is pending (MokNew).
  update_efi_img

  msg "Building the hybrid ISO (BIOS + UEFI)"
  rm -f "$OUT.tmp"
  xorriso -as mkisofs \
    -r -J -joliet-long -l -iso-level 3 \
    -isohybrid-mbr "$mbr" -partition_offset 16 \
    -c isolinux/boot.cat \
    -b isolinux/isolinux.bin -no-emul-boot -boot-load-size 4 -boot-info-table \
    -eltorito-alt-boot -e boot/grub/efi.img -no-emul-boot -isohybrid-gpt-basdat \
    -V "ZanOS-1.3-amd64" \
    -o "$OUT.tmp" "$ISO_DIR"
  mv -f "$OUT.tmp" "$OUT"
  mark iso

  msg "Done"
  ls -lh "$OUT"
  sha256sum "$OUT" | tee "$OUT.sha256"
  printf '\nWrite it to a USB stick with:\n  sudo dd if=%s of=/dev/sdX bs=8M status=progress\n' "$OUT"
}

pack() {
  has unpack || die "nothing to pack; run ./build.sh unpack first"
  [ -d "$CHROOT" ] || die "no root file system; run ./build.sh unpack"
  sign_kernel
  squash
  build_boot
  write_iso
}

# ------------------------------------------------------------
#  Status, clean
# ------------------------------------------------------------
status() {
  local s state extra
  printf 'ZanOS build state\n'
  printf '  work folder : %s\n' "$WORK"
  printf '  base ISO    : %s\n' "$([ -f "$BASE_FILE" ] && du -h --apparent-size "$BASE_FILE" | cut -f1 || echo 'not downloaded')"
  printf '  rootfs      : %s\n' "$([ -d "$CHROOT" ] && du -sh "$CHROOT" | cut -f1 || echo 'not unpacked')"
  printf '  output ISO  : %s\n' "$([ -f "$OUT" ] && du -h --apparent-size "$OUT" | cut -f1 || echo 'not built')"
  printf '\n  step        state\n'
  for s in "${STAGE_NAMES[@]}"; do
    if has "$s"; then state="done  $(cat "$STATE/$s")"; else state="pending"; fi
    printf '  %-11s %s\n' "$s" "$state"
  done
  printf '\n  Re-run ./build.sh all to continue. Use --force to redo.\n'
}

clean_work() {
  keep_iso="$1"
  rm -rf "$STATE" "$CHROOT" "$ISO_DIR" "$OUT" "$OUT.sha256" "$OUT.tmp" "$ISO_DIR"/live/filesystem.squashfs.tmp 2>/dev/null || true
  if [ "$keep_iso" != "keep" ]; then rm -f "$BASE_FILE" "$BASE_FILE.part"; fi
  msg "Cleaned. Kept the base ISO: $([ -f "$BASE_FILE" ] && echo yes || echo no)"
}

# ------------------------------------------------------------
#  Main
# ------------------------------------------------------------
parse_args "$@"

case "$CMD" in
  all|unpack|rootfs|packages|pack|status) check_state ;;
esac

if [ "$FORCE" = "1" ]; then
  case "$CMD" in
    status|clean|distclean) ;;
    *)
      msg "Forcing a rebuild: clearing markers and generated files"
      rm -rf "$STATE" "$OUT" "$OUT.sha256" "$OUT.tmp"
      ;;
  esac
fi

case "$CMD" in
  deps)     host_deps ;;
  fetch)    fetch ;;
  unpack)   unpack ;;
  rootfs|packages) customise ;;
  overlay)  refresh_overlay ;;
  boot)     build_boot ;;
  pack)     pack ;;
  status)   status ;;
  clean)    clean_work keep ;;
  distclean) clean_work all ;;
  all)      host_deps; fetch; unpack; customise; pack ;;
  help|-h|--help) sed -n '2,40p' "$0" ;;
  *)        die "unknown step: $CMD (try ./build.sh help)" ;;
esac
