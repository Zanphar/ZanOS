ZanOS inside Windows (Zubi)
===========================

This folder installs ZanOS inside Windows, in one file on the Windows NTFS
disk. It does not make or change a disk partition.

The installer and the uninstaller are self-contained C++ programs:
Install-ZanOS.exe and Uninstall-ZanOS.exe. They need only Windows 10 or 11;
they do not use PowerShell or a script runtime.

The same Zubi files are on the ZanOS ISO file in the folder \zubi. On
Windows, you can open the ISO, go into the zubi folder and run
Install-ZanOS.exe from there. You do not need to unpack the ZIP.

What you need
-------------
- Windows 10 or 11 on a 64-bit PC, with BIOS or UEFI start.
- The ZanOS 1.3 Workstation & Server Edition ISO file (6.88 GiB, 7,384,301,568 bytes).
- 20 GB or more free space on the Windows drive (C:). The default ZanOS disk
  is 24 GB. You can pick 20 GB or more. The installer needs the disk size plus
  1 GB free while it copies.
- On a UEFI computer, Secure Boot can stay on. The installer stages the MOK
  automatically; on the first start, the blue MokManager screen asks for
  confirmation and the password 1 (see "Secure Boot (UEFI)" below). You can
  also turn Secure Boot off if you prefer.
- Turn off Windows Fast Startup. In Windows: Control Panel > Power Options >
  Choose what the power buttons do > Change settings that are currently
  unavailable > clear "Turn on fast startup". In Windows 11: Settings >
  System > Power & battery > Additional power settings.
- Do not hibernate Windows. Use Shut down or Restart.
- If BitLocker protection is on for the Windows drive, the installer turns it
  off for 2 restarts before it changes the boot entry. Windows turns it on
  again by itself after the next Windows starts. This stops the BitLocker
  recovery key prompt after the boot menu change.

Install
-------
1. Unpack this folder to a folder, for example Downloads\ZanOS-Zubi, or open
   the ZanOS ISO and go to the zubi folder.
2. Keep the ZanOS ISO file in the same folder, in Downloads, or have its
   path ready.
3. Double-click Install-ZanOS.exe. Answer Yes when Windows asks for
   administrator rights. Or right-click the file and pick Run as
   administrator.
4. The ZanOS Setup window opens. Click Next. On the Account page, give the
   ZanOS user name, full name, computer name and password. On the Disk size
   page, pick the size (default 24 GB).
5. On the ZanOS files page, Zubi shows the ZanOS disc or the ZanOS ISO file
   it found. Click Browse for ISO... to pick another file, then click
   Install.
6. Wait while the installer copies the ISO files (about 6.3 GB) to
   C:\ZanOS\install. Then it adds the boot entry. On the last page, click
   Restart now, or click Close and restart the computer yourself later.
7. The first ZanOS start shows "ZanOS Zubi" messages. ZanOS makes
   C:\ZanOS\disks\root.disk and copies the system into it. This takes several
   minutes. Do not turn off the computer.
8. The ZanOS login window shows. Sign in with the user name and password you
   gave. The install files in C:\ZanOS\install are removed after the copy.
   In ZanOS, the Windows disk is at /host (for example: ls /host in a
   terminal).

Start ZanOS again
-----------------
- BIOS: the Windows boot menu shows "ZanOS 1.3". Pick it with the arrow keys.
  After the first start, Windows is the default again.
- UEFI: open the boot menu of the computer (often F12, F11 or Esc at power
  on) and pick "ZanOS 1.3". Windows Boot Manager stays the normal start. To
  make ZanOS the default, change the boot order in the firmware settings.
  After installation, the computer starts ZanOS one time by itself to
  finish the install.

Secure Boot (UEFI)
------------------
With Secure Boot on, the ZanOS boot chain is:
  shimx64.efi -> grubx64.efi -> ZanOS kernel
shimx64.efi is the Debian shim, signed by Microsoft. It trusts the Debian
Secure Boot CA and the Machine Owner Key (MOK) that you enrol. Both
grubx64.efi and the ZanOS kernel are signed with the ZanOS MOK. Windows and
the firmware do not trust that key until you enrol it once.

On UEFI Secure Boot systems the installer now stages the MOK for enrolment
automatically: it writes the MokNew and MokAuth EFI variables, so MokManager
already has the key ready. On the first start MokManager still asks for
confirmation. Follow these steps:
1. MokManager starts by itself and shows the blue box "Shim UEFI key
   management" ("Press any key to perform MOK management"). If a
   "Verification failed: (0x1A) Security Violation" box appears first,
   press Enter on OK. Press Enter.
