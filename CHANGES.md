# ZanOS change log

This file records every known change to ZanOS, newest first. It lists the
completed changes and gives the rules for future changes and updates.

## How to record a future change

1. Put new work under **Unreleased** at the top, or under a new date section
   when the work is finished.
2. Use the date format `YYYY-MM-DD`. Use one bullet for each change.
3. Say what changed and why. Name the files or folders that changed.
4. When a change makes a new ISO, add these items to the entry:
   - the new ISO SHA-256 hash, size and build date;
   - the updates to `README.md`, `site/download.html`, `dist/*.sha256` and
     `site/downloads/*.sha256`;
   - the result of `tools/check-site-hashes.sh`.
5. When a change makes a new Zubi package, record its new SHA-256 hash too. For
   the source archive, record that its hash is in its `.sha256` file; the archive
   contains this file, so a fixed hash here would go stale at once.
6. Move the **Unreleased** items under the release date when the ISO is built.
7. Keep this file in simple English. Do not delete old entries.
8. The scripts keep the **Current artifacts (automatic)** block under
   **Unreleased** in step with the ISO, the Zubi ZIP and the source archive.
   `tools/update-changes.py` writes this block; `tools/make-zubi-zip.py`,
   `distro.sh`, `distro.bat` and `tools/check-site-hashes.sh` run it. Do not
   edit the block by hand. Still add the change bullets yourself for every
   change, without waiting for a request.

## Unreleased

### QEMU boot smoke test for the ISO

- Added `tools/smoke-iso.sh`. It pulls each `/live/initrd.img*` start image from the ISO and checks with `lsinitramfs` that it holds `kernel/x86/microcode/AuthenticAMD.bin` and `kernel/x86/microcode/GenuineIntel.bin`. Then it starts the live kernel and live start image from the ISO in QEMU twice, with the AMD CPU model `EPYC` and the Intel CPU model `Skylake-Client`, and checks that the kernel starts, the early start shell opens and `/proc/cpuinfo` shows the right CPU vendor. It does no full live boot, so it takes about one minute. Ran it against the current `ZanOS-1.3-amd64-workstation-server.iso` (SHA-256 `83cc0e802e8367391169dd8d82ca1077ca7e2d5d9ef15d0b877fcd5b9ab36633`): all three start images hold both microcode files, and the AMD and Intel boots pass. Also booted the same ISO live from a USB stick on the real AMD laptop (Ryzen 7 6800HS): `journalctl -k -b` shows `microcode: Updated early from: 0x0a404102` and `microcode: Current revision: 0x0a404107`. The `Transient Scheduler Attacks: Vulnerable: Clear CPU buffers attempted, no microcode` line in that log is a separate CPU status, not a failed update; it appears also with the newer microcode. No artifact changed, so the hashes are the same.

<!-- artifacts:start -->
<!-- Written by tools/update-changes.py. Do not edit this block by hand. -->
- **Current artifacts (automatic).**
  - ZanOS ISO: `ZanOS-1.3-amd64-workstation-server.iso`, 7,384,301,568 bytes (6.88 GiB), built 28 Dec 2026, SHA-256 `83cc0e802e8367391169dd8d82ca1077ca7e2d5d9ef15d0b877fcd5b9ab36633`.
  - Zubi package: `ZanOS-Zubi.zip`, 2,952,723 bytes (2884 KB), SHA-256 `3d665edccc4af7581126afe11450a16a9f37fba5e222b8972836116e67a213fd`.
  - Source archive: `ZanOS-1.3-source.tar.gz`, 10,390,944,365 bytes (9.68 GiB); its SHA-256 is in `site/downloads/ZanOS-1.3-source.tar.gz.sha256`.
<!-- artifacts:end -->

## 2026-12-28

### AMD and Intel microcode in every start image, and a guard for it

- `overlay/etc/initramfs-tools/hooks/zz-cpu-microcode` (new): a hook that runs last when `update-initramfs` makes a start image. It checks the early archive for `kernel/x86/microcode/AuthenticAMD.bin` and `GenuineIntel.bin` and adds each missing file, whatever CPU is in the PC and whatever the settings in `/etc/default/amd64-microcode` and `/etc/default/intel-microcode` say. So a package update, config reset or start-image rebuild on an AMD or Intel PC cannot remove the microcode again.
- The live desktop and safe graphics boot entries on the ISO use `/live/initrd.img-6.12.117+deb13-amd64` from the Debian live base ISO. That start image held only the Intel microcode. `build.sh` now calls `ensure_microcode` for every `/live/initrd.img-*` file and for the generic `/live/initrd.img`, and adds both microcode files in a small early start archive in front when one is missing. The start-image check after `update-initramfs` also stops the build with an error (`die`) on a missing microcode file instead of only a warning.
- Rebuilt `ZanOS-1.3-amd64-workstation-server.iso` with `bash ./build.sh overlay` and `bash ./build.sh pack` in WSL: 7,384,301,568 bytes (6.88 GiB), built 28 Dec 2026, SHA-256 `83cc0e802e8367391169dd8d82ca1077ca7e2d5d9ef15d0b877fcd5b9ab36633` (was `d2e83f46cc6e1e6b0df2f3e20db690475a751ae2378afd9f1895662da8a92a2a`). The build log shows `AMD and Intel microcode added to initrd.img-6.12.117+deb13-amd64`, `AMD and Intel microcode are in initrd.img-6.12.122+deb13-amd64` and `AMD and Intel microcode are in initrd.img`. Checked with `lsinitramfs` on the three `/live/initrd.img*` files extracted from the ISO: each holds `kernel/x86/microcode/AuthenticAMD.bin` and `GenuineIntel.bin`. Copied the ISO to `dist/` and `site/downloads/`; updated the ISO `.sha256` files, `zubi/iso.sha256`, `site/download.html` and `README.md`.
- Rebuilt `site/downloads/ZanOS-Zubi.zip` with the new `zubi/iso.sha256`: 2,952,723 bytes (2.8 MB), SHA-256 `3d665edccc4af7581126afe11450a16a9f37fba5e222b8972836116e67a213fd` (was `8e5be78e17666c3940c687b464c5493292a97435f25354da675a9a0e713fd884`). `tools/make-zubi-zip.py` updated the Zubi hash on `site/download.html` and the automatic block in `CHANGES.md`.
- Rebuilt `site/downloads/ZanOS-1.3-source.tar.gz` with `bash distro.sh` in WSL so the archive holds `zz-cpu-microcode`, `ensure_microcode` in `build.sh`, the updated docs and this change log: 10,390,944,365 bytes (9.68 GiB); SHA-256 `a2f83ed8b9fe0e86a1def84cfc83e5549a65ad63ad409cf858f54681baae3032` is in `site/downloads/ZanOS-1.3-source.tar.gz.sha256`. Updated the hash and size on `site/download.html`, the size in `README.md` and the automatic block in `CHANGES.md`; `sha256sum -c` and `gzip -t` pass and `tools/check-site-hashes.sh` reports OK.

### Zubi old-install cleanup and start diagnostics

- `zubi/src/zanos-zubi.cpp`: the uninstaller now finds and removes every ZanOS boot entry in the Windows and firmware menus by description or loader path, including old `ZanOS 1.1` and `ZanOS 1.2` entries and entries without a saved GUID. It always tries to remove `\EFI\ZanOS`, removes old `wubildr`, `wubildr.mbr` and `ZanOS.install.lock` files on the install drive and `C:`, removes `C:\ProgramData\ZanOS` logs, and deletes the old `SOFTWARE\ZanOS` key and the 32-bit `WOW6432Node` uninstall key. Rebuilt `zubi/Install-ZanOS.exe` (SHA-256 `f51a18d810442e55df23f0c5a1a2e193c0fb4acda2a542e63877061cc8c8c76e`), `zubi/Uninstall-ZanOS.exe` (`68de3ca5cea87a98517241de038777352af125a945317ab36d1ed53d89b32221`) and `zubi/Resize-ZanOS.exe` (`8a1979f535ae08809b3868cd070e03e43d41803c686df4dd74a99b4209e68343`) with `zubi/build-zubi.sh`; the self-tests pass.
- Rebuilt `ZanOS-1.3-amd64-workstation-server.iso` with `bash ./build.sh pack` in WSL: 7,384,301,568 bytes (6.88 GiB), built 28 Dec 2026, SHA-256 `d2e83f46cc6e1e6b0df2f3e20db690475a751ae2378afd9f1895662da8a92a2a` (was `552ca5156857690bdd68944823c44adb4cde08b52dcbb9288da904be927909c4`). Checked with `xorriso` that `/zubi/Install-ZanOS.exe`, `/zubi/Uninstall-ZanOS.exe` and `/zubi/Resize-ZanOS.exe` in the ISO match the files in `zubi/`. Copied the ISO to `dist/` and `site/downloads/`; updated the ISO `.sha256` files, `zubi/iso.sha256`, `site/download.html` and `README.md`.
- Rebuilt `site/downloads/ZanOS-Zubi.zip` with the new programs and `zubi/iso.sha256`: 2,952,723 bytes (2.8 MB), SHA-256 `8e5be78e17666c3940c687b464c5493292a97435f25354da675a9a0e713fd884`. `tools/make-zubi-zip.py` updated the Zubi hash on `site/download.html` and the automatic block in `CHANGES.md`.
- Rebuilt `site/downloads/ZanOS-1.3-source.tar.gz` with `bash distro.sh` in WSL so the archive holds the new Zubi programs, `zubi/iso.sha256`, docs and this change log: 10,390,929,400 bytes (9.68 GiB); SHA-256 `be2c7531d2763dfc0aad23951ab7003385040232940e5a68fb8e7aa1c2a0827e` is in `site/downloads/ZanOS-1.3-source.tar.gz.sha256`. Updated the hash and size on `site/download.html`, the size in `README.md` and the automatic block in `CHANGES.md`; `sha256sum -c` and `gzip -t` pass and `tools/check-site-hashes.sh` reports OK.
- `zubi/src/zanos-zubi.cpp`: the 1.3 installer now removes an old Zubi install that never made `C:\ZanOS\disks\root.disk` (such as an old 1.2 install left by a failed first start) before it copies the new files, so old `ZanOS 1.2` boot entries, EFI files and read-only files do not stay. The uninstaller now removes all ZanOS boot entries and the EFI folder also when the old registry record is missing, accepts `ZanOS 1.1`/`ZanOS 1.2` descriptions, clears read-only, hidden and system attributes, does not descend into junctions, retries deletes, and reports the file it cannot remove without leaving the registry and boot entries behind. Rebuilt `zubi/Install-ZanOS.exe` (SHA-256 `f93a8399c1900acfcd6490badd47703c4bee6a2dc5b996fbc095090de771770e`), `zubi/Uninstall-ZanOS.exe` (`2e655e8b151d7188d923d61b652c76846d0a9498b4d97bdd103347f3138ff3d8`) and `zubi/Resize-ZanOS.exe` (`fd6480bcb1d51aad47c577111c6daa5868b3c20fe9ea0ab28e3a2c65191c07f6`) with `zubi/build-zubi.sh`; the self-tests pass.
- `overlay/etc/initramfs-tools/scripts/local-top/zz-zubi`: when the Windows disk does not open and no log file exists, the error text on the screen now also lists the block devices and their file systems and the last 20 kernel lines, so the AMD PC failure can be read or photographed.
- `zubi/README.txt`, `README.md`, `site/docs.html`: added the old 1.1/1.2 Zubi install cleanup and uninstaller notes.
- Cause of the AMD Zubi fault on this PC: `C:\ZanOS` was an old 1.2 install (from an old disc), its `install\initrd.img` held only `GenuineIntel.bin`, and its first start never made `root.disk`. The 1.3 ISO's `live\initrd.img-6.12.122+deb13-amd64` holds both `AuthenticAMD.bin` and `GenuineIntel.bin`.
- Rebuilt `ZanOS-1.3-amd64-workstation-server.iso` with `bash ./build.sh overlay` and `bash ./build.sh pack` in WSL: 7,384,301,568 bytes (6.88 GiB), built 28 Dec 2026, SHA-256 `552ca5156857690bdd68944823c44adb4cde08b52dcbb9288da904be927909c4` (was `21fe78b8253464b5729538f7754ddc30c6f611cae5761cf2317d8a862b38b500`). Checked with `xorriso` that `/zubi/Install-ZanOS.exe`, `/zubi/Uninstall-ZanOS.exe`, `/zubi/Resize-ZanOS.exe` and `/zubi/README.txt` in the ISO match the files in `zubi/`, and with `unmkinitramfs` that `/live/initrd.img-6.12.122+deb13-amd64` holds `AuthenticAMD.bin`, `GenuineIntel.bin` and the new `zz-zubi` error text. Copied the ISO to `dist/` and `site/downloads/`; updated `dist/ZanOS-1.3-amd64-workstation-server.iso.sha256`, `site/downloads/ZanOS-1.3-amd64-workstation-server.iso.sha256`, `zubi/iso.sha256`, `site/download.html` and `README.md`. Updated the ISO build date to 28 Dec 2026 in `README.md`, `site/download.html` and `site/index.html`.
- Rebuilt `site/downloads/ZanOS-Zubi.zip` with the new programs, `zubi/README.txt` and `zubi/iso.sha256`: 2,949,252 bytes (2.8 MB), SHA-256 `73ffe8f8fb5f7057d447d4f9b27241796446ff3fe1cb6a677a3de0781756f018`. `tools/make-zubi-zip.py` updated the Zubi hash on `site/download.html` and the automatic block in `CHANGES.md`.
- Rebuilt `site/downloads/ZanOS-1.3-source.tar.gz` with `bash distro.sh` in WSL so the archive holds the new Zubi programs, `zubi/README.txt`, the new `zz-zubi`, docs and this change log: 10,390,929,576 bytes (9.68 GiB); SHA-256 `6e047f5f29fe33d2379ecfa5a4339ec17c5a5774df230d745cf43a65ca01110d` is in `site/downloads/ZanOS-1.3-source.tar.gz.sha256`. Updated the hash and size on `site/download.html`, the size in `README.md` and the automatic block in `CHANGES.md`; `sha256sum -c` and `gzip -t` pass and `tools/check-site-hashes.sh` reports OK.

### AMD CPU start and AMD microcode in the start image

- `site/download.html`: added an "AMD CPU start fix" card to the "What is new in 1.3" list. Rebuilt `site/downloads/ZanOS-1.3-source.tar.gz` with `bash distro.sh` in WSL so the archive holds the new card, the updated hash on the download page and this note. The new size and hash are in the automatic block below and in `site/downloads/ZanOS-1.3-source.tar.gz.sha256`.
- `overlay/etc/default/amd64-microcode` (new): sets `AMD64UCODE_INITRAMFS=early`, so `update-initramfs` always puts the AMD CPU microcode (`kernel/x86/microcode/AuthenticAMD.bin`) into every start image. With the package default (`auto`), the `amd64_microcode` hook looks at the CPU of the build PC, saw the Intel CPU of this PC and left the AMD updates out. The start images of earlier builds held only `GenuineIntel.bin`, so AMD CPUs started without microcode updates; a test boot with an AMD CPU model showed `Speculative Return Stack Overflow: Vulnerable: Safe RET, no microcode`. `overlay/etc/default/intel-microcode` (new): sets `IUCODE_TOOL_INITRAMFS=early` and `IUCODE_TOOL_SCANCPUS=no`, so the Intel microcode for all processor models is in every start image, also when the image is built on an AMD PC.
- `build.sh`: after `update-initramfs`, the rootfs step now checks every `/boot/initrd.img-*` for `kernel/x86/microcode/AuthenticAMD.bin` and `GenuineIntel.bin` and prints `ok` or a warning for each.
- `overlay/usr/local/sbin/zanos-zubi-update-grub`: removed `quiet splash $vt_handoff` from the Zubi boot menu it writes, so the "ZanOS Zubi" messages and the error text show on the screen when a Zubi start fails instead of only the shell prompt. `zubi/boot/install.cfg` (first start) had no quiet or splash already.
- `overlay/etc/initramfs-tools/scripts/local-top/zz-zubi`: the "The Windows disk with /ZanOS was not found" error now also says that a SATA or NVMe controller in RAID mode (AMD RAID or Intel RST/VMD) hides the disk, and to set it to AHCI, start Windows, shut it down fully and try again.
- Checked the Zubi start with an AMD CPU model (`-cpu EPYC`, TCG, no KVM) and the ZanOS 1.3 kernel and start image in QEMU: the script found `/dev/vda1`, attached `/dev/loop0` and the installed system booted. Earlier Zubi tests ran on the Intel CPU of this PC only. The real-hardware AMD start was not tested here; the AMD PC still has to show if the problem is gone.
- Updated `README.md`, `zubi/README.txt` and `site/docs.html` with the RAID/AHCI note and the visible Zubi boot messages.
- Cleaned the WSL build tree with `bash ./build.sh distclean` and rebuilt everything from a new Debian 13.8.0 live base ISO with `bash ./build.sh all`. The build log shows `ok` for each step: build tools, base ISO, extracted ISO, root file system, overlay, 120 packages, Darling, FreeBSD layer, compilers, Freebuff, VSCodium, themes, the boot screen, `AuthenticAMD.bin` and `GenuineIntel.bin` in `initrd.img-6.12.117+deb13-amd64` and `initrd.img-6.12.122+deb13-amd64`, the ZanOS MOK kernel signatures, the system image, the Zubi boot files and the ISO steps. Rebuilt `zubi/Install-ZanOS.exe`, `zubi/Uninstall-ZanOS.exe` and `zubi/Resize-ZanOS.exe` with `zubi/build-zubi.sh`; the `Resize-ZanOS.exe --selftest` check passes.
- Rebuilt `ZanOS-1.3-amd64-workstation-server.iso`: 7,384,301,568 bytes (6.88 GiB), built 27 Dec 2026, SHA-256 `21fe78b8253464b5729538f7754ddc30c6f611cae5761cf2317d8a862b38b500` (was `2d4d43e8c31abbd3c84470df6120728eb50ac3e0a60c86026150d9062121ec84`). Checked with `xorriso` and `lsinitramfs` that `/live/initrd.img-6.12.122+deb13-amd64` in the ISO holds `kernel/x86/microcode/AuthenticAMD.bin` and `GenuineIntel.bin`. The generic `/live/initrd.img` and `/live/initrd.img-6.12.117+deb13-amd64` come from the Debian live base ISO and hold only `GenuineIntel.bin`, as in earlier builds. Copied the ISO to `dist/` and `site/downloads/` and checked it with `sha256sum -c`; updated `dist/ZanOS-1.3-amd64-workstation-server.iso.sha256`, `site/downloads/ZanOS-1.3-amd64-workstation-server.iso.sha256`, `zubi/iso.sha256`, `site/download.html` and `README.md`.
- Rebuilt `site/downloads/ZanOS-Zubi.zip` with the new `zubi/iso.sha256` and the rebuilt Zubi programs: 2,946,180 bytes (2.8 MB), SHA-256 `b40a7bf3df1d9d363ef915aa2a8fb50bf405c986836564e7ad363d1fece49edd`. `tools/check-site-hashes.sh` reports OK.
- Rebuilt `site/downloads/ZanOS-1.3-source.tar.gz` with `bash distro.sh` in WSL from the cleaned tree. New size: 10,390,914,018 bytes (9.68 GiB); its SHA-256 `e8686eccddb1d5ba73a43d3af74a7c77561596fcab45c5a3fe104f0b01d5eb33` is in `site/downloads/ZanOS-1.3-source.tar.gz.sha256`. Updated the source hash on `site/download.html`, the size in `README.md` and the automatic block in `CHANGES.md`; `sha256sum -c` passes on the copy in `site/downloads/`.

