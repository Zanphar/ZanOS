#!/usr/bin/env python3
"""Check the ZanOS version string, the package list in the docs and the notes.

1. The version string comes from overlay/etc/os-release (VERSION_ID). It must
   be in every version file and doc below.
2. The package block in README.md (between <!-- packages:start --> and
   <!-- packages:end -->) must be the same list as packages.list, in the same
   order, with no missing or extra package.
3. When packages.list changed since the base commit, CHANGES.md must add a
   line that mentions a package or the package list (a change note).

The base commit comes from the CHECK_BASE environment variable when it names
a commit (the GitHub Action sets it to the previous commit or the pull
request base). Without it the script uses origin/main, then HEAD~1. It works
on a fresh checkout with no large archives.

  python3 tools/check-version-packages.py    check, exit 1 on a problem
"""
import os
import re
import subprocess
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
PKG_START = "<!-- packages:start -->"
PKG_END = "<!-- packages:end -->"
CHANGES = "CHANGES.md"
NOTE_WORDS = ("package", "packages.list", "packages")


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


def package_list(text):
    names = []
    for line in text.splitlines():
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        names.append(line.split()[0])
    return names


def readme_packages(text):
    """Return the package names in the README package block, or None."""
    start = text.find(PKG_START)
    end = text.find(PKG_END)
    if start == -1 or end == -1 or end < start:
        return None
    block = text[start + len(PKG_START):end]
    names = []
    for line in block.splitlines():
        line = line.strip()
        if line and not line.startswith("```"):
            names.append(line)
    return names


def git(*args):
    try:
        out = subprocess.run(["git"] + list(args), cwd=HERE,
                             stdout=subprocess.PIPE, stderr=subprocess.DEVNULL,
                             universal_newlines=True)
    except OSError:
        return None
    if out.returncode != 0:
        return None
    return out.stdout


def find_base():
    """Return the base commit for the change check, or '' when there is none."""
    env = os.environ.get("CHECK_BASE", "").strip()
    if env and set(env) != {"0"} and git("cat-file", "-e", env + "^{commit}") is not None:
        return env
    for candidate in ("origin/main", "HEAD~1"):
        if git("rev-parse", "--verify", "--quiet", candidate + "^{commit}"):
            return candidate
    return ""


def check_change_note(problems, base):
    """When packages.list changed since base, CHANGES.md must note it."""
    if git("rev-parse", "--is-inside-work-tree") is None:
        print("SKIP     package change note (not a git checkout)")
        return
    if not base:
        print("SKIP     package change note (no base commit)")
        return
    changed = git("diff", "--name-only", base, "--", PACKAGES)
    if changed is None:
        print("SKIP     package change note (cannot diff against %s)" % base)
        return
    if not changed.strip():
        print("OK       package list change note (packages.list did not change)")
        return
    note = ""
    diff = git("diff", "-U0", base, "--", CHANGES) or ""
    for line in diff.splitlines():
        if line.startswith("+") and not line.startswith("+++"):
            added = line[1:]
            # Only a bullet of its own ("- ..." at column 0), not the
            # automatic artifact block or its indented lines.
            if not added.startswith("- "):
                continue
            low = added.lower()
            if any(word in low for word in NOTE_WORDS):
                note = added.strip()
                break
    if note:
        print("OK       package list change note in %s" % CHANGES)
    else:
        problems.append("%s: packages.list changed since %s, but %s adds no "
                        "note about the packages" % (CHANGES, base[:12], CHANGES))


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
        names = package_list(plist)
        block = readme_packages(readme)
        if not names:
            problems.append("%s: no packages" % PACKAGES)
        elif block is None:
            problems.append("%s: the package block (%s ... %s) is missing" %
                            (README, PKG_START, PKG_END))
        elif block != names:
            missing = [n for n in names if n not in block]
            extra = [n for n in block if n not in names]
            for n in missing:
                problems.append("%s package block: missing the package %s from %s" %
                                (README, n, PACKAGES))
            for n in extra:
                problems.append("%s package block: has the package %s, which is not in %s" %
                                (README, n, PACKAGES))
            if not missing and not extra:
                problems.append("%s package block: same packages as %s, but in a "
                                "different order" % (README, PACKAGES))
        else:
            print("OK       %s package block lists the same %d packages as %s" %
                  (README, len(names), PACKAGES))

    check_change_note(problems, find_base())

    if problems:
        for p in problems:
            print("STALE    " + p)
        print("Fix the version string, sync the package block in README.md "
              "with packages.list, or add the change note to CHANGES.md.")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
