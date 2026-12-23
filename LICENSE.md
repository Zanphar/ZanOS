# ZanOS licenses

ZanOS 1.1 "Northern Lights" is a live desktop and installer image. The image,
the Zubi package and the source archive contain the ZanOS project files and a
large amount of third-party software. This file lists the copyright and the
licenses of each part.

## 1. ZanOS project files

Copyright © 2026-2027 Charles McDonald. All rights reserved.

This applies to the files written for ZanOS: `build.sh`, `distro.sh`,
`distro.bat`, `postinstall.sh`, `overlay/`, `zubi/` (except `zubi/boot/`),
`tools/`, `assets/`, `patches/`, `site/`, `README.md`, `CHANGES.md`,
`IMAGES.md`, `AGENTS.md` and `LICENSE.md`.

No permission is given to copy, change or share these files without written
permission from the copyright holder, except where a third-party license
below allows it for the third-party files.

Third-party files keep their own licenses. Examples are the files in
`zubi/boot/` (GRUB, GPL-2.0-or-later and GPL-3.0-or-later), the software
sources in `os-sources/`, and the software listed in this file.

## 2. Debian packages in the image

The image is built from the Debian live Xfce image (Debian GNU/Linux 13
"trixie") and has 2,881 installed Debian packages. Their source code is in
`os-sources/debian/` in the source archive (1,340 source packages).

Each Debian package keeps its own license. Most are free software licenses:

- GNU GPL, versions 1, 2 and 3 (often "or later");
- GNU LGPL, versions 2, 2.1 and 3 (often "or later");
- GNU AGPL 3;
- Apache License 2.0 (some packages use 1.1);
- MIT / Expat, ISC, BSD 2-clause, 3-clause and 4-clause, 0BSD;
- Mozilla Public License 2.0 (some packages use 1.1);
- Creative Commons licenses (CC0, CC BY, CC BY-SA), GNU GFDL;
- SIL Open Font License 1.1, zlib, Artistic 1.0 and 2.0, BSL-1.0;
- public domain, permissive, and package-specific licenses.

The package sources also include `contrib` and `non-free-firmware` packages,
such as hardware firmware, under their own redistribution terms.

The `steam-installer` package is free software (CC0-1.0 / Expat). The non-free
Steam client that it can download is under Valve's Steam terms, not under the
`steam-installer` license.

Examples of the main packages:

| Package | License |
| --- | --- |
| Linux kernel (`linux-image-6.12.122+deb13-amd64`) | GPL-2.0 (with GPL-2.0-or-X11 and other file licenses) |
| Xfce (`xfwm4`, `xfce4-panel`, `thunar`, ...) | GPL-2.0-or-later, LGPL-2.1-or-later |
| LightDM and LightDM GTK Greeter | GPL-2.0, GPL-3.0-or-later |
| Plank | GPL-3.0-or-later, LGPL-2.0-or-later |
| Firefox ESR, Thunderbird | MPL-2.0 (Thunderbird also GPL-2.0 / LGPL-2.1) |
| VLC | GPL-2.0-or-later, LGPL-2.1-or-later |
| LibreOffice | MPL-2.0 and others |
| Krita, OBS Studio | GPL / LGPL, GPL-2.0-or-later |
| Wine | LGPL-2.1-or-later |
| Apache HTTP Server | Apache-2.0 |
| PHP 8.4 | PHP-3.01 and BSD-TSRM |
| MariaDB | GPL-2.0 |
| BIND 9 | MPL-2.0, ISC, BSD-2-clause, BSD-3-clause |
| OpenSSH | OpenSSH license, BSD-style licenses |
| Sendmail | Sendmail license |
| UFW, Fail2Ban | GPL-3.0, GPL-2.0 |
| Git | GPL-2.0 and BSD-3-clause |
| Inter font, Noto Color Emoji font | OFL-1.1 (Inter also Apache-2.0) |
| GCC, build tools, Python, GTK, and the other packages | see their own copyright files |

## 3. Extra layers in the image (outside Debian)

These layers come from the project sources in `os-sources/extra/` or from
`zubi/`. The versions are those used by `build.sh`.

| Component | Where it is | Copyright | License |
| --- | --- | --- | --- |
| Darling v0.1.20260608 | deb packages, `/usr/share/doc/darling*`; source in `os-sources/extra/darling/` (161 archives) | 2012-2023 Darling developers; 1999-2017 Apple, Inc.; 1989-2005 Free Software Foundation, Inc. | GPL-3.0 (root `LICENSE`). Submodules have their own licenses (for example APSL-2.0, GPL-2.0-or-later, MIT, BSD). |
| bsdulator (commit 5fab5df3511ebcbb2f4abf703129133ad73b637f), with `patches/bsdulator-zanos.patch` | `/usr/local/bin/bsdulator`; source in `os-sources/extra/bsdulator-5fab5df3511ebcbb2f4abf703129133ad73b637f.tar.gz` | Copyright (c) 2024-2025 BSDulator Contributors | BSDulator Source Available License 1.0 (non-commercial use; commercial use needs a separate license). Full text in Appendix A. |
| FreeBSD 14.4-RELEASE base | `/opt/freebsd`; source in `os-sources/extra/freebsd-14.4-RELEASE-src.txz` | 1992-2023 The FreeBSD Project; 1979-1994 The Regents of the University of California; other authors | BSD-2-Clause. Other notices are in `/opt/freebsd/COPYRIGHT`. |
| Zig 0.17.1 | `/opt/zig`, `/usr/local/bin/zig`; source in `os-sources/extra/zig-0.17.1-src.tar.xz` | Copyright (c) Zig contributors | MIT (Expat). Full text in `/opt/zig/LICENSE`. |
| Freebuff Desktop v0.0.211 | `/opt/Freebuff`; source in `os-sources/extra/freebuff-desktop-v0.0.211.tar.gz` | Copyright (c) 2025 Codebuff; Electron contributors; 2013-2020 GitHub Inc. | MIT (`LICENSE` in the source archive). Electron and Node are MIT (`/opt/Freebuff/LICENSE.electron.txt`, `/opt/Freebuff/resources/node/LICENSE`). Chromium and other parts are listed in `/opt/Freebuff/LICENSES.chromium.html`. |
| VSCodium 1.143.17232, based on VS Code 1.143.1 | `/usr/share/codium`; sources in `os-sources/extra/vscodium-1.143.17232.tar.gz` and `os-sources/extra/vscode-1.143.1.tar.gz` | 2018-present The VSCodium contributors; 2018-present Peter Squicciarini; 2015-present Microsoft Corporation | MIT. Full text in `/usr/share/codium/resources/app/LICENSE.txt`. Chromium and other parts are listed in `/usr/share/codium/LICENSES.chromium.html`. |
| WhiteSur GTK theme | `/usr/share/themes/WhiteSur*`; source in `os-sources/extra/WhiteSur-gtk-theme-master.tar.gz` | Copyright (c) 2021 WhiteSur Developers | MIT (`COPYING` in the source archive). |
| WhiteSur icon theme | `/usr/share/icons/WhiteSur*`; source in `os-sources/extra/WhiteSur-icon-theme-master.tar.gz` | WhiteSur Developers | GPL-3.0 (`COPYING` in the source archive). |
| ZanOS Zubi boot files (`wubildr`, `grubx64.efi`) | `zubi/boot/` and `/zubi/boot` on the ISO | GRUB developers | GPL-3.0-or-later (GNU GRUB 2.14) |
| ZanOS Zubi Secure Boot shim and MokManager (`shimx64.efi`, `mmx64.efi`) | `zubi/boot/` and `/zubi/boot` on the ISO | 2012 Red Hat, Inc.; 2009-2012 Intel Corporation; Debian EFI Team; see `zubi/boot/SOURCES.txt` | BSD-2-Clause (shim); the Debian signatures are public domain |
| ZanOS Zubi boot menus (`wubildr.cfg`, `wubildr-bootstrap.cfg`, `install.cfg`) | `zubi/boot/` | Written for ZanOS | GPL-2.0-or-later, as stated in `zubi/boot/SOURCES.txt` |
| ZanOS Zubi BIOS MBR helper (`wubildr.mbr`) | `zubi/boot/` | Bean (ntldr-img, grub-extras) via WubiUEFI; see `zubi/boot/SOURCES.txt` | GPL-2.0-or-later source files; `COPYING` is GPL-3.0 |