### Version 1.3 bump

- Bumped the ZanOS version from 1.2 to 1.3 across the image, Zubi, docs, site and build scripts. Updated `overlay/etc/os-release`, `overlay/etc/lsb-release`, `overlay/etc/calamares/branding/zanos/branding.desc`, `overlay/usr/share/zanos/welcome.html`, `overlay/usr/share/plymouth/themes/zanos/zanos.plymouth`, `overlay/usr/share/man/man1/zanos.1`, `overlay/usr/share/applications/zanos-install.desktop`, `overlay/usr/local/sbin/zanos-zubi-update-grub`, `zubi/src/zanos-zubi.cpp`, `zubi/README.txt`, `zubi/_finish_rootdisk.sh`, `zubi/_make_installed_rootdisk.sh`, `assets/make-splash.py` and `assets/make-installer.py`. Updated `build.sh`, `README.md`, `LICENSE.md`, `packages.list`, `AGENTS.md`, `site/index.html`, `site/docs.html`, `site/download.html`, `distro.sh`, `distro.bat`, `tools/boot-qemu.sh`, `tools/boot-splash.sh`, `tools/check-dist-iso.sh`, `tools/check-sha256-paths.sh`, `tools/check-site-hashes.sh`, `tools/darling-cli-check.sh`, `tools/login-check.sh`, `tools/release.sh`, `tools/update-changes.py` and `tools/verify-iso.sh`. Renamed the build outputs to `ZanOS-1.3-amd64-workstation-server.iso` and `ZanOS-1.3-source.tar.gz`.
- Regenerated `assets/boot-splash.png`, `assets/installer-welcome.png` and the three installer slides with `assets/make-splash.py` and `assets/make-installer.py`, so the boot screen and installer welcome text say ZanOS 1.3.
- Rebuilt `zubi/Install-ZanOS.exe`, `zubi/Uninstall-ZanOS.exe` and `zubi/Resize-ZanOS.exe` with `bash zubi/build-zubi.sh`; all 33 self-test checks pass. New program SHA-256: `Install-ZanOS.exe` `00c0f9b7e83385ec0d095296661f782db00e69fe87b2e51a8380c7fc6c0480df`, `Uninstall-ZanOS.exe` `8dc9ed3ee9c7bd00b45abaf3d1955eb5528bb53666db80438eae48d3dd00ffba`, `Resize-ZanOS.exe` `208ea134a488a2afbfd61e26802fe35db11bd6aa89a19b6cfdd3c823009bc804`. Artifact rebuild and hash updates are in the bullets below.
- Rebuilt `ZanOS-1.3-amd64-workstation-server.iso` with `bash ./build.sh overlay` and `bash ./build.sh pack` in WSL, so the image holds the 1.3 version strings and the new boot and installer pictures. New ISO: 7,384,301,568 bytes (6.88 GiB), built 27 Dec 2026, SHA-256 `d9e1d897ee744686e49767ae6d4487c74707afaeee00645f339a0928767a2c92`. Checked with `xorriso` that `/zubi/Install-ZanOS.exe` and `/zubi/Resize-ZanOS.exe` in the ISO match the rebuilt programs, that `/boot/grub/grub.cfg` and `/.disk/info` show ZanOS 1.3, and that `/etc/os-release` and `/etc/lsb-release` in the system image show 1.3. Copied the ISO to `dist/` and `site/downloads/` and checked both with `sha256sum -c`; renamed the hash files to `dist/ZanOS-1.3-amd64-workstation-server.iso.sha256` and `site/downloads/ZanOS-1.3-amd64-workstation-server.iso.sha256`; updated `zubi/iso.sha256`, `site/download.html` and `README.md`.
- Rebuilt `site/downloads/ZanOS-Zubi.zip` with the new programs and `iso.sha256`: 2,946,002 bytes (2.8 MB), SHA-256 `75a26903ebff13078cc6990938364fcaf7bb4f533355a50b6caf301961d81fe1`. Updated the Zubi hash on `site/download.html`.
- Rebuilt `site/downloads/ZanOS-1.3-source.tar.gz` with `bash distro.sh` in WSL. New size: 10,391,590,429 bytes (9.68 GiB); its SHA-256 `eb47cbc9a8e0c6d962c0ac26d7e38c83e98d6b7725fa68a7194fe48f9c7c263f` is in `site/downloads/ZanOS-1.3-source.tar.gz.sha256`. Updated the source hash and size on `site/download.html`, the size in `README.md`, and the automatic block in `CHANGES.md`.

### Zubi installer uses the ZanOS logo

- `zubi/install.ico`: replaced the generic green download-arrow icon with the ZanOS logo (`assets/zanos-logo.png`), with sizes 16, 24, 32, 48, 64, 128 and 256 pixels. Rebuilt `zubi/Install-ZanOS.exe`, `zubi/Uninstall-ZanOS.exe` and `zubi/Resize-ZanOS.exe` with `bash zubi/build-zubi.sh`; all 33 self-test checks pass. New program SHA-256: `Install-ZanOS.exe` `501acf677e6610fc5af6acbea6f7608094a5e7cfb9be5aa0efc1f80d8cae46d0`, `Uninstall-ZanOS.exe` `604c7e3f925b8e47969cd4780f23adeb56fffe2fe95bda03ea0cd3a50e1acb65`, `Resize-ZanOS.exe` `ef30da49c245a5088a122f592a9ed9d924e8500a6b67c7866e8700506b6cd432`.
- Rebuilt `ZanOS-1.2-amd64-workstation-server.iso` with `bash build.sh pack` in WSL (the system image was unchanged). New ISO: 7,384,301,568 bytes (6.88 GiB), built 27 Dec 2026, SHA-256 `f036c6411d834a86045571ad937fa4f42221dbff547c032398a3d644c77db713` (was `ebce92afcd4bd6c0a3d1e022867085cac789add507e1263177358056df61bf26`). Checked with `xorriso` that `/zubi/Install-ZanOS.exe` and `/zubi/Resize-ZanOS.exe` in the ISO match the rebuilt programs. Copied the ISO to `dist/` and `site/downloads/` and checked both with `sha256sum -c`; updated `dist/ZanOS-1.2-amd64-workstation-server.iso.sha256`, `site/downloads/ZanOS-1.2-amd64-workstation-server.iso.sha256`, `zubi/iso.sha256`, `site/download.html` and `README.md`.
- Rebuilt `site/downloads/ZanOS-Zubi.zip` with the new programs and `iso.sha256`: 2,946,001 bytes (2.8 MB), SHA-256 `84bb0e68299cb4ee4758a7f7ef914e08b19e37761a2ed11df575087e50f92d46`. Updated the Zubi hash on `site/download.html`.
- Rebuilt `site/downloads/ZanOS-1.2-source.tar.gz` with `bash distro.sh` in WSL. New size: 10,391,589,033 bytes (9.68 GiB); its SHA-256 `e1e547affc36ce0387cc68e7759e2f09ba75bdd709e04d15ca26717423435c85` is in `site/downloads/ZanOS-1.2-source.tar.gz.sha256`. Updated the source hash and size on `site/download.html`, the size in `README.md`, and the automatic block in `CHANGES.md`.

### Resize-ZanOS self-test covers error paths

- `zubi/src/zanos-zubi.cpp`: added error-path checks to `Resize-ZanOS.exe --selftest` for a missing install folder, a read-only `zubi.conf` and low free space. `DoResize` now calls `DoResizeEx`, which takes a free-space value for the test, so the low-space check runs without a full drive. The new checks confirm the error message and that nothing changed: the config keeps its size, `root.disk` keeps its size, and no `resize.pending`, `resize.lock` or `.tmp` file is left. Rebuilt `zubi/Install-ZanOS.exe`, `zubi/Uninstall-ZanOS.exe` and `zubi/Resize-ZanOS.exe` with `bash zubi/build-zubi.sh`; all 33 self-test checks pass. New program SHA-256: `Install-ZanOS.exe` `edc1bb3301d4f4790036f2e8dfafdc53144de7db4d1a4358f8b7e9abd6040bda`, `Uninstall-ZanOS.exe` `d8480e5e580d73b4e9c9ed089583bafc335a98567e08ccbc0e42a9e2237be5c7`, `Resize-ZanOS.exe` `0098952776fd0a95b015235710589eba805ba117056b29d7462bae38f6bbc6b0`.
- Rebuilt `ZanOS-1.2-amd64-workstation-server.iso` with `bash build.sh pack` in WSL (the system image was unchanged). New ISO: 7,384,301,568 bytes (6.88 GiB), built 27 Dec 2026, SHA-256 `f036c6411d834a86045571ad937fa4f42221dbff547c032398a3d644c77db713` (was `6fefe05e611cd0bf244c74c5bc5babf3aafc0872706f4b13a1c30d364f4d5960`). Checked with `xorriso` that `/zubi/Resize-ZanOS.exe` in the ISO matches the rebuilt program (`0098952776fd0a95b015235710589eba805ba117056b29d7462bae38f6bbc6b0`) and that `/zubi/README.txt` matches. Copied the ISO to `dist/` and `site/downloads/` and checked both with `sha256sum -c`; updated `dist/ZanOS-1.2-amd64-workstation-server.iso.sha256`, `site/downloads/ZanOS-1.2-amd64-workstation-server.iso.sha256`, `zubi/iso.sha256`, `site/download.html` and `README.md`.
- Rebuilt `site/downloads/ZanOS-Zubi.zip` with the new programs and `iso.sha256`: 2,941,465 bytes (2.8 MB), SHA-256 `92c17c9e30af3dd0e2f916bfeb9af8a8d4d6cbacbcb5b05b9e8e78e4023e6467`. Updated the Zubi hash on `site/download.html`.
- Rebuilt `site/downloads/ZanOS-1.2-source.tar.gz` with `bash distro.sh` in WSL. New size: 10,391,578,065 bytes (9.68 GiB); its SHA-256 `4f10667a916316fa97512fb145f4bd96c884fb1956ce194454ea8d31dd29bbaf` is in `site/downloads/ZanOS-1.2-source.tar.gz.sha256`. Updated the source hash and size on `site/download.html`, the size in `README.md`, and the automatic block in `CHANGES.md`.

### CharlieWARE link in README.md uses valid Markdown

- Fixed the CharlieWARE SOFTWARE link in `README.md` from `(text)[url]` to `[text](url)`, so it renders as a link.

### Source archive rebuilt with the Resize-ZanOS changes

- Rebuilt `site/downloads/ZanOS-1.2-source.tar.gz` with `bash distro.sh`, so the archive holds the fixed `zubi/src/zanos-zubi.cpp`, the rebuilt `zubi/Install-ZanOS.exe`, `zubi/Uninstall-ZanOS.exe` and `zubi/Resize-ZanOS.exe`, the updated `build.sh`, `zubi/README.txt`, `README.md`, `site/docs.html`, `site/download.html`, `site/index.html`, the new `zubi/iso.sha256` and this change log. The new source archive size is 10,391,569,599 bytes (9.68 GiB); its SHA-256 `2ed1136c5113994484928ea0eed826232ee831233059bdc7b305ed8f0ba6870c` is in `site/downloads/ZanOS-1.2-source.tar.gz.sha256` (the archive cannot hold its own final hash). Updated the hash and size on `site/download.html`, the size in `README.md`, and the automatic block in `CHANGES.md`; `sha256sum -c` and `gzip -t` pass.

### Resize-ZanOS reads and changes a Zubi install correctly

- `zubi/src/zanos-zubi.cpp`: fixed `Resize-ZanOS.exe`. It read `size_mb` from `C:\ZanOS\zubi.conf` as MB but used it as GB, so the window showed a wrong size and refused every resize as "shrinking". It now reads the size from `C:\ZanOS\disks\root.disk`, and from `zubi.conf` only before the first start (the first start removes `zubi.conf`). It writes the new size to `zubi.conf` when that file exists, grows `root.disk` when it exists, and writes `C:\ZanOS\resize.pending` only when `root.disk` grew. It now checks free space on the drive that holds the install, not always C:. Config read and write use UTF-8, so the full name and password keep their characters, and the config update replaces only the `size_mb=` line. It fails with a clear message when `root.disk` and `zubi.conf` are both missing. Added `--install-dir PATH` for a different Zubi folder. Expanded the `Resize-ZanOS.exe --selftest` checks to read, change and grow a test install (the disk test uses a sparse file). Rebuilt `zubi/Install-ZanOS.exe`, `zubi/Uninstall-ZanOS.exe` and `zubi/Resize-ZanOS.exe` with `bash zubi/build-zubi.sh`; the resize self-test passes.
- `README.md`, `zubi/README.txt`, `site/docs.html`: updated the resize notes for the size file, growth marker, first start and the copy of `Resize-ZanOS.exe` on the ISO.

### Resize-ZanOS on the ZanOS ISO

- `build.sh`: the ISO `zubi/` folder now also gets `Resize-ZanOS.exe`; it was left out before. The ISO build checks for all three programs. `zubi/build-zubi.sh` lists all three output files. `tools/make-zubi-zip.py` docstring names all three programs.
- Rebuilt `ZanOS-1.2-amd64-workstation-server.iso` with `./build.sh pack` (the system image was unchanged; the ISO was rewritten with the new `zubi/` files). New ISO: 7,384,301,568 bytes (6.88 GiB), built 27 Dec 2026, SHA-256 `6fefe05e611cd0bf244c74c5bc5babf3aafc0872706f4b13a1c30d364f4d5960` (was `e9f708415b3c5ed46ee41bad43838b6402aea90bcada5937604e5f9b44dd3c4d`). Checked with `xorriso` that the ISO `zubi/` folder holds `Resize-ZanOS.exe` (SHA-256 `456a2e10b54ea49910771cb44112f46745b73269b96d2a425d2cc7ff39131b6b`, same as the rebuilt program) and the updated `README.txt`. Copied it to `dist/` and `site/downloads/` (both hashes match); updated `dist/ZanOS-1.2-amd64-workstation-server.iso.sha256`, `site/downloads/ZanOS-1.2-amd64-workstation-server.iso.sha256`, `zubi/iso.sha256`, `site/download.html`, `site/index.html`, `README.md` and `zubi/README.txt` (size 6.88 GiB, 7,384,301,568 bytes). Rebuilt `site/downloads/ZanOS-Zubi.zip` with the new programs and `iso.sha256`: 2,937,336 bytes (2.8 MB), SHA-256 `252c9afa6da20488fe62fc90881b705ddce75195e67ce0bab19e0321b891c789`. Updated the Zubi hash on `site/download.html` and the Zubi asset on the GitHub release. `tools/check-site-hashes.sh` reports OK.

### Source archive rebuilt with the new screenshots

- Rebuilt `site/downloads/ZanOS-1.2-source.tar.gz` with `bash distro.sh`, so the archive holds the new screenshots (`shots/zanos-desktop.png`, `shots/app-drawer.png`, `shots/menu-bar.png`), the new site pictures (`site/img/desktop.jpg`, `site/img/drawer.jpg`), the new installer slide `assets/installer-slide-2.png`, the new ISO hash in `site/download.html` and `README.md`, this change log and the updated docs. The new source archive size is 10,390,884,541 bytes (9.68 GiB); its SHA-256 is in `site/downloads/ZanOS-1.2-source.tar.gz.sha256` (the archive cannot hold its own final hash). Updated the hash and size on `site/download.html`, the size in `README.md`, and the automatic block in `CHANGES.md`; `sha256sum -c` and `gzip -t` pass.

### ISO rebuilt with the new screenshots

- Regenerated `assets/installer-slide-2.png` with `assets/make-installer.py`, so the installer slide shows the new desktop screenshot with the fixed top bar. Rebuilt `ZanOS-1.2-amd64-workstation-server.iso` with `./build.sh overlay` and `./build.sh pack`, so the ISO holds the new installer slide, the top bar fix and the overlay changes. New ISO: 7,377,076,224 bytes (6.87 GiB), built 27 Dec 2026, SHA-256 `e9f708415b3c5ed46ee41bad43838b6402aea90bcada5937604e5f9b44dd3c4d` (was `fd500fd657e92a8123c4f6b77c3124bda21cdb35ae6c96cacd96573922a2ddde`). Copied it to `dist/` and `site/downloads/` (both hashes match); updated `dist/ZanOS-1.2-amd64-workstation-server.iso.sha256`, `site/downloads/ZanOS-1.2-amd64-workstation-server.iso.sha256`, `zubi/iso.sha256`, `site/download.html`, `README.md` and the release notes. Rebuilt `site/downloads/ZanOS-Zubi.zip` with the new `iso.sha256`: 2,921,124 bytes (2.8 MB), SHA-256 `313b6cdae0dc94ba4ec9886200fd9e5482e84cb6402eb81c67a917fbaf719723`. Updated the Zubi hash on `site/download.html` and the Zubi asset on the GitHub release.

### New screenshots with the fixed top bar

- Replaced the stale desktop pictures with new screenshots from the current 1.2 ISO, taken in a QEMU test machine after sign-in: the top bar shows the ZanOS logo, the App Drawer grid icon and the focused program's menus, with no "Menu" or "No items" text. New files: `shots/zanos-desktop.png` (the desktop), `shots/app-drawer.png` (the App Drawer grid) and `shots/menu-bar.png` (a terminal window with its menus in the top bar). Updated `site/img/desktop.jpg` and `site/img/drawer.jpg` from the same screenshots, so the home page, the gallery and the ZanBar card on `site/download.html` show the fixed bar. The source archive is not rebuilt yet; it still holds the older pictures.

