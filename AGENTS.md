# Project rules for coding agents

- Update `CHANGES.md` automatically for every change, without waiting for the
  user to ask. Add one bullet per change under `## Unreleased` (or under a new
  dated section when a release is finished). Follow the rules at the top of
  `CHANGES.md`. Say what changed, why, and which files changed.
- When a change rebuilds an artifact (`ZanOS-1.2-amd64-workstation-server.iso`,
  `site/downloads/ZanOS-Zubi.zip`, `site/downloads/ZanOS-1.2-source.tar.gz`),
  record the new hashes in `CHANGES.md` as its rules say, update the docs and
  hash files, and run `tools/check-site-hashes.sh`.
- Do not edit the block between `<!-- artifacts:start -->` and
  `<!-- artifacts:end -->` in `CHANGES.md` by hand. `tools/update-changes.py`
  writes it. `tools/make-zubi-zip.py`, `distro.sh`, `distro.bat` and
  `tools/check-site-hashes.sh` run it automatically. After you copy a new ISO
  into `dist/`, run `python3 tools/update-changes.py` or
  `tools/check-site-hashes.sh` so the block matches the new files.
- Keep `zubi/Install-ZanOS.exe` and `zubi/Uninstall-ZanOS.exe` identical; both
  come from `zubi/src/zanos-zubi.cpp` by running `bash zubi/build-zubi.sh`.
