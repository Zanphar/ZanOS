#!/bin/bash
# dist/ is the one source of the ISO and its .sha256 file. The site keeps a
# copy of both in site/downloads/, so the download buttons work from the site
# folder alone. This check fails when:
#   - the site copy of the ISO hash file differs from the one in dist/,
#   - the ISO in site/downloads/ is missing or differs from the one in dist/,
#   - a hash file in site/downloads/ does not match its archive.
#
#   tools/check-site-hashes.sh          compare, exit 1 on a difference
#   tools/check-site-hashes.sh --fix    copy the ISO and its hash file from
#                                       dist/ first
set -u
HERE=$(cd "$(dirname "$0")/.." && pwd)
DIST="$HERE/dist"
SITE="$HERE/site/downloads"
ISO="ZanOS-1.2-amd64-workstation-server.iso"
SUMFILE="$ISO.sha256"
ARCHIVES="ZanOS-Zubi.zip ZanOS-1.2-source.tar.gz ZanBar.zip"

if [ "${1:-}" = "--fix" ]; then
  mkdir -p "$SITE"
  cp -f "$DIST/$SUMFILE" "$SITE/$SUMFILE" || exit 1
  if [ -f "$DIST/$ISO" ]; then
    if [ ! -f "$SITE/$ISO" ] || ! cmp -s "$DIST/$ISO" "$SITE/$ISO"; then
      cp -f "$DIST/$ISO" "$SITE/$ISO" || exit 1
    fi
  fi
  echo "Copied the image and its hash file from dist into the site."
fi

fail=0
if [ ! -f "$DIST/$SUMFILE" ]; then
  echo "MISSING  dist/$SUMFILE"
  fail=1
elif [ ! -f "$SITE/$SUMFILE" ]; then
  echo "MISSING  site/downloads/$SUMFILE"
  fail=1
elif cmp -s "$DIST/$SUMFILE" "$SITE/$SUMFILE"; then
  echo "SAME     $SUMFILE"
else
  h1=$(head -n 1 "$DIST/$SUMFILE" | awk '{print $1}')
  h2=$(head -n 1 "$SITE/$SUMFILE" | awk '{print $1}')
  echo "DIFFER   $SUMFILE"
  if [ "$h1" = "$h2" ]; then
    echo "         the hash is the same, but the text of the file differs"
  else
    echo "         dist:           $h1"
    echo "         site/downloads: $h2"
  fi
  fail=1
fi

if [ ! -f "$DIST/$ISO" ]; then
  echo "MISSING  dist/$ISO"
  fail=1
elif [ ! -f "$SITE/$ISO" ]; then
  echo "MISSING  site/downloads/$ISO"
  fail=1
elif cmp -s "$DIST/$ISO" "$SITE/$ISO"; then
  echo "SAME     $ISO"
else
  echo "DIFFER   $ISO"
  echo "         the image in site/downloads is not the same as dist/$ISO"
  fail=1
fi

for a in $ARCHIVES; do
  if [ ! -f "$SITE/$a" ]; then
    echo "MISSING  site/downloads/$a"
    fail=1
  elif [ ! -f "$SITE/$a.sha256" ]; then
    echo "MISSING  site/downloads/$a.sha256"
    fail=1
  elif ( cd "$SITE" && sha256sum -c "$a.sha256" >/dev/null 2>&1 ); then
    echo "OK       $a"
  else
    echo "FAILED   $a"
    echo "         the archive does not match its .sha256 file"
    fail=1
  fi
done

if [ "$fail" -ne 0 ]; then
  echo
  echo "A file in the site is out of step. For the image and its hash file run:"
  echo "  tools/check-site-hashes.sh --fix"
  echo "For a stale source archive, run distro.sh."
  exit 1
fi

# Keep the artifact facts in CHANGES.md in step with the checked files.
if [ -f "$HERE/tools/update-changes.py" ]; then
  PY=""
  if command -v python3 >/dev/null 2>&1; then PY="python3"
  elif command -v python >/dev/null 2>&1; then PY="python"
  fi
  if [ -n "$PY" ]; then
    "$PY" "$HERE/tools/update-changes.py"
  else
    echo "Python not found; skipped the automatic CHANGES.md update."
  fi
fi

echo "The site copies match dist."