### Source archive rebuilt with the Zubi README fix

- Rebuilt `site/downloads/ZanOS-1.2-source.tar.gz` with `bash distro.sh`, so the archive holds the fixed `zubi/README.txt`, the new Zubi ZIP hash in `site/download.html`, this change log and the updated `README.md`. The new source archive size is 10,418,232,872 bytes (9.70 GiB); its SHA-256 is in `site/downloads/ZanOS-1.2-source.tar.gz.sha256` (the archive cannot hold its own final hash). Updated the hash and size on `site/download.html`, the size in `README.md`, and the automatic block in `CHANGES.md`; `sha256sum -c` and `gzip -t` pass.

### Zubi README sizes and file list

- `zubi/README.txt`: the ISO size said 5.7 GiB; it now says 6.87 GiB (7,377,076,224 bytes), the size of the current image. The copy step said about 5.2 GB; the system image `filesystem.squashfs` is 6,278,033,408 bytes (about 5.85 GiB), so it now says about 6.3 GB. Added `Resize-ZanOS.exe` and `boot\wubildr-bootstrap.cfg` to the "Files in this folder" list, which left them out, and fixed the indentation of the `boot\sbat.csv` line. Checked the rest: the 1.2 names and the other numbers (20 GB free, 24 GB default disk, 2 BitLocker restarts, 48-digit key, password 1, GRUB 2.14) are current.
- Rebuilt `site/downloads/ZanOS-Zubi.zip` with `tools/make-zubi-zip.py`: 2,921,124 bytes (2.8 MB), SHA-256 `0354127895ec184bb20f0bc64207fb38fe394d0791b772a997359a0c89fb2e72`. Updated the hash and size on `site/download.html`, the Zubi asset on the GitHub release, and the automatic block in `CHANGES.md`.

### Upgrade ZanOS says when it finds a Zubi install

- Decision: Zubi installs (ZanOS inside Windows) stay out of the Upgrade ZanOS list. They live in one disk image file on the NTFS disk (`C:\ZanOS\disks\root.disk`), not on a disk partition, so the partition copy in `zanos-image-upgrade-apply` does not apply. Package and kernel updates on Zubi use **System Upgrade** inside that ZanOS.
- `overlay/usr/local/bin/zanos-image-upgrade`: the window now checks for `/host/ZanOS`. When it finds a Zubi install and no disk install, it shows a warning banner and tells the user to start that ZanOS and use **System Upgrade**. When disk installs exist too, the note adds a sentence that the Zubi install is not listed and where to update it.
- `README.md`, `site/docs.html`, `zubi/README.txt` and `overlay/usr/share/man/man1/zanos.1` (Upgrade ZanOS and Zubi sections): say the same. The manual page also now names `Install-ZanOS.exe` and `Uninstall-ZanOS.exe` (it still said `.cmd`).

- Rebuilt `ZanOS-1.2-amd64-workstation-server.iso` with `./build.sh overlay` and `./build.sh pack`, so the ISO holds the new Upgrade ZanOS window, the manual page and the overlay changes. New ISO: 7,377,076,224 bytes (6.87 GiB), built 27 Dec 2026, SHA-256 `fd500fd657e92a8123c4f6b77c3124bda21cdb35ae6c96cacd96573922a2ddde` (was `1d03d0de7cf7376b9e245cfcb841dca8d6471c7c2263f19b438d7f0f939abb98`). Copied it to `dist/` and `site/downloads/` (both hashes match); updated `dist/ZanOS-1.2-amd64-workstation-server.iso.sha256`, `site/downloads/ZanOS-1.2-amd64-workstation-server.iso.sha256`, `zubi/iso.sha256`, `site/download.html` and `README.md`. Rebuilt `site/downloads/ZanOS-Zubi.zip` with the new `iso.sha256` and `zubi/README.txt`: 2,921,066 bytes (2.8 MB), SHA-256 `9d56897daff7516a2fb3980966e1e9dab89eae96f1b5c281466ef9f478bd24e0`.
- Rebuilt `site/downloads/ZanOS-1.2-source.tar.gz` with `bash distro.sh`, so the archive holds the new window, `build.sh` overlay step, the moved `tools/boot-qemu.sh`, the download page section and this change log. New source archive: 10,412,232,305 bytes (9.70 GiB); its SHA-256 `52b800c57ce7f209aad18820c020358afb967d64936cd2d38c8af17d43b77080` is in `site/downloads/ZanOS-1.2-source.tar.gz.sha256`. Updated the hash and size on `site/download.html`, the size in `README.md`, and the automatic block in `CHANGES.md`; `sha256sum -c` and `gzip -t` pass.

### Fast overlay refresh step

- `build.sh`: added `./build.sh overlay`. It runs `apply_overlay`, `apply_identity` and `clean_image` on the unpacked root file system, drops the `squash` and `iso` markers, and skips apt and the downloaded layers. Run `./build.sh pack` afterwards to write the ISO. Measured in the WSL build tree: about 1 minute 11 seconds, against about 25 minutes for `rootfs` + `pack`. It is documented in the header help and in the README section "Build an image yourself".

### Project root cleanup, part 2

- Removed the old scripts that pointed at `/home/zanphar/ZanOS/work/rootfs`: `prepkernel.sh`, `buildkernel.sh`, `instkernel.sh`, `instdeps.sh`, `postinstall.sh`, `cleanbuild.sh`, `checksrc.sh` and `pack.sh`. Nothing in the project refers to them. Moved `boot-qemu.sh` to `tools/boot-qemu.sh` and fixed its root folder lookup; removed the empty `ex/` folder.

### Release notes on the download page

- `site/download.html`: added a "What is new in 1.2" section with four cards: Compiz desktop effects, the ZanOS installer look, the ZanOS logo at sign-in, and the top bar with Repair/Reinstall and ClamAV.

### CI checks script syntax

- `.github/workflows/check-site-hashes.yml`: added two steps before the hash check. **Check the shell script syntax** runs `bash -n` on the root `*.sh`, `tools/*.sh`, `zanbar/*.sh`, `zubi/*.sh` and the shell scripts in `overlay/usr/local/bin/` (scripts whose first line names Python go to `py_compile` instead). **Check the Python script syntax** runs `python3 -m py_compile` on `tools/*.py`, `assets/*.py` and the root `*.py` helpers. A syntax error now fails the workflow in seconds instead of after a long ISO or source rebuild. Ran the same commands locally: all scripts pass.

### Tidy project root

- Removed old one-off scripts from the project root that nothing uses: `sq.sh`, `sq2.sh` to `sq7.sh`, `sqlevel15.sh`, `fix.sh`, `fix2.sh`, `inspect.sh`, `inspect2.sh` and `tmp-darling-deps.sh`. They pointed at the old `/home/zanphar/ZanOS` and `/root/zanos-build` paths. Removed the stray test screenshots `shot-dl-final.png`, `shot-ed-final.png` and `shot-ed-final2.png` from the root (the source archive already left out `shot-*.png`; they only lived in git). No file in the project refers to them; `tools/` files and the build scripts (`build.sh`, `distro.sh`, `distro.bat`, `tools/*.sh`) stay.
- Rebuilt `site/downloads/ZanOS-1.2-source.tar.gz` with `bash distro.sh`, so the archive no longer holds those files. New source archive: 10,412,136,660 bytes (9.70 GiB), which is 3 MB more than the old archive because gzip blocks shift when file content changes; the archive holds 16 files fewer. Its SHA-256 `4a4c82aa5fcb93e11a844cf86097ba65312c1ffc845ddd60734e9b7a546310ee` is in `site/downloads/ZanOS-1.2-source.tar.gz.sha256`. Updated the hash and size on `site/download.html`, the size in `README.md`, and the automatic block in `CHANGES.md`; `sha256sum -c` and `gzip -t` pass, and the archive root has none of the removed files.

### Top bar no longer says "Menu No items"

- The desktop top bar showed **Menu No items** just after sign-in. Two causes: the Whisker Menu button had `show-button-title=true`, so the word "Menu" sat next to the ZanOS logo even though the layout comment says logo only; and the App Drawer launcher item pointed to `zanos-drawer.desktop`, which had `NoDisplay=true`, so the Xfce panel launcher rejected it and showed "No items". Set `show-button-title=false` and the App Drawer `show-label=false` in `overlay/etc/skel/.config/xfce4/xfconf/xfce-perchannel-xml/xfce4-panel.xml` and in the ZanBar copy, and removed `NoDisplay=true` from `overlay/usr/share/applications/zanos-drawer.desktop` and the ZanBar copy. `zanos-drawer` now skips its own entry (command `zanos-drawer`) so the App Drawer grid does not list itself; the App Drawer now appears in the menu as a normal program. Checked in a QEMU boot of the rebuilt ISO: the bar shows the logo, the grid icon and the focused-app menus, with no "Menu" or "No items" text. Rebuilt `site/downloads/ZanBar.zip` with `tools/make-zanbar-zip.py`: 9,525 bytes (9 KB), SHA-256 `75fc6738fd7eed270b799380d23b6967b31883911461bb7cc86bcef71a0bdeb2`, and updated the hash on `site/download.html`.
- Rebuilt `ZanOS-1.2-amd64-workstation-server.iso` on the WSL Ubuntu build host with `./build.sh rootfs` and `./build.sh pack`, so the ISO holds the fixed panel layout and desktop entry. New ISO: 7,377,076,224 bytes (6.87 GiB), built 27 Dec 2026, SHA-256 `1d03d0de7cf7376b9e245cfcb841dca8d6471c7c2263f19b438d7f0f939abb98` (was `f984f0e4a1f261d577f6aeaf98e57f37736777b8d6c3d91e8d39eb43097ebafd`). Copied it to `dist/` and `site/downloads/` (both hashes match); updated `dist/ZanOS-1.2-amd64-workstation-server.iso.sha256`, `site/downloads/ZanOS-1.2-amd64-workstation-server.iso.sha256`, `zubi/iso.sha256`, `site/download.html`, `site/index.html` and `README.md` (hash and build date 27 Dec 2026). Rebuilt `site/downloads/ZanOS-Zubi.zip` with the new `iso.sha256`: 2,921,046 bytes (2.8 MB), SHA-256 `cd7db59d08fae10facc565fcc5ca5bc4b994828469dee105ab13a63966e33547`.

- Rebuilt `site/downloads/ZanOS-1.2-source.tar.gz` with `bash distro.sh`, so the archive holds the top bar fix, the Compiz recovery note, this change log and the updated docs. New source archive: 10,409,128,717 bytes (9.69 GiB); its SHA-256 `24872c22c3cc7e70924361c0930cce1a66f6b2f8b1d6421a8ee6f769ca19487e` is in `site/downloads/ZanOS-1.2-source.tar.gz.sha256`. Updated the hash and size on `site/download.html`, the size in `README.md`, and the automatic block in `CHANGES.md`; `sha256sum -c` and `gzip -t` pass.

### Note on how to get back to Xfce after Compiz

- `README.md` and `site/docs.html`: added a short note to the Compiz text. If Compiz breaks the desktop and log out is not possible, press **Ctrl+Alt+F2**, sign in, type `DISPLAY=:0 xfwm4 --replace &`, then press **Ctrl+Alt+F7**. Log out and sign in again also returns to Xfce.

### README removal note says version 1.2

- `README.md`: the Zubi removal note in "Install inside Windows" said **Settings > Apps > ZanOS 1.1 (inside Windows)**. It now says **ZanOS 1.2 (inside Windows)**, the name the rebuilt `Uninstall-ZanOS.exe` writes when it registers the program. A search of the project for other `1.1` version text found none outside license names in `LICENSE.md`, IP addresses and old entries in this change log.

### Login screen user picture

- `build.sh`: the login window showed the Debian swirl because the `desktop-base` package installs `/etc/skel/.face` (SVG) and `.face.icon`, and the build copied that skeleton to `/home/zanos`. The build now removes both old files and installs `assets/zanos-logo.png` as `.face` and `.face.icon` in `/etc/skel` and `/home/zanos`, so the live account and new accounts show the ZanOS logo.
- Replaced `shots/login-window.png` with a screenshot of the login window from the rebuilt ISO; it shows the ZanOS logo.
- Rebuilt `ZanOS-1.2-amd64-workstation-server.iso` with `./build.sh rootfs` and `./build.sh pack`, so the ISO holds the ZanOS logo as the login picture. New ISO: 7,377,076,224 bytes (6.87 GiB), built 26 Dec 2026, SHA-256 `f984f0e4a1f261d577f6aeaf98e57f37736777b8d6c3d91e8d39eb43097ebafd`. Copied it to `dist/` and `site/downloads/` (both hashes match); updated the `.iso.sha256` files, `zubi/iso.sha256`, `README.md`, `site/download.html` and the release notes. Rebuilt `site/downloads/ZanOS-Zubi.zip` with the new `iso.sha256`: 2,921,044 bytes (2.8 MB), SHA-256 `f9be536160c2fcd81e93341bb9ececead5c978ade0b62547e586cfbde3279578`.
- Rebuilt `site/downloads/ZanOS-1.2-source.tar.gz` with `bash distro.sh`, so the archive holds the `build.sh` change, the new `shots/login-window.png`, this change log and the updated docs. New source archive: 10,397,787,272 bytes (9.68 GiB); its SHA-256 `daa1490dbcd4692970eda01d1e4d16e8635e8f596978f50f24ab4a74e81215e7` is in `site/downloads/ZanOS-1.2-source.tar.gz.sha256`. Updated the hash and size on `site/download.html`, the size in `README.md`, the hash and size in the GitHub release notes, and the automatic block in `CHANGES.md`.

### Calamares installer look fixes

- `overlay/etc/calamares/branding/zanos/stylesheet.qss`: fixed unreadable text found in a VM check of the new ISO. Unnamed child widgets now get the dark background and light text. Checkboxes and radio buttons use light text, with a readable gray for disabled items. Calamares draws the partition preview labels in hard-coded black and gray, so the partition bars and labels now sit on a light rounded strip (`PartitionLabelsView`, `PartitionBarsView`).
- Booted the rebuilt ISO in QEMU and walked through Welcome, Location, Keyboard, Partitions, Users, Summary and About. The windows show the ZanOS 1.2 (Northern Lights) name, the dark background, the purple accent and the ZanOS logo, with no Debian text. Saved screenshots in `shots/installer-*.png`.
- Rebuilt `ZanOS-1.2-amd64-workstation-server.iso` with `./build.sh rootfs` and `./build.sh pack`, so the ISO holds the fixed stylesheet. New ISO: 7,377,076,224 bytes (6.87 GiB), built 26 Dec 2026, SHA-256 `b2b2890e44fac6f5dbc58a83558005c6c8daede1e80cb11d28e5151fee54dc7f`. Copied it to `dist/` and `site/downloads/` (both hashes match); updated the `.iso.sha256` files, `zubi/iso.sha256`, `README.md`, `site/download.html` and the release notes. Rebuilt `site/downloads/ZanOS-Zubi.zip` with the new `iso.sha256`: 2,921,045 bytes (2.8 MB), SHA-256 `101e94ecee5ab142a0452efeb0d8944c8858f081d95748d0018108870a7d87d5`.
- Rebuilt `site/downloads/ZanOS-1.2-source.tar.gz` with `bash distro.sh`, so the archive holds the fixed stylesheet, the new screenshots in `shots/installer-*.png`, this change log and the updated docs. New source archive: 10,397,787,272 bytes (9.68 GiB); its SHA-256 `daa1490dbcd4692970eda01d1e4d16e8635e8f596978f50f24ab4a74e81215e7` is in `site/downloads/ZanOS-1.2-source.tar.gz.sha256`. Updated the hash and size on `site/download.html`, the size in `README.md`, the hash and size in the GitHub release notes, and the automatic block in `CHANGES.md`.

### Compiz desktop effects

- Added Compiz to `packages.list`: `compiz` (core, main plugins, GTK window decorator and CompizConfig Settings Manager) and `compiz-plugins-extra`. The packages come from Debian 13 main (2:0.8.18-8). The menu and App Drawer now show **CompizConfig Settings Manager** and **Compiz Start**. Documented it in `README.md` and `site/docs.html` (the README package list follows `packages.list`).
- Rebuilt `ZanOS-1.2-amd64-workstation-server.iso` on the WSL Ubuntu build host with `./build.sh rootfs` and `./build.sh pack`, so the ISO holds Compiz, its plugins and the CompizConfig Settings Manager. New ISO: 7,377,076,224 bytes (6.87 GiB), built 26 Dec 2026, SHA-256 `4d16184058728e6f67d9aa95b8bbb6da5d1a6000b233934a444cda7f267e6736`. Copied the ISO to `dist/` and `site/downloads/`; updated `dist/ZanOS-1.2-amd64-workstation-server.iso.sha256`, `site/downloads/ZanOS-1.2-amd64-workstation-server.iso.sha256`, `zubi/iso.sha256`, `site/download.html` and `README.md`; rebuilt `site/downloads/ZanOS-Zubi.zip` with the new `iso.sha256` (2,921,046 bytes, SHA-256 `dbf4d87e54103aa0fb43d87a4d9f6830ffa398b46199329512433abba440d922`).
- Rebuilt `site/downloads/ZanOS-1.2-source.tar.gz` with `bash distro.sh`, so the archive holds the new `packages.list`, this change log and the updated docs. New source archive: 10,397,787,272 bytes (9.68 GiB); its SHA-256 `daa1490dbcd4692970eda01d1e4d16e8635e8f596978f50f24ab4a74e81215e7` is in `site/downloads/ZanOS-1.2-source.tar.gz.sha256`. Updated the hash and size on `site/download.html`, the size in `README.md`, the hash and size in the GitHub release notes, and the automatic block in `CHANGES.md`.

### Installer uses the ZanOS look and no Debian text

- Rebuilt `ZanOS-1.2-amd64-workstation-server.iso` on the WSL Ubuntu build host with `./build.sh rootfs` and `./build.sh pack`, so the ISO holds the new installer brand, icons and ZanOS identity text. New ISO: 7,377,076,224 bytes (6.87 GiB), built 26 Dec 2026, SHA-256 `4d16184058728e6f67d9aa95b8bbb6da5d1a6000b233934a444cda7f267e6736`. Copied the ISO to `dist/` and `site/downloads/`; updated `dist/ZanOS-1.2-amd64-workstation-server.iso.sha256`, `site/downloads/ZanOS-1.2-amd64-workstation-server.iso.sha256`, `zubi/iso.sha256`, `site/download.html` and `README.md`; rebuilt `site/downloads/ZanOS-Zubi.zip` with the new `iso.sha256`.
- Rebuilt `site/downloads/ZanOS-1.2-source.tar.gz` with `bash distro.sh`, so the archive holds the new installer brand (`stylesheet.qss`, colors), the ZanOS installer icon, the identity files and this change log. New source archive: 10,397,787,272 bytes (9.68 GiB); its SHA-256 `daa1490dbcd4692970eda01d1e4d16e8635e8f596978f50f24ab4a74e81215e7` is in `site/downloads/ZanOS-1.2-source.tar.gz.sha256`. Updated the hash and size on `site/download.html`, the size in `README.md`, the hash and size in the GitHub release notes, and the automatic block in `CHANGES.md`.

