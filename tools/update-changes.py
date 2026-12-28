#!/usr/bin/env python3
"""Keep the artifact facts in CHANGES.md up to date automatically.

It rewrites the block between <!-- artifacts:start --> and
<!-- artifacts:end --> in the Unreleased section of CHANGES.md with the
current ISO, Zubi ZIP and source archive facts. The scripts call it after
they rebuild an artifact:
  tools/make-zubi-zip.py, distro.sh, distro.bat and
  tools/check-site-hashes.sh.

Run it by hand after you copy a new ISO into dist/:
  python3 tools/update-changes.py
"""
import datetime
import hashlib
import os
import re
import stat
import sys

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CHANGES = os.path.join(HERE, "CHANGES.md")
DIST = os.path.join(HERE, "dist")
DOWN = os.path.join(HERE, "site", "downloads")
ISO = "ZanOS-1.3-amd64-workstation-server.iso"
ZIP = "ZanOS-Zubi.zip"
SRC = "ZanOS-1.3-source.tar.gz"
START = "<!-- artifacts:start -->"
END = "<!-- artifacts:end -->"


def read_hash(path):
    """Return the first 64 hex digits of a .sha256 file, or ''."""
    try:
        with open(path, "r", encoding="ascii", errors="ignore") as f:
            text = f.read(200)
    except OSError:
        return ""
    for word in text.split():
        if len(word) == 64 and all(c in "0123456789abcdef" for c in word.lower()):
            return word.lower()
    return ""


def human_size(n):
    if n >= 1 << 30:
        return "%.2f GiB" % (n / float(1 << 30))
    if n >= 1024:
        return "%d KB" % round(n / 1024.0)
    return "%d bytes" % n


def describe(path, hash_path):
    sha = read_hash(hash_path)
    if not sha or not os.path.isfile(path):
        return None
    size = os.path.getsize(path)
    when = datetime.datetime.fromtimestamp(os.path.getmtime(path))
    return "`%s`, %s bytes (%s), built %s, SHA-256 `%s`" % (
        os.path.basename(path), format(size, ","), human_size(size),
        when.strftime("%d %b %Y"), sha)


def build_block():
    lines = [
        START,
        "<!-- Written by tools/update-changes.py. Do not edit this block by hand. -->",
        "- **Current artifacts (automatic).**",
    ]
    iso = describe(os.path.join(DIST, ISO), os.path.join(DIST, ISO + ".sha256"))
    if iso:
        lines.append("  - ZanOS ISO: " + iso + ".")
    else:
        lines.append("  - ZanOS ISO: not found in `dist/`.")
    zpath = os.path.join(DOWN, ZIP)
    if os.path.isfile(zpath):
        sha = read_hash(zpath + ".sha256")
        size = os.path.getsize(zpath)
        if sha:
            lines.append("  - Zubi package: `%s`, %s bytes (%s), SHA-256 `%s`." %
                         (ZIP, format(size, ","), human_size(size), sha))
        else:
            lines.append("  - Zubi package: `%s`; its `.sha256` file is missing." % ZIP)
    else:
        lines.append("  - Zubi package: not found in `site/downloads/`.")
    spath = os.path.join(DOWN, SRC)
    ssum = spath + ".sha256"
    if os.path.isfile(spath):
        if read_hash(ssum):
            size = os.path.getsize(spath)
            lines.append("  - Source archive: `%s`, %s bytes (%s); its SHA-256 is in "
                         "`site/downloads/%s.sha256`." %
                         (SRC, format(size, ","), human_size(size), SRC))
        else:
            lines.append("  - Source archive: `%s`; its `.sha256` file is missing." % SRC)
    else:
        lines.append("  - Source archive: not found in `site/downloads/`.")
    lines.append(END)
    return "\n".join(lines)


