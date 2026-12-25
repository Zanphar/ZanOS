#!/bin/bash
# Package the complete ZanOS source for the web site.
# Output: site/downloads/ZanOS-1.2-source.tar.gz and its .sha256 file.
# Run from the project folder: ./distro.sh
# It includes the ZanOS project and os-sources/: the source code of the
# software in the image (Debian source packages and the extra layers).
# It prints every step and every file it copies, leaves out or removes.
set -euo pipefail

step() { echo; echo "== $* =="; }

HERE="$(cd "$(dirname "$0")" && pwd)"
NAME="ZanOS-1.2-source"
OUT_DIR="$HERE/site/downloads"
OUT="$OUT_DIR/$NAME.tar.gz"
SUMFILE="$OUT.sha256"
HTML="$HERE/site/download.html"

echo "ZanOS source packager"
echo "Project folder: $HERE"
echo "Output archive: $OUT"
echo "Output hash:    $SUMFILE"
echo "Download page:  $HTML"

step "1. Check the project files and tools"
echo "Check: $HERE/build.sh"
if [ ! -f "$HERE/build.sh" ]; then
  echo "Run this from the ZanOS project folder (build.sh is missing)." >&2
  exit 1
fi
echo "  found build.sh"
echo "Check: tar is installed"
if ! command -v tar >/dev/null 2>&1; then
  echo "tar is not installed." >&2
  exit 1
fi
echo "  found: $(command -v tar)"
echo "Check: sha256sum is installed"
if ! command -v sha256sum >/dev/null 2>&1; then
  echo "sha256sum is not installed." >&2
  exit 1
fi
echo "  found: $(command -v sha256sum)"

step "2. Make the output folder and a temp folder"
if [ -d "$OUT_DIR" ]; then
  echo "  exists: $OUT_DIR"
else
  echo "  create: $OUT_DIR"
fi
mkdir -p "$OUT_DIR"
TMP="$(mktemp -d "${TMPDIR:-/tmp}/zanos-distro.XXXXXX")"
echo "  temp folder: $TMP"
trap 'echo; echo "Clean up the temp folder: $TMP"; rm -rf "$TMP"' EXIT
ROOT="$TMP/$NAME"
mkdir -p "$ROOT"
echo "  source root in the archive: $NAME/"

step "3. Get the software sources for os-sources/"
echo "List: $HERE/tools/os-sources.tsv"
echo "Folder: $HERE/os-sources"
if [ ! -f "$HERE/tools/os-sources.tsv" ]; then
  echo "tools/os-sources.tsv is missing; the archive would hold no software sources." >&2
  exit 1
fi
if [ ! -f "$HERE/tools/get-os-sources.sh" ]; then
  echo "tools/get-os-sources.sh is missing." >&2
  exit 1
fi
echo "Run: bash tools/get-os-sources.sh \"$HERE/os-sources\""
bash "$HERE/tools/get-os-sources.sh" "$HERE/os-sources"