- Calamares brand `overlay/etc/calamares/branding/zanos`: new `stylesheet.qss` with the ZanOS dark background, light text and purple accent `#7b52d3`; `branding.desc` sidebar colors now use `#171a26`, `#f2f4f8` and the purple accent instead of the old blue.
- `overlay/usr/share/applications/zanos-install.desktop`: the installer icon is `zanos-installer` instead of `calamares`. `build.sh` installs `assets/zanos-logo.png` as `/usr/share/icons/hicolor/256x256/apps/zanos-installer.png` and `/usr/share/pixmaps/zanos-installer.png`, and removes the remaining Debian installer files: `calamares.desktop.orig`, `add-calamares-desktop-icon` and `96_calamares-settings-debian.gschema.override` (along with the old Debian brand folder and desktop entry).
- `overlay/usr/local/bin/zanos-installer`: the window now shows the ZanOS logo in the header and uses it as the window icon.
- Live and installed system identity: `build.sh` now writes `/etc/issue.net` and `/etc/motd` with ZanOS 1.2 text (they said "Debian GNU/Linux 13"), and writes `/etc/dpkg/origins/zanos` (with `Parent: Debian`) as the default dpkg vendor. Removed the leftover `UBUNTU_CODENAME=bookworm` line from `overlay/etc/os-release`. Reworded a comment in `overlay/etc/calamares/modules/users.conf`.

### Zubi programs show version 1.2

- Rebuilt `zubi/Install-ZanOS.exe`, `zubi/Uninstall-ZanOS.exe` and `zubi/Resize-ZanOS.exe` with `bash zubi/build-zubi.sh`. The old programs came from 23 Dec 2026, before the version bump, and their text still said "ZanOS 1.1". The source `zubi/src/zanos-zubi.cpp` already said 1.2. The new programs say "ZanOS 1.2" and `1.2` everywhere. Rebuilt `site/downloads/ZanOS-Zubi.zip` from the new programs, with its `.sha256` file and the hash on `site/download.html`. After the ISO rebuild the ZIP also has the new `iso.sha256`; its final size is 2,921,046 bytes (2.8 MB) and its final SHA-256 is `dbf4d87e54103aa0fb43d87a4d9f6830ffa398b46199329512433abba440d922`. Rebuilt the ZIP again after the second ISO rebuild, so `iso.sha256` matches that ISO.
- Rebuilt `ZanOS-1.2-amd64-workstation-server.iso` on the WSL Ubuntu build host with `./build.sh rootfs` and `./build.sh pack`, so the ISO holds the 1.2 Zubi programs in `/zubi` and the top bar fix. New ISO: 7,377,076,224 bytes (6.87 GiB), built 26 Dec 2026, SHA-256 `4d16184058728e6f67d9aa95b8bbb6da5d1a6000b233934a444cda7f267e6736` (was `d44d1080e4a49475224e5ca2e24dd57aef1830d91b3dbf63a5f13f21022295af`). Copied the ISO to `dist/` and `site/downloads/`; updated `dist/ZanOS-1.2-amd64-workstation-server.iso.sha256`, `site/downloads/ZanOS-1.2-amd64-workstation-server.iso.sha256`, `zubi/iso.sha256`, `site/download.html` and `README.md`; rebuilt `site/downloads/ZanOS-Zubi.zip` with the new `iso.sha256`.

### Boot menu shows version 1.2

- Fixed the ISO boot menu titles. `build.sh` rewrote old `ZanOS 1.0` titles but not `ZanOS 1.1` titles that stayed in the reused build tree, so the boot menus still said "ZanOS 1.1". Added `-e 's/ZanOS 1\.1/ZanOS 1.2/g'` to the title rewrite in `write_iso()`. Also changed `tools/archive-modes.ps1` to accept `ZanOS-1.<digit>-source/` paths instead of only `ZanOS-1.1-source/`.

### Source archive holds version 1.2 files

- Rebuilt `site/downloads/ZanOS-1.2-source.tar.gz` with `bash distro.sh`, so the archive holds the new Zubi programs, `zubi/iso.sha256`, the 1.2 pictures and the current docs. New source archive: 10,397,787,272 bytes (9.68 GiB); its SHA-256 `daa1490dbcd4692970eda01d1e4d16e8635e8f596978f50f24ab4a74e81215e7` is in `site/downloads/ZanOS-1.2-source.tar.gz.sha256`. Updated the hash and size on `site/download.html`, the size in `README.md`, the hash and size in the GitHub release notes, and the automatic block in `CHANGES.md`.

### Pictures on the web site show version 1.2

- Replaced the old version text in the pictures: `site/img/boot.jpg` showed "ZanOS 1.0" and `site/img/zubi.png` showed "ZanOS 1.1". `site/img/boot.jpg` now comes from `assets/boot-splash.png` and `site/img/zubi.png` from `assets/installer-welcome.png`, both version 1.2. Also redrew `shots/boot-splash.png` from `assets/boot-splash.png` (it showed 1.0), and replaced `shots/boot-menu.png` with a picture of the boot menu from the new 1.2 ISO (it showed 1.0).

### Top bar readable in dark, light and automatic themes

