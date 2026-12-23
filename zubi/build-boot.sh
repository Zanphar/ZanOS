#!/bin/bash
# Rebuild zubi/boot/wubildr (BIOS core) and zubi/boot/grubx64.efi (UEFI core)
# from the GRUB configuration files in this folder, then sign grubx64.efi
# with the ZanOS Machine Owner Key (MOK) so Secure Boot can start it.
#
# GRUB 2.14 does not register its NTFS driver in lockdown mode (UEFI Secure
# Boot). Zubi keeps root.disk and the install files on the Windows NTFS disk,
# so the UEFI core is built from the official GRUB 2.14 source with
# boot/grub-2.14-ntfs-lockdown.patch, which lets the NTFS driver work in
# lockdown mode, as it did in older GRUB releases. The built GRUB tree is kept
# in GRUB_BUILD_DIR (default /root/grub-build) and reused. The BIOS core uses
# the distribution i386-pc modules (BIOS does not use lockdown).
#
# Run on Debian/Ubuntu (as root) with: grub-common grub-pc-bin build-essential
# bison flex gettext pkg-config libdevmapper-dev libfuse3-dev libfreetype-dev
# libefivar-dev libefiboot-dev liblzma-dev uuid-dev python3 sbsigntool openssl
# curl tar patch
# The MOK private key stays outside the source tree. Set MOK_KEY to its path;
# the default is /root/zanos-mok/MOK.key. The matching certificate is
# zubi/boot/MOK.cer (set MOK_CERT to use another file).
# The ntldr-img MBR helper (zubi/boot/wubildr.mbr) comes from WubiUEFI; see
# zubi/boot/SOURCES.txt.
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
BOOT="$HERE/boot"
MOK_KEY="${MOK_KEY:-/root/zanos-mok/MOK.key}"
MOK_CERT="${MOK_CERT:-$BOOT/MOK.cer}"
GRUB_VERSION="2.14"
GRUB_URL="https://ftp.gnu.org/gnu/grub/grub-$GRUB_VERSION.tar.xz"
GRUB_TARBALL_SHA256="bc8d3c73535b8838d8c8e2654d73edc4e6ae8c8acdb45d5df5dc9a1547446d43"
GRUB_SRC_DIR="${GRUB_SRC_DIR:-/root/grub-$GRUB_VERSION}"
GRUB_TARBALL="${GRUB_TARBALL:-/root/grub-$GRUB_VERSION.tar.xz}"
GRUB_BUILD_DIR="${GRUB_BUILD_DIR:-/root/grub-build}"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT

die() { echo "$*" >&2; exit 1; }

# Check the signing tools and files first, so a missing key stops the build
# before it writes new boot files.
for tool in sbsign sbverify openssl; do
  command -v "$tool" >/dev/null 2>&1 ||
    die "Missing $tool. Install sbsigntool openssl (Debian/Ubuntu)."
done
if [ ! -f "$MOK_KEY" ]; then
  echo "Missing MOK private key: $MOK_KEY" >&2
  echo "Set MOK_KEY to the path of the key that matches $MOK_CERT." >&2
  exit 1
fi
if [ ! -f "$MOK_CERT" ]; then
  echo "Missing MOK certificate: $MOK_CERT" >&2
  exit 1
fi

PC_MKIMAGE="${PC_MKIMAGE:-grub-mkimage}"
PC_MODDIR="${PC_MODDIR:-/usr/lib/grub/i386-pc}"
EFI_MKIMAGE="$GRUB_BUILD_DIR/efi/grub-mkimage"
EFI_MODDIR="$GRUB_BUILD_DIR/efi/grub-core"

# The BIOS core does not use lockdown (so its NTFS driver works with the
# distribution modules); it uses the distribution i386-pc modules.
command -v "$PC_MKIMAGE" >/dev/null 2>&1 ||
  die "Missing grub-mkimage. Install grub-common grub-pc-bin (Debian/Ubuntu)."
[ -f "$PC_MODDIR/ntfs.mod" ] && [ -f "$PC_MODDIR/lnxboot.img" ] ||
  die "Missing GRUB i386-pc modules in $PC_MODDIR. Install grub-pc-bin (Debian/Ubuntu)."

