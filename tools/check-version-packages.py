#!/usr/bin/env python3
"""Check the ZanOS version string and the package list in the docs.

1. The version string comes from overlay/etc/os-release (VERSION_ID). It must
   be in every version file and doc below.
2. Every package in packages.list must be named in README.md as its own name
   (for example clamav, wine32:i386, waydroid/trixie-backports).

It needs only the files in git, so it runs in the GitHub Action on a fresh
checkout with no large archives.

  python3 tools/check-version-packages.py    check, exit 1 on a problem
"""
import os
import re
import sys

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

OS_RELEASE = "overlay/etc/os-release"
VERSION_FILES = [
    OS_RELEASE,
    "overlay/etc/lsb-release",
    "overlay/etc/calamares/branding/zanos/branding.desc",
    "overlay/usr/share/man/man1/zanos.1",
    "overlay/usr/share/zanos/welcome.html",
]
DOCS = [
    "README.md",
    "site/index.html",
    "site/download.html",
    "site/docs.html",
    "CHANGES.md",
]
PACKAGES = "packages.list"
README = "README.md"


def read(rel):
    try:
        with open(os.path.join(HERE, rel), "r", encoding="utf-8", errors="replace") as f:
            return f.read()
    except OSError:
        return None


def has_version(text, version):
    # "1.2" must not be part of a longer number, such as "1.20" or "11.2".
    pattern = r"(?<![0-9.])" + re.escape(version) + r"(?![0-9.])"
    return re.search(pattern, text) is not None


def has_package(text, name):
    # The package name must stand alone, so "wine" does not match "wine64".
    pattern = r"(?<![A-Za-z0-9_.:+-])" + re.escape(name) + r"(?![A-Za-z0-9_.:+-])"
    return re.search(pattern, text) is not None


def main():
    problems = []

    osr = read(OS_RELEASE)
    if osr is None:
        print("MISSING  %s" % OS_RELEASE)
        return 1
    m = re.search(r'^VERSION_ID="?([^"\n]+)"?', osr, re.MULTILINE)
    if not m:
        print("MISSING  VERSION_ID in %s" % OS_RELEASE)
        return 1
    version = m.group(1).strip()
    if not re.match(r"^[0-9]+(\.[0-9]+)+$", version):
        problems.append("%s: VERSION_ID '%s' is not a version number" %
                        (OS_RELEASE, version))

    for rel in VERSION_FILES + DOCS:
        text = read(rel)
        if text is None:
            problems.append("%s: file is missing" % rel)
        elif not has_version(text, version):
            problems.append("%s: does not contain the version %s" % (rel, version))
    if not problems:
        print("OK       version %s is in %d version files and docs" %
              (version, len(VERSION_FILES) + len(DOCS)))

    plist = read(PACKAGES)
    readme = read(README)
    if plist is None:
        problems.append("%s: file is missing" % PACKAGES)
    elif readme is None:
        problems.append("%s: file is missing" % README)
    else:
        names = []
        for line in plist.splitlines():
            line = line.strip()
            if not line or line.startswith("#"):
                continue
            names.append(line.split()[0])
        missing = [n for n in names if n and not has_package(readme, n)]
        for n in missing:
            problems.append("%s: does not list the package %s" % (README, n))
        if not names:
            problems.append("%s: no packages" % PACKAGES)
        elif not missing:
            print("OK       %s lists all %d packages in %s" %
                  (README, len(names), PACKAGES))

    if problems:
        for p in problems:
            print("STALE    " + p)
        print("Fix the version string or add the missing packages to README.md.")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
