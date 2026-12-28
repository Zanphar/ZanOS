# ZanOS 1.3 "Northern Lights"

ZanOS is a live desktop and installer for 64-bit PCs. It uses the Xfce desktop. You
can boot it from a USB stick and use it straight away, install it to a disk with
the ZanOS Installer, or install it inside Windows in one file on the NTFS disk
(Zubi).

The image starts on BIOS and on UEFI machines. The live account is `zanos` with the
password `zanos`.

*The actual ISO images and source files are available on [CharlieWARE SOFTWARE](https://www.chware.org/ZanOS/) as these files are too large for GitHub to support.*

---

## The image

The image is in the `dist` folder. It boots a live desktop and installs to a disk.

| File | Sign-in | Built | Use it for | Size |
| --- | --- | --- | --- | --- |
| `ZanOS-1.3-amd64-workstation-server.iso` | Login window, user `zanos`, password `zanos` | 28 Dec | Daily use and installs. | 7,384,301,568 bytes (6.88 GiB) |

A `.sha256` file sits next to it:

| File | SHA-256 |
| --- | --- |
| `ZanOS-1.3-amd64-workstation-server.iso` | `83cc0e802e8367391169dd8d82ca1077ca7e2d5d9ef15d0b877fcd5b9ab36633` |

### `ZanOS-1.3-amd64-workstation-server.iso` — the product

This is the image to give to a user. The ZanOS login window comes first, on virtual
terminal 7. After the password the desktop starts on that same screen, so no second
desktop runs out of sight on another terminal.

It has everything in it:

- the working ZanOS Installer: the brand file matches its folder name, so the
  installer starts; it creates the account you name, with your password, sets
  the root password you enter, and removes the live account `zanos` from the
  disk. A short password is accepted, but it cannot be empty, and the default
  computer name is `zanos`. Its welcome
  picture and its slides show the ZanOS logo and the ZanOS desktop, not Debian
  art;
- **Repair and Reinstall** in the same **ZanOS Installer** window: **Repair
  ZanOS** puts the system files, programs and boot files from the live image
  back on an installed disk and keeps your files, accounts and settings;
  **Reinstall ZanOS** installs the system files again and resets the system
  settings to the defaults in the image while keeping your home folders,
  accounts, network connections and server data. Both list each installed
  ZanOS, save the old `/etc` and `/boot` in
  `/var/backups/zanos-repair-<date>` or `/var/backups/zanos-reinstall-<date>`,
  and write a line to `/var/log/zanos-installer.log`;
- the corrected file permissions, the working **Server** app, **Fail2Ban** and **ClamAV** (antivirus, in both client and server modes);
- the **Darling** layer, the Darwin code, so macOS command line programs run
  (`sw_vers` prints macOS 11.7.4). The two Mac apps with a window that were tried
  did not start; see the note below;
- the **FreeBSD** layer, the bsdulator code, so FreeBSD command line programs run
  from the FreeBSD 14.4-RELEASE base system (`uname -a` prints FreeBSD
  14.4-RELEASE). It runs as a normal user and needs no virtual machine; see the
  note below;
- the **Windows** layer, Wine 10.0, so 64-bit and 32-bit Windows programs run.
  Open **Windows** for a Windows command prompt, or **Run a Windows Program**
  for a `.exe` file; see the note below;
- **compilers** for programs on Linux, Windows and macOS: `gcc`, `g++`, `make`,
  `cmake` and `pkg-config` for Linux; `x86_64-w64-mingw32-gcc`,
  `x86_64-w64-mingw32-g++` and the `i686-w64-mingw32-` versions for 32-bit
  Windows; `zanos-macos-gcc` and `zanos-macos-g++` for macOS (Intel by default,
  `--arm64` for Apple Silicon), with the Zig compiler in `/opt/zig`. See the
  note below;
- trusted desktop icons, so one click opens a launcher and Xfce does not ask
  "Untrusted application launcher". The **ZanOS Installer** and **Upgrade
  ZanOS** icons are on the live desktop only; the installed system does not get
  them;
- **Upgrade ZanOS**: start a newer ZanOS image, open **Upgrade ZanOS**, pick the
  installed system and press **Upgrade ZanOS**. It copies the system files,
  programs and kernel from the live image to the installed disk and updates
  the boot menu. Your home folders, accounts and passwords, network settings,
  server data and logs stay. Before it changes the disk it saves the old
  `/etc` and `/boot` in   `/var/backups/zanos-upgrade-<date>` on the installed system, and it writes a line to `/var/log/zanos-release-upgrade.log`. Same
  version restores the system files; an installed system newer than the image
  is not changed. Zubi installs (ZanOS inside Windows) are not in the list,
  because they are a disk image file on the Windows disk, not a partition. The
  window says when it finds a Zubi install: start that ZanOS and use **System
  Upgrade** in it;
- the sound volume starts at 50% (not at the maximum) and the level you set
  is saved for the whole system and put back at the next sign-in: all
  accounts share the level in `/var/lib/zanos/volume`, written by the
  background helper `zanos-volume`;
- the ZanOS boot screen in the start image, fitted to the screen;
- **ZanOS inside Windows (Zubi)**: install ZanOS in one file on the Windows
  NTFS disk, without changing a partition. See the Zubi section below.

---

## Check a download before you use it

The [ZanOS 1.3 GitHub release](https://github.com/ZanPhar/ZanOS/releases/tag/v1.3)
has the Zubi package and the SHA-256 hash files. The ISO and the source archive are
larger than the 2 GiB limit for GitHub release files, so they are on the download
page (`site/download.html` and `site/downloads/`).

Run this in the folder that holds the image:

```
sha256sum -c ZanOS-1.3-amd64-workstation-server.iso.sha256
```

A good file prints `OK`. A bad one prints `FAILED`; download it again. On Windows,
use `Get-FileHash .\ZanOS-1.3-amd64-workstation-server.iso -Algorithm SHA256` in PowerShell and
compare the printed value with the table above.

## Write a USB stick

The write replaces everything on the stick. Check the device name twice.

```
sudo dd if=ZanOS-1.3-amd64-workstation-server.iso of=/dev/sdX bs=8M status=progress
sync
```

On Windows and macOS, balenaEtcher also works; on Windows, Rufus works in DD mode.
Use a stick of 8 GB or more.

---

## Install inside Windows (Zubi)

The `zubi/` folder has a Windows installer and uninstaller that put ZanOS in a
file on the Windows NTFS disk, like Zubi. Both are self-contained C++ programs
(`Install-ZanOS.exe`, `Uninstall-ZanOS.exe` and `Resize-ZanOS.exe`, source in
`zubi/src/zanos-zubi.cpp`), so they do not need PowerShell or a script runtime.
They share one wizard-style interface with pages for the account, disk size,
ZanOS files, copy progress and the result.
The programs also ship on the ZanOS ISO in the folder `zubi/`: on Windows, open
the ISO and run `zubi\Install-ZanOS.exe`; you do not need the ZIP. The web site
has the same files as `site/downloads/ZanOS-Zubi.zip` (`ZanOS-Zubi.zip` with its
`.sha256` file); the files are also in `zubi/` in the source tree.

What it needs:

- Windows 10 or 11 on a 64-bit PC, with BIOS or UEFI start.
- The ZanOS ISO file (the same image that is on the download page).
- 20 GB or more free space on the Windows drive (C:). The default ZanOS disk
  is 24 GB; you can pick 20 GB or more.
- The Windows disk must be visible to Linux: set the SATA or NVMe controller
  to AHCI in the firmware settings, not AMD RAID or Intel RST/VMD. In RAID
  mode the disk is hidden from ZanOS and the Zubi start stops.
- Fast Startup off. Do not hibernate Windows. On UEFI computers, Secure Boot
  can stay on: the installer stages the MOK automatically, and on the first
  start the blue MokManager screen asks for confirmation and the password `1`
  (see the Secure Boot note below).

Steps:

1. Unpack `ZanOS-Zubi.zip` (or the `zubi/` folder), or open the ZanOS ISO and
   go to `zubi/`.
2. Double-click `Install-ZanOS.exe`. Answer Yes for administrator rights if
   Windows asks. Click Next. On the Account page, give the ZanOS user name,
   full name, computer name and password. On the Disk size page, pick the size
   (20 GB or more, default 24 GB). On the ZanOS files page, the installer shows
   the ZanOS disc or ISO file it found; click Browse for ISO... to pick another
   file, then click Install.
3. The installer copies the ISO files to `C:\ZanOS\install` and adds a boot
   entry. On the last page, click Restart now (or Close and restart later). On
   the next start, ZanOS makes `C:\ZanOS\disks\root.disk` and copies the
   system into it. This takes several minutes. Do not turn off the computer.
4. Sign in with the account you made. The Windows disk is at `/host` in ZanOS.

To start ZanOS again, pick **ZanOS 1.3** in the Windows boot menu (BIOS), or
open the computer boot menu (often F12, F11 or Esc) and pick **ZanOS 1.3**
(UEFI). On UEFI, Windows Boot Manager stays the normal start.

Notes:

- The ZanOS system is one file, `C:\ZanOS\disks\root.disk`. It grows as you
  add files in ZanOS. Keep free space on C: for it. Do not move or delete
  `C:\ZanOS`, `C:\wubildr` or `C:\wubildr.mbr` while ZanOS is installed.
- Zubi installs use **System Upgrade** in ZanOS for package and kernel
  updates. The kernel update hook `zz-zanos-zubi` writes the Zubi boot menu
  again. The **Upgrade ZanOS** desktop app on a newer live image does not list
  Zubi installs (it looks at disk partitions); it says so when it finds one.
  Use System Upgrade in the Zubi system instead.
- To remove ZanOS, run `Uninstall-ZanOS.exe` or use **Settings > Apps > ZanOS
  1.3 (inside Windows)**, then click Remove. It removes the recorded boot entry
  and any extra ZanOS boot entries (also `ZanOS 1.1` and `ZanOS 1.2` entries),
  the boot loader and `C:\ZanOS` with all files in it. If an old `ZanOS 1.2`
  uninstaller in `C:\ZanOS` cannot delete its own folder, run the new
  `Uninstall-ZanOS.exe` from the 1.3 ZIP or ISO as administrator instead; it
  finds the old folder, boot entries and EFI files without the registry record.
- An old Zubi install from ZanOS 1.1 or 1.2 has only Intel microcode in its
  start image and can stop in a BusyBox shell on an AMD PC. Run the new
  `Install-ZanOS.exe` from the 1.3 ISO or ZIP: when `C:\ZanOS\disks\root.disk`
  does not exist, it removes the old files, boot entries and EFI folder first,
  then installs 1.3 with the AMD and Intel microcode start image.
- `Install-ZanOS.exe --dry-run --iso <iso>` checks the steps without changes.
  `Install-ZanOS.exe --diagnose` writes a diagnostics file (BitLocker, boot
  entries, Zubi logs) without changes; run it as administrator.
  `Uninstall-ZanOS.exe --dry-run` shows what a removal would do.
- `Resize-ZanOS.exe` changes the size of the ZanOS disk. It reads
  `C:\ZanOS\disks\root.disk`, grows it and writes the new size in
  `C:\ZanOS\resize.pending`, and ZanOS grows its file system to match on the
  next start. Before the first start it sets the size in `C:\ZanOS\zubi.conf`,
  and the first start makes `root.disk` at that size. It also ships on the
  ZanOS ISO in `zubi/`. Shrinking is not supported.
- If BitLocker protection is on for the Windows drive, `Install-ZanOS.exe`
  turns it off for 2 restarts before it changes the boot entry; Windows turns
  it on again by itself after the next Windows starts. This stops the
  BitLocker recovery key prompt after the boot menu change. The Zubi GRUB menu
  also sets `tpm_fail_fatal=0`, so a GRUB TPM measurement error does not stop
  the start. The installer writes `C:\ProgramData\ZanOS\zubi-install.log` and
  `C:\ProgramData\ZanOS\zubi-diag.txt`; the first start writes
  `C:\ZanOS\zubi-boot.log` and, on an error, `C:\ZanOS\zubi-last-error.txt`.
  The Zubi boot shows its messages on the screen (no quiet or splash option),
  so an error text is visible before the shell prompt.
- Every start image carries the CPU microcode for AMD and Intel CPUs: the
  Zubi and installed system images, and the live desktop and safe graphics
  images on the ISO. The hook
  `overlay/etc/initramfs-tools/hooks/zz-cpu-microcode` runs last when an
  initramfs is made and adds each missing microcode file, also after a package
  or kernel update. `build.sh` checks both files in every start image and
  stops with an error if one is missing.
- `zubi/README.txt` has the full steps and the common problems.
- Secure Boot uses a signed boot chain: `shimx64.efi` -> `grubx64.efi` -> ZanOS kernel. The shim is the Debian 13 shim, signed by Microsoft. GRUB (`grubx64.efi`, with SBAT metadata) and the ZanOS kernel are signed with the ZanOS Machine Owner Key (MOK), so after the one-time enrolment the shim trusts them. The installer now stages the MOK for enrolment automatically on UEFI Secure Boot systems: it writes the `MokNew` and `MokAuth` EFI variables, so MokManager already has the key ready. On the first start, shim starts MokManager (`mmx64.efi`) by itself and shows a blue screen for confirmation: if "Verification failed" appears, press Enter; press Enter at "Shim UEFI key management", pick **Enroll MOK**, pick **Continue**, pick **Yes**, enter the password `1`, and pick **Reboot**. After that, ZanOS starts with Secure Boot on. You enrol the key only once per computer. The installer copies these files to `\EFI\ZanOS` on the EFI System Partition and creates the boot entry for `shimx64.efi`.
- To build the two programs again, run `zubi/build-zubi.sh` (needs
  `x86_64-w64-mingw32-g++`, from `g++-mingw-w64-x86-64` or MSYS2 MinGW-w64).
  `python3 tools/make-zubi-zip.py` rebuilds `site/downloads/ZanOS-Zubi.zip`,
  its `.sha256` file and the Zubi hash and size on the download page.
- To rebuild and sign the Zubi boot files, run `zubi/build-boot.sh` (needs
  `grub-pc-bin`, `grub-efi-amd64-bin` and `sbsigntool`). It builds
  `grubx64.efi` with SBAT data, signs it with the ZanOS MOK using `sbsign`, and
  checks the signature with `sbverify`. The private key is not in the source
  tree: set `MOK_KEY` to its path (default `/root/zanos-mok/MOK.key`). The
  default build step `./build.sh boot` runs it, and every `./build.sh pack`
  runs it before it writes the ISO.

---

## Restore from a repair or reinstall backup

Repair ZanOS and Reinstall ZanOS save the old `/etc` and `/boot` on the installed
disk in `/var/backups/zanos-repair-<date>/` or
`/var/backups/zanos-reinstall-<date>/`. Each backup folder has an `etc/` folder
and a `boot/` folder. Home folders and accounts are not in the backup, because
repair and reinstall keep them.

To restore settings or boot files from a backup:

1. Sign in as root, or use `sudo`.
2. Find the backup folder: `ls -d /var/backups/zanos-repair-* /var/backups/zanos-reinstall-*`.
3. Make a new backup of the current files first.
4. To restore settings, copy the backup files back:
   `cp -a /var/backups/zanos-repair-<date>/etc/. /etc/`.
5. To restore boot files, copy them back:
   `cp -a /var/backups/zanos-repair-<date>/boot/. /boot/`, then run `update-grub`.
6. Restart the computer.

Restore only the files you need. Do not restore a backup made by a different
ZanOS version without checking the files first.

## What is on the stick

- **Desktop**: Xfce with the ZanOS wallpaper, a top panel, a dock (Plank) and a small
  Python GTK app drawer that lists every program. The **App Drawer** button in the
  dock and the grid button on the top bar open it. The dock also holds the
  Trashcan; the dock icons are locked, so the Trashcan cannot be dragged, moved,
  removed or deleted. If the dock crashes or closes, it starts again by itself. The desktop shows one folder icon, **Home**: your home folder. The top bar carries a global application menu: the focused program's File, Edit and other menus appear there, in the macOS style, instead of inside each window. The bar keeps its own dark background and light text (`~/.config/gtk-3.0/gtk.css`, panel rules only), so it stays readable with a dark theme, a light theme or automatic colors.
  File System, Trash and all other drives, media and network shares are hidden.
- **Compiz**: the Compiz window manager with its main plugins and the CompizConfig Settings Manager are installed. Open **CompizConfig Settings Manager** in the App Drawer or the menu to pick effects, then **Compiz Start** to start Compiz in place of the Xfce window manager. Log out and sign in again to return to Xfce (xfwm4). If Compiz breaks the desktop and you cannot log out, press **Ctrl+Alt+F2**, sign in with your user name and password, type `DISPLAY=:0 xfwm4 --replace &`, then press **Ctrl+Alt+F7** to go back to the desktop with Xfce in control again.
- **Apps**: Firefox, Thunderbird, VLC, LibreOffice Writer, Calc and Impress, Evince,
  Rhythmbox, the archive manager, Catfish, Recoll, a terminal and a disk tool.
- **Help**: **ZanOS Welcome** in the menu or the App Drawer opens the Welcome
  page (`/usr/share/zanos/welcome.html`). For the ZanOS manual page, open a
  terminal and type `man zanos`. The page is `/usr/share/man/man1/zanos.1` and
  covers the desktop, the ZanOS commands and the compatibility layers.
- **User Accounts**: open **User Accounts** in the App Drawer or the menu to add,
  change or remove the normal accounts on the computer. **Add Account** makes the
  home folder from the desktop skeleton, sets the password and chooses Standard
  user or Administrator (sudo). **Edit** changes the full name, password or role.
  **Remove** can also delete the home folder and its files. Each change asks for
  the administrator password once through `pkexec`. You cannot remove the account
  you are signed in with, and the last administrator account stays an
  administrator. The login window reads its user list directly from the system
  accounts, so every account made by the installer or by User Accounts is in the
  list. The helper is `/usr/local/bin/zanos-users-apply` and it logs to
  `/var/log/zanos-users.log`.
- **Freebuff Desktop**: the free coding agent app. Open **Freebuff** in the App
  Drawer or the menu. The first start asks for a Freebuff account sign-in. The app
  updates itself.
- **VSCodium**: the free code editor, built from the open-source VS Code sources.
  Open **VSCodium** in the App Drawer or the menu.
- **Krita**: the digital painting program. Open **Krita** in the App Drawer or
  the menu.
- **OBS Studio**: screen recording and live streaming. Open **OBS Studio** in
  the App Drawer or the menu.
- **Server stack**: Apache with PHP, MariaDB, pure-ftpd, Sendmail, BIND
  and OpenSSH. These are real packages with real sockets. Server Setup has
  a theme switch (System, Light or Dark) that changes only its own window.
- **System Upgrade**: upgrades the packages on the installed system in one
  action. The window checks the Debian stable, update and security package
  lists, shows how many packages can be upgraded, and installs them all with
  one password prompt. It updates the desktop, programs, server packages,
  security fixes and the kernel, and keeps your files and settings. It works
  on an installed system; the live stick shows a note to install ZanOS first
  or to use Upgrade ZanOS with a newer image.
- **DMG Opener**: opens macOS disk images (`.dmg`) and extracts files or macOS apps.
  Double-click a `.dmg` file in Thunar, or open **DMG Opener** in the App Drawer. From a
  terminal, `zanos-dmg list FILE` shows the macOS apps and other items, `zanos-dmg
  extract-app FILE [FOLDER]` copies the `.app` folders out, `zanos-dmg extract FILE
  [FOLDER]` copies every file, and `zanos-dmg open FILE` extracts the image and opens the
  folder in Thunar. It reads HFS, HFS+ and APFS images with 7-Zip. A macOS app is a folder
  that ends in `.app`; it does not run as a Linux program. After you extract it, try it
  with **Run a macOS App**. Encrypted or damaged images cannot be opened.
- **Fail2Ban**: watches the OpenSSH sign-in in the systemd journal. After five
  failed tries in ten minutes it bans the address for one hour. It starts at boot
  in both modes, workstation and server. Its settings are in
  `/etc/fail2ban/jail.d/zanos.conf`. Server Setup shows one line for it: whether
  it runs, and how many addresses it has banned. It is not one of the switches.
- **macOS programs (Darwin)**: the Darling layer, the Darwin code in user space. It runs
  macOS command line programs such as `sw_vers` and `ls`. **Run a macOS App** starts a
  program from its `.app` folder, and `zanos-darwin --app <folder>` does the same from a
  terminal. In Thunar, right-click the `.app` folder and pick **Run a macOS App**. A
  double click on the folder opens it instead, because Thunar treats it as a folder.
  Two Mac apps with a window were tried in the test image, and neither started: MacDown
  stopped at a WebKit symbol that Darling does not have, and Hex Fiend asked for a Tcl
  framework that Darling does not ship. No other app with a window was tried. The
  perl, ruby and python2 packages are left out to keep the image small. The
  **Darwin (macOS)** icon is not on the desktop; open **Darwin (macOS)** in the App
  Drawer or the menu, or run `zanos-darwin` in a terminal.
- **FreeBSD programs**: the bsdulator layer, a FreeBSD system-call translator in
  user space. It runs the FreeBSD 14.4-RELEASE base system in `/opt/freebsd` as a
  normal user and needs no virtual machine. Open **FreeBSD** in the App Drawer or
  the menu for a FreeBSD console, or use `zanos-freebsd
  COMMAND` in a terminal. **Run a FreeBSD Program** starts a FreeBSD program file,
  and `zanos-freebsd --program FILE` does the same from a terminal. FreeBSD system
  paths (`/bin`, `/usr/bin`, `/etc`, `/usr/local` and others) point into
  `/opt/freebsd`; `/home` and `/tmp` are shared with ZanOS. In the test image the
  FreeBSD shell ran command lines with pipes and redirection, and so did `uname`,
  `ls`, `cat`, `grep`, `find`, `sed`, `awk`, `tr`, `wc`, `sort` and `mkdir`. The
  interactive FreeBSD shell does not work on a terminal in this layer, so the
  FreeBSD console runs each line you type as a separate FreeBSD shell command.
  Some FreeBSD programs do not work in this layer: `head` and `tail` stop at
  Capsicum ("unable to init casper"), `ps` cannot read kernel memory, and a shell
  script that starts with `#!/bin/sh` starts the Linux shell instead of the
  FreeBSD one.
- **Android apps**: the Waydroid layer, a container that runs a full Android
  system on ZanOS. Open **Android** in the App Drawer or the menu. The first
  start downloads the Android system image (about 1 GB) and needs network
  access. Android runs inside a nested Wayland window, because ZanOS uses
  X11. The kernel is rebuilt with binderfs enabled (`CONFIG_ANDROID_BINDERFS=y`)
  so Waydroid's binder filesystem is available.
- **Windows programs**: the Wine layer, a Windows API implementation in user
  space. It runs 64-bit and 32-bit Windows programs without a virtual machine or
  a copy of Windows. Open **Windows** in the App Drawer or the menu for a Windows
  command prompt, or use `zanos-windows COMMAND` in a terminal. **Run a Windows
  Program** starts a `.exe` file, and `zanos-windows --program FILE` does the
  same from a terminal. Double-clicking a `.exe` file in Thunar opens it with
  **Run a Windows Program**. The Windows drive `C:` is in `~/.wine/drive_c`;
  `/home` and `/tmp` are shared with ZanOS. `zanos-windows --config` opens the
  Wine settings window, and `winetricks` is installed for extra components.
  Many programs work; programs that need kernel drivers or anti-cheat software
  usually do not.
- **Windows Mode**: runs a full Windows 11 Pro system in a QEMU virtual machine
  with UEFI and a TPM 2.0 device. Open **Windows Mode** in the App Drawer or the
  menu to turn it on or off. Microsoft does not provide a direct Windows 11 Pro
  ISO download link, so the ISO must be downloaded by hand from the official
  Microsoft download page and picked in the app before Windows Mode can start.
- **Compilers**: tools to build programs for Linux, Windows and macOS. For example,
  `gcc hello.c -o hello` builds a Linux program, `x86_64-w64-mingw32-gcc hello.c
  -o hello.exe` builds a 64-bit Windows program (`i686-w64-mingw32-gcc` builds a
  32-bit one), and `zanos-macos-gcc hello.c -o hello` builds a macOS program for
  Intel Macs. Add `--arm64` after `zanos-macos-gcc` for Apple Silicon. `g++`,
  `x86_64-w64-mingw32-g++`, `i686-w64-mingw32-g++` and `zanos-macos-g++` do the
  same for C++. `make`, `cmake` and `pkg-config` are installed. The macOS
  compiler is Zig (`zig` in `/opt/zig`), which carries its own macOS headers and
  linker, so no Apple SDK is needed. Windows programs run with the Windows
  layer (Wine). macOS programs run only partly under Darling.

The test machine ran the image with 4 GB of memory. From a slow USB stick the start
takes about 100 seconds; from a disk it is much shorter.

---

## Packages in the image

`packages.list` is the source of this list. The `rootfs` step of `build.sh`
installs every package in it. ClamAV is the antivirus (`clamav`,
`clamav-daemon` and `clamav-freshclam`). The full list is:

<!-- packages:start -->
```
xfce4
xfce4-whiskermenu-plugin
xfce4-taskmanager
compiz
compiz-plugins-extra
xfce4-appmenu-plugin
appmenu-gtk3-module
appmenu-registrar
libdbusmenu-glib4
libdbusmenu-gtk3-4
lightdm
lightdm-gtk-greeter
python3-gi
gir1.2-gtk-3.0
gir1.2-gdkpixbuf-2.0
plank
sassc
git
thunar-archive-plugin
catfish
recoll
gnome-disk-utility
file-roller
polkitd
pkexec
sudo
zenity
network-manager-gnome
fonts-inter
fonts-noto-color-emoji
plymouth
plymouth-themes
initramfs-tools
live-boot
firefox-esr
thunderbird
vlc
libreoffice-writer
libreoffice-calc
libreoffice-impress
evince
rhythmbox
krita
obs-studio
build-essential
cmake
pkg-config
gcc-mingw-w64-x86-64
g++-mingw-w64-x86-64
gcc-mingw-w64-i686
g++-mingw-w64-i686
apache2
libapache2-mod-php
php
php-mysql
mariadb-server
mariadb-client
pure-ftpd
sendmail-bin
sendmail-cf
openssh-server
bind9
bind9utils
ufw
fail2ban
python3-systemd
clamav
clamav-daemon
clamav-freshclam
wine
wine64
wine32:i386
wine-binfmt
fonts-wine
winetricks
cabextract
steam-installer
mesa-vulkan-drivers
libglx-mesa0:i386
mesa-vulkan-drivers:i386
libgl1-mesa-dri:i386
waydroid/trixie-backports
cage
lxc
amd64-microcode
intel-microcode
firmware-linux
firmware-linux-nonfree
curl
wget
nano
vim-tiny
htop
rsync
unzip
mc
lynx
net-tools
qemu-system-x86
qemu-system-gui
qemu-utils
ovmf
swtpm
swtpm-tools
audacity
ardour
lmms
mhwaveedit
kdenlive
openshot-qt
shotcut
flowblade
pitivi
geany
codeblocks
codelite
qtcreator
kdevelop
emacs
neovim
```
<!-- packages:end -->

---

## The project folders

| Path | What is in it |
| --- | --- |
| `CHANGES.md` | The change log: completed changes and the rules for future entries. The automatic artifact block is refreshed by `tools/update-changes.py`. |
| `AGENTS.md` | Short rules for coding agents: update `CHANGES.md` for every change, and keep artifacts and hashes in step. |
| `dist/` | The finished image and its `.sha256` file. Nothing else. |
| `build.sh` | The builder. It runs in steps and can be resumed. |
| `os-sources/` | Source code of the software in the image: Debian source packages in `debian/` and the extra layers in `extra/`. It is large (about 9.6 GiB). `tools/get-os-sources.sh` or `tools/get-os-sources.ps1` fills it from `tools/os-sources.tsv`. |
| `distro.sh`, `distro.bat` | Make the source archive for the web site (`distro.sh` on Linux, WSL or Git Bash; `distro.bat` on Windows). They include `os-sources/` and download missing files first. |
| `packages.list` | The packages that go into the image. |
| `overlay/` | Files that are copied into the image, including the Zubi start-image hook and boot helper. |
| `zubi/` | Self-contained C++ installer, uninstaller and resize tool for ZanOS inside Windows (Zubi): `src/zanos-zubi.cpp`, `build-zubi.sh`, the built `Install-ZanOS.exe`, `Uninstall-ZanOS.exe` and `Resize-ZanOS.exe`, the boot files (`wubildr`, `wubildr.mbr`, `shimx64.efi` (Debian shim, Microsoft-signed), `mmx64.efi` (Debian MokManager), `grubx64.efi` (GRUB 2.14 with SBAT, MOK-signed), `MOK.cer`, `sbat.csv` and others), `README.txt` and `iso.sha256` (the ISO hash sidecar, optional). The programs also ship on the ISO in `zubi/` (without `iso.sha256`). |
| `patches/` | The bsdulator patch for the FreeBSD layer. |
| `assets/` | Pictures: boot screen, wallpapers, logo, app grid, and the scripts that draw them. |
| `tools/` | Checks: image tests in QEMU, one that keeps the site hash files in step (`check-site-hashes.sh`), and `update-changes.py`, which keeps the artifact facts in `CHANGES.md` in step automatically. |
| `shots/` | Screenshots of the working image (see below). |
| `site/` | The ZanOS web site (static HTML, CSS and a small script). |

### Screenshots

`shots/` holds pictures of the ZanOS image, made while it ran:

- `boot-menu.png`, `boot-splash.png` — the boot menu and the ZanOS boot screen.
- `login-window.png`, `login-after-password.png`, `login-desktop-same-screen.png` —
  the sign-in, and the desktop on that same screen.
- `desktop-after-login.png`, `zanos-desktop.png`, `menu-bar.png`, `app-drawer.png` —
  the desktop, its panel and the app drawer.
- `darwin-desktop.png`, `darwin-sw-vers.png`, `darwin-trusted-icon.png`,
  `darwin-shell-from-icon.png` — the Darwin icon, no trust question, and `sw_vers`.

Three scripts draw the pictures in `assets/`:

```
python3 assets/make-splash.py      # boot-splash.png
python3 assets/make-art.py         # zanos-logo.png and zanos-apps.png
python3 assets/make-installer.py   # installer-welcome.png and installer-slide-*.png
```

---

## Build an image yourself

Run the builder on a Linux machine or in WSL2 Ubuntu, as root, inside a Linux folder
(not on a Windows drive). It needs about 12 GB free and network access.

```
sudo bash build.sh all   # every step that is not done yet
bash build.sh status     # which steps are done
./build.sh rootfs --force   # redo the system and the image after a change
```

The steps are `deps`, `fetch`, `unpack`, `rootfs` and `pack`. A finished step writes a
marker in `work/.state`, so a second run continues where the first stopped. The build
takes about 25 to 40 minutes on a normal machine; most of that is the system image
(squashfs) and the ISO write.

For a small change to files in `overlay/`, run `./build.sh overlay` and then
`./build.sh pack`. The `overlay` step copies the overlay and identity files into
the unpacked root file system again and drops the old squash and ISO markers. It
skips the package install and the downloaded layers, so it takes seconds instead
of many minutes; `pack` then still compresses the system image and writes the ISO.

The output is `ZanOS-1.3-amd64-workstation-server.iso` with its `.sha256` file next to it. This is
the same name as the file in `dist/`, so the image needs no new name.

### Source package for the web site

`bash distro.sh` on Linux, WSL or Git Bash, or `distro.bat` on Windows, packages the complete
source as `site/downloads/ZanOS-1.3-source.tar.gz` with its `.sha256` file. It updates the
SHA-256 hash on the download page (`site/download.html`).

The archive holds the ZanOS project folder and `os-sources/`, the source code of the
software in the image:

- `os-sources/debian/` holds the Debian source packages for all packages
  installed in the image, with the versions in the image (1340 source
  packages, 4299 files, about 8.6 GiB). The files keep their Debian pool paths.
- `os-sources/extra/` holds the source code of the extra layers that `build.sh`
  fetches outside Debian: Darling v0.1.20260608 with its submodules, bsdulator,
  the FreeBSD 14.4-RELEASE source, the Zig 0.17.1 source, Freebuff Desktop
  v0.0.211, VSCodium 1.143.17232, VS Code 1.143.1 and the WhiteSur GTK and
  icon themes. Darling has 161 archives: the main repository and its 160
  submodules.

The archive is 9.68 GiB (10,390,944,365 bytes). Before it makes the archive, the script runs
`tools/get-os-sources.sh` or `tools/get-os-sources.ps1`. That script downloads
any missing or damaged file in `os-sources/` from the list `tools/os-sources.tsv`
and checks each SHA-256 hash. The first run needs network access and downloads
many GB from the Debian mirrors and GitHub. The archive leaves out `dist/`,
`work/`, `.freebuff/`, temporary screenshots and the output files in
`site/downloads/` (except `HOW-TO.txt`). Run the script again after you change
the source. The download page has a **Download source** button that reads this
archive.

### Rebuild all release artifacts

After you rebuild the image, change files in `zubi/`, or change the docs or the
web site, run:

```
bash tools/release.sh
```

It runs the steps in order and stops at the first one that fails:

1. rebuilds `site/downloads/ZanOS-Zubi.zip` with `tools/make-zubi-zip.py`;
2. rebuilds the source archive with `distro.sh`;
3. updates the automatic artifacts block in `CHANGES.md` with
   `tools/update-changes.py`;
4. runs `tools/check-site-hashes.sh`.

The source archive step takes a long time and needs the software sources in
`os-sources/` (with network access on the first run). The script does not build
the ISO: build it with `./build.sh pack`, copy it to `dist/` and
`site/downloads/` (or run `tools/check-site-hashes.sh --fix`), then run
`tools/release.sh`.

### Checks

`tools/` holds these checks and helpers. Most of the checks boot an image in QEMU:

| Script | What it checks |
| --- | --- |
| `tools/login-check.sh` | Boots the image, types the password and captures the login and the desktop. |
| `tools/boot-splash.sh` | Boots the image from its own boot loader and captures the boot screen. |
| `tools/check-dist-iso.sh` | Boots the image in `dist` and takes one picture. |
| `tools/darling-cli-check.sh` | Boots the image and runs a macOS program. |
| `tools/check-darling-hash.sh` | Tests the Darling download guard and the left-out package list. |
| `tools/verify-iso.sh` | Compares the built image hash with the hash in `dist`. |
| `tools/check-site-hashes.sh` | Compares the image, its hash file and the archive hashes in `site/downloads` with `dist`, and the hashes on `site/download.html` and `README.md` with their `.sha256` files; `--fix` copies the image and its hash file; `--ci` checks only the files in git and runs in the GitHub Action `.github/workflows/check-site-hashes.yml` on each push and pull request. Run it after a rebuild. |
| `tools/archive-modes.ps1` | Sets the file modes in the source archive made by `distro.bat`: `0755` on folders and program files, `0644` on other files. Windows `tar.exe` stores every file as `0666`, which stops `./build.sh` from running after an unpack on Linux. `distro.bat` runs it for you. |
| `tools/get-os-sources.sh` | Downloads the software sources in `tools/os-sources.tsv` to `os-sources/` and checks each SHA-256 hash (Linux, WSL or Git Bash). `distro.sh` runs it before it makes the archive. |
| `tools/get-os-sources.ps1` | The same for Windows PowerShell. `distro.bat` runs it before it makes the archive. |
| `tools/os-sources.tsv` | The list of the software source files: SHA-256, size, path in `os-sources/` and URL. It has 4468 files (1340 Debian source packages, 161 Darling archives and 8 other source archives). |
| `tools/make-zubi-zip.py` | Builds `site/downloads/ZanOS-Zubi.zip` and its `.sha256` file from `zubi/`, and updates the Zubi hash and size on `site/download.html`. Run it after `zubi/build-zubi.sh` or a change to `zubi/README.txt`. |
| `tools/release.sh` | Runs the release rebuild steps in order: Zubi ZIP, source archive, the automatic block in `CHANGES.md`, then `tools/check-site-hashes.sh`. |
| `tools/check-sha256-paths.sh` | Checks that every tracked `.sha256` file under `site/downloads/`, `dist/` and `zubi/` names only its own file, with no build path. Runs in the GitHub Action. |
| `tools/check-version-packages.py` | Checks that the version string from `overlay/etc/os-release` (`1.3`) is in the version files and docs (`os-release`, `lsb-release`, installer branding, `zanos.1`, welcome page, `README.md`, `site/index.html`, `site/download.html`, `site/docs.html`, `CHANGES.md`), that the package block in `README.md` holds the same packages in the same order as `packages.list`, and that a change to `packages.list` adds a note about the packages to `CHANGES.md`. Runs in the GitHub Action. |

---

## Web site

`site/` is a static web site: `index.html`, `download.html`, `docs.html`, `style.css`,
`app.js`, `img/` and `downloads/`. It works from its own folder, with no file outside it.
Serve that folder:

```
cd site
python3 -m http.server 8000
```

The download buttons read `downloads/`, a folder inside the site. It holds the image, its
hash file, the Zubi package `ZanOS-Zubi.zip` with its hash file, and the source archive
`ZanOS-1.3-source.tar.gz` with its hash file. `ZanOS-Zubi.zip` is built from the `zubi/`
folder (the `Install-ZanOS.exe` and `Uninstall-ZanOS.exe` C++ programs, `boot/` files,
`README.txt` and `iso.sha256`) with `python3 tools/make-zubi-zip.py`, and is small, so it stays
in `site/downloads/`. The same Zubi files are on the ISO in `zubi/`. The image and its
`.sha256` file are copies of the ones in `dist/`, which is the one source:
`tools/check-site-hashes.sh` fails when the copy is out of step or when the image in
`site/downloads/` differs from `dist/`, and `tools/check-site-hashes.sh --fix` copies
the image and its hash file again. It also checks the source and Zubi archives against
their hash files. Copy the one `.iso` file from `dist/` into that folder before you
upload the site. `site/downloads/HOW-TO.txt` gives the details, including how to link
the folder to `dist/` on a Linux web server instead of copying the image.

---

## Notes

- The boot menu shows on the image. Press Enter for
  `ZanOS 1.3 (Northern Lights) - live desktop`.
- The login window runs on virtual terminal 7 and the desktop re-uses it. Press
  `Ctrl+Alt+F7` if the screen shows text.
- The boot screen is a Plymouth theme named `zanos`. Its picture is
  `assets/boot-splash.png`, and the theme fits it to the screen.
- The live images carry a trust mark for each desktop icon, and
  `/usr/local/bin/zanos-trust-desktop` writes the mark again at every login.