`Install-ZanOS.exe` and `Uninstall-ZanOS.exe` are built from
`zubi/src/zanos-zubi.cpp` and are ZanOS project files (section 1).

## 4. Where the full license texts are

- Each Debian package has its full license text in the installed image at
  `/usr/share/doc/<package>/copyright`.
- Standard license texts are in the installed image at
  `/usr/share/common-licenses/`: `AGPL-3.0`, `Apache-2.0`, `Artistic`,
  `Artistic-2.0`, `BSD`, `BSL-1.0`, `CC-BY-3.0`, `CC-BY-4.0`,
  `CC-BY-SA-3.0`, `CC-BY-SA-4.0`, `CC0-1.0`, `GFDL`, `GFDL-1.1`,
  `GFDL-1.2`, `GFDL-1.3`, `GPL`, `GPL-1`, `GPL-2`, `GPL-3`, `LGPL`,
  `LGPL-2`, `LGPL-2.1`, `LGPL-3`, `MPL-1.1`, `MPL-2.0`, `OFL-1.1`.
- The license files of the extra layers are named in the table in section 3.
  They are in the installed image and in the source archive
  `site/downloads/ZanOS-1.1-source.tar.gz`.
- The source code for the image is in that same source archive (`os-sources/`).
- The complete text of the BSDulator Source Available License 1.0 is in
  Appendix A. The standard MIT and BSD-2-Clause texts are below.
- Appendix B lists every license expression in the Debian copyright files of
  the image (2,691 files with 76,405 `License:` fields).

### MIT License

```text
MIT License

Copyright (c) <year> <copyright holders>

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

### BSD-2-Clause License

```text
BSD 2-Clause License

Copyright (c) <year> <copyright holder>
All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice,
   this list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright notice,
   this list of conditions and the following disclaimer in the documentation
   and/or other materials provided with the distribution.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDER AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
POSSIBILITY OF SUCH DAMAGE.
```

## Appendix A: BSDulator Source Available License 1.0

This is the license of bsdulator. The ZanOS build applies
`patches/bsdulator-zanos.patch` to it; that changed source stays under the
same license.

```text
# BSDulator Source Available License

Version 1.0, January 2025

## Terms and Conditions

### 1. Definitions

**"Software"** means the BSDulator source code, documentation, and associated files made available under this License.

**"Licensor"** means the copyright holder(s) of the Software.

**"You"** means the individual or legal entity exercising permissions granted by this License.

**"Commercial Use"** means any use of the Software intended for or directed toward commercial advantage or monetary compensation, including but not limited to:
- Providing the Software as a hosted or managed service
- Incorporating the Software into a commercial product
- Using the Software to provide commercial services
- Distributing the Software as part of a commercial offering

**"Non-Commercial Use"** means personal, educational, research, or internal business use that does not constitute Commercial Use.

### 2. Grant of Rights

Subject to the terms of this License, Licensor hereby grants You a worldwide, royalty-free, non-exclusive license to:

#### 2.1 Non-Commercial Use
- Use, copy, and modify the Software for Non-Commercial purposes
- Create derivative works for Non-Commercial purposes
- Distribute the Software and derivative works for Non-Commercial purposes

#### 2.2 Source Code Access
- View, study, and analyze the source code
- Modify the source code for personal use
- Submit contributions back to the project

### 3. Commercial Use Restriction

**Commercial Use of the Software requires a separate commercial license agreement with the Licensor.**

To obtain a commercial license, contact: Zachary Kleckner | zkleckner@dyber.org

### 4. Conditions

Any exercise of the rights granted herein is subject to the following conditions:

#### 4.1 Attribution
You must retain all copyright, patent, trademark, and attribution notices in the Software.

#### 4.2 Notice
You must include a copy of this License with any distribution of the Software.

#### 4.3 Source Availability
If you distribute derivative works, you must make the source code available under this same License.

#### 4.4 No Trademark Rights
This License does not grant permission to use the trade names, trademarks, service marks, or product names of the Licensor.

### 5. Contributions

Any contributions you submit to the project are subject to the terms of this License and the Contributor License Agreement (if applicable). By submitting a contribution, you represent that you have the right to license your contribution under this License.

### 6. Patent Rights

If you institute patent litigation against any entity alleging that the Software constitutes patent infringement, then any patent licenses granted to you under this License terminate as of the date such litigation is filed.

### 7. Disclaimer of Warranty

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

### 8. Limitation of Liability

IN NO EVENT SHALL LICENSOR BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

### 9. Termination

This License automatically terminates if You fail to comply with its terms. Upon termination, You must cease all use and distribution of the Software.

### 10. Governing Law

This License shall be governed by and construed in accordance with the laws of the United States, without regard to its conflict of law provisions.

---

## Summary (Not Legal Advice)

| Use Case | Permitted |
|----------|-----------|
| Personal projects | ✅ Yes |
| Educational use | ✅ Yes |
| Research | ✅ Yes |
| Internal company tools (non-revenue) | ✅ Yes |
| Open source projects (non-commercial) | ✅ Yes |
| Commercial products | ❌ Requires commercial license |
| Hosted/SaaS offerings | ❌ Requires commercial license |
| Reselling or bundling | ❌ Requires commercial license |

---

## Copyright Notice

Copyright (c) 2024-2025 BSDulator Contributors

All rights reserved.