def update_changes():
    if not os.path.isfile(CHANGES):
        return False
    with open(CHANGES, "r", encoding="utf-8") as f:
        text = f.read()
    block = build_block()
    start = text.find(START)
    end = text.find(END)
    if start != -1 and end != -1 and end > start:
        end += len(END)
        new = text[:start] + block + text[end:]
    else:
        head = "## Unreleased\n"
        idx = text.find(head)
        if idx == -1:
            # Put the Unreleased section right after the opening rules.
            nxt = text.find("\n## ", len("# ZanOS change log"))
            if nxt == -1:
                new = text.rstrip("\n") + "\n\n## Unreleased\n\n" + block + "\n"
            else:
                new = text[:nxt] + "\n\n## Unreleased\n\n" + block + "\n" + text[nxt:]
        else:
            nxt = text.find("\n## ", idx + len(head))
            if nxt == -1:
                new = text.rstrip("\n") + "\n\n" + block + "\n"
            else:
                new = text[:nxt].rstrip("\n") + "\n\n" + block + "\n" + text[nxt:]
    if new != text:
        with open(CHANGES, "w", encoding="utf-8", newline="\n") as f:
            f.write(new)
    return True


def find_block(text):
    """Return the automatic block text, or '' when it is missing."""
    start = text.find(START)
    end = text.find(END)
    if start == -1 or end == -1 or end < start:
        return ""
    return text[start:end + len(END)]


def check_changes():
    """Check that the automatic block matches the hash files and any files present.

    It works without the large artifacts (as in CI): the hashes come from the
    .sha256 files in git. When an artifact file is there, its size and ISO
    build date must match the block too. Return the list of problems.
    """
    if not os.path.isfile(CHANGES):
        return ["CHANGES.md is missing"]
    with open(CHANGES, "r", encoding="utf-8") as f:
        text = f.read()
    block = find_block(text)
    if not block:
        return ["the automatic block (%s ... %s) is missing" % (START, END)]
    # The source archive contains its own .sha256 file, so its hash is not in
    # the block; the block only names the hash file (see the rules in CHANGES.md).
    items = [
        ("ZanOS ISO", os.path.join(DIST, ISO),
         [os.path.join(DIST, ISO + ".sha256"),
          os.path.join(DOWN, ISO + ".sha256")], True),
        ("Zubi package", os.path.join(DOWN, ZIP),
         [os.path.join(DOWN, ZIP + ".sha256")], True),
        ("Source archive", os.path.join(DOWN, SRC),
         [os.path.join(DOWN, SRC + ".sha256")], False),
    ]
    problems = []
    for label, path, hash_files, hash_in_block in items:
        line = ""
        for candidate in block.splitlines():
            if candidate.strip().startswith("- " + label + ":"):
                line = candidate.strip()
                break
        if not line:
            problems.append("%s: no line in the automatic block" % label)
            continue
        sha = ""
        for hf in hash_files:
            sha = read_hash(hf)
            if sha:
                break
        if not sha:
            problems.append("%s: the .sha256 file is missing or empty" % label)
        elif hash_in_block and sha not in line:
            problems.append("%s: the block hash does not match %s" %
                            (label, os.path.basename(hash_files[0])))
        elif not hash_in_block and os.path.basename(hash_files[0]) not in line:
            problems.append("%s: the block does not name %s" %
                            (label, os.path.basename(hash_files[0])))
        if not hash_in_block:
            # The source archive hash is not in the block, but its size is.
            if not re.search(r", [0-9,]+ bytes \(", line):
                problems.append("%s: the block does not record the size" % label)
            elif os.path.isfile(path):
                size = os.path.getsize(path)
                if format(size, ",") + " bytes" not in line:
                    problems.append("%s: the block size does not match the file" % label)
        if hash_in_block and os.path.isfile(path):
            size = os.path.getsize(path)
            if format(size, ",") + " bytes" not in line:
                problems.append("%s: the block size does not match the file" % label)
            if label == "ZanOS ISO":
                when = datetime.datetime.fromtimestamp(os.path.getmtime(path))
                if "built " + when.strftime("%d %b %Y") not in line:
                    problems.append("%s: the block build date does not match the file" % label)
    return problems


def main():
    if "--check" in sys.argv[1:]:
        problems = check_changes()
        if problems:
            for p in problems:
                print("STALE    " + p)
            print("The automatic block in CHANGES.md is out of date; "
                  "run tools/update-changes.py.")
            sys.exit(1)
        print("OK       CHANGES.md automatic block")
        return
    if update_changes():
        print("Updated CHANGES.md (automatic artifact status).")
    else:
        print("CHANGES.md not found; skipped the automatic update.")


if __name__ == "__main__":
    main()