2. In "Perform MOK management", pick "Enroll MOK".
3. Pick "Continue", then "Yes" to enrol the key.
4. Enter the password: 1
5. Pick "Reboot". After the restart, ZanOS starts normally.

If the installer could not stage the MOK automatically, MokManager falls back
to manual enrolment: in "Perform MOK management", pick "Enroll key from disk",
pick the EFI System Partition, then EFI\ZanOS\MOK.cer (or the Windows drive and
then ZanOS\winboot\MOK.cer), pick "Continue", pick "Yes" and reboot.

Do this once for each computer. The key stays in the firmware. If you
install ZanOS again on the same computer, no new enrolment is needed. If
an older Zubi install already has the old ZanOS key, the first start after
this update asks you to enrol the new MOK.cer in the same way.

Notes and limits
----------------
- Resize-ZanOS.exe (in the Zubi folder, also on the ZanOS ISO) changes the
  size of the ZanOS disk. It reads root.disk on the Windows disk. It grows
  root.disk and writes the new size for ZanOS to grow its file system on the
  next start. Before the first start, it changes the disk size in
  C:\ZanOS\zubi.conf and the first start makes root.disk at that size.
  Run "Resize-ZanOS.exe --help" for the options.
- The ZanOS system is one file: C:\ZanOS\disks\root.disk. It starts small on
  the Windows disk and grows as you add files in ZanOS. Keep free space on
  C: for it.
- Zubi installs use System Upgrade in ZanOS for package and kernel updates.
  A kernel update writes the Zubi boot menu again.
- The Upgrade ZanOS desktop app on a newer live image does not list Zubi
  installs, because it looks at disk partitions. It says when it finds a Zubi
  install. Use System Upgrade in the installed Zubi system instead, for
  packages and kernel updates.
- Do not move or delete C:\ZanOS, C:\wubildr or C:\wubildr.mbr while ZanOS is installed.
- Windows can check the disk with chkdsk; see "Problems" below.

Check without changes
---------------------
Open Command Prompt (or PowerShell) in this folder and run (change the ISO
path to yours):

  Install-ZanOS.exe --dry-run --iso "D:\ZanOS-1.3-amd64-workstation-server.iso"

The program opens the ISO read-only and shows the steps. It does not change
files or boot entries and does not need administrator rights.

  Install-ZanOS.exe --selftest --iso "D:\ZanOS-1.3-amd64-workstation-server.iso"

checks the program and reads the ISO file list.

To write a diagnostics file without changing anything, run:

  Install-ZanOS.exe --diagnose

The file is C:\ProgramData\ZanOS\zubi-diag.txt.

ISO hash check
--------------
When you install from an ISO file, the installer checks the ISO file before it
copies anything. It reads the expected SHA-256 from iso.sha256 (or from
ZanOS-1.3-amd64-workstation-server.iso.sha256) next to the installer, or from
iso.sha256 next to the ISO file. It then computes the SHA-256 of the ISO file
and compares the two. If they do not match, the install stops with a message.

The check runs only when an ISO file is used. It is skipped when:
- the installer runs from a ZanOS disc or mounted ISO (no ISO file hash check
  is needed in that case); or
- no sidecar file (iso.sha256) is found next to the installer or the ISO
  file. In that case the installer prints a message and continues.

The sidecar file is shipped in the Zubi download (ZanOS-Zubi.zip), but not on
the ZanOS ISO, because putting it on the ISO would change the ISO hash. So a
Zubi copy taken from the ZanOS ISO has no sidecar and skips the hash check.

Remove ZanOS
------------
Run Uninstall-ZanOS.exe (or right-click it and pick Run as administrator).
Or open Settings > Apps > ZanOS 1.3 (inside Windows) > Uninstall.
The ZanOS Uninstall window opens. Click Remove. The uninstaller removes the
boot entry (including extra ZanOS boot entries, also "ZanOS 1.1" and
"ZanOS 1.2"), the boot loader and C:\ZanOS with all files in it. Windows and
your other files are not changed.

If an old ZanOS 1.2 uninstaller in C:\ZanOS does not remove the folder (it
cannot delete its own file), run the new Uninstall-ZanOS.exe from the 1.3 ZIP
or ISO as administrator. It removes C:\ZanOS and all old ZanOS boot entries
and EFI files even when the old registry record is missing.

An old Zubi install from ZanOS 1.1 or 1.2 has only Intel microcode in its start
image. On an AMD PC it can stop in a BusyBox shell. When
C:\ZanOS\disks\root.disk does not exist, the new Install-ZanOS.exe removes the
old files, boot entries and EFI folder first, then installs 1.3 with the AMD
and Intel microcode start image.