For commercial licensing inquiries, please contact: support@dyber.org
```


## Appendix B: All license expressions in the image

These are the distinct values of the `License:` fields in the Debian
copyright files of the image. `or` means the package lets you choose a
license; `and` means more than one license applies. The exact terms for each
package are in its `/usr/share/doc/<package>/copyright` file.

```text
* Permission to use this software in any way is granted without
0BSD
0BSD or ISC
A-special-License
A-special-License and Tix-License or pTk-License
ACPICA
AFL-2.0
AFL-2.0 or LGPL-2
AFL-2.0 or LGPL-2+
AFL-2.0 or LGPL-2.1+
AFL-2.1
AFL-2.1 or GPL-2+
AGPL-3
AGPL-3 with Font exception
AGPL-3+
AGPL-3+ and FTL
AGPL-3+ with font exception
APACHE-2-LLVM-EXCEPTIONS
APACHE-2.0
APSL-2.0
AS_IS
ATT-Public-License
Abstyles
Academia-Sinicai-XML-Now
Afmparse
All-permissive
Apache
Apache or Expat
Apache-1.1
Apache-2
Apache-2 and Bitstream-Vera and OFL-1.1
Apache-2.0
Apache-2.0 AND BSD-3-Clause
Apache-2.0 OR BSD-3-clause
Apache-2.0 and BSD-3-Clause
Apache-2.0 and BSD-3-clause-Cambridge
Apache-2.0 and BSL-1.0
Apache-2.0 and Cisco
Apache-2.0 and Expat
Apache-2.0 and Expat and GPL-2
Apache-2.0 and Haines
Apache-2.0 and MD5
Apache-2.0 and MIT and GPL-2
Apache-2.0 and Zeus
Apache-2.0 or BSD-2-clause
Apache-2.0 or BSD-3-clause or Expat
Apache-2.0 or BSL-1.0
Apache-2.0 or CC0-1.0 or OpenSSL
Apache-2.0 or CC0-1.0 or OpenSSL+SSLeay
Apache-2.0 or Expat
Apache-2.0 or GPL-2+
Apache-2.0 or MPL-2.0
Apache-2.0 with LLVM exception
Apache-2.0+
Apache-2.0, and BSD-2-clause, and BSD-3-clause, and Expat, and Apache-2.0 or Expat or 0BSD, and Apache-2.0 or Boost-1.0, and Apache-2.0 or Expat, and Expat or Unlicense, and MPL-2.0, and Sun-permissive, and zlib
Apache-2.0-with-GPL2-LGPL2-Exception
Apache-2.0-with-GPL2-LGPL2-Exception or BSD-2-clause
Artistic
Artistic or BSD-3-clause
Artistic or GPL-1+
Artistic or GPL-1+ or Artistic-dist
Artistic or GPL-2+
Artistic-1
Artistic-1.0
Artistic-2
Artistic-2.0
Artistic-dist
Atmel
BCM_LEGAL
BSD
BSD (2 clause)
BSD (3 clause)
BSD-0-Clause
BSD-1-Clause
BSD-1-clause
BSD-1-clause-UCB
BSD-124-clause-UCB
BSD-2
BSD-2-Clause
BSD-2-Clause and GPL-2+
BSD-2-Clause or ISC
BSD-2-Clause-Chemeris
BSD-2-Clause-NetBSD
BSD-2-Clause-Patent
BSD-2-Clause-Views
BSD-2-Clause-alike
BSD-2-Clause-netbsd
BSD-2-Clause-regents
BSD-2-clause
BSD-2-clause and BSD-1-clause-UCB
BSD-2-clause and BSD-124-clause-UCB
BSD-2-clause and BSD-3-clause
BSD-2-clause and BSD-3-clause-UCB
BSD-2-clause and Expat
BSD-2-clause and GPL-2
BSD-2-clause and LGPL-3+
BSD-2-clause and MIT-CMU
BSD-2-clause or BSL-1.0
BSD-2-clause or CC-BY-3.0
BSD-2-clause or Expat
BSD-2-clause or GPL-2
BSD-2-clause or GPL-2+
BSD-2-clause or LGPL-2.1+
BSD-2-clause-Darwin
BSD-2-clause-Myricom
BSD-2-clause-NetBSD
BSD-2-clause-NetBSD and ISC
BSD-2-clause-OpenIB.org
BSD-2-clause-author
BSD-2-clause-beyond
BSD-2-clause-junction
BSD-2-clause-libmagic
BSD-2-clause-verbatim
BSD-2.2-clause
BSD-3
BSD-3+RSDL
BSD-3-Clause
BSD-3-Clause and HDF5
BSD-3-Clause and curl
BSD-3-Clause and custom-1
BSD-3-Clause or GPL-2
BSD-3-Clause-Attribution
BSD-3-Clause-Attribution and IBM-as-is
BSD-3-Clause-Attribution and MIT-Export
BSD-3-Clause-Clear
BSD-3-Clause-Clear or GPL-2
BSD-3-Clause-Clear or GPL-2, and BSD-4-Clause
BSD-3-Clause-Google
BSD-3-Clause-Hiroshima-University
BSD-3-Clause-Kitware
BSD-3-Clause-Variant
BSD-3-Clause-with-ICOT-term
BSD-3-Clause~Adobe
BSD-3-Clause~Google
BSD-3-clause
BSD-3-clause and APSL-2.0 and Apache-2.0
BSD-3-clause and BSD-3-clause-generic
BSD-3-clause and Expat
BSD-3-clause and GPL-2+ or LGPL-3+
BSD-3-clause and ISC
BSD-3-clause and LGPL-2.1
BSD-3-clause and LGPL-2.1+
BSD-3-clause and MPL-2.0
BSD-3-clause and PHP-3.01
BSD-3-clause and public-domain
BSD-3-clause or BSL-1.0
BSD-3-clause or Expat
BSD-3-clause or GPL
BSD-3-clause or GPL-2
BSD-3-clause or GPL-2+
BSD-3-clause or GPL-3 or hidapi-orig, and zlib/libpng
BSD-3-clause or GPL-3+
BSD-3-clause or ISC
BSD-3-clause or LGPL-2.1
BSD-3-clause or LGPL-2.1+
BSD-3-clause or LGPL-3+
BSD-3-clause-3Com
BSD-3-clause-Aaron-D-Gifford
BSD-3-clause-Agere
BSD-3-clause-Berkeley
BSD-3-clause-Berkeley and BSD-3-clause-WIDE
BSD-3-clause-Berkeley and DEC
BSD-3-clause-Berkeley and DEC and IBM and ISC
BSD-3-clause-Berkeley and DEC and ISC
BSD-3-clause-Berkeley and DEC and ISC and LGPL-2.1+
BSD-3-clause-Berkeley and DEC and LGPL-2.1+
BSD-3-clause-Berkeley and ISC
BSD-3-clause-Berkeley and LGPL-2.1+
BSD-3-clause-Berkeley and LGPL-2.1+ and Univ-Coimbra
BSD-3-clause-California
BSD-3-clause-Cambridge
BSD-3-clause-Cambridge with BINARY LIBRARY-LIKE PACKAGES exception
BSD-3-clause-Carnegie
BSD-3-clause-Ecma
BSD-3-clause-GENERIC
BSD-3-clause-Google
BSD-3-clause-Ikanos
BSD-3-clause-Intel
BSD-3-clause-JANET
BSD-3-clause-JANET and BSD-3-Clause-Attribution
BSD-3-clause-John-Birrell
BSD-3-clause-Kitware
BSD-3-clause-Lockless
BSD-3-clause-NVIDIA-LICENSE
BSD-3-clause-Oracle
BSD-3-clause-PADL
BSD-3-clause-PADL and MIT-OpenVision
BSD-3-clause-Qualcomm
BSD-3-clause-Regents
BSD-3-clause-Regents and BSD-2-clause-NetBSD
BSD-3-clause-Schneider
BSD-3-clause-Smrgrav
BSD-3-clause-UCB
BSD-3-clause-WIDE
BSD-3-clause-adam-barth
BSD-3-clause-alike-CREATIS
BSD-3-clause-alike-Jan-de-Vaan
BSD-3-clause-alike-Mathieu-Malaterre
BSD-3-clause-alike-Theodore-Ts
BSD-3-clause-apple
BSD-3-clause-author
BSD-3-clause-canon
BSD-3-clause-carnegie
BSD-3-clause-chromium
BSD-3-clause-code-aurora
BSD-3-clause-copyright-holder
BSD-3-clause-ericsson
BSD-3-clause-fjord
BSD-3-clause-generic
BSD-3-clause-google
BSD-3-clause-intel
BSD-3-clause-jochen-kalmbach
BSD-3-clause-kitware
BSD-3-clause-microsoft
BSD-3-clause-motorola
BSD-3-clause-opera
BSD-3-clause-variant
BSD-3-clause-with-weird-numbering
BSD-3-clause~Cisco
BSD-3-clause~Ingate
BSD-3-cluase
BSD-3-google
BSD-3-snowball
BSD-4
BSD-4-Clause
BSD-4-Clause-CMU
BSD-4-Clause-UC
BSD-4-clause
BSD-4-clause and GPL-2+
BSD-4-clause and Linux-man-pages-copyleft
BSD-4-clause-California
BSD-4-clause-Kawasaki-LSI
BSD-4-clause-POWERDOG
BSD-4-clause-UC
BSD-4-clause-UC and MIT-like
BSD-4-clause-UCB
BSD-4-clause-valgrind
BSD-5-clause-Peter-Wemm
BSD-BY-LC-NE
BSD-LIKE
BSD-LIKE and BSD-3-clause
BSD-Style
BSD-TSRM
BSD-custom
BSD-custom or BSL-1.0
BSD-libtiff
BSD-like-Spencer
BSD-like-bzip2
BSD-like-with-advertising-clause
BSD-tcp_wrappers
BSD-variant
BSD-with-FSF-change-public-domain
BSD2
BSD2 and BSL-1.0
BSD3
BSD3_DEShaw
BSD3_DEShaw and BSL-1.0
BSD3_Google
BSL
BSL-1
BSL-1.0
BSL-1.0 and CrystalClear
BSL-1.0 and HP and SGI
BSL-1.0 and Jam
BSL-1.0 and Kempf
BSL-1.0 and MIT
BSL-1.0 and NIST
BSL-1.0 and OldBoost1
BSL-1.0 and OldBoost2
BSL-1.0 and Python
BSL-1.0 and SGI
BSL-1.0 and Zlib
BSLA
BZIP
BZIP2
Base64
Beerware
Bellcore
Bitstream
Bitstream-Vera
Bitstream-Vera-Fonts
Boost
Boost-1.0
BrownUn_UnCalifornia_ErikCorry
By obtaining, using, and/or copying this software and/or its
CC-0 1.0
CC-BY-3.0
CC-BY-3.0 and CC-BY-SA-3.0 and GPL-2 and GPL-2+
CC-BY-3.0-US
CC-BY-4.0
CC-BY-4.0 or Expat or GPL-2 or LGPL-2.1
CC-BY-SA
CC-BY-SA-2.0-IT
CC-BY-SA-3.0
CC-BY-SA-3.0 or LGPL-3
CC-BY-SA-3.0 or LGPL-3+ or BSD-3-clause
CC-BY-SA-3.0 or LGPL-3, and CC-BY-SA-4.0
CC-BY-SA-3.0-US
CC-BY-SA-3.0-US or LGPL-3
CC-BY-SA-3.0-Unported
CC-BY-SA-4.0
CC-BY-SA-4.0 or LGPL-3
CC-SA-1.0
CC-zero-waive-1.0-us
CC0
CC0 license
CC0 or Apache-2.0
CC0 or GPL-2+
CC0-1.0
CC0-1.0 and NPES
CC0-1.0 or Apache-2.0
CC0-1.0 or BSD-2-Clause
CC0-1.0 or Mingw-PD
CC0-1.0-Universal
CDDL-1.0
CORE-MATH
CPL-1
CYPRESS-WIRELESS-CONNECTIVITY-DEVICES-DRIVER-END-USER-LICENSE-AGREEMENT
Caramel
Carnegie
Carnegie and LGPL-2.1+
Chromium
Chromium-BSD-style
Cisco
ClArtistic
Compaq
CrystalClear
Custom
Custom-FFT
Custom-Unicode
Custom-pg_dump
Custom-regex
Cygwin
DEC
DEC-BSD-LIKE
DONT-CHANGE-THE-GPL
David-Gay
EDL-1
EDL-1.0
EPL-1
EPL-1.0
EPL-2.0
EPL-2.0 and FSFUL
Example
Expat
Expat and BSD-2-clause
Expat and BSD-3-Clause
Expat and BSD-3-clause
Expat and Base64
Expat and GPL-2
Expat and GPL-2+
Expat and GPL-3+ with Bison exception
Expat and LGPL-2.1+
Expat and MIT-open-group
Expat and PostgreSQL
Expat and SGI-B-2.0
Expat and public-domain
Expat and zlib
Expat or CC0-1.0
Expat or GPL-1+ or Artistic
Expat or GPL-2
Expat or GPL-2+
Expat or LGPL-2+
Expat or Vim
Expat with embedded exception
Expat-CMU~warranty
Expat-ISC
Expat-Precision
Expat-RedHat
Expat-UNM
Expat-X
Expat-advertising
Expat-like
Expat-with-advertising-restriction
Expat_or_PublicDomain_or_DualExpatPD
Expat~Boehm
Expat~Ghostgum
Expat~SunSoft
Expat~SunSoft with SunSoft exception
Expat~X
Expat~X with X exception
F5
FDL-1.2+
FDL-1.2+ or GPL-2+
FFTPACK
FSF-Install
FSF-manpages
FSF-unlimited
FSF-unlimited and GPL-2+ with Autoconf exception
FSF-unlimited and GPL-2+ with Libtool exception
FSF-unlimited and OpenLDAP-2.8
FSFAP
FSFAP and FSFULLR
FSFAP-no-warranty
FSFAP-with-endorsements-clause
FSFUL
FSFUL and EPL-2.0
FSFULL
FSFULLR
FSFULLR and EPL-2.0
FSFULLR and GPL-2+ with Libtool exception
FSFULLR and MIT
FSFULLR and MIT-CMU
FSFULLR or GPL or LGPL
FSFULLR-No-Warranty
FSFULLRWD
FSFULLR~Makefile.in
FSFUL~Boost
FSFUL~documentation
FSF_unlimited
FSF_unlimited or GPL-2+ with AutoConf exception
FSF_unlimited or GPL-2+ with LibTool exception
FTL
FTL and Expat
FUJITSU-BSD-LIKE
Feedparser-documentation-license
FreeSoftware
GAP
GAP~INSTALL
GAP~Makefile
GAP~Makefile.in
GAP~configure
GAP~m4reqdef
GD
GFDL
GFDL-1.1+
GFDL-1.1+ or CC-BY-SA-3.0
GFDL-1.1-or-later
GFDL-1.2
GFDL-1.2+
GFDL-1.2+ or CC-BY-SA-3.0-Unported or CC-BY-SA-2.0-IT, and CC-BY-3.0-US
GFDL-1.2+ or GPL-3+ or LGPL-3
GFDL-1.3+
GFDL-1.3+-no-invariant
GFDL-NIV
GFDL-NIV+
GFDL-NIV+ or GPL-3+
GFDL-NIV-1.1+
GFDL-NIV-1.2
GFDL-NIV-1.2+
GFDL-NIV-1.2+ or GPL-2+
GFDL-NIV-1.3
GFDL-NIV-1.3+
GFDL-NIV-1.3+ or GFDL-NIV-1.3+
GFL
GNU-All-Permissive-License
GNU-All-Permissive-License-FSF
GPL
GPL (see /usr/share/common-licenses/GPL)
GPL or Artistic
GPL or LGPL
GPL or LGPL or MPL or Apache-2.0 or CC-SA-1.0
GPL or MIT-US-export
GPL with Autoconf exception
GPL with automake exception
GPL-1
GPL-1+
GPL-1+ or Artistic
GPL-1+ or Artistic or Artistic-dist
GPL-1+ or Artistic, and BSD-3-clause-GENERIC
GPL-1+ or Artistic, and BSD-4-clause-POWERDOG
GPL-1+ or Artistic, and Expat
GPL-1+ or Artistic, and Unicode
GPL-1+ or Artistic-1
GPL-1.0-or-later
GPL-2
GPL-2 OR BSD-3-clause
GPL-2 and EXPAT
GPL-2 and LGPL-2+
GPL-2 or Artistic
GPL-2 or BSD-2-clause
GPL-2 or Expat
GPL-2 or GPL-3
GPL-2 or LGPL-2.1 or MPL-1.1
GPL-2 or LGPL-2.1 or MPL-1.1 or Apache-2.0 or CC-BY-4.0
GPL-2 or MIT
GPL-2 or MPL-1.1
GPL-2 with Autoconf-data exception
GPL-2 with Font exception
GPL-2 with Linux-syscall-note exception
GPL-2 with Linux-syscall-note exception OR BSD-3-Clause
GPL-2 with Linux-syscall-note exception or MIT
GPL-2 with OpenSSL exception
GPL-2+
GPL-2+ and EXPAT
GPL-2+ and ISC
GPL-2+ and LGPL-2+
GPL-2+ and LGPL-2+ and Expat
GPL-2+ and LGPL-2.1+
GPL-2+ and Linux-man-pages-copyleft
GPL-2+ and curl
GPL-2+ and public-domain
GPL-2+ or AFL-2.1
GPL-2+ or AFL-2.1 or Expat
GPL-2+ or AFL-2.1, and Expat
GPL-2+ or AFL-2.1, and Expat and Tcl-BSDish
GPL-2+ or Apache-2.0
GPL-2+ or Artistic
GPL-2+ or BSD-2-clause
GPL-2+ or BSD-3-Clause
GPL-2+ or BSD-3-clause
GPL-2+ or BSD-like-with-advertising-clause
GPL-2+ or FTL
GPL-2+ or GPL-3 or LGPL-2.1 or LGPL-3
GPL-2+ or LGPL-2+
GPL-2+ or LGPL-2.1 or LGPL-3.0
GPL-2+ or LGPL-2.1 or MPL-1.1
GPL-2+ or LGPL-2.1+
GPL-2+ or LGPL-2.1+ or MPL-1.1
GPL-2+ or LGPL-2.1+ or MPL-1.1+
GPL-2+ or LGPL-3+
GPL-2+ with AutoConf exception
GPL-2+ with Autoconf exception
GPL-2+ with Autoconf generic exception
GPL-2+ with Autoconf-2.0~Archive exception
GPL-2+ with Autoconf-data exception
GPL-2+ with Bison exception
GPL-2+ with Font exception
GPL-2+ with LibTool exception
GPL-2+ with Libtool Exception
GPL-2+ with Libtool exception
GPL-2+ with Libtool exception and GPL-3+ with Libtool exception and GPL-3+
GPL-2+ with OpenSSL exception
GPL-2+ with Texinfo exception
GPL-2+ with autoconf-macro exception
GPL-2+ with distribution exception
GPL-2+ with distribution exception, Expat and GPL-2+
GPL-2+ with other exception
GPL-2+ with sane exception
GPL-2+-Autoconf
GPL-2+-Autoconf-Archive
GPL-2+-OCTAPI
GPL-2+-autoconf-exception
GPL-2+-libtool-exception
GPL-2+-or-X11
GPL-2+-shorttext
GPL-2+-with-bison-exception
GPL-2+-with-exception
GPL-2+-with-link-exception
GPL-2+-with-linking-exception
GPL-2+3+KDEeV
GPL-2-Digium
GPL-2-and-LICENSE-BITSTREAM
GPL-2-fonts-exception
GPL-2-only
GPL-2-only and ISC
GPL-2-only-with-system-calls-note
GPL-2-or-3 with KDE Exception
GPL-2-with-exceptions
GPL-2.0
GPL-2.0 or ACPICA
GPL-2.0 or GPL-3.0
GPL-2.0+
GPL-2.0+ or Artistic-1.0
GPL-2.0+ or LGPL-2.1+ or MPL-1.1
GPL-2.0+ with Autoconf exception
GPL-2.0+ with Font exception
GPL-2.0+ with Texinfo exception
GPL-2.0+ with autoconf exception
GPL-2.0-only
GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
GPL-2.0-or-later
GPL-2.with.nonstandard.Autoconf-data.exception
GPL-2~either
GPL-2~or
GPL-3
GPL-3 and GFDL-1.2
GPL-3 or LGPL-2.1 or LGPL-3
GPL-3 or LGPL-3 or LGPL-2.1
GPL-3 or LGPL-3 or MPL-1.1
GPL-3 with Autoconf-data exception
GPL-3 with OpenSSL-xxhash exception
GPL-3 with Qt-1.0 exception
GPL-3+
GPL-3+ and Apache-2.0+
GPL-3+ and BSD-4-clause-UC
GPL-3+ and FSFULLR
GPL-3+ and ISC
GPL-3+ and LGPL-3+
GPL-3+ and LGPL-3+ and Expat
GPL-3+ and public-domain
GPL-3+ or BSD-3-clause
GPL-3+ or CC-BY-SA-3.0
GPL-3+ or Custom
GPL-3+ or LGPL-3+
GPL-3+ or LGPL-3+ or MPL-1.1+
GPL-3+ or LGPL-3+ or MPL-2.0+
GPL-3+ or Less
GPL-3+ or Less, and X11
GPL-3+ with AutoConf exception
GPL-3+ with Autoconf Macros exception
GPL-3+ with Autoconf exception
GPL-3+ with Autoconf generic exception
GPL-3+ with Autoconf-2.0~Archive exception
GPL-3+ with Autoconf-data exception
GPL-3+ with Bison exception
GPL-3+ with Bison-2.2 exception
GPL-3+ with Libtool exception
GPL-3+ with OpenSSL-xxhash exception
GPL-3+ with Special Font Exception
GPL-3+ with autoconf exception
GPL-3+ with tex exception
GPL-3+ with texinfo exception
GPL-3+-WITH-BISON-EXCEPTION
GPL-3+-autoconf-exception
GPL-3+-with-bison-exception
GPL-3+_AutoConfException
GPL-3+~file
GPL-3+~file with Autoconf exception
GPL-3.0
GPL-3.0 or BSD-3-clause or HIDAPI
GPL-3.0+
GPL-3.0+ with Autoconf macro archive exception
GPL-3.0+ with Font Exception
GPL-3.0+ with Font Exception or OFL-1.1
GPL-3.0+ with autoconf exception
GPL-3.0+ with font exception
GPL-3.0-only
GPL-3.0-or-later
GPL-3.0-or-later-WITH-Autoconf-exception-macro
GPL-and-LGPL
GPL-any
GPL-unspecified
GPL2+-with-Autoconf-Macros-exception
GPL2+-with-font-exception
GPL3+ with autoconf exception
GPL3+-with-Autoconf-Macros-exception
GPL3+-with-Autoconf-Macros-exception-GNU
GPL3+-with-font-exception
GPL3.0+ with Autoconf exception
GPLWithACException
GPLv2+_DOC_FULL
GPLv3
GPLv3+
Gareth_McCaughan
Google
Gray-Watson
HDF4
HDF4Examples
HDF5
HIDAPI
HP
HPND
HPND-3i
HPND-disclaimer
HPND-eos
HPND-p-sl-sgi
HPND-sell-variant
HPND-sl-gl-sgi
HPND-sl-sgi
Haines
Harfbuzz
Hybrid-BSD
Hylafax
IBM
IBM and ISC
IBM-as-is
ICANN-Public
ICC
ICU
IJG
IJG and BSD-3-clause and Zlib
IPA-1
ISC
ISC and BSD-2-clause
ISC and LGPL-2.1+
ISC or LGPL-2.1+
ISC or MPL-2.0
ISC-Fujitsu
ISC-Intel
ISC-License
ISC-NCR
ISC-Original
ISC-Sun
ISC-no-attribution
ITT
Iconv-PD
ImageMagick
ImageMagickLicensePartEZXML
ImageMagickLicensePartFIG
ImageMagickLicensePartGsview
ImageMagickLicensePartOpenSSH
ImageMagickPartGraphicsMagick
ImageMagickPartlibjpeg
ImageMagickPartlibsquish
Info-ZIP
Inner-Net
Inner-Net and LGPL-2.1+
Intel-SOF-Firmware-Release-Licence
Intel-SOF-Firmware-Release-Licence or NXP-SOF-Firmware-Release-Licence
Ispell
JCG
JMVBSD
Jam
Janik-permissive
Janik-permissive and old-glib-tests
KISSFFTBSD
Kazlib
Keith-Marshall
Kempf
Khronos
Kuchling-PD
LGPL
LGPL or SISSL
LGPL | MPL
LGPL-1.1+
LGPL-2
LGPL-2 or MPL-1.1
LGPL-2+
LGPL-2+ and ICU
LGPL-2+ and LGPL-2.1+
LGPL-2+ and LGPL-2.1+ and CC0-1.0
LGPL-2+ and LGPL-2.1+ and Expat
LGPL-2+ and LGPL-2.1+ and FSFULLR and CC0-1.0
LGPL-2+ and LGPL-2.1+ and sun-permissive and lcs-telegraphics-permissive and X11R5-permissive and Expat and BSD-3-clause-Google and Apache-2.0 and CC0-1.0 and ZPL-2.1
LGPL-2+ and TCL
LGPL-2+ and ZPL-2.1
LGPL-2+ or BSD-3-clause
LGPL-2+ or LGPL-3+
LGPL-2+ or MPL-1.1
LGPL-2+ or SWL
LGPL-2+ or cfortran
LGPL-2+3+KDEeV
LGPL-2-or-later
LGPL-2.0+
LGPL-2.0+ and Expat
LGPL-2.0-Only
LGPL-2.0-only
LGPL-2.0-only OR LGPL-3.0-only
LGPL-2.0-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
LGPL-2.0-or-later
LGPL-2.0-or-later_with_parts_under_ODbL-1.0
LGPL-2.1
LGPL-2.1 and Expat and Unicode and BSD-3-clause
LGPL-2.1 and MIT and Unicode and BSD-3-clause
LGPL-2.1 or Apache-2.0
LGPL-2.1 or BSD-2-Clause
LGPL-2.1 or BSD-2-clause
LGPL-2.1 or CDDL-1.0
LGPL-2.1 or GPL-2 or MPL-1.1
LGPL-2.1 or LGPL-3
LGPL-2.1 or LGPL-3 or GPL-3
LGPL-2.1 or MPL-1.1
LGPL-2.1+
LGPL-2.1+ and BSD-2-clause
LGPL-2.1+ and BSD-3-clause
LGPL-2.1+ and BSL
LGPL-2.1+ and CC0
LGPL-2.1+ and Expat
LGPL-2.1+ and GPL-2
LGPL-2.1+ and Kuchling-PD and Plumb-PD
LGPL-2.1+ and SunPro
LGPL-2.1+ and Sundry
LGPL-2.1+ and Zlib
LGPL-2.1+ or BSD-3-clause
LGPL-2.1+ or Expat
LGPL-2.1+ or GPL-2+ or Apache-2.0
LGPL-2.1+ or GPL-2+ or Apache-2.0+
LGPL-2.1+ or GPL-2+ or MPL-1.1
LGPL-2.1+ or GPL-2+ or NPL-1.1
LGPL-2.1+ or MIT
LGPL-2.1+ or MIT/X11
LGPL-2.1+ or MPL-1.1
LGPL-2.1+ or MPL-1.1 or GPL-2+
LGPL-2.1+ or Zlib
LGPL-2.1+ with OpenSSL exception
LGPL-2.1+-with-link-exception
LGPL-2.1+3+KDEeV
LGPL-2.1+~OpenSSL
LGPL-2.1+~OpenSSL or BSD-2-clause or BSD-3-clause
LGPL-2.1,
LGPL-2.1-3-KDEeV
LGPL-2.1-only
LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
LGPL-2.1-only_OR_LGPL-3.0-only_OR_LicenseRef-KDE-Accepted-LGPL
LGPL-2.1-or-later
LGPL-2.1-or-later OR BSD-2-Clause
LGPL-2.1-or-later or CC0-1.0
LGPL-2.1-with-Qt-Exception
LGPL-3
LGPL-3 or GPL-2
LGPL-3 or GPL-2+
LGPL-3 or GPL-2, and HPND-sell-variant
LGPL-3 or GPL-2-or-3 with KDE Exception
LGPL-3 or MPL
LGPL-3+
LGPL-3+ and BSD-2-clause
LGPL-3+ or BSD-3-clause
LGPL-3+ or GPL-2+
LGPL-3+ or GPL-3+
LGPL-3+KDEeV
LGPL-3.0+
LGPL-3.0+ or GPL-2+
LGPL-3.0-only
LGPL-3.0-or-later
LGPLv2.1+
LGPLv3+_or_GPLv2+
LIBPNG
LIBTIFF
LIBTIFF-GLARSON
LIBTIFF-PIXAR
LPPL
LPPL-1.0+
LPPL-1.3
LPPL-1.3+
LPPL-1.3c+
LRMI
LRUCache11
LUCENT
Latex2e
Less
LibJPEG
LicenseRef-KDE-Accepted-GPL
LicenseRef-KDE-Accepted-LGPL
LicenseRef-Wrobel
Linux-man-pages-1-para
Linux-man-pages-copyleft
Linux-man-pages-copyleft-2-para
Linux-man-pages-copyleft-var
Lucent
M+Font
M+Font and SazanamiFont and BSD-3-Clause
MD5
MIT
MIT and GPL-2
MIT and ISC-NCR
MIT and SGI-B-2.0
MIT and public-domain
MIT or Apache-2.0
MIT or GPL-2+
MIT or LGPL-2.1+
MIT | GPL-2
MIT+FSF-public
MIT-0
MIT-1
MIT-CMU
MIT-Export
MIT-Modern-Variant
MIT-Old-Style-with-legal-disclaimer-2
MIT-Open-Group
MIT-OpenVision
MIT-SMC
MIT-XC
MIT-like
MIT-like-Lord
MIT-like-cldr
MIT-old
MIT-open-group
MIT/X
MIT/X Consortium License
MIT/X11
MIT/X11 (BSD like)
MIT/X11 (BSD like) GPL
MIT/X11 (BSD like) LGPL-2+
MIT/X11 and SGI-B-2.0
MIT/X11/BSD-like
MIT2
MIT_OLIF
MIT~OldStyleWithLegalDisclaimer
MLAA
MPL 2.0
MPL or LGPL-3+
MPL | GPL2+ | LGPL2+
MPL-1.0
MPL-1.0 or GPL-2+ or LGPL-2.1+
MPL-1.1
MPL-1.1 GPL
MPL-1.1 GPL GPL-2+ LGPL (v2 or later) (with incorrect FSF address)
MPL-1.1 LGPL-2+
MPL-1.1 and GPL-2+ and LGPL-2.1
MPL-1.1 or GPL-2 or LGPL-2.1
MPL-1.1 or GPL-2 or LGPL-2.1, and BSD-3-clause
MPL-1.1 or GPL-2 or LGPL-2.1, and BSD-3-clause and BSD-2-clause
MPL-1.1 or GPL-2 or LGPL-2.1, and MPL-1.1 or LGPL-2.1, and MIT
MPL-1.1 or GPL-2+ or LGPL-2.1+
MPL-1.1 or GPL-3+ or LGPL-3+
MPL-1.1 or LGPL-2.1
MPL-1.1 or MPL-2.0 or GPL-2 or LGPL-2.1
MPL-1.1 | GPL-3 | LGPL-3
MPL-1.1 | GPL-3+ | LGPL-3+
MPL-1.1+
MPL-2.0
MPL-2.0 and ISC
MPL-2.0 and ISC and BSD-2-clause and BSD-3-clause
MPL-2.0 and public-domain
MPL-2.0 or BSD-3-clause
MPL-2.0 or Expat
MPL-2.0 or GPL-2 or LGPL-2.1
MPL-2.0 or GPL-2+ or LGPL-2.1+
MPL-2.0 or LGPL-2.1+
MPL-2.0 or RSA-Other
MPL-2.0 | LGPL-2+
MPL-2.0+
MPL2.0 | LGPL-2+
MS-ADSL
MS-PL
Magick++
Makefile-in
Makefile-in and Imagemagick
Mazieres-BSD-style
Mingw-PD
Monotype
Mozilla-permissive
Mozilla-permissive and Expat and zlib/libpng
Ms-PL
NCSA
NCSA-LLVM
NCSA-license
NIST
NOSA
NPES
NPL-1.1
NRL-2-clause
NRL-3-clause
NTP
NTP~Lucent
NTP~Rushing
NTP~WSU
NXP-SOF-Firmware-Release-Licence
NeoSoft-permissive
NetCDF
NetCDF and BSL-1.0
NetCDF and HDF4
ODbL-1.0
OFL
OFL-1.0
OFL-1.1
OFL-1.1 and Apache-2.0
OFL-1.1 and GPL-2 and bitstream-vera
OFL-1.1 or LGPL-3
OFL-1.1-RFN
OFL1.1
OGDI-3I
OGDI-LAS
OGDI-QUEEN
OLDAP-2.8
OPL-1+
Octasic
OldBoost1
OldBoost2
OldBoost3
OpenGroup-MIT
OpenLDAP
OpenLDAP-2.8
OpenLDAP-2.8 and BSD-3-clause
OpenLDAP-2.8 and BSD-3-clause-variant
OpenLDAP-2.8 and BSD-4-clause-California
OpenLDAP-2.8 and Beerware
OpenLDAP-2.8 and Expat
OpenLDAP-2.8 and Expat-ISC
OpenLDAP-2.8 and Expat-UNM
OpenLDAP-2.8 and FSF-unlimited and GPL-2+ with Libtool exception
OpenLDAP-2.8 and JCG and UMich
OpenLDAP-2.8 and UMich
OpenLDAP-2.8 and UMich and F5
OpenSSH
OpenSSL
OpenSSL and SSLeay and ISC and Expat and BSD-3-clause
OpenSSL and SSLeay and ISC and MIT and BSD-3-clause
OpenSSL+SSLeay
PCRE
PD
PD-debian
PERMISSIVE
PHP-3.0
PHP-3.01
PSF-2
PSFL-2
Paul-Vixie's-license
Paul-Vixie's-license and GPL-2+ and ISC
Perl-like-License
Perllikelicence
Permission  is  hereby granted,  free  of charge,  to  any person
Permission is hereby granted, free of charge, to any person obtaining
Permission to use, copy, modify, and distribute this software and
Permission to use, copy, modify, and distribute this software and its
Permission to use, copy, modify, and distribute this software for any
Permissive
Permissive-Sun
Plumb-PD
PostgreSQL
PostgreSQL and BSD-3-clause
PostgreSQL and Custom-regex and Tcl
Powell-BSD-style
Public Domain
Public-Domain
Public-Domain or Expat
Public-domain
PublicDomain_David_Ludwig
PublicDomain_Edgar_Simo
PublicDomain_Sam_Lantinga
Public_Domain_1
Public_Domain_2
Purdue
Python
QPL or GPL-2
Qhull
REGCOMP
REGCOMP, and GPL-1+ or Artistic
RFC-Reference
RFC-special
RSA
RSA-MD
RSA-Other
RSA_Data_Security
Redistribution and use in source and binary forms, with or without
Retain-Copyright-Notices
Reuters-21578 - Distribution 1.0
SAO
SDBM-PUBLIC-DOMAIN
SGI
SGI-1.1
SGI-2
SGI-B-2.0
SGI-Free-Software-License-B
SIL-1.1
SIL-OFL-1.1
SISSL
SMAIL-GPL
SSH
SSLeay
STEREO_CALIB_PERMISSIVE
SUN-HP-BSD-LIKE
SWL
SWsoft
SazanamiFont
Scintilla-and-Scite
Sleepycat
Sleepycat and BSD-3-clause
Spencer
Spencer-86
Spherepack
Sun-permissive
SunPro
Sundry
TCL
TCL-like
TCP-wrappers
TEXT-TABS
TLP-4
TU-Berlin-2.0
Tcl
Tcl-BSDish
TeX-Live
The GNU General Public License (see /usr/share/common-licenses/GPL-2)
The main library is licensed under GNU Lesser
This software is provided 'as-is', without any express or implied
This software is provided as-is, without express or implied
TinySCHEME
Tix-License
U-OF-I-BSD-LIKE
UC
UFL-1.0
UMich
UNICODE-INC-LICENSE-AGREEMENT
UNKNOWN
Unicode
Unicode-DFS-2016
Unicode-data
Unicode-license-v3
Univ-Coimbra
Unlicense
Unlicense or MIT-0
VPFLIB
Vim
Vim-Regexp
W3C
WEBP
WTFPL
WTFPL-2
X11
X11 and public-domain
X11-install-sh
X11R5-permissive
XFIG
XPM
Xen-interface
Xorcom-Firmwares
ZLIB
ZPL-2.1
Zend-Engine-2.00
Zeus
Zlib
Zlib and BSD-3-clause
__AUTO_PERMISSIVE__
aclocal
ad-hoc
all-permissive
attribution
binary-redist-AMD-permissive
binary-redist-AMD-restrictive
binary-redist-AMD-restrictive-2
binary-redist-Abilis
binary-redist-Airoha
binary-redist-Amlogic-vdec
binary-redist-Amphion
binary-redist-Arm-CSF
binary-redist-Atheros
binary-redist-Broadcom-wifi
binary-redist-Cadence
binary-redist-Cavium
binary-redist-Chelsio
binary-redist-Chips-Media
binary-redist-Cirrus
binary-redist-Comtrol
binary-redist-Conexant
binary-redist-Creative
binary-redist-Cypress
binary-redist-DiBcom
binary-redist-ENE
binary-redist-EULA-Hauppuage
binary-redist-EULA-Intel-Pro-Wireless
binary-redist-ITEtech
binary-redist-Imagination
binary-redist-Intel
binary-redist-Intel-1
binary-redist-Intel-2
binary-redist-Intel-3
binary-redist-Intel-Ice-enhanced
binary-redist-Intel-narrower-patent
binary-redist-Lontium
binary-redist-MTS
binary-redist-Marvell
binary-redist-Marvell-OLPC
binary-redist-Matrox
binary-redist-MediaTek
binary-redist-Microchip
binary-redist-Micronas
binary-redist-Moxa
binary-redist-NXP-1
binary-redist-NXP-2
binary-redist-NXP-SDMA
binary-redist-NetLogic
binary-redist-Netronome
binary-redist-Nvidia
binary-redist-QLogic-1
binary-redist-QLogic-2
binary-redist-QLogic-3
binary-redist-QLogic-4
binary-redist-QLogic-BR-series
binary-redist-Qualcomm-Atheros
binary-redist-Qualcomm-media
binary-redist-Qualcomm-media-2
binary-redist-Ralink
binary-redist-Realtek-permissive
binary-redist-Realtek-restrictive
binary-redist-Renesas
binary-redist-Rockchip
binary-redist-STMicro
binary-redist-Samsung
binary-redist-Sensoray
binary-redist-Siano
binary-redist-Silicon-Labs
binary-redist-Terratec
binary-redist-Texas-Instruments
binary-redist-Texas-Instruments-TSPA
binary-redist-VIA-vt6656
binary-redist-Xceive
binary-redist-firmware
bitstream-vera
brg-endian
bsd-3-clause
bzip2-1.0.5
bzip2-1.0.6
cfortran
check-gdk-cairo-permissive
cipic
cmph
configure
cpl-mem-cache
curl
curl and ISC
custom
custom-1
custom-PFFFT
custom-base64
custom-bsd
custom-bsd-4-clauses
custom-farmhash
custom-fft
custom-fft2d
custom-fft4g
custom-fftreal
custom-g711
custom-g722
custom-libzip
custom-license
custom-neon_2_sse
custom-portaudio
custom-sigslot
custom-sil-open-font-license
custom-zlib
custom0
custom1
custom2
customFSFUL
customFSFULLRWD
daniel-font
dlmalloc
double-metaphone
expat
fontconfig
freely-redistributable
g10-permissive
gdcmjpeg
gettext-Makefile-license
gfdl-1.2+
gfdl-1.3+
gnulib
gsm
hdparm
hidapi-orig
imath
installsh
isc
jpeg-group
keld-license
lcs-telegraphics-permissive
libjpeg
libjpeg and BSD-3-clause and Zlib
libpng
libpng OR Apache-2.0 OR BSD-3-clause
libpng-2.0
libpwquality
libpwquality or GPL-2+
listen-ircam
lucent
man-page
may be freely modified and distributed
mingw-runtime
mit-kemar
nagaysau-ishii
ncxml
noderivs
none
old-MIT
old-glib-tests
openexr
other
other-1
other-2
other-3
other-4
other-5
other-MetroLink
other-MetroLink and other-XFree
other-Sendmail
other-XFree
other-mit
pTk-License
part MIT, part LGPL, see below.
pcre
pd-bubblewrap.jpg
permissive
permissive'
permissive-1
permissive-Advansys
permissive-BayCom
permissive-Makefile
permissive-author-grant-attribution
permissive-autoconf-m4
permissive-autoconf-m4-no-warranty
permissive-axboost-1
permissive-configure
permissive-debian
permissive-fsf
permissive-fsf-grant
permissive-fsf-grant-attribution
permissive-libtool
permissive-m4
permissive-makefile-in
permissive-nowarranty
permissive-po
permissive1
permissive2
ppowell
probably-GPL-2
pubic-domain
public-domain
public-domain and BSD-3-clause
public-domain or Expat
public-domain-1
public-domain-Vizzini
public-domain-md4
public-domain-md5
public-domain-s-s-d
public-domain-sha1
public-domain~Kroon
public_domain
recode-manual-license
rfc3533-license
rfc5334-license
sil-1.1
snprintf
socketxx
solar-public-domain
sun
sun-permissive
the GNU General Public License (GPL), version 2 or later
u-o-tennesee
unencumbered
unicode
unicode-data
unicode-dfs-2016
unlicense
unlimited-free-doc
urn:dje:license:public-domain
verbatim
verbatim-FSF
xerces-Apache-2.0
xorg
zlib
zlib-libpng-like-permissive
zlib/libpng
zlib/libpng and Expat-like and Apache-2.0
zlib/libpng and RSA_Data_Security
zlib/libpng and zlib-libpng-like-permissive
```

