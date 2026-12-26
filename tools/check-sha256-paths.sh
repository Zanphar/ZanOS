#!/bin/bash
# Check that every tracked .sha256 file under site/downloads, dist and zubi
# names only its own file, with a relative file name and no build path.
# The build host writes the absolute build path into its .sha256 file, so a
# copy from the build tree can carry /home/... into the site or the repo.
#
#   tools/check-sha256-paths.sh    check, exit 1 on a bad line
#
# It checks the files in git, so it works on a fresh checkout without the
# large archives. Used by the GitHub Action.
set -u
HERE=$(cd "$(dirname "$0")/.." && pwd)
cd "$HERE" || exit 1

fail=0
count=0

if git rev-parse --is-inside-work-tree >/dev/null 2>&1; then
  files=$(git ls-files -- 'site/downloads/*.sha256' 'dist/*.sha256' 'zubi/*.sha256')
else
  files=$(find site/downloads dist zubi -maxdepth 1 -type f -name '*.sha256' 2>/dev/null | sort)
fi

while IFS= read -r f; do
  [ -n "$f" ] || continue
  count=$((count + 1))
  lines=0
  while IFS= read -r line || [ -n "$line" ]; do
    lines=$((lines + 1))
    line=${line%$'\r'}
    if ! printf '%s\n' "$line" | grep -qE '^[0-9a-fA-F]{64} [ *]?[^/\\ :]+$'; then
      echo "BAD      $f line $lines: $line"
      fail=1
    fi
  done < "$f"
  if [ "$lines" -eq 0 ]; then
    echo "BAD      $f: the file is empty"
    fail=1
  fi
done <<< "$files"

if [ "$fail" -ne 0 ]; then
  echo "A .sha256 file names a path or is not in the form '<hash>  <file>'."
  echo "Rewrite it so it names only the file, for example:"
  echo "  <hash>  ZanOS-1.2-amd64-workstation-server.iso"
  exit 1
fi

echo "OK       $count .sha256 files name only their own file"