Problems
--------
- Secure Boot: on the first start, a blue MokManager screen asks you to
  confirm the staged MOK and enter the password 1. Do the steps in "Secure
  Boot (UEFI)" above. If you do not see the blue screen, open the computer
  boot menu and pick "ZanOS 1.3". If the first start still does not boot,
  turn off Secure Boot in the firmware settings and start again.
- TPM or BitLocker message on the first start: write down or photograph the
  exact text. Start Windows and send these files:
    C:\ProgramData\ZanOS\zubi-diag.txt
    C:\ZanOS\zubi-last-error.txt
    C:\ZanOS\zubi-boot.log
  If zubi-diag.txt is missing or old, run Install-ZanOS.exe --diagnose in an
  administrator Command Prompt to make it again. The Zubi GRUB menu sets
  tpm_fail_fatal=0, so a GRUB TPM measurement error does not stop the start.
- BitLocker asks for a recovery key after the first start: enter the 48-digit
  key from your Microsoft account (aka.ms/myrecoverykey). Install-ZanOS.exe
  turns BitLocker protection off for 2 restarts before it changes the boot
  entry, and Windows turns it on again by itself. If it still asks, start
  Windows and run "manage-bde -protectors -disable C: -rebootcount 2" in an
  administrator Command Prompt before you install ZanOS again.
- "Could not open the Windows disk for writing": start Windows, turn off
  Fast Startup, shut down fully, start Windows again and shut down fully
  again. Run "chkdsk C: /f" in Windows (it checks at the next start).
- The Zubi start shows its boot messages on the screen (there is no quiet
  or splash option), so an error text is visible before the shell prompt.
  Write it down or photograph it; the same text is in
  C:\ZanOS\zubi-last-error.txt and the boot messages in C:\ZanOS\zubi-boot.log.
  If the Windows disk did not open, no log file exists yet: the error text on
  the screen then also lists the disks and the last kernel lines.
- "The Windows disk with /ZanOS was not found": if the firmware sets the
  SATA or NVMe controller to RAID mode (AMD RAID or Intel RST/VMD), the disk
  is hidden from ZanOS. Set the controller to AHCI in the firmware settings,
  start Windows and shut it down fully, then try ZanOS again. Also run
  "chkdsk C: /f" in Windows. If it still fails, run Uninstall-ZanOS and
  install again.
- The first start stops with an error: write down the message. The error text
  is also saved in C:\ZanOS\zubi-last-error.txt and the boot messages in
  C:\ZanOS\zubi-boot.log. Run Uninstall-ZanOS, check the free space and the
  Windows disk, then install again.
- The computer starts Windows instead of ZanOS after the first start: open
  the boot menu and pick "ZanOS 1.3" (see "Start ZanOS again").
- "ZanOS could not find /ZanOS/disks/root.disk": start Windows and run
  "chkdsk /f C:". If it still fails, run Uninstall-ZanOS and install again.

Files in this folder
--------------------
  Install-ZanOS.exe            Installer program (C++, static).
  Uninstall-ZanOS.exe          Uninstaller program (C++, static).
  Resize-ZanOS.exe             Grows the ZanOS disk file after install (C++, static).
  boot\wubildr                 BIOS boot core (GRUB 2).
  boot\wubildr.mbr             BIOS MBR helper (ntldr-img from WubiUEFI).
  boot\wubildr.cfg             Boot menu script found in the cores.
  boot\wubildr-bootstrap.cfg   Extra boot menu script for the BIOS core.
  boot\shimx64.efi             Debian Secure Boot shim (Microsoft-signed); it
                               trusts the Debian CA and the enrolled MOK.
  boot\mmx64.efi               Debian MokManager, used to enrol the Machine Owner Key.
  boot\grubx64.efi             UEFI boot core (GRUB 2, signed with the ZanOS MOK).
  boot\MOK.cer                 ZanOS Machine Owner Key certificate for MokManager.
  boot\sbat.csv                SBAT metadata used when grubx64.efi is built.
  boot\grub-2.14-ntfs-lockdown.patch
                               Patch for GRUB 2.14 used to build grubx64.efi:
                               GRUB reads NTFS with Secure Boot on.

  boot\install.cfg             First-start menu copied to the Windows disk.
  boot\SOURCES.txt             Where the boot files come from.
  build-boot.sh                Rebuild wubildr and grubx64.efi on Linux, and sign
                               grubx64.efi with the ZanOS MOK (needs the key,
                               set by MOK_KEY; default /root/zanos-mok/MOK.key).
  iso.sha256                   SHA-256 hash of the ZanOS ISO file. The installer reads
                               it to check the ISO file. It is optional: if it is
                               missing, the installer skips the ISO hash check.
  README.txt                   This file.
  LICENSE.md                   Licenses for ZanOS and the software it includes.
