#!/usr/bin/env python3
"""Build site/downloads/ZanBar.zip and its .sha256 file from zanbar/."""
import hashlib
import os
import zipfile

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(HERE, "zanbar")
OUTDIR = os.path.join(HERE, "site", "downloads")
ZIP_PATH = os.path.join(OUTDIR, "ZanBar.zip")
SUM_PATH = ZIP_PATH + ".sha256"
NAME = "ZanBar.zip"

def main():
    if not os.path.isdir(SRC):
        raise SystemExit("Missing " + SRC)
    os.makedirs(OUTDIR, exist_ok=True)
    fixed = (2026, 1, 1, 0, 0, 0)
    with zipfile.ZipFile(ZIP_PATH, "w", zipfile.ZIP_DEFLATED) as z:
        z.writestr(zipfile.ZipInfo("ZanBar/", fixed), b"")
        for root, dirs, files in os.walk(SRC):
            dirs.sort()
            files.sort()
            rel = os.path.relpath(root, SRC)
            if rel != ".":
                arc = "ZanBar/" + rel.replace(os.sep, "/") + "/"
                z.writestr(zipfile.ZipInfo(arc, fixed), b"")
            for fn in files:
                full = os.path.join(root, fn)
                arcname = "ZanBar/" + (rel.replace(os.sep, "/") + "/" if rel != "." else "") + fn
                z.write(full, arcname)
    h = hashlib.sha256()
    with open(ZIP_PATH, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    digest = h.hexdigest()
    with open(SUM_PATH, "w", encoding="ascii", newline="\n") as f:
        f.write(digest + "  " + NAME + "\n")
    size = os.path.getsize(ZIP_PATH)
    if size >= 1048576:
        size_text = "%.1f MB" % (size / 1048576.0)
    else:
        size_text = "%d KB" % round(size / 1024.0)
    print("%s: %d bytes (%s)" % (ZIP_PATH, size, size_text))
    print("SHA-256: " + digest)
    print("Wrote " + SUM_PATH)


if __name__ == "__main__":
    main()