# Build GRUB 2.14 from source with the NTFS lockdown patch, once.
if [ ! -x "$EFI_MKIMAGE" ] || [ ! -f "$EFI_MODDIR/ntfs.mod" ]; then
  for tool in gcc make bison flex python3 pkg-config curl tar patch; do
    command -v "$tool" >/dev/null 2>&1 ||
      die "Missing $tool. Install build-essential bison flex gettext pkg-config libdevmapper-dev libfuse3-dev libfreetype-dev libefivar-dev libefiboot-dev liblzma-dev uuid-dev python3 sbsigntool openssl (Debian/Ubuntu)."
  done
  if [ ! -d "$GRUB_SRC_DIR" ]; then
    if [ ! -f "$GRUB_TARBALL" ]; then
      echo "Downloading GRUB $GRUB_VERSION source..."
      curl -fsSL -o "$GRUB_TARBALL" "$GRUB_URL"
    fi
    echo "$GRUB_TARBALL_SHA256  $GRUB_TARBALL" | sha256sum -c - >/dev/null ||
      die "GRUB source tarball has the wrong SHA-256: $GRUB_TARBALL"
    rm -rf "$GRUB_SRC_DIR"
    tar -xf "$GRUB_TARBALL" -C "$(dirname "$GRUB_SRC_DIR")"
  fi
  if grep -q "grub_is_lockdown" "$GRUB_SRC_DIR/grub-core/fs/ntfs.c"; then
    patch -p1 -d "$GRUB_SRC_DIR" < "$BOOT/grub-$GRUB_VERSION-ntfs-lockdown.patch"
  fi
  echo "Building GRUB $GRUB_VERSION (UEFI) with the NTFS lockdown patch..."
  rm -rf "$GRUB_BUILD_DIR/efi"
  mkdir -p "$GRUB_BUILD_DIR/efi"
  (
    cd "$GRUB_BUILD_DIR/efi"
    "$GRUB_SRC_DIR/configure" --target=x86_64 --with-platform=efi \
      --disable-werror --disable-nls --enable-grub-mkfont=no \
      --enable-grub-mount=no > configure.log 2>&1
    make -j"$(nproc)" > make.log 2>&1
  ) || {
    tail -n 30 "$GRUB_BUILD_DIR/efi/configure.log" "$GRUB_BUILD_DIR/efi/make.log" 2>/dev/null || true
    die "GRUB UEFI build failed"
  }
  [ -x "$EFI_MKIMAGE" ] && [ -f "$EFI_MODDIR/ntfs.mod" ] ||
    die "GRUB build did not make grub-mkimage"
fi

# Make the small tar disk that holds wubildr.cfg. GRUB reads it as (memdisk).
tar --format=ustar -cf "$WORK/wubildr.tar" -C "$BOOT" wubildr.cfg

# Core modules common to BIOS and UEFI.
MODS_COMMON="part_msdos part_gpt fat ntfs ext2 ntfscomp iso9660 loopback search linux boot echo test gzio normal memdisk tar configfile sleep probe"
MODS_BIOS="$MODS_COMMON biosdisk minicmd cat cpuid chain halt help ls reboot font gfxterm gettext true vbe vga all_video video_bochs video_cirrus"
MODS_EFI="$MODS_COMMON minicmd cat cpuid chain halt help ls reboot font gfxterm gettext true efi_gop png all_video video_bochs video_cirrus"

# BIOS core: lnxboot.img lets the Windows boot manager start it as wubildr.
"$PC_MKIMAGE" -O i386-pc -d "$PC_MODDIR" -c "$BOOT/wubildr-bootstrap.cfg" \
    -m "$WORK/wubildr.tar" -o "$WORK/core.img" $MODS_BIOS
cat "$PC_MODDIR/lnxboot.img" "$WORK/core.img" > "$BOOT/wubildr"
chmod 644 "$BOOT/wubildr"

# UEFI core. It includes the SBAT metadata from sbat.csv, so shim can load it
# with Secure Boot on.
"$EFI_MKIMAGE" -O x86_64-efi -d "$EFI_MODDIR" -c "$BOOT/wubildr-bootstrap.cfg" \
    -m "$WORK/wubildr.tar" -s "$BOOT/sbat.csv" -o "$WORK/grubx64.efi" $MODS_EFI

# Sign the UEFI core. shim only starts a GRUB that has a valid signature from
# an enrolled key (the ZanOS MOK) and SBAT data. sbsign needs a PEM
# certificate, so convert MOK.cer (DER) for the signing step.
openssl x509 -inform DER -in "$MOK_CERT" -out "$WORK/MOK.pem"
sbsign --key "$MOK_KEY" --cert "$WORK/MOK.pem" \
    --output "$BOOT/grubx64.efi" "$WORK/grubx64.efi"
chmod 644 "$BOOT/grubx64.efi"

# Stop if the signature does not check against the shipped certificate.
sbverify --cert "$WORK/MOK.pem" "$BOOT/grubx64.efi" >/dev/null

echo "Built and signed $BOOT/wubildr and $BOOT/grubx64.efi"
ls -l "$BOOT/wubildr" "$BOOT/grubx64.efi"