step "4. Copy the source tree"
echo "Leave out: .freebuff, dist, work, $NAME.tar.gz, $NAME.tar.gz.sha256, $NAME.zip, shot-*.png, *.iso, *.iso.sha256"
shopt -s dotglob nullglob
for item in "$HERE"/*; do
  name="$(basename "$item")"
  case "$name" in
    .freebuff|dist|work|"$NAME.tar.gz"|"$NAME.tar.gz.sha256"|"$NAME.zip"|shot-*.png|*.iso|*.iso.sha256)
      echo "  skip:   $name"
      continue
      ;;
    site)
      echo "  copy:   site/ (without site/downloads, then site/downloads/HOW-TO.txt)"
      mkdir -p "$ROOT/site/downloads"
      for sub in "$item"/*; do
        subname="$(basename "$sub")"
        if [ "$subname" = downloads ]; then
          echo "  skip:   site/downloads/"
          continue
        fi
        echo "  copy:   site/$subname"
        cp -a "$sub" "$ROOT/site/"
      done
      if [ -f "$item/downloads/HOW-TO.txt" ]; then
        echo "  copy:   site/downloads/HOW-TO.txt"
        cp -a "$item/downloads/HOW-TO.txt" "$ROOT/site/downloads/"
      else
        echo "  note:   site/downloads/HOW-TO.txt is missing"
      fi
      ;;
    *)
      if [ -d "$item" ]; then
        echo "  copy:   $name/"
      else
        echo "  copy:   $name"
      fi
      cp -a "$item" "$ROOT/"
      ;;
  esac
done

step "5. Remove files that are not part of the source"
echo "Remove tools/*.png (test screenshots):"
for f in "$ROOT/tools/"*.png; do
  [ -e "$f" ] || continue
  echo "  remove: ${f#"$ROOT"/}"
done
rm -f "$ROOT/tools/"*.png
echo "Remove shot-*.png (temporary screenshots):"
for f in "$ROOT/shot-"*.png; do
  [ -e "$f" ] || continue
  echo "  remove: ${f#"$ROOT"/}"
done
rm -f "$ROOT/shot-"*.png
echo "Remove __pycache__ folders:"
while IFS= read -r d; do
  echo "  remove: ${d#"$ROOT"/}/"
done < <(find "$ROOT" -type d -name __pycache__ | sort)
find "$ROOT" -type d -name __pycache__ -prune -exec rm -rf {} + 2>/dev/null || true
echo "Remove *.pyc files:"
while IFS= read -r f; do
  echo "  remove: ${f#"$ROOT"/}"
done < <(find "$ROOT" -type f -name '*.pyc' | sort)
find "$ROOT" -type f -name '*.pyc' -delete 2>/dev/null || true
echo "Remove *.part files (unfinished downloads):"
while IFS= read -r f; do
  echo "  remove: ${f#"$ROOT"/}"
done < <(find "$ROOT" -type f -name '*.part' | sort)
find "$ROOT" -type f -name '*.part' -delete 2>/dev/null || true

step "6. List the source files in the archive"
count=0
while IFS= read -r f; do
  echo "  ${f#"$ROOT"/}"
  count=$((count + 1))
done < <(find "$ROOT" -type f | sort)
echo "  total: $count files"

step "7. Write the archive"
echo "Run: tar -C \"$TMP\" -czf \"$OUT\" \"$NAME\""
tar -C "$TMP" -czf "$OUT" "$NAME"
size="$(wc -c < "$OUT" | tr -d ' ')"
echo "  archive: $OUT"
echo "  size:    $size bytes"

step "8. Write the SHA-256 hash file"
( cd "$OUT_DIR" && sha256sum "$NAME.tar.gz" | awk '{h=$1; f=$2; sub(/^\*/,"",f); print h "  " f}' > "$NAME.tar.gz.sha256" )
SUM="$(awk '{print $1}' "$SUMFILE")"
echo "  SHA-256:   $SUM"
echo "  hash file: $SUMFILE"
echo "  text:      $(cat "$SUMFILE")"

step "9. Update the hash on the download page"
if [ -f "$HTML" ]; then
  echo "  page: $HTML"
  OLD_HASH="$(grep -oE 'id="source-hash">[0-9a-f]{64}' "$HTML" | head -n 1 | cut -d'>' -f2 || true)"
  echo "  old hash on the page: ${OLD_HASH:-not found}"
  sed -i -E \
    "s/(<code id=\"source-hash\">)[0-9a-f]{64}(<\/code>)/\1${SUM}\2/; s/(<button class=\"copy\" type=\"button\" data-copy=\")[0-9a-f]{64}(\" id=\"source-hash-copy\")/\1${SUM}\2/" \
    "$HTML"
  NEW_HASH="$(grep -oE 'id="source-hash">[0-9a-f]{64}' "$HTML" | head -n 1 | cut -d'>' -f2 || true)"
  echo "  new hash on the page: ${NEW_HASH:-not found}"
  if [ "$NEW_HASH" != "$SUM" ]; then
    echo "The hash on the download page does not match the new archive." >&2
    exit 1
  fi
  echo "  page hash updated"
else
  echo "  no download page at $HTML; nothing to update"
fi

step "10. Update CHANGES.md"
if [ -f "$HERE/tools/update-changes.py" ]; then
  PY=""
  if command -v python3 >/dev/null 2>&1; then PY="python3"
  elif command -v python >/dev/null 2>&1; then PY="python"
  fi
  if [ -n "$PY" ]; then
    echo "Run: $PY $HERE/tools/update-changes.py"
    "$PY" "$HERE/tools/update-changes.py"
  else
    echo "Python not found; skipped the automatic CHANGES.md update."
  fi
else
  echo "tools/update-changes.py is missing; skipped the automatic CHANGES.md update."
fi

step "Done"
echo "Source package: $OUT"
echo "SHA-256: $SUM"
echo "Hash file: $SUMFILE"
