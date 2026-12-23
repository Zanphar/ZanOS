#!/bin/bash
# Download the source code of the software in the ZanOS image.
# The list is tools/os-sources.tsv: SHA-256, size, path in os-sources, URL.
# Run from anywhere: bash tools/get-os-sources.sh [os-sources folder]
# It prints every file. A file already there with the right SHA-256 is kept.
# The first run downloads many GB from the Debian mirrors and GitHub.
set -u
HERE="$(cd "$(dirname "$0")/.." && pwd)"
LIST="$HERE/tools/os-sources.tsv"
DEST="${1:-$HERE/os-sources}"

if [ ! -f "$LIST" ]; then
  echo "Missing $LIST" >&2
  exit 1
fi
if ! command -v curl >/dev/null 2>&1; then
  echo "curl is not installed." >&2
  exit 1
fi
if ! command -v sha256sum >/dev/null 2>&1; then
  echo "sha256sum is not installed." >&2
  exit 1
fi

TMPD="$(mktemp -d "${TMPDIR:-/tmp}/zanos-os-sources.XXXXXX")"
trap 'rm -rf "$TMPD"' EXIT

# First check the files that are already there, with one sha256sum run over
# all of them, so the check is fast.
declare -A good=()
: > "$TMPD/check.list"
while IFS=$'\t' read -r sha size rel url; do
  [ -n "$sha" ] || continue
  dst="$DEST/$rel"
  if [ -f "$dst" ]; then
    printf '%s  %s\n' "$sha" "$rel" >> "$TMPD/check.list"
  fi
done < "$LIST"
if [ -s "$TMPD/check.list" ]; then
  ( cd "$DEST" && sha256sum -c "$TMPD/check.list" > "$TMPD/check.out" 2>/dev/null ) || true
  while IFS= read -r line; do
    case "$line" in
      *": OK") good["${line%: OK}"]=1 ;;
    esac
  done < "$TMPD/check.out"
fi

total=0; have=0; fetch=0; fail=0
while IFS=$'\t' read -r sha size rel url; do
  [ -n "$sha" ] || continue
  total=$((total + 1))
  dst="$DEST/$rel"
  if [ -n "${good[$rel]:-}" ]; then
    echo "  have:   $rel ($size bytes)"
    have=$((have + 1))
    continue
  fi
  echo "  get:    $rel ($size bytes)"
  echo "          $url"
  mkdir -p "$(dirname "$dst")"
  rm -f "$dst.part"
  if curl -fsSL --retry 3 --connect-timeout 20 -C - -o "$dst.part" "$url" &&
     [ "$(wc -c < "$dst.part" | tr -d ' ')" = "$size" ] &&
     [ "$(sha256sum "$dst.part" | awk '{print $1}')" = "$sha" ]; then
    mv -f "$dst.part" "$dst"
    echo "  saved:  $dst"
    fetch=$((fetch + 1))
  else
    rm -f "$dst.part"
    echo "  FAILED: $rel" >&2
    fail=$((fail + 1))
  fi
done < "$LIST"

echo "OS sources: $total files, $have present, $fetch downloaded, $fail failed."
[ "$fail" -eq 0 ] || exit 1
