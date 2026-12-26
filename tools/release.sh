#!/bin/bash
# Rebuild the release artifacts in order:
#   1. site/downloads/ZanOS-Zubi.zip    (tools/make-zubi-zip.py)
#   2. site/downloads/ZanOS-1.2-source.tar.gz (distro.sh)
#   3. the automatic block in CHANGES.md (tools/update-changes.py)
#   4. the site hash check (tools/check-site-hashes.sh)
# Run from anywhere: bash tools/release.sh
# It stops at the first step that fails.
# The ISO itself is not built here: build it with ./build.sh pack, copy it
# into dist/ and site/downloads/, then run this script.
set -euo pipefail

HERE="$(cd "$(dirname "$0")/.." && pwd)"
cd "$HERE"

PY=""
if command -v python3 >/dev/null 2>&1; then PY="python3"
elif command -v python >/dev/null 2>&1; then PY="python"
fi
if [ -z "$PY" ]; then
  echo "Python is not installed (python3 or python)." >&2
  exit 1
fi

step() { echo; echo "== $* =="; }

step "1/4 Rebuild the Zubi ZIP"
"$PY" tools/make-zubi-zip.py

step "2/4 Rebuild the source archive"
bash "$HERE/distro.sh"

step "3/4 Update the automatic block in CHANGES.md"
"$PY" tools/update-changes.py

step "4/4 Check the site hashes"
bash "$HERE/tools/check-site-hashes.sh"

step "Done"
echo "Release artifacts and the site are in step."
