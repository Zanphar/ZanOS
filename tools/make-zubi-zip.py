#!/usr/bin/env python3
"""Build site/downloads/ZanOS-Zubi.zip and its .sha256 file from zubi/.

The ZIP holds the three self-contained Windows programs (Install-ZanOS.exe,
Uninstall-ZanOS.exe and Resize-ZanOS.exe), their boot files, build-boot.sh,
README.txt, iso.sha256 and LICENSE.md, under the folder ZanOS-Zubi/.
"""
import hashlib
import os
import re
import zipfile

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ZUBI = os.path.join(HERE, "zubi")
OUTDIR = os.path.join(HERE, "site", "downloads")
ZIP_PATH = os.path.join(OUTDIR, "ZanOS-Zubi.zip")
SUM_PATH = ZIP_PATH + ".sha256"
PAGE = os.path.join(HERE, "site", "download.html")
NAME = "ZanOS-Zubi.zip"

FILES = ["Install-ZanOS.exe", "Uninstall-ZanOS.exe", "Resize-ZanOS.exe", "README.txt", "iso.sha256", "build-boot.sh"]
BOOT = ["SOURCES.txt", "shimx64.efi", "mmx64.efi", "grubx64.efi", "MOK.cer", "sbat.csv", "install.cfg", "wubildr", "wubildr-bootstrap.cfg",
        "wubildr.cfg", "wubildr.mbr", "grub-2.14-ntfs-lockdown.patch"]
LICENSE = os.path.join(HERE, "LICENSE.md")


def main():
    for name in FILES + ["boot/" + b for b in BOOT]:
        path = os.path.join(ZUBI, name)
        if not os.path.isfile(path):
            raise SystemExit("Missing " + path)
    if not os.path.isfile(LICENSE):
        raise SystemExit("Missing " + LICENSE)
    os.makedirs(OUTDIR, exist_ok=True)
    # Fixed timestamps for the folder entries keep the ZIP hash repeatable.
    fixed = (2026, 1, 1, 0, 0, 0)
    with zipfile.ZipFile(ZIP_PATH, "w", zipfile.ZIP_DEFLATED) as z:
        z.writestr(zipfile.ZipInfo("ZanOS-Zubi/", fixed), b"")
        z.writestr(zipfile.ZipInfo("ZanOS-Zubi/boot/", fixed), b"")
        z.write(LICENSE, "ZanOS-Zubi/LICENSE.md")
        for name in FILES:
            z.write(os.path.join(ZUBI, name), "ZanOS-Zubi/" + name)
        for name in BOOT:
            z.write(os.path.join(ZUBI, "boot", name), "ZanOS-Zubi/boot/" + name)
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
    if os.path.isfile(PAGE):
        with open(PAGE, "r", encoding="utf-8") as f:
            text = f.read()
        text = re.sub(
            r'(<article class="iso-card" id="zubi">.*?<code>)[0-9a-f]{64}(</code>.*?data-copy=")[0-9a-f]{64}(")',
            lambda m: m.group(1) + digest + m.group(2) + digest + m.group(3),
            text, count=1, flags=re.S)
        text = re.sub(
            r'(<article class="iso-card" id="zubi">.*?<div><span>Size</span><b>)[^<]*(</b></div>)',
            lambda m: m.group(1) + size_text + m.group(2),
            text, count=1, flags=re.S)
        with open(PAGE, "w", encoding="utf-8", newline="\n") as f:
            f.write(text)
    print("%s: %d bytes (%s)" % (ZIP_PATH, size, size_text))
    print("SHA-256: " + digest)
    print("Wrote " + SUM_PATH)
    # Keep the artifact facts in CHANGES.md in step with the new ZIP.
    try:
        import importlib.util
        updater = os.path.join(os.path.dirname(os.path.abspath(__file__)), "update-changes.py")
        spec = importlib.util.spec_from_file_location("update_changes", updater)
        mod = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(mod)
        if mod.update_changes():
            print("Updated CHANGES.md (automatic artifact status).")
    except Exception as exc:
        print("Note: could not update CHANGES.md: %s" % exc)


if __name__ == "__main__":
    main()