- Added `overlay/etc/skel/.config/gtk-3.0/gtk.css`. The rules apply to the Xfce panel only (`.xfce4-panel`): dark background `rgba(18, 18, 28, 0.96)`, light text `#ffffff`, a light bottom border and hover/checked marks with light text. Before, the bar had a fixed dark background while its text color came from the GTK theme, so dark text sat on the dark bar in a light theme. Other programs still use the theme you pick. New accounts and the live account get the file from `/etc/skel` in the image.
- `overlay/etc/skel/.config/xfce4/xfconf/xfce-perchannel-xml/xfce4-panel.xml`: raised the panel opacity from 92% to 96% (`background-alpha` 235 to 245, `background-rgba` alpha 0.92 to 0.96).
- ZanBar package: added the same `gtk.css` to `zanbar/files/.config/gtk-3.0/gtk.css`, same opacity in `zanbar/files/.../xfce4-panel.xml`, and `zanbar/install.sh` now copies the file (a user's own `gtk.css` is kept as `gtk.css.before-zanbar`). Updated `zanbar/README.txt`. Rebuilt `site/downloads/ZanBar.zip`: 9,490 bytes (9 KB), SHA-256 `ca19014f0a86d961e8c5cac6827b3331f9f45828b1aafeb57e30894078b56125`, with its `.sha256` file and the hash and size on `site/download.html`.
- Documented the top bar colors in `README.md` and `site/docs.html`. The ISO itself is not rebuilt; run `./build.sh rootfs` and `pack` to put the new files in the image.

### Source archive rebuilt with the package list and checks

- Rebuilt `site/downloads/ZanOS-1.2-source.tar.gz`, so the archive holds the current `README.md` with the section "Packages in the image" and the new checks (`tools/check-version-packages.py`, updated `tools/check-site-hashes.sh` and `tools/update-changes.py`). New source archive: 10,393,293,576 bytes (9.68 GiB); its SHA-256 `0b6979f1d68910804f06c11752213dd7f6c4b578242fdc0ea61a4fc8cd632ed4` is in `site/downloads/ZanOS-1.2-source.tar.gz.sha256`. Updated the hash and size on `site/download.html`, the size in `README.md`, the hash and size in the GitHub release notes, and the automatic block in `CHANGES.md`.
- The first run of `tools/release.sh` made a corrupt archive: `gzip -t` reported `invalid compressed data--crc error` and the hash did not match the `.sha256` file, so the script stopped at its check step with exit 1. A second run of `bash distro.sh` made a good archive; `sha256sum -c`, `gzip -t` and a test unpack of `README.md` all pass. The Zubi ZIP did not change (SHA-256 `b8dbd8429f0a2cf837ec2ec277b85a854da259e0bd6a493af2dc9ef8a4fdb0ea`).

### CI check for package list drift and the change note

- Extended `tools/check-version-packages.py`. The package list in `README.md` now sits between `<!-- packages:start -->` and `<!-- packages:end -->`, and the check fails when that block differs from `packages.list` (a missing package, an extra package or a different order).
- The check also fails when `packages.list` changed since the base commit and `CHANGES.md` adds no bullet (a line that starts with `- `) that mentions a package or the package list. The base is the `CHECK_BASE` value from the GitHub Action: the previous commit on a push, or the pull request base. Without it, the script uses `origin/main`, then `HEAD~1`. The workflow now checks out with `fetch-depth: 0` so the base commit is there. Updated the `README.md` checks table row.

### CI check for the version string and the package list

- Added `tools/check-version-packages.py` and a step in `.github/workflows/check-site-hashes.yml`. It reads the version from `overlay/etc/os-release` (`1.2`) and fails when that string is missing from the version files and docs: `overlay/etc/os-release`, `overlay/etc/lsb-release`, `overlay/etc/calamares/branding/zanos/branding.desc`, `overlay/usr/share/man/man1/zanos.1`, `overlay/usr/share/zanos/welcome.html`, `README.md`, `site/index.html`, `site/download.html`, `site/docs.html` and `CHANGES.md`.
- It also fails when `README.md` does not name a package from `packages.list` as its own name. Added the section "Packages in the image" to `README.md` with all 118 packages and a note that ClamAV (`clamav`, `clamav-daemon`, `clamav-freshclam`) is the antivirus. Added a `tools/check-version-packages.py` row to the checks table in `README.md`.

### Source archive size on the pages and in the checks

- Added the exact source archive size (9.68 GiB, 10,393,098,774 bytes) to the download page (`site/download.html`) and `README.md`, in place of "about 9.6 GiB".
- `tools/update-changes.py` now records the source archive size in the automatic block of `CHANGES.md`. `tools/update-changes.py --check` fails when the block size does not match the archive file, or when the block has no size. `tools/check-site-hashes.sh` fails when the download page or `README.md` size does not match the block (also in `--ci` mode without the archive file).

### Source archive rebuilt with the release link

- Rebuilt `site/downloads/ZanOS-1.2-source.tar.gz` with `bash tools/release.sh`, so the archive holds the current `README.md` and `site/download.html` with the GitHub release link. New source archive: 10,393,098,774 bytes (9.68 GiB); its SHA-256 `bc8ef1ed1541d9f7829b2e1fb07405cd6e89c1a077202f3b9278718232ac9a75` is in `site/downloads/ZanOS-1.2-source.tar.gz.sha256`. Updated the hash on `site/download.html` and in the GitHub release notes. `tools/check-site-hashes.sh` reports OK. The Zubi ZIP did not change (SHA-256 `b8dbd8429f0a2cf837ec2ec277b85a854da259e0bd6a493af2dc9ef8a4fdb0ea`).

### GitHub release link on the download page and README.md

- Added a link to the ZanOS 1.2 GitHub release (`https://github.com/ZanPhar/ZanOS/releases/tag/v1.2`) on `site/download.html` and in `README.md`. The page and README note that the release has the Zubi package and the hash files, while the ISO and the source archive are larger than the 2 GiB limit for GitHub release files and stay on the download page.

### Check the .sha256 file names in CI

- Added `tools/check-sha256-paths.sh`, which fails when a tracked `.sha256` file under `site/downloads/`, `dist/` or `zubi/` does not name only its own file. Every line must be `<hash>  <file>`, with no `/`, `\` or drive letter in the name. The build host writes the absolute build path into its `.sha256` file, so a copy from the build tree can carry that path into the site or the repo. Added the step `bash tools/check-sha256-paths.sh` to `.github/workflows/check-site-hashes.yml`, so a bad `.sha256` file fails the workflow. Updated the scripts table in `README.md`. `bash tools/check-sha256-paths.sh` reports OK on the current files.

### Release script

- Added `tools/release.sh`, which runs the release rebuild steps in order: rebuild `site/downloads/ZanOS-Zubi.zip` with `tools/make-zubi-zip.py`, rebuild the source archive with `distro.sh`, update the automatic artifacts block in `CHANGES.md` with `tools/update-changes.py`, then run `tools/check-site-hashes.sh`. It stops at the first step that fails. It does not build the ISO. Documented it in `README.md`. Ran `bash tools/release.sh`: it rebuilt `ZanOS-Zubi.zip` and the source archive (10,392,996,049 bytes; its SHA-256 `21b7d203d2a7b807b4333a583da1ef425d1fbbbc008f70499bc10af845662b00` is in `site/downloads/ZanOS-1.2-source.tar.gz.sha256`), updated the hash on `site/download.html`, updated the automatic block, and `tools/check-site-hashes.sh` reports OK.

### Check the automatic block in CHANGES.md

- Added a `--check` mode to `tools/update-changes.py`. It fails with exit 1 when the automatic artifacts block in `CHANGES.md` is missing or out of date. It compares the ISO and Zubi hashes in the block with their `.sha256` files and checks that the source line names its `.sha256` file, so it works in CI without the large files; when an artifact file is present, it also checks the size and the ISO build date. Added the step `python3 tools/update-changes.py --check` to `.github/workflows/check-site-hashes.yml`, so a stale block fails the workflow.

### GitHub Action uses the current checkout version

- Updated `.github/workflows/check-site-hashes.yml` from `actions/checkout@v4` to `actions/checkout@v7`, the current release. GitHub Actions showed a warning that Node.js 20 is deprecated for `actions/checkout@v4`. The workflow runs the same hash check as before.

### Source archive rebuilt with the latest files

- Rebuilt `site/downloads/ZanOS-1.2-source.tar.gz` with `bash distro.sh` so the archive holds the current `build.sh`, `packages.list`, `README.md`, `CHANGES.md`, download and index pages, and hash check script. New source archive: 10,389,933,168 bytes (9.68 GiB); its SHA-256 `7d552560888e8f296fa6846e0b43bdca460eac72a79f55dcab34bf597c743385` is in `site/downloads/ZanOS-1.2-source.tar.gz.sha256`. `distro.sh` updated the hash on `site/download.html`. `tools/check-site-hashes.sh` reports OK.

### ISO rebuilt with ClamAV

- Rebuilt `ZanOS-1.2-amd64-workstation-server.iso` on the WSL Ubuntu build host with `./build.sh rootfs` and `./build.sh pack`, so the image now holds ClamAV 1.4.6 (`clamav`, `clamav-daemon`, `clamav-freshclam`) and starts `clamav-daemon.service` and `clamav-freshclam.service` at boot in both workstation and server modes. New ISO: 7,377,076,224 bytes (6.87 GiB), built 26 Dec 2026, SHA-256 `d44d1080e4a49475224e5ca2e24dd57aef1830d91b3dbf63a5f13f21022295af` (was `02aa7443ac6643ef2282f5229c1ca6f8ae90d9cc76539870b246128e48a8b248`, 7,355,400,192 bytes). Copied the ISO to `dist/` and `site/downloads/`; updated `dist/ZanOS-1.2-amd64-workstation-server.iso.sha256`, `site/downloads/ZanOS-1.2-amd64-workstation-server.iso.sha256`, `zubi/iso.sha256`, `site/download.html`, `site/index.html` and `README.md`; rebuilt `site/downloads/ZanOS-Zubi.zip` with the new `iso.sha256` (SHA-256 `b8dbd8429f0a2cf837ec2ec277b85a854da259e0bd6a493af2dc9ef8a4fdb0ea`, 2,921,035 bytes) and updated its hash on `site/download.html`. `tools/check-site-hashes.sh` reports OK.

### ISO build date on the download and index pages

- Added the ISO build date (`Built 25 Dec 2026`) to the ISO card on `site/download.html` and to the spec list on `site/index.html`. The hash check in `tools/check-site-hashes.sh` now fails when either page shows no build date or a different date; it no longer skips them.

### CI check for the ISO size and build date

- Extended the hash check in `tools/check-site-hashes.sh` so it also fails when the ISO size or build date is out of date. It reads the ISO size and build date from the **Current artifacts (automatic)** block in `CHANGES.md` (written by `tools/update-changes.py` from the ISO in `dist/`), then compares them with `site/download.html` (ISO card and USB stick card size), `site/index.html` (hero note, stats box and edition card size) and `README.md` (the Built and Size cells of the ISO row). If `site/download.html` or `site/index.html` shows a `Built <date>` text that differs from the ISO build date, it fails too. This runs in `--ci` mode, so `.github/workflows/check-site-hashes.yml` now catches a stale size or date on every push and pull request, without `dist/` or the large archives. `tools/check-site-hashes.sh --ci` reports OK on the current files.

### ClamAV in both modes

- Added ClamAV to `packages.list` (`clamav`, `clamav-daemon`, `clamav-freshclam`), so the image has the antivirus scanner, the scan daemon and the virus database updater in both workstation (client) mode and server mode. `build.sh` enables `clamav-daemon.service` and `clamav-freshclam.service` at boot, like Fail2Ban, so they run whatever the Server Setup mode is. Updated `README.md`. Rebuild the ISO with `./build.sh rootfs` then `pack` so the packages are in the image.

### GitHub Action for the download hashes

- Added `.github/workflows/check-site-hashes.yml`, which runs `tools/check-site-hashes.sh --ci` on every push and pull request, so a stale download hash fails before it ships. Added the `--ci` mode to `tools/check-site-hashes.sh`: it checks only the files in git, so it works on a fresh checkout without `dist/` or the large archives. It checks that `site/downloads/*.sha256` matches each tracked archive, that `zubi/iso.sha256` matches `site/downloads/ZanOS-1.2-amd64-workstation-server.iso.sha256`, and that the hashes on `site/download.html` and in `README.md` match their `.sha256` files. The normal mode also runs these checks. Fixed the stale ISO facts the new check found: `site/download.html` and `README.md` still showed the old ISO hash `d78a6b25eb6e635234492f33c36854ac3e89b6f1157232f3e7ad4332af11ce00` and size 6.18 GiB; they now show SHA-256 `02aa7443ac6643ef2282f5229c1ca6f8ae90d9cc76539870b246128e48a8b248`, 7,355,400,192 bytes (6.85 GiB), built 25 Dec 2026. Updated the ISO size on `site/index.html` to 6.85 GiB too. `tools/check-site-hashes.sh --ci` reports OK.

### Source archive rebuilt without the ISO

- Rebuilt `site/downloads/ZanOS-1.2-source.tar.gz` with `distro.sh` so the archive holds only source code and no built ISO file. `distro.sh` now skips `*.iso` and `*.iso.sha256` files, so the ISO and its hash file no longer go into the archive. New source archive: `ZanOS-1.2-source.tar.gz`, 10,385,679,239 bytes, SHA-256 `14fd0a48c8f939313c424ee5ead844e561dd888e85769bfe0bd491a797683fb6`. Updated `site/downloads/ZanOS-1.2-source.tar.gz.sha256` and `site/download.html`. `tools/check-site-hashes.sh` reports OK.

### Version 1.2 splash and installer pictures

- Regenerated `assets/boot-splash.png` and `assets/installer-welcome.png` with `assets/make-splash.py` and `assets/make-installer.py`, so both pictures show `ZanOS 1.2 (Northern Lights)`. The earlier pictures did not match the current script output because the DejaVu fonts were missing on the Windows side. Rebuilt `ZanOS-1.2-amd64-workstation-server.iso` on Ubuntu/WSL with `./build.sh pack`; new ISO SHA-256 `02aa7443ac6643ef2282f5229c1ca6f8ae90d9cc76539870b246128e48a8b248`, 7,355,400,192 bytes (6.85 GiB), built 25 Dec 2026. Copied the ISO to `dist/` and `site/downloads/`; updated `dist/*.sha256`, `site/downloads/*.sha256`, `zubi/iso.sha256` and `site/download.html`; rebuilt `site/downloads/ZanOS-Zubi.zip` (SHA-256 `9eceb178a3b532a4bcdad68495a6465e62654d9aa131a5bf886b3f3715fdca89`) and `site/downloads/ZanOS-1.2-source.tar.gz` (its SHA-256 is in its `.sha256` file). `tools/check-site-hashes.sh` reports OK.

### Version 1.2 bump

- Bumped the ZanOS version from 1.1 to 1.2 across the image, Zubi, docs, site and build scripts. Updated `overlay/etc/os-release`, `overlay/etc/lsb-release`, `overlay/etc/calamares/branding/zanos/branding.desc`, `overlay/usr/share/zanos/welcome.html`, `overlay/usr/share/plymouth/themes/zanos/zanos.plymouth`, `overlay/usr/share/man/man1/zanos.1`, `overlay/usr/share/applications/zanos-install.desktop`, `overlay/usr/local/sbin/zanos-zubi-update-grub`, `zubi/src/zanos-zubi.cpp`, `zubi/README.txt`, `zubi/_finish_rootdisk.sh`, `zubi/_make_installed_rootdisk.sh`, `assets/make-splash.py` and `assets/make-installer.py`. Updated `build.sh`, `README.md`, `LICENSE.md`, `packages.list`, `os-sources/README.txt`, `site/index.html`, `site/docs.html`, `site/download.html`, `AGENTS.md`, `distro.sh`, `distro.bat`, `boot-qemu.sh`, and the tools under `tools/`. Renamed the build outputs to `ZanOS-1.2-amd64-workstation-server.iso` and `ZanOS-1.2-source.tar.gz`. The artifact rebuild and hash updates are recorded in the splash picture entry above and in the automatic artifact block.


### Sound volume: start at 50% and remember one level for the whole system

- Changed the sound volume to start at 50% instead of the maximum (100%), and to remember one level for the whole system. Added `overlay/usr/local/bin/zanos-volume` and the autostart entry `overlay/etc/xdg/autostart/zanos-volume.desktop`. At sign-in the helper waits for the PulseAudio default output, puts the saved volume and mute state on it, or sets 50% when there is no saved level and saves it. It then follows `pactl subscribe` and writes each volume or mute change to `/var/lib/zanos/volume` (`volume=<percent>` and `muted=<0|1>`), and gives a newly selected output device the saved level. The file is one system-wide setting shared by all accounts: added `overlay/var/lib/zanos/volume` with `volume=50` and `muted=0`, and `build.sh` sets the folder to `root:audio` mode 775 and the file to `root:audio` mode 664 so every normal account (member of the audio group) can save the level. `zanos-volume --get` prints the saved level and `zanos-volume --set N` saves N percent. Updated `overlay/usr/share/man/man1/zanos.1`, `README.md` and `site/docs.html`.

### Repair and Reinstall in the ZanOS Installer

- Added **Repair ZanOS** and **Reinstall ZanOS** to the ZanOS Installer. `overlay/usr/local/bin/zanos-installer` is now a small GTK window with three choices: Install ZanOS, Repair ZanOS and Reinstall ZanOS. Install starts Calamares through the new `overlay/usr/local/bin/zanos-installer-calamares`, which keeps the old installer start code (the fstab move and the X bell off). Repair and Reinstall list each installed ZanOS on the computer and run the new `overlay/usr/local/bin/zanos-installer-apply` as root through pkexec. Repair puts the system files, programs and boot files from the live image back on the installed disk and updates the boot menu; home folders, accounts, passwords, settings, network settings and server data stay. Reinstall installs the system files and programs from the image again and resets the system settings to the defaults in the image; home folders, accounts, passwords, network connections, SSH host keys and server data stay. Both need 1 GB free, save the old `/etc` and `/boot` in `/var/backups/zanos-repair-<date>` or `/var/backups/zanos-reinstall-<date>` on the installed disk, write a line to `/var/log/zanos-installer.log`, put the old boot menu back and exit with status 7 when the boot files cannot be updated, and run on the live system only. Updated `overlay/usr/share/applications/zanos-install.desktop` (comment and keywords), `overlay/usr/share/man/man1/zanos.1`, `README.md` and `site/docs.html`. Documented where repair and reinstall backups are stored and how to restore from them in `README.md`, `site/docs.html` and `overlay/usr/share/man/man1/zanos.1`.

### Windows Mode (run Windows 11 Pro in a VM)

- Added a new "Windows Mode" app in `overlay/usr/local/bin/zanos-windows-mode` and `overlay/usr/share/applications/zanos-windows-mode.desktop`. It enables or disables a virtual machine that runs Windows 11 Pro on ZanOS using QEMU with UEFI (OVMF) and a TPM 2.0 device (swtpm). Because Microsoft does not offer a direct Windows 11 Pro ISO link, the ISO is not downloaded automatically: the app opens the official Microsoft download page so the user can get the ISO themselves, then the user picks the local ISO file. When enabled it creates a qcow2 virtual disk and starts the machine; when disabled it stops the machine. Settings (local ISO, RAM, disk size) are saved in the user config. The QEMU launch uses KVM when `/dev/kvm` is usable, the Secure Boot OVMF firmware (OVMF_CODE_4M.secboot.fd, the 4M image Debian 13 ships) for Windows 11, and reports clear errors when QEMU, swtpm or OVMF are missing. VM files are stored under the user's home folder so they persist on an installed system.
- Added the QEMU/KVM stack to `packages.list` (`qemu-system-x86`, `qemu-system-gui`, `qemu-utils`, `ovmf`, `swtpm`, `swtpm-tools`) so the image can run Windows 11 Pro.
- Extended `overlay/usr/local/bin/zanos-windows-mode` with the follow-up features: a first-run onboarding wizard (tool check, ISO download, disk creation), a shared folder between ZanOS and Windows (9p/virtiofs), graceful recovery when swtpm or QEMU dies mid-run with a Restart action, growing the virtual disk after creation, pause and resume of the VM, a system-tray toggle, a disk-space check before disk creation, VM snapshots (create, restore, delete), clipboard and mouse integration through SPICE, optional autostart on login, optional ISO SHA-256 verification, and a cleanup action that removes the VM files. Refactored enable and disable into reusable functions and added `--start` for headless autostart.

### Screenshots beside the Zubi and ZanBar download cards

- Added a screenshot beside the "Install inside Windows (Zubi)" and "ZanBar (top bar for Xfce)" cards on `site/download.html` (`img/zubi.png` and `img/desktop.jpg`).

### ZanBar available as a separate download

- Packaged the ZanOS top bar on its own as `site/downloads/ZanBar.zip` (SHA-256 `798cf17b04f2a7ec223eb4b4bb9c0c458cebbc4ee90e1974ad450e02f553553c`): panel layout, the App Drawer program, the global-menu setup and install steps, plus `README.txt` and `install.sh`. Added `zanbar/` with these files and `tools/make-zanbar-zip.py` to build the ZIP. Added a download card on `site/download.html`. Added `ZanBar.zip` to `tools/check-site-hashes.sh`.

### ZanBar (top panel) visibility and navigation

- Made the Xfce top panel easier to see and use in `overlay/etc/skel/.config/xfce4/xfconf/xfce-perchannel-xml/xfce4-panel.xml`: raised the panel height from 30 to 36, the icon size from 18 to 20, and the background opacity from about 72% to about 92%, so the bar stands out from the desktop. The ZanOS menu button now shows the word "Menu" next to its logo and opens a wider, taller menu. The App Drawer button now shows its "App Drawer" label. The whisker menu and app drawer open larger windows. No package or build script changes.

### Zubi first start could not find /ZanOS/disks/root.disk on UEFI Secure Boot PCs

- Fixed the Zubi first start on UEFI Secure Boot PCs. On the test PC (UEFI, Secure Boot on, ZanOS MOK enrolled) the firmware started `\EFI\ZanOS\shimx64.efi`, shim started `grubx64.efi`, and GRUB then showed `error: no such device: /ZanOS/disks/root.disk.` and `error: no such device: /ZanOS/winboot/install.cfg.` followed by the "ZanOS could not find /ZanOS/disks/root.disk on the Windows disk" message, so the first start never ran. The cause was GRUB 2.14: when UEFI Secure Boot is on, GRUB enters lockdown mode and its NTFS driver (`grub-core/fs/ntfs.c`) does not register its file system (`if (!grub_is_lockdown ())`). GRUB therefore could not read the Windows NTFS disk at all, and `/ZanOS/disks/root.disk`, `/ZanOS/winboot/install.cfg` and the install files all live on that disk. The "run chkdsk /f C:" text in the panic message was misleading; GRUB has no dirty-volume check. Added `zubi/boot/grub-2.14-ntfs-lockdown.patch` and changed `zubi/build-boot.sh` to build the UEFI core from the official GRUB 2.14 source (grub-2.14.tar.xz, SHA-256 `bc8d3c73535b8838d8c8e2654d73edc4e6ae8c8acdb45d5df5dc9a1547446d43`) with that patch, so the ntfs module always registers its file system as it did in older GRUB releases; the script still signs the core with the ZanOS MOK. The BIOS core continues to use the distribution i386-pc modules (BIOS GRUB does not use lockdown). Added the GRUB build packages to `host_deps` and `host_tools_present` in `build.sh`, copied the patch into the ISO `/zubi/boot` folder and the Zubi ZIP, and updated `zubi/boot/SOURCES.txt` and `zubi/README.txt`. Verified in a QEMU/OVMF Secure Boot VM (`OVMF_CODE_4M.secboot.fd`, vars with the ZanOS `MOK.cer` in `db`, Secure Boot on): the old core printed `error: no such device: /ZanOS/winboot/install.cfg.` with `lockdown=y`; the new core, run directly by the firmware with Secure Boot on, found the NTFS file and showed the `ZanOS - first start (install inside Windows)` menu (a test image with no kernel stopped at the missing `vmlinuz`, as expected). Rebuilt `zubi/boot/grubx64.efi` (960,128 bytes, SHA-256 `26c1afa0106d4b71ebebb8381c06fc236522dddae8f841454ee04da1c44a8de8`) and copied it to this PC's EFI System Partition (`\EFI\ZanOS\grubx64.efi`) and `C:\ZanOS\winboot\grubx64.efi` (SHA-256 matches). Rebuilt `ZanOS-1.1-amd64-workstation-server.iso` on Ubuntu/WSL with `./build.sh pack`; new ISO SHA-256 `e1ac83fb0e0772548a20b838e851ead39bba9c660346bc542066c07936aa8829`, 6,310,821,888 bytes (5.88 GiB), built 23 Dec 2026. Copied the ISO to `dist/` and `site/downloads/`; updated `dist/*.sha256`, `site/downloads/*.sha256`, `zubi/iso.sha256`, `README.md` and `site/download.html`; rebuilt `site/downloads/ZanOS-Zubi.zip` (SHA-256 `5edc847527d2dbf3a2bff2dd80de30e902a0f00b1f49a99adf928ad417a9ce17`) and `site/downloads/ZanOS-1.1-source.tar.gz` (SHA-256 `cdca8ce6b6efd8262a5019cc9b783665da20dba3efdb7302b7dcea72533a80c9`). `tools/check-site-hashes.sh` reports OK. The real first start on the test PC still needs a restart to confirm.

### Zubi install errors on BitLocker-off systems and MOK staging

- Fixed the short-lived error message during a Zubi install on a Windows system without BitLocker. On a PC where device encryption is prevented by policy (`PreventDeviceEncryption=1`), `manage-bde -status` reported that the volume could not be opened by BitLocker and `manage-bde -protectors -disable C: -rebootcount 2` returned `0x80070057` (the parameter is incorrect); Zubi printed that error text in the install window and log even though the install continued. `Install-ZanOS.exe` (`zubi/src/zanos-zubi.cpp`) now treats `PreventDeviceEncryption=1`, "not a valid BitLocker volume", "could not be opened by BitLocker" and "not encrypted" as BitLocker protection off, and skips the BitLocker suspend step. `StageMokEnrollment` now enables `SeSystemEnvironmentPrivilege` before it writes the `MokNew` and `MokAuth` EFI variables, because Windows needs that privilege to write EFI variables, and reports the exact reason in the install log if staging still fails. Rebuilt `zubi/Install-ZanOS.exe`, `zubi/Uninstall-ZanOS.exe` and `zubi/Resize-ZanOS.exe` with `bash zubi/build-zubi.sh`; the installer self-test passes. Rebuilt `ZanOS-1.1-amd64-workstation-server.iso` on Ubuntu/WSL with `./build.sh pack`; new ISO SHA-256 `a990d0996987d3fd79c3eebf915d66fe2bcea779be80e22d3d932c55399faf61`, 6,310,821,888 bytes (5.88 GiB), built 23 Dec 2026. Copied the ISO to `dist/` and `site/downloads/`; updated `dist/*.sha256`, `site/downloads/*.sha256`, `zubi/iso.sha256`, `README.md` and `site/download.html`; rebuilt `site/downloads/ZanOS-Zubi.zip` (SHA-256 `554199d39217e06d4dde220d6c98737ddcdca16c8f8108352b4e9ebf7b072c96`) and `site/downloads/ZanOS-1.1-source.tar.gz` (its SHA-256 is in its `.sha256` file). `tools/check-site-hashes.sh` reports OK.

### MokManager in the ISO UEFI boot image and Secure Boot MOK staging check

- Added MokManager (`mmx64.efi`) to the ISO UEFI El Torito boot image (`boot/grub/efi.img`), so shim can start MokManager on a Secure Boot start of the ISO when a Machine Owner Key is pending (`MokNew`). Added `update_efi_img()` to `build.sh` (project copy and WSL build host copy): when `boot/grub/efi.img` has no `mmx64.efi`, it rebuilds the image as an 8 MiB FAT12 image with `bootx64.efi`, `grubx64.efi`, `mmx64.efi` and `boot/grub/grub.cfg` with `mformat` and `mcopy`; added `mtools` (`mformat`, `mcopy`) to the host build tools. Removed the temporary `EFI/boot/mmx64.efi` test copy from the ISO folder. Updated the MokManager steps in `README.md`, `site/docs.html`, `site/download.html` and `zubi/README.txt` to match the observed screen: MokManager starts by itself ("Shim UEFI key management"), then Enroll MOK, Continue, Yes, password `1`, Reboot. Updated the ISO size in `README.md`, `site/download.html` and `site/index.html` to 5.88 GiB (6,310,821,888 bytes). Rebuilt `ZanOS-1.1-amd64-workstation-server.iso` on Ubuntu/WSL with `./build.sh pack`; new ISO SHA-256 `e87831cd40d4493319eeca296e2cf95b335496619a574b062189f4ed3ac989ba`, 6,310,821,888 bytes (5.88 GiB), built 23 Dec 2026. Copied the ISO to `dist/` and `site/downloads/`; updated `dist/*.sha256`, `site/downloads/*.sha256`, `zubi/iso.sha256`, `README.md` and `site/download.html`; rebuilt `site/downloads/ZanOS-Zubi.zip` and `site/downloads/ZanOS-1.1-source.tar.gz` (its SHA-256 is in its `.sha256` file). Verified in a QEMU/OVMF Secure Boot VM (`-machine q35,smm=on`, `OVMF_CODE_4M.secboot.fd` with a copy of `OVMF_VARS_4M.ms.fd`): staged `MokNew` and `MokAuth` for the ZanOS `MOK.cer` from the initramfs root shell (`break=bottom`) and restarted with Secure Boot; MokManager appeared by itself ("Shim UEFI key management" / "Press any key to perform MOK management"), accepted the password `1` on "Enroll the key(s)?", the MokManager menu then showed `Reboot` without `Enroll MOK`, and the next Secure Boot start went straight to the GRUB menu with `MokList` holding the ZanOS certificate. The Windows guest path (`Install-ZanOS.exe` inside Windows) could not be run in this VM because no Windows guest is available. `tools/check-site-hashes.sh` reports OK.

### Version 1.1 bump

- Bumped the ZanOS version from 1.0 to 1.1 (Northern Lights) in the image, Zubi, docs, site and build scripts. Updated `overlay/etc/os-release`, `overlay/etc/lsb-release`, `overlay/etc/calamares/branding/zanos/branding.desc`, `overlay/usr/share/zanos/welcome.html`, `overlay/usr/share/plymouth/themes/zanos/zanos.plymouth`, `overlay/usr/share/man/man1/zanos.1`, `overlay/usr/share/applications/zanos-install.desktop`, `overlay/usr/local/sbin/zanos-zubi-update-grub`, `zubi/src/zanos-zubi.cpp`, `zubi/README.txt`, `zubi/_finish_rootdisk.sh`, `zubi/_make_installed_rootdisk.sh`, `assets/make-splash.py` and `assets/make-installer.py`, and regenerated `assets/boot-splash.png` and `assets/installer-welcome.png`. Updated `build.sh` (including the ISO volume label and boot titles, and a rewrite of old `ZanOS 1.0` titles so a reused build tree updates to 1.1), `README.md`, `LICENSE.md`, `packages.list`, `os-sources/README.txt`, `site/index.html`, `site/docs.html`, `site/download.html`, `AGENTS.md`, `distro.sh`, `distro.bat`, `boot-qemu.sh`, `tools/boot-splash.sh`, `tools/darling-cli-check.sh`, `tools/login-check.sh`, `tools/check-dist-iso.sh`, `tools/check-site-hashes.sh`, `tools/verify-iso.sh`, `tools/archive-modes.ps1` and `tools/update-changes.py`. Renamed the artifacts to `ZanOS-1.1-amd64-workstation-server.iso` and `ZanOS-1.1-source.tar.gz`. Updated the rootfs files and rebuilt `/boot/initrd.img-6.12.122` with the new boot splash. Rebuilt the Zubi programs with `bash zubi/build-zubi.sh`; the installer, uninstaller and resize self-tests pass, and the installer self-test reads the new ISO. Rebuilt `ZanOS-1.1-amd64-workstation-server.iso` on Ubuntu/WSL with `./build.sh pack`; new ISO SHA-256 `5eafaa374f0d25a3e705db5c669d3aa00dc6a90952776d9206812bcadf173bb5`, 6,179,346,432 bytes (5.75 GiB), built 22 Dec 2026; the ISO has no `MOK.key`, and its boot menus, `.disk/info`, `/etc/os-release` and `/etc/issue` say 1.1. Copied the ISO to `dist/` and `site/downloads/`; updated `dist/*.sha256`, `site/downloads/*.sha256`, `zubi/iso.sha256`, `README.md`, `site/download.html` and `site/index.html`. Rebuilt `site/downloads/ZanOS-Zubi.zip` (SHA-256 `34a5aae2c9d89c1a087935b6ec0ca604d9fa8d94446e18038faa477e1ff59661`) with the new `iso.sha256`, programs, boot files and README. Rebuilt the source archive `site/downloads/ZanOS-1.1-source.tar.gz` with `bash distro.sh`; its SHA-256 is in its `.sha256` file. `tools/check-site-hashes.sh` reports `SAME` for the ISO and its `.sha256` file and `OK` for the Zubi ZIP and the source archive.

### TPM and BitLocker handling in the Zubi flow

- Added TPM and BitLocker handling to the Zubi flow and a way to capture the exact error text. Zubi now sets `set tpm_fail_fatal=0` in `zubi/boot/wubildr.cfg`, `zubi/boot/install.cfg` and the GRUB menu that `overlay/usr/local/sbin/zanos-zubi-update-grub` writes, so a GRUB TPM measurement error does not stop the boot. Before it changes the boot entry, `Install-ZanOS.exe` checks BitLocker with `manage-bde -status`; if protection is on (or the status cannot be read), it runs `manage-bde -protectors -disable <drive> -rebootcount 2`, so Windows does not ask for a BitLocker recovery key after the boot order change, and Windows turns protection on again by itself after the next Windows starts. On a failed install the installer turns BitLocker protection back on. The installer writes `C:\ProgramData\ZanOS\zubi-install.log` and a diagnostics file `C:\ProgramData\ZanOS\zubi-diag.txt` (firmware, Secure Boot, `manage-bde -status`, `bcdedit /enum firmware`, `bcdedit /enum`, and the Zubi start logs), and `Install-ZanOS.exe --diagnose` writes the diagnostics file without changes. `overlay/etc/initramfs-tools/scripts/local-top/zz-zubi` now writes the boot log to `C:\ZanOS\zubi-boot.log`, and on an error writes the exact error text, `/proc/cmdline` and the last 200 `dmesg` lines to `C:\ZanOS\zubi-last-error.txt`. The root file system was missing `initramfs-tools`; installed it, rebuilt `/boot/initrd.img-6.12.122`, and added `initramfs-tools` to `packages.list`. Updated `zubi/README.txt`, `README.md`, `site/docs.html` and `site/download.html`. Rebuilt the Zubi programs with `bash zubi/build-zubi.sh`; the installer, uninstaller and resize self-tests pass. Rebuilt the Zubi boot files (`wubildr`, `grubx64.efi`) with the ZanOS MOK and rebuilt `ZanOS-1.0-amd64-workstation-server.iso` on Ubuntu/WSL with `./build.sh pack`; new ISO SHA-256 `fd54ff5be14b0dc59f1d32fa1d65acb4c0af6a40ff7fae22698408c754727d63`, 6,173,282,304 bytes (5.75 GiB), built 22 Dec 2026. Copied the ISO to `dist/` and `site/downloads/`; updated `dist/*.sha256`, `site/downloads/*.sha256`, `zubi/iso.sha256`, `README.md` and `site/download.html`. Rebuilt `site/downloads/ZanOS-Zubi.zip` (SHA-256 `506f1b3a15aafb04ce32a43eee9c3593cc9c80f1941680618bce82d1b501e1e4`, 2,893,761 bytes). `tools/check-site-hashes.sh` reports `SAME` for the ISO and `OK` for the Zubi ZIP and source archive. Rebuilt `site/downloads/ZanOS-1.0-source.tar.gz` with `bash distro.sh` so it includes the new `build.sh`, `README.md`, docs, Zubi changes and `packages.list` change; its new SHA-256 is in `site/downloads/ZanOS-1.0-source.tar.gz.sha256` and on `site/download.html`.

### Fix the Secure Boot start after the kernel rebuild

- Signed the rebuilt kernel `vmlinuz-6.12.122` with the ZanOS Machine Owner Key (MOK). The kernel built for Android binderfs was not signed for Secure Boot, so with Secure Boot on the Zubi start stopped at the kernel signature check. Added `sign_kernel` to `build.sh`: `./build.sh pack` now signs each kernel in the root file system with the MOK (key path from `MOK_KEY`, default `/root/zanos-mok/MOK.key`) and checks it with `sbverify`. `write_iso` now removes `MOK.key` and `MOK.pem` from the ISO folder before writing the image, so the private key is never shipped; an earlier build had left `MOK.key` in the ISO folder. Rebuilt `ZanOS-1.0-amd64-workstation-server.iso` on Ubuntu/WSL with `./build.sh pack`; new ISO SHA-256 `341cfb4c35b1710d48cf785eb4c58ebd6c3678a5f82f3db50742cf4013fedea9`, 6,088,384,512 bytes (5.67 GiB), built 22 Dec 2026. Removed old copies `vmlinuz-6.12.122+deb13-amd64` and `initrd.img-6.12.122+deb13-amd64` from the ISO `live/` folder (the boot menu does not use them). Updated `README.md`, `site/download.html`, `site/docs.html` and `zubi/README.txt` to say that GRUB and the kernel are signed with the ZanOS MOK. Copied the ISO to `dist/` and `site/downloads/`; updated `dist/*.sha256`, `site/downloads/*.sha256`, `zubi/iso.sha256`, `README.md` and `site/download.html`. Rebuilt `site/downloads/ZanOS-Zubi.zip` (SHA-256 `798c81f749f8ce606bda209cb5dc54e237cb3a027af8fd58650d01fb4de00f91`) with the new `iso.sha256` and `README.txt`. `tools/check-site-hashes.sh` reports `SAME` for the ISO and `OK` for the Zubi ZIP and source archive.

### ISO rebuild with kernel binderfs for Waydroid

- Rebuilt the Debian 13 kernel with `CONFIG_ANDROID_BINDER_IPC=y` and `CONFIG_ANDROID_BINDERFS=y` (the stock Debian kernel only enables binder IPC, not binderfs), installed the new `linux-image-6.12.122_6.12.122-4_amd64.deb` into the rootfs, and removed the kernel source tree and build dependencies. Updated `build.sh` `write_iso` to select the kernel whose config has `CONFIG_ANDROID_BINDERFS=y`. Rebuilt `ZanOS-1.0-amd64-workstation-server.iso` on Ubuntu/WSL with `./build.sh pack`; new ISO SHA-256 `be2a9c70d8c8f6603f873cf861a261af6e4611050192308eb5bc40625f802d0f`, 6,242,697,216 bytes (5.81 GiB), built 22 Dec 2026. Copied the ISO to `dist/` and `site/downloads/`; updated `dist/*.sha256`, `site/downloads/*.sha256`, `zubi/iso.sha256`, `README.md` and `site/download.html`. `tools/check-site-hashes.sh` reports `SAME` for the ISO and `OK` for the Zubi ZIP and source archive.

### Secure Boot keys on the ISO

- `build.sh` `write_iso` now copies `zubi/boot/MOK.cer` and `/root/zanos-mok/MOK.crt` (if present) to the root of the ISO image, so the Secure Boot public certificate can be found and enrolled. The private key is not shipped.

### ISO rebuild with Android packages

- Rebuilt `ZanOS-1.0-amd64-workstation-server.iso` on Ubuntu/WSL with `./build.sh rootfs` then `pack` so the Waydroid (Android) packages and the Secure Boot keys are included; new ISO SHA-256 `361b2d26ce6b7b8139eac6b4c40046b0ba9a83febf654afe84d8f3057683ab64`, 9,486,643,200 bytes (8.84 GiB), built 21 Dec 2026. Copied the ISO to `dist/` and `site/downloads/`; updated `dist/*.sha256`, `site/downloads/*.sha256`, `zubi/iso.sha256`, `README.md` and `site/download.html`. `tools/check-site-hashes.sh` reports `SAME` for the ISO and `OK` for the Zubi ZIP and source archive.

### Android support (Waydroid)

- Added Android support to ZanOS through Waydroid, a container that runs a full Android system. Added `waydroid` (from trixie-backports), `cage`, `lxc` and the supporting packages to `packages.list`. Added the trixie-backports source to `overlay/etc/apt/sources.list`. Added `overlay/usr/local/bin/zanos-android` to start Waydroid inside a nested Wayland compositor (cage), since ZanOS uses X11, and `overlay/usr/share/applications/zanos-android.desktop` for the App Drawer. Added `overlay/etc/modules-load.d/zanos-android.conf` to load the `binder_linux` kernel module. Updated `README.md` to mention Android. Note: the Debian 13 kernel enables `CONFIG_ANDROID_BINDER_IPC` as a module but not `CONFIG_ANDROID_BINDERFS`; the kernel was rebuilt with both enabled (`CONFIG_ANDROID_BINDER_IPC=y`, `CONFIG_ANDROID_BINDERFS=y`) so Waydroid's binderfs is available.

### Linux top menu bar (global application menu)

- Added a macOS-style global application menu to the Xfce top panel in ZanOS, porting the ZanBar idea to Linux. The top bar now shows the focused program's menus (File, Edit, View and so on) through `xfce4-appmenu-plugin`, with `appmenu-gtk3-module` and `appmenu-registrar` exporting GTK application menus. Added both packages to `packages.list`. Updated `overlay/etc/skel/.config/xfce4/xfconf/xfce-perchannel-xml/xfce4-panel.xml` to place the AppMenu plugin in the top panel between the app drawer and the window list. Added `overlay/etc/environment` with `GTK_MODULES="appmenu-gtk-module"` so GTK menus are exported, and `overlay/usr/local/bin/zanos-appmenu-setup` (run from `overlay/etc/xdg/autostart/zanos-appmenu.desktop`) to set `/Gtk/ShellShowsMenubar`, `/Gtk/ShellShowsAppmenu` and `/Gtk/Modules` in Xfce xsettings. Updated `README.md` to mention the global menu. Extended the global menu to more programs: added `libdbusmenu-glib4` and `libdbusmenu-gtk3-4` to `packages.list` so Electron programs can export their menus (Electron uses its built-in global menu support when the D-Bus menu library is present). Qt programs are not covered, because Debian 13 does not package `appmenu-qt5`; they keep in-window menus. Rebuilt `ZanOS-1.0-amd64-workstation-server.iso` on Ubuntu/WSL with `./build.sh rootfs` then `pack` so the global menu packages are installed, using zstd level 15 for the squashfs; new ISO SHA-256 `fff5b94fcff9a7694177378a4ed767d0d7ef34b2683968dcd9cbc835a856592d`, 6,678,927,360 bytes (6.22 GiB), built 21 Dec 2026. Copied the ISO to `dist/` and `site/downloads/`; updated `dist/*.sha256`, `site/downloads/*.sha256`, `zubi/iso.sha256`, `README.md` and `site/download.html`.

### Automatic rebuild and signing of grubx64.efi

- Updated `zubi/build-boot.sh` so it builds `grubx64.efi` with the SBAT data from `zubi/boot/sbat.csv`, signs it with the ZanOS Machine Owner Key using `sbsign`, and checks the signature with `sbverify`. The script stops if the key or the signing tools are missing. The MOK private key stays outside the source tree: set `MOK_KEY` to its path (default `/root/zanos-mok/MOK.key`); the matching certificate is `zubi/boot/MOK.cer`, converted to PEM for `sbsign`. Updated `build.sh` (project and WSL host) with a new `boot` step (`./build.sh boot`) that runs `zubi/build-boot.sh`, made every `./build.sh pack` run it before it writes the ISO, and added `grub-pc-bin`, `grub-efi-amd64-bin`, `sbsigntool` and `openssl` to the host build tools. Updated `zubi/boot/SOURCES.txt`, `zubi/README.txt` and `README.md`. Rebuilt `zubi/boot/grubx64.efi` with the new step; new SHA-256 `2327e88732d47d3509437adc069088e19e4f1739dfac754b9eec828368e0705a`, signed with the ZanOS MOK; `sbverify` reports OK and the `.sbat` section is present. Rebuilt `ZanOS-1.0-amd64-workstation-server.iso` on Ubuntu/WSL with `./build.sh pack`, which ran the new boot step; new ISO SHA-256 `3f64c497d8f4f4dfeee2fed07e3ed05bc563633a76cc4218e9228a81fb05f7db`, 6,586,675,200 bytes (6.13 GiB), built 21 Dec 2026. Copied the ISO to `dist/` and `site/downloads/`; updated `dist/*.sha256`, `site/downloads/*.sha256`, `zubi/iso.sha256`, `README.md` and `site/download.html`. Rebuilt `site/downloads/ZanOS-Zubi.zip` (SHA-256 `94d133b907bf0079c91b3a09ea35601a5773d13d2c22eeed0d9c402dc2e5ba63`) and `site/downloads/ZanOS-1.0-source.tar.gz` (hash in its `.sha256` file). `tools/check-site-hashes.sh` reports OK.

### Fix Secure Boot red screen (signed shim, SBAT GRUB, new MOK)

- Fixed the Secure Boot boot chain in `zubi/boot/`. The old `shimx64.efi` was the unsigned copy from the Ubuntu `shim-signed` package, so the firmware rejected it with a red Security Violation screen and started Windows again. The custom `grubx64.efi` also had no `.sbat` section, which shim 15.4 and later rejects. Replaced `zubi/boot/shimx64.efi` with the signed Debian 13 shim (`shim-signed` 1.51~1+deb13u1+16.1-2~deb13u1, signed by Microsoft UEFI CA 2011 and 2023) and `zubi/boot/mmx64.efi` with the Debian-signed MokManager from `shim-helpers-amd64-signed` 1+16.1+2~deb13u1. The Debian shim trusts the Debian Secure Boot CA, so it trusts the Debian-signed ZanOS kernel and modules (also after kernel updates). Added `zubi/boot/sbat.csv` with the GRUB 2.14 SBAT metadata, updated `zubi/build-boot.sh` to pass `-s sbat.csv` to `grub-mkimage`, rebuilt `grubx64.efi`, generated a new ZanOS Machine Owner Key and signed `grubx64.efi` with `sbsign`. Updated `zubi/boot/MOK.cer` and `zubi/boot/SOURCES.txt`. The new MOK private key is kept outside the source tree at `/root/zanos-mok/MOK.key` on the WSL build host. Existing Zubi installs must enrol the new `MOK.cer` once on the blue MokManager screen; fresh installs enrol it on the first start. Updated `build.sh` (project and WSL host) to copy `sbat.csv` to the ISO's `zubi/boot/`, updated `tools/make-zubi-zip.py` to ship `sbat.csv`, and updated `README.md`, `zubi/README.txt`, `site/docs.html`, `site/download.html` and `LICENSE.md` with the boot chain and the blue-screen enrolment steps. Rebuilt `ZanOS-1.0-amd64-workstation-server.iso` on Ubuntu/WSL with `./build.sh pack`; new ISO SHA-256 `8770099bc304a6f7278b9fe8d7056dc8482bf391e1bad128581b207fdee08fd1`, 6,586,675,200 bytes (6.13 GiB), built 21 Dec 2026. Copied the ISO to `dist/` and `site/downloads/`; updated `dist/*.sha256`, `site/downloads/*.sha256`, `README.md`, `site/download.html` and `zubi/iso.sha256`. Rebuilt `site/downloads/ZanOS-Zubi.zip` (SHA-256 `4c7e5ea8b74bcb48fbadf7612eab0e336e880ac3faeacb53b5d2c1378fe82011`). Rebuilt `site/downloads/ZanOS-1.0-source.tar.gz` with `bash distro.sh`; its SHA-256 is in its `.sha256` file. Checked the signatures with `sbverify`: shim signed by Microsoft UEFI CA 2011 and 2023, MokManager and kernel signed by Debian Secure Boot CA, GRUB signed with the ZanOS MOK and with the `.sbat` section. `tools/check-site-hashes.sh` reports OK. The real Secure Boot start on hardware must be tried by the user.

### ISO rebuild with Secure Boot boot files in the ISO

- Fixed `build.sh` (the project copy and the WSL host copy) to copy `shimx64.efi`, `mmx64.efi` and `MOK.cer` into the ISO's `zubi/boot/` folder. Rebuilt `ZanOS-1.0-amd64-workstation-server.iso` on Ubuntu/WSL with `./build.sh pack`; the ISO now contains the Microsoft-signed shim, MokManager, MOK-signed GRUB and the MOK certificate. New ISO SHA-256 `2d4163fa48773a085e4c57f8984dcc6b616248f6a04f9dd849a0af7cee7ae1a2`, 6,586,675,200 bytes (6.13 GiB), built 21 Dec 2026. This ISO replaces the earlier rebuild (`d591f79238f26b70b351775d08eda9d3dfa35eae3f8c03e6f6945b84e03c08ba`), which lacked those boot files in its `zubi/boot/`. Copied the ISO to `dist/` and `site/downloads/`; updated `dist/*.sha256`, `site/downloads/*.sha256`, `README.md` and `site/download.html`. Updated `zubi/iso.sha256` to the new hash and rebuilt `site/downloads/ZanOS-Zubi.zip` (SHA-256 `304649875bbf6d39a16923460812a4000ae265834218653efef7d32d32d4b1c9`). Rebuilt `site/downloads/ZanOS-1.0-source.tar.gz` with `bash distro.sh` so it includes the fixed `build.sh` and the updated files; its SHA-256 is in its `.sha256` file. `tools/check-site-hashes.sh` reports OK.

### ISO rebuild with Secure Boot shim

- Rebuilt `ZanOS-1.0-amd64-workstation-server.iso` on Ubuntu/WSL with `./build.sh all`, using the updated Zubi boot files (Microsoft-signed shim, MokManager, MOK-signed GRUB) and installer. New ISO SHA-256 `d591f79238f26b70b351775d08eda9d3dfa35eae3f8c03e6f6945b84e03c08ba`, 6,586,675,200 bytes (6.13 GiB). Copied it to `dist/` and `site/downloads/`; `tools/check-site-hashes.sh` reports OK.

### Clean rebuild of all buildable artifacts

- Rebuilt `zubi/Install-ZanOS.exe`, `zubi/Uninstall-ZanOS.exe` and `zubi/Resize-ZanOS.exe` with `bash zubi/build-zubi.sh`; both self-tests pass. Rebuilt `site/downloads/ZanOS-Zubi.zip` (SHA-256 `9742025a261e184dd6d451f4f5fe9792f59448331a19d2b8044f7772edaf7856`) with `python3 tools/make-zubi-zip.py`. Rebuilt `site/downloads/ZanOS-1.0-source.tar.gz` (SHA-256 `cdcac8ab3bfc4774cbfebfd0e8b89e6769fab663cebdfd395bd66d02a279284e`) with `bash distro.sh`. `tools/check-site-hashes.sh` reports OK. The ISO was not rebuilt because that needs the Linux build host.

### AMD and Intel compatibility

- Added `amd64-microcode` and `intel-microcode` to `packages.list` so the image carries CPU microcode updates for both AMD and Intel processors.
- Added `firmware-linux` and `firmware-linux-nonfree` to `packages.list` for AMD and Intel graphics and device firmware.
- Added `all_video` to the BIOS GRUB module list in `zubi/build-boot.sh` so the Zubi boot menu works on a wider range of AMD and Intel graphics.

### ISO rebuild for AMD and Intel compatibility

- Rebuilt `ZanOS-1.0-amd64-workstation-server.iso` with the new microcode and firmware packages and the `all_video` GRUB change. New ISO SHA-256 `78f28d529d7bf33e1db379803fd8f6076792928caa73c501bc713c602142ac2d`, 6,586,675,200 bytes (6.13 GiB), built 20 Dec 2026. Updated `dist/*.sha256` and `site/downloads/*.sha256`. `tools/check-site-hashes.sh` reports OK. Updated the expected ISO SHA-256 in `zubi/src/zanos-zubi.cpp` to the new hash and rebuilt `site/downloads/ZanOS-Zubi.zip` (SHA-256 `1160948fa4802f94e21959e6aa61da6e77700f2601ca07a9e8f38e3da02c9ad4`).

### Check the ISO hash before install (sidecar)

- `Install-ZanOS.exe` now reads the expected ISO SHA-256 from a sidecar file named `iso.sha256` next to the program instead of a value built into the program. This removes the hash cycle: the Zubi ZIP can be updated for a rebuilt ISO without rebuilding the installer. If the sidecar is missing, the hash check is skipped. Shipped `zubi/iso.sha256` with the current ISO hash. Rebuilt the three programs and `site/downloads/ZanOS-Zubi.zip` (SHA-256 `cd3a44f7645071e915979c733b56949d83d620dc5c86274289ba3ff1471d77b0`).

### Secure Boot support in Zubi

- Removed the hard stop when Secure Boot is on in `zubi/src/zanos-zubi.cpp`: the installer now allows the install and tells the user to enrol the Machine Owner Key (MOK) on the first start. Updated `zubi/README.txt`, `README.md`, `site/download.html`, `site/docs.html` and the ZanOS man page to say Secure Boot can stay on. Rebuilt the three programs and `site/downloads/ZanOS-Zubi.zip` (SHA-256 `83d63a78696c95f80752221253bc8d6dad8f26b8036bae392184db6436c4f3a3`). Note: the boot files are still unsigned in this tree; a fully signed build still needs a MOK signing step.

### Secure Boot shim and MOK signing

- Downloaded the Microsoft-signed `shimx64.efi` and `mmx64.efi` from the Ubuntu `shim-signed` package into `zubi/boot/`. Generated a ZanOS Machine Owner Key, signed `zubi/boot/grubx64.efi` with it using `signtool.exe`, and shipped `zubi/boot/MOK.cer`. Updated `zubi/src/zanos-zubi.cpp` so the UEFI install copies the shim, MokManager, signed GRUB and MOK certificate to `\EFI\ZanOS` and creates the firmware boot entry for `shimx64.efi`. Updated `tools/make-zubi-zip.py` and `zubi/README.txt`. Rebuilt the three programs and `site/downloads/ZanOS-Zubi.zip` (SHA-256 `b114b46020f52213f8eab496c00fa1a22103a071d4a61a02028a3cc0557ddef0`).

### Document the shipped iso.sha256 sidecar

- Listed `iso.sha256` as a shipped Zubi file in `zubi/README.txt`, `README.md`, `site/download.html` and `site/docs.html`, and explained when the ISO hash check runs (install from an ISO file with a sidecar present) and when it is skipped (install from a disc, or no sidecar found). Added `iso.sha256` to the file list in `tools/make-zubi-zip.py` so the sidecar ships in `site/downloads/ZanOS-Zubi.zip`. Rebuilt `site/downloads/ZanOS-Zubi.zip` (SHA-256 `200c4ac575647c5199795b35627d0e448ee2e09b0a00f5c909226386d9710626`).

### Check the ISO hash before install

- Made `Install-ZanOS.exe` check the SHA-256 of the ISO file before copying any files. It computes the hash of the ISO and compares it with the expected ZanOS 1.0 ISO hash, and fails early with a clear message if they do not match. Added the SHA-256 helper and linked `advapi32`. Rebuilt the three programs and `site/downloads/ZanOS-Zubi.zip` (SHA-256 `e61dd40430ca42cd244e456d877f9e89d5f61df73f6c7b4bf112d81aff49a0dc`).

### Verify resize growth on boot

- Made `Resize-ZanOS.exe` able to check that a resize really took effect: added `--verify`, which reads `zubi.conf`, `resize.pending` and `resize.result` and reports whether `root.disk` and the file system grew. Added a resize self-test (`--selftest`) with checks for the new helpers. Updated `overlay/usr/local/sbin/zanos-zubi-grow` to record before/after device and file-system sizes in `/host/ZanOS/resize.result`, check that `resize2fs` succeeded, that `root.disk` reached the requested size, and that the file system grew, and to keep `resize.pending` when a check fails so the next boot retries. Rebuilt the three programs and `site/downloads/ZanOS-Zubi.zip` (SHA-256 `e12004860ee1ae868fd1dcfb24ce6ccd0f27259b8749b7063daf582012667a41`).

### Zubi window polish

- Made the installer, uninstaller and resize windows more professional and
  appealing in `zubi/src/zanos-zubi.cpp`: added the program icon to the window
  title bar and header, a taller header band with an accent stripe, a footer
  band, and a version line in the installer header. The resize window now uses
  the same header, footer and icon style, with a larger client area and a note
  about file-system growth. Centered all three windows on screen. Rebuilt the
  three programs and `site/downloads/ZanOS-Zubi.zip`
  (SHA-256 `a8e98260a3ea7594570d3e91564364154f61cf7b914c479acaeaae81674e92de`).
- Reviewed and cleaned up the GUI code in `zubi/src/zanos-zubi.cpp`: cached the
  program icon instead of loading it on every paint, replaced repeated brush
  creation with a small fill helper, removed the unneeded white-brush globals,
  centered windows on the nearest monitor, and shared one window-class setup
  helper for the three windows. Rebuilt the three programs and
  `site/downloads/ZanOS-Zubi.zip`
  (SHA-256 `d157a29b9f40ca64d7cdaf5363b2747ae936375697396e6ffe22f1a95ba3e6c6`).
- Further cleaned `zubi/src/zanos-zubi.cpp`: removed duplicate window-handle globals and an unused finish-text handle, and made the resize window support Tab navigation with `IsDialogMessageW`. Rebuilt the three programs and `site/downloads/ZanOS-Zubi.zip` (SHA-256 `e5c3f175fa2d76499741be00b1aa75707dec9b03b2fce5fc52b42355d42607cf`).

### Zubi resize utility

- Added `Resize-ZanOS.exe` to Zubi (`zubi/src/zanos-zubi.cpp`): a self-contained
  Windows utility that grows the ZanOS disk. It enlarges `C:\ZanOS\disks\root.disk`,
  updates `zubi.conf`, and writes `C:\ZanOS\resize.pending`. ZanOS grows its file
  system on the next start via the new `zanos-zubi-grow` service. Added
  `overlay/usr/local/sbin/zanos-zubi-grow` and its systemd unit, enabled in
  `overlay/etc/initramfs-tools/scripts/local-top/zz-zubi`, and `build.sh` modes.
  Rebuilt the Zubi programs and `site/downloads/ZanOS-Zubi.zip`
  (SHA-256 `6d79c2224ebf44c2c80933b42bb98f6515309a4732dd0fb38709c2f26159934e`).

### Install safety and rollback

- Made `Install-ZanOS.exe` safer in `zubi/src/zanos-zubi.cpp`: it now uses an
  install lock file (`ZanOS.install.lock`) to stop two installs at once, checks
  for and removes a partial or interrupted previous install before starting,
  saves install state (`install.state`) and writes `install.complete` only at
  the end, and runs rollback on any failure. Rollback now finds ZanOS boot
  entries even when the saved GUID is missing, and removes the lock and state
  files. Rebuilt the three programs and `site/downloads/ZanOS-Zubi.zip`
  (SHA-256 `30547a03a09ba60c16b7405b52db0b8ea84649ee392cdaabf5f0a4be2d823500`).

### Safer resize

- Made `Resize-ZanOS.exe` safer in `zubi/src/zanos-zubi.cpp`: it now uses a
  lock file (`resize.lock`) to stop two resizes at once, reuses a stale lock
  only when the old process is gone, checks free space before growing
  `root.disk`, grows the disk with error checking and size verification, and
  updates `zubi.conf` by writing a temp file and renaming it. The CLI path
  (`--size-gb`) and the GUI now share this code. Rebuilt the three programs
  and `site/downloads/ZanOS-Zubi.zip` (SHA-256
  `591c0dedfc8f7a2358df973e62fbb793f4465a143388757a6b2dd26eb9af83f2`).

### Disk size above 64 GB

- Removed the 64 GB cap on the ZanOS disk in `zubi/src/zanos-zubi.cpp`: the
  installer now accepts 20 GB or more, subject to free space on C:. The Disk
  size page uses a number field instead of a fixed list. Updated the help text,
  `zubi/README.txt`, `README.md` and `site/docs.html`. Rebuilt
  `zubi/Install-ZanOS.exe` and `zubi/Uninstall-ZanOS.exe`, and rebuilt
  `site/downloads/ZanOS-Zubi.zip` (SHA-256
  `db5dd1bd94a8dc51e58b5f66f4f52b9368117e88dbceebc65351ad0881869e28`).
  The ISO still ships the old programs; rebuild it to refresh them.

### License file

- Added `LICENSE.md`: lists the copyright and terms of the ZanOS project
  files, the licenses of the 2,881 Debian packages and the extra layers in
  the image (Darling, bsdulator, FreeBSD, Zig, Freebuff Desktop, VSCodium,
  the WhiteSur themes and the Zubi GRUB boot files), where the full license
  texts are, the full text of the BSDulator Source Available License 1.0,
  and all 1,317 license expressions in the image's Debian copyright files.
  Updated `CHANGES.md`.
- `LICENSE.md` now ships with the artifacts: `build.sh` copies it to the ISO
  top folder and the `zubi/` folder, `tools/make-zubi-zip.py` adds it to the
  Zubi package as `ZanOS-Zubi/LICENSE.md`, and `zubi/README.txt` lists it.
  Rebuilt the ISO, the Zubi ZIP and the source archive. New ISO:
  `ZanOS-1.0-amd64-workstation-server.iso`, 6,586,675,200 bytes (6.13 GiB),
  built 20 Dec 2026, SHA-256
  `082d9bec1aa5cf1711e3fbd9ddff0c9755a349ba8ff91e35f16d95529c7e2107`.
  New Zubi ZIP: `ZanOS-Zubi.zip`, 954,162 bytes (932 KB), SHA-256
  `7a640232f1bc414e207b6e677b8c765f50540deb272857b4f2802e53710ace36`.
  New source archive: `ZanOS-1.0-source.tar.gz`, 10,320,554,812 bytes
  (9.61 GiB), SHA-256
  `226764593424af7d89e9d58fb22ad126e9b55fd6b528d900852eed253d9dc919`.
  Updated `README.md`, `site/download.html`, `dist/*.sha256` and
  `site/downloads/*.sha256`. `tools/check-site-hashes.sh` reports `SAME` for
  the ISO `.sha256` file, `OK` for the Zubi ZIP and the source archive, and
  `DIFFER` for the ISO until the locked `dist/` ISO file is replaced with
  `dist/ZanOS-1.0-amd64-workstation-server.iso.new`. Updated `CHANGES.md`.

### Zubi first start on real hardware

- Fixed `overlay/etc/initramfs-tools/scripts/local-top/zz-zubi`: `mount_host` and
  `probe_mount` now fall back to ntfs-3g with `force,remove_hiberfile` when the
  normal mount fails, so a Windows disk left hibernated by Fast Startup no
  longer makes the first start drop to a busybox shell. The panic messages now
  name Fast Startup / hibernation and `chkdsk` as the cause.
- Rebuilt ISO: `ZanOS-1.0-amd64-workstation-server.iso`, 6,586,675,200 bytes
  (6.13 GiB), built 20 Dec 2026, SHA-256
  `56f91c37ad6d8bde0b21394bf4812c759a2a35576f70c204d4adbea4749fee12`.
  This rebuild replaces the 19 Dec rebuild
  (`8962448c97b1bd9eb5dc2359aef51569862cf243d38658a8043c86e27e1446d3`),
  whose start image had a `dd ... status=progress` line that the busybox `dd`
  in the start image rejects. That made the Zubi first start drop to a busybox
  shell. The ISO now uses the tested `truncate` allocation again, and its
  system image also has the fixed `zz-zubi` script and start image.
  Updated `README.md`, `site/download.html`, `dist/*.sha256` and
  `site/downloads/*.sha256`, and copied the new ISO to `site/downloads/` and
  `dist/ZanOS-1.0-amd64-workstation-server.iso.new`. The old `dist/` ISO file
  is still locked by a system filter in this session, so
  `tools/check-site-hashes.sh` reports `SAME` for the `.sha256` file, `OK` for
  the Zubi ZIP and source archive, and `DIFFER` for the ISO until `.new` is
  renamed to `.iso` (or the computer is restarted).
- Booted the rebuilt ISO in QEMU on the existing NTFS host image
  (UUID `688FF8E50560FE7D`) with a serial console and ran the Zubi first-start
  path from scratch: Zubi made `root.disk`, copied the system, started the
  installed ZanOS, and reached `zanos login:` with no busybox shell.

### Zubi first start reaches the login prompt

- Fixed `overlay/etc/initramfs-tools/scripts/local-top/zz-zubi`: the `rsync`
  step now keeps the `/dev`, `/proc`, `/sys`, `/run`, `/tmp`, `/media`,
  `/mnt` and `/lost+found` directories (exclude `/*` instead of the whole
  directory), so the installed system has the virtual file system mount points
  and systemd can start; the first start no longer panics with
  "Attempted to kill init".
- Rebuilt the initramfs and the ISO with the fixed script. New ISO:
  `ZanOS-1.0-amd64-workstation-server.iso`, 5,511,131,136 bytes,
  SHA-256 `da1913d52dc4977022f9e0959f0904a175add202305b6abb64a201adc066e973`.
- Updated `README.md`, `site/download.html`, `dist/ZanOS-1.0-amd64-workstation-server.iso`
  and `site/downloads/ZanOS-1.0-amd64-workstation-server.iso` plus their
  `.sha256` files. `tools/check-site-hashes.sh` passed.
- Booted the new ISO in QEMU with a serial console and ran the Zubi first-start
  path: `root.disk` was created as ext4 (label `ZanOS-Zubi`, 20 GB) and ZanOS
  reached the `zos-test login:` prompt instead of a busybox shell.

### Automatic CHANGES.md updates

- Added `tools/update-changes.py`. It rewrites the **Current artifacts
  (automatic)** block in `CHANGES.md` with the current ISO size, build date
  and SHA-256, the Zubi ZIP size and SHA-256, and the source archive pointer.
- `tools/make-zubi-zip.py`, `distro.sh`, `distro.bat` and
  `tools/check-site-hashes.sh` now run the updater automatically after they
  rebuild or check an artifact, so `CHANGES.md` stays in step with the files.
- `tools/make-zubi-zip.py` now gives the ZIP folder entries a fixed timestamp,
  so the same files always make the same ZIP SHA-256.
- Added `AGENTS.md` with the rule that every change updates `CHANGES.md`
  without a request, and updated the rules at the top of `CHANGES.md`.

### Zubi modern setup and uninstall wizard

- Replaced the plain Zubi log window with a modern installer and uninstall
  utility in `zubi/src/zanos-zubi.cpp`: a wizard with Welcome, Account, Disk
  size, ZanOS files, Progress and Finish pages, plus an Uninstall window with
  Confirm, Progress and Finish pages. It uses themed Windows controls, one
  shared program for both modes, inline checks on the account page, a
  progress bar, and Restart now / Close buttons on the last page.
- The ZanOS files page uses the ZanOS disc when present, then a ZanOS ISO
  file, and has a Browse for ISO button.
- Fixed the blank first window when the program starts without administrator
  rights: the elevated copy now starts alone and the starter exits.
- The uninstaller now also removes extra or stale "ZanOS 1.0" firmware boot
  entries and resets the firmware boot timeout.
- Updated `zubi/manifest.xml` (common controls v6), `zubi/build-zubi.sh`
  (links comctl32 and comdlg32), `zubi/README.txt`, `README.md` and
  `site/docs.html`.
- Embedded distinct icons in the two programs: added `zubi/install.ico` and
  `zubi/uninstall.ico`, added icon entries to `zubi/resource.rc`, and changed
  `zubi/build-zubi.sh` to build `Install-ZanOS.exe` and `Uninstall-ZanOS.exe`
  separately with `windres -D INSTALL_ICON` and `windres -D UNINSTALL_ICON`.
  Rebuilt `site/downloads/ZanOS-Zubi.zip`: SHA-256
  `90dd72d24f67f2517d168869364bccb4225db735174263fbafaceb32283a726e`.
- Rebuilt the ISO so the start image carries the full `mke2fs`, `chroot` and
  `blkid` programs under the `zanos-zubi-*` names: the first Zubi start script
  now uses them instead of the busybox applets, so `mke2fs -t ext4` succeeds and
  `root.disk` is made and filled instead of dropping to a busybox shell.
  New ISO SHA-256: `387d8110bd6da26c5d32cff8c107b74ff91e27e44607ff6d366d94e2d1e13288`
  (5,511,131,136 bytes, 5.13 GiB).
- Simplified the worker thread and cross-thread UI updates in
  `zubi/src/zanos-zubi.cpp`: `UiProgress` and `Out` now post `WM_ZUBI_PROGRESS`
  and `WM_ZUBI_LOG` instead of using blocking `SendMessageW`, so the worker
  no longer waits on the UI thread; the handlers free the posted strings.
  Removed dead code in the wizard finish handler and switched both window
  classes and the wizard body to a white background to avoid a black client
  area in dark mode.
- Rebuilt `site/downloads/ZanOS-Zubi.zip`: SHA-256
  `c11006166732ec9f6891924c909bba496a7f547e4adaf326f69e84edcfa0b977`.
- Rebuilt the ISO with the new programs in its `zubi/` folder:
  `ZanOS-1.0-amd64-workstation-server.iso`, built 19 Dec.
  SHA-256: `91a3097125f201fb1598b6fb3cf4d470f6852c7f0aeaef4d1871e70325693608`.
- Updated the ISO hash in `README.md`, `site/download.html`,
  `dist/*.sha256` and `site/downloads/*.sha256`.
- Rebuilt `site/downloads/ZanOS-1.0-source.tar.gz` with `bash distro.sh`; its
  SHA-256 is in its `.sha256` file.
- `tools/check-site-hashes.sh` passed: the site copies match `dist/`.

- Fixed the source archive from `distro.bat`: Windows `tar.exe` stores every
  file as `0666`, which made `./build.sh` and the other scripts fail after an
  unpack on Linux. `distro.bat` now runs `tools/archive-modes.ps1` to set
  `0755` on folders and program files and `0644` on the other files. Both
  `distro.sh` and `distro.bat` package all source files (build scripts,
  `packages.list`, `overlay/`, `patches/`, `assets/`, `zubi/`, `tools/`,
  `shots/`, `site/` and `CHANGES.md`); they leave out `dist/`, `work/`,
  `.freebuff/`, test screenshots and the files in `site/downloads/` except
  `HOW-TO.txt`.
- Documented `tools/archive-modes.ps1` in the checks table in `README.md`.
- `distro.sh` and `distro.bat` now print every step: the files they copy,
  leave out and remove, the list of source files and the count, the archive
  size, the SHA-256 hash and the old and new hash on the download page.

### Software sources in the archive

- `distro.sh` and `distro.bat` now include `os-sources/`, the source code of
  the software in the image:
  - `os-sources/debian/` holds the Debian source packages for all 2672
    installed packages, with the versions in the image: 1340 source packages,
    4299 files, 8.6 GiB. They come from the Debian trixie, trixie-updates and
    trixie-security pools and keep their pool paths.
  - `os-sources/extra/` holds Darling v0.1.20260608 as 161 archives (the
    main repository and its 160 submodules, in `extra/darling/`), bsdulator
    5fab5df, the FreeBSD 14.4-RELEASE source, the Zig 0.17.1 source, Freebuff
    Desktop v0.0.211, VSCodium 1.143.17232, VS Code 1.143.1 and the WhiteSur
    GTK and icon themes. The software sources total 4468 files, 9.64 GiB.
- Added `tools/os-sources.tsv` with the SHA-256 hash, size, path in
  `os-sources/` and URL of each software source file.
- Added `tools/get-os-sources.sh` and `tools/get-os-sources.ps1`. They
  download missing or damaged files from `tools/os-sources.tsv` and check each
  SHA-256 hash. The download scripts run them before they make the archive.
- Rewrote `tools/archive-modes.ps1` to read and write the archive as a stream,
  so the large source archive needs no large memory.
- Updated `README.md`, `site/download.html`, `site/downloads/HOW-TO.txt` and
  `os-sources/README.txt` to describe the software sources.
- Rebuilt `site/downloads/ZanOS-1.0-source.tar.gz` with `bash distro.sh`
  and `distro.bat`; the final archive is from `bash distro.sh`. Its SHA-256
  is in `site/downloads/ZanOS-1.0-source.tar.gz.sha256`.

## 2026-12-18

### Zubi (ZanOS inside Windows)

- Added the Windows installer and uninstaller in `zubi/`:
  `Install-ZanOS.cmd`, `Install-ZanOS.ps1`, `Uninstall-ZanOS.cmd` and
  `Uninstall-ZanOS.ps1`. It installs ZanOS in one sparse file,
  `C:\ZanOS\disks\root.disk`, on the Windows NTFS disk. It adds a BIOS or UEFI
  boot entry and does not make or change a partition.
- Added the Zubi boot files in `zubi/boot/`: `wubildr`, `wubildr.mbr`,
  `wubildr.cfg`, `wubildr-bootstrap.cfg`, `grubx64.efi`, `install.cfg` and
  `SOURCES.txt`, plus `zubi/build-boot.sh` to build them again.
- Added the first-boot and installed-boot scripts in `overlay/`:
  - `etc/initramfs-tools/hooks/zz-zubi` copies the tools into the start image.
  - `etc/initramfs-tools/scripts/local-top/zz-zubi` finds `/host`, mounts or
    creates `root.disk` with ntfs-3g, falling back to ntfs3, copies the system
    with rsync, makes the user, writes `grub.cfg` and writes the marker
    `/etc/zanos-zubi-installed`.
  - `etc/initramfs-tools/scripts/init-bottom/zz-zubi` finishes the mount switch
    to the installed system.
  - `usr/local/sbin/zanos-zubi-update-grub` and
    `etc/kernel/postinst.d/zz-zanos-zubi` write the Zubi boot menu again after
    a kernel update.
- Added the shutdown fix for Zubi:
  `usr/local/sbin/zanos-zubi-shutdown` runs `sync`, remounts `/` read-only, and
  falls back to sysrq `u` if the remount fails. The unit
  `etc/systemd/system/zanos-zubi-shutdown.service` runs it before systemd stops
  ntfs-3g. The first-boot script enables the unit.
- Updated `build.sh` to set safe modes for the new Zubi scripts, helper and
  service in the image.
- Added `zubi/README.txt` with the install steps, limits and common problems.
- Published `site/downloads/ZanOS-Zubi.zip` and its `.sha256` file.
  SHA-256: `931606717b035635c888df3bb37c83021b1ec1f0c12de262188fdd86f3e4aca5`
  (rebuilt on 18 Dec with the size fix in its `README.txt`).
- Updated `README.md` with the Zubi section.

### Zubi ported to pure C++

- Ported the Windows installer and uninstaller to pure self-contained C++
  programs: `zubi/src/zanos-zubi.cpp` builds `Install-ZanOS.exe` and
  `Uninstall-ZanOS.exe` with MinGW-w64. They use only the Windows API and the
  C++ standard library, with no PowerShell or script runtime. The old
  `Install-ZanOS.cmd`, `Install-ZanOS.ps1`, `Uninstall-ZanOS.cmd` and
  `Uninstall-ZanOS.ps1` wrappers were removed from `zubi/`.
- Rebuilt `site/downloads/ZanOS-Zubi.zip` from `zubi/`:
  SHA-256: `15a2b127aeebf30eac0668f2c7c02fd5a3766648811cfc54c3a2fed004d00b9c`
  (810,811 bytes, 792 KB). The ZIP now holds the C++ programs.
- Rebuilt the ISO so the C++ programs ship in its `zubi/` folder:
  `ZanOS-1.0-amd64-workstation-server.iso`, 5,801,951,232 bytes (5.4 GiB),
  built 18 Dec 09:11.
  SHA-256: `b74eec872b7ec06665da0ed01b1488077880668b509942cd0910b94e331a8595`.
- Updated the ISO hash in `README.md`, `site/download.html`,
  `dist/*.sha256` and `site/downloads/*.sha256`.
- `tools/check-site-hashes.sh` passed: the site copies match `dist/`.

### Build and downloads

- Rebuilt the ISO with `./build.sh rootfs` and `./build.sh pack` in WSL:
  `ZanOS-1.0-amd64-workstation-server.iso`, 5,801,951,232 bytes (5.4 GiB),
  built 18 Dec 05:11.
  SHA-256: `5070eff25e63074efaea76e609dcb03344cd651e6f04656398d2039b64abd4b0`.
- Copied the new ISO to `dist/` and updated `dist/*.sha256` and
  `site/downloads/*.sha256` with the new hash.
- Updated the hash, size and date in `README.md` and `site/download.html`.
- Rebuilt the source archive with `bash distro.sh`:
  `site/downloads/ZanOS-1.0-source.tar.gz`. Its current SHA-256 is in
  `site/downloads/ZanOS-1.0-source.tar.gz.sha256`.
- `tools/check-site-hashes.sh` passed. The site copies match `dist/`.
- Removed the temporary build files `/root/wi` and `/root/zanos-build/work`.

### Download fixes

- Replaced the old ISO in `site/downloads/` with the new ISO from `dist/`. The
  old file was 6,580,224,000 bytes and did not match the hash file.
- Extended `tools/check-site-hashes.sh` to compare the site ISO with the ISO in
  `dist/`, and to check the source archive and Zubi archive against their hash
  files. `--fix` now copies the image and its hash file from `dist/`.
- Corrected the image size on the site, in `site/downloads/HOW-TO.txt` and in
  `zubi/README.txt` from 6.1 GB to 5.4 GiB (5,801,951,232 bytes).
- Corrected the Darling version on `site/index.html` to v0.1.20260608, which
  matches `build.sh`.
- Added a note in `site/docs.html` that the Darwin prefix is in `/run/zanos/darling`
  on the live system and in `~/.darling` on an installed system.
- Added the Zubi and source links to the footer of `site/index.html`.
- Converted `zubi/Install-ZanOS.cmd` and `zubi/Uninstall-ZanOS.cmd` to CRLF line
  endings.
- Rebuilt `site/downloads/ZanOS-Zubi.zip` from `zubi/` so its `README.txt` has
  the 5.4 GiB size and its files match the source folder. The new SHA-256 is
  `931606717b035635c888df3bb37c83021b1ec1f0c12de262188fdd86f3e4aca5`; the download
  page and the `.sha256` file have the new hash.
- Added `CHANGES.md` to the README project folder table and updated the
  `tools/check-site-hashes.sh` description in `README.md`.
- Rebuilt the source archive with `bash distro.sh` so it includes `CHANGES.md`
  and these fixes. The download page source hash is updated too.

## 2026-12-23

### System Upgrade (apt-get update and apt-get upgrade)

- Made `zanos-upgrade-apply` prepare dpkg before it runs apt-get (`dpkg --configure -a`, `apt-get -f install`), create the apt list/archive directories, raise retries to 3, and set non-interactive needrestart/ucf options.

## 2026-12-17

### Zubi and upgrade work

- Added `distro.sh` and `distro.bat`. They package the source as
  `site/downloads/ZanOS-1.0-source.tar.gz` with its `.sha256` file and update
  the hash on `site/download.html`.
- Added the manual page `overlay/usr/share/man/man1/zanos.1` for `man zanos`.
- Added **Upgrade ZanOS** for installed systems:
  - `zanos-image-upgrade` and `zanos-image-upgrade-apply` in
    `overlay/usr/local/bin/`.
  - It copies system files, programs and the kernel from a newer live image,
    keeps home folders, accounts, network settings and server data, saves the
    old `/etc` and `/boot` in `/var/backups/zanos-upgrade-<date>`, and logs to
    `/var/log/zanos-release-upgrade.log`.
  - Added the **Upgrade ZanOS** desktop entry for the live desktop only.
  - Updated `README.md` and the web site.
- Fixed the login window to list the accounts made by the installer and by
  **User Accounts**: LightDM reads `/etc/passwd` and `accounts-daemon` is
  masked.
- Fixed account creation and the root password in the installer.
- Fixed **FTP** and **BIND** switches in **Server Setup**.
- Changed the **File System** desktop icon to **Home**.
- Removed the **Darwin (macOS)** and **FreeBSD** icons from the desktop. They
  stay in the menu and the App Drawer.
- Renamed the Calamares installer to **ZanOS Installer** and removed Debian
  references from it. Removed the installer beep sounds.
- Added `steam-installer` and the 32-bit Mesa packages
  (`mesa-vulkan-drivers`, `libglx-mesa0:i386`, `libgl1-mesa-dri:i386`).
- Added **VSCodium**, **Krita**, **OBS Studio** and **Freebuff Desktop**.
- Added the **Windows** layer (Wine 10.0): `zanos-windows`, the **Windows**
  console, **Run a Windows Program**, the `.exe` file association, and
  `zanos-windows --config`.
- Added the **User Accounts** app and `zanos-users-apply`.
- Updated the web site text, "Workstation & Server Edition" name, copyright
  line, screenshots, dates and package details.
- Erased the test virtual machines and freed space. Compacted the WSL Ubuntu
  virtual disk. Removed the empty `D:\Virtual Machines` folder.

## 2026-12-16

- Added **Server Setup** polish: a cleaner window with System, Light and Dark
  themes.
- Added **System Upgrade** for installed systems: `zanos-upgrade` and
  `zanos-upgrade-apply`; it updates packages and the kernel, and keeps files
  and settings. Fixed the window so its buttons stay above the dock at
  1280x800. The cancel path was tested.
- Added the dock **Trashcan** and kept it locked, so it cannot be moved,
  removed or deleted. Moved it to the far right of the dock.
- Added **zanos-plank** to start a fresh dock when it crashes or closes.
- Added **App Drawer** buttons in the dock and on the top bar.
- Changed the desktop to show only the system drive/hidden items, then named
  the one folder icon **Home**.
- Added **DMG Opener** (`zanos-dmg` with GUI and CLI) to list, extract and open
  `.dmg` files and `.app` folders.
- Added the **FreeBSD** layer: bsdulator built from source with
  `patches/bsdulator-zanos.patch`, the FreeBSD 14.4-RELEASE base system in
  `/opt/freebsd`, `zanos-freebsd`, **Run a FreeBSD Program** and the
  **FreeBSD** console.
- Added compilers for Linux, Windows and macOS: `gcc`, `g++`, `make`,
  `cmake`, `pkg-config`, the `x86_64-w64-mingw32-` and `i686-w64-mingw32-`
  compilers, and `zanos-macos-gcc` / `zanos-macos-g++` using Zig in
  `/opt/zig` (with `--arm64` for Apple Silicon).
- Added `mc`, `lynx` and `net-tools`.
- Added `Fail2Ban` support and kept the server stack off until **Server Setup**
  starts it.

## 2026-12-15

- Renamed "Aurora" to "Northern Lights" in the image, site, README and
  screenshots. Checked the rebuilt ISO for old names.
- Checked the new Northern Lights image in a VM: login screen and desktop
  start.

## 2026-12-14

- Added **Server Setup**: enable or disable Apache, MariaDB/MySQL, pure-ftpd,
  Sendmail, BIND and OpenSSH (client and server modes), with a theme switch and
  a Fail2Ban status line. Added the **Server Setup** dock item.
- Added **Darwin** to the login edition and renamed the image to
  **Workstation & Server Edition**.
- Added the **Fail2Ban** default setup and status timer for workstation and
  server modes.
- Made the **ZanOS Installer** work: brand folder, welcome picture and slides,
  user and root password, remove the live user, short password allowed,
  computer name defaults to `zanos`. The install icon is live-only.
- Added the **Run a macOS App** action and the Thunar action for `.app` folders.
- Fixed overlay modes in `build.sh` so no file in `/usr/local/bin` or
  `/usr/share/applications` is world-writable.
- Added the **Fail2Ban** status to Server Setup.
- Tested Mac apps with a window and reworded the README and docs to say what
  was tested, not a general rule.
- Updated site wording and the copyright line.

## 2026-12-13

- Fixed the login window (LightDM greeter) and made the desktop open on the
  same screen as the login window (virtual terminal 7).
- Added the macOS-style top bar and the **App Drawer**.
- Added the ZanOS **Plymouth** boot screen and fixed the black boot screen.
- Added **Darling** (Mac/Darwin layer):
  - pinned download hash and left out perl, ruby and python2 packages;
  - kept the Darwin prefix on disk, using `/run` only on the live overlay;
  - added trusted, executable desktop icons with a gvfs trust mark;
  - added `zanos-darwin` and the **Darwin (macOS)** menu entry.
- Made the desktop icons trusted with `zanos-trust-desktop`.
- Removed the leftover browser version files from the project root.
- Removed the one-off demo scripts. Moved the picture generators to `assets/`
  (`make-splash.py`, `make-art.py`, `make-installer.py`).
- Rebuilt the boot picture and updated the image and hash.
- Added the static web site in `site/` and the single-source README/IMAGES
  docs.
- Fixed the site for phone and tablet widths and made its download folder
  self-contained.
- Added `tools/check-site-hashes.sh` to keep the `dist/` and site hashes equal.
- Replaced Debian names with ZanOS names, rebuilt the image, and set the build
  output name to match `dist/`.
- Updated the build host packages and ran a full `./build.sh all` build; updated
  the hash, size and date in the README and site.

## 2026-12-12

- Replaced the browser-only ZanOS mockup with a bootable Linux live image and
  installer builder in `build.sh`.
- Made `build.sh` resumable: kept the downloaded base ISO and the unpacked root
  file system, and skipped steps that already succeeded.
- Built the first ISO in WSL2 and fixed build errors.
- Moved the required files and the ISO to `dist/`.
- Fixed the wallpaper start script so it does not leave a black desktop by
  restarting `xfdesktop` reliably.
- Added the **ZanOS Installer** flow and tested an install in QEMU.
- Added the trusted desktop icons, panel, dock, wallpaper and app drawer
  layout for the Xfce desktop.
