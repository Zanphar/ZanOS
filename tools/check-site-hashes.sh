#!/bin/bash
# dist/ is the one source of the ISO and its .sha256 file. The site keeps a
# copy of both in site/downloads/, so the download buttons work from the site
# folder alone. This check fails when:
#   - the site copy of the ISO hash file differs from the one in dist/,
#   - the ISO in site/downloads/ is missing or differs from the one in dist/,
#   - a hash file in site/downloads/ does not match its archive,
#   - a hash on site/download.html or README.md does not match its .sha256 file,
#   - the ISO size or build date on site/download.html, site/index.html or
#     README.md does not match, or is missing, against the artifacts block in
#     CHANGES.md, which
#     tools/update-changes.py writes from the ISO in dist/.
#
#   tools/check-site-hashes.sh          compare, exit 1 on a difference
#   tools/check-site-hashes.sh --fix    copy the ISO and its hash file from
#                                       dist/ first
#   tools/check-site-hashes.sh --ci     check only the files in git, so it works
#                                       on a fresh checkout without dist/ or the
#                                       large archives. Used by the GitHub Action.
set -u
HERE=$(cd "$(dirname "$0")/.." && pwd)
DIST="$HERE/dist"
SITE="$HERE/site/downloads"
ISO="ZanOS-1.2-amd64-workstation-server.iso"
SUMFILE="$ISO.sha256"
ARCHIVES="ZanOS-Zubi.zip ZanOS-1.2-source.tar.gz ZanBar.zip"
MODE="${1:-}"

sha_of() {
  # First 64 hex digits of a .sha256 file, in lower case.
  head -n 1 "$1" 2>/dev/null | tr 'A-F' 'a-f' | grep -oE '[0-9a-f]{64}' | head -n 1
}

first_hash() {
  # First 64 hex digits in the text on standard input, in lower case.
  tr 'A-F' 'a-f' | grep -oE '[0-9a-f]{64}' | head -n 1
}

check_tracked() {
  # Checks that need only the files in git: the tracked archives match their
  # .sha256 files, and the hashes shown on the download page and README.md
  # match those .sha256 files.
  local name expected actual

  for name in $ARCHIVES; do
    if [ ! -f "$SITE/$name.sha256" ]; then
      echo "MISSING  site/downloads/$name.sha256"
      fail=1
      continue
    fi
    if [ ! -f "$SITE/$name" ]; then
      if [ "$name" = "ZanOS-1.2-source.tar.gz" ]; then
        # The source archive is too large for git; its .sha256 file is still
        # checked against the download page below.
        echo "SKIP     $name (not in git)"
      else
        echo "MISSING  site/downloads/$name"
        fail=1
      fi
      continue
    fi
    if ( cd "$SITE" && sha256sum -c "$name.sha256" >/dev/null 2>&1 ); then
      echo "OK       $name"
    else
      echo "FAILED   $name"
      echo "         the archive does not match its .sha256 file"
      fail=1
    fi
  done

  # The ISO hash file has two copies in git: the download copy and the copy
  # inside the Zubi program folder.
  if [ ! -f "$SITE/$SUMFILE" ]; then
    echo "MISSING  site/downloads/$SUMFILE"
    fail=1
  elif [ ! -f "$HERE/zubi/iso.sha256" ]; then
    echo "MISSING  zubi/iso.sha256"
    fail=1
  else
    expected=$(sha_of "$SITE/$SUMFILE")
    actual=$(sha_of "$HERE/zubi/iso.sha256")
    if [ -n "$expected" ] && [ "$expected" = "$actual" ]; then
      echo "OK       zubi/iso.sha256"
    else
      echo "FAILED   zubi/iso.sha256"
      echo "         the copy in zubi/ does not match site/downloads/$SUMFILE"
      fail=1
    fi
  fi

  # The download page shows a hash for each of the four files.
  if [ -f "$HERE/site/download.html" ]; then
    for name in "$ISO" ZanOS-Zubi.zip ZanBar.zip ZanOS-1.2-source.tar.gz; do
      expected=$(sha_of "$SITE/$name.sha256")
      case "$name" in
        "$ISO")
          actual=$(sed -n '1,/id="zubi"/p' "$HERE/site/download.html" | first_hash) ;;
        ZanOS-Zubi.zip)
          actual=$(sed -n '/id="zubi"/,/id="zanbar"/p' "$HERE/site/download.html" | first_hash) ;;
        ZanBar.zip)
          actual=$(sed -n '/id="zanbar"/,/id="source"/p' "$HERE/site/download.html" | first_hash) ;;
        ZanOS-1.2-source.tar.gz)
          actual=$(grep -oE 'id="source-hash">[0-9A-Fa-f]{64}' "$HERE/site/download.html" \
            | tr 'A-F' 'a-f' | grep -oE '[0-9a-f]{64}' | head -n 1) ;;
      esac
      if [ -z "$expected" ]; then
        echo "MISSING  site/downloads/$name.sha256"
        fail=1
      elif [ "$expected" = "$actual" ]; then
        echo "OK       download page hash for $name"
      else
        echo "STALE    download page hash for $name"
        echo "         page:   ${actual:-none}"
        echo "         sha256: $expected"
        fail=1
      fi
    done
  else
    echo "MISSING  site/download.html"
    fail=1
  fi

  # README.md shows the ISO hash in its image table.
  if [ -f "$HERE/README.md" ]; then
    expected=$(sha_of "$SITE/$SUMFILE")
    actual=$(sed -n '/^## The image/,/^### /p' "$HERE/README.md" | first_hash)
    if [ -n "$expected" ] && [ "$expected" = "$actual" ]; then
      echo "OK       README.md ISO hash"
    else
      echo "STALE    README.md ISO hash"
      echo "         README: ${actual:-none}"
      echo "         sha256: ${expected:-none}"
      fail=1
    fi
  fi

  # The ISO size and build date come from the automatic artifacts block in
  # CHANGES.md. tools/update-changes.py writes that block from dist/, so it is
  # the record kept in git for the size, the build date and the hash.
  local iso_line iso_bytes_fmt iso_gib iso_date iso_day iso_row
  iso_line=$(sed -n '/<!-- artifacts:start -->/,/<!-- artifacts:end -->/p' "$HERE/CHANGES.md" 2>/dev/null \
    | grep -m 1 'ZanOS ISO:.*bytes')
  iso_bytes_fmt=$(printf '%s\n' "$iso_line" | grep -oE '[0-9,]+ bytes' | head -n 1 | awk '{print $1}')
  iso_gib=$(printf '%s\n' "$iso_line" | grep -oE '[0-9]+\.[0-9]+ GiB' | head -n 1 | awk '{print $1}')
  iso_date=$(printf '%s\n' "$iso_line" | grep -oE 'built [0-9]{1,2} [A-Za-z]+ [0-9]{4}' | head -n 1 | sed 's/^built //')
  iso_day=$(printf '%s\n' "$iso_date" | awk '{print $1" "$2}')
  if [ -z "$iso_bytes_fmt" ] || [ -z "$iso_gib" ] || [ -z "$iso_date" ]; then
    echo "MISSING  ISO size and build date in the CHANGES.md artifacts block"
    fail=1
  else
    # site/download.html: the ISO card shows the size in GiB and bytes, and
    # the USB stick card shows the size in GiB.
    if [ -f "$HERE/site/download.html" ]; then
      if grep -qF "$iso_gib GiB &middot; $iso_bytes_fmt bytes" "$HERE/site/download.html" \
         && grep -qF "The image is $iso_gib GiB" "$HERE/site/download.html"; then
        echo "OK       download page ISO size"
      else
        echo "STALE    download page ISO size"
        echo "         expected: $iso_gib GiB ($iso_bytes_fmt bytes)"
        fail=1
      fi
    fi

    # site/index.html: the hero note, the stats box and the edition card.
    if [ -f "$HERE/site/index.html" ]; then
      if grep -qF "About $iso_gib GiB" "$HERE/site/index.html" \
         && grep -qF "<b>$iso_gib GiB</b><span>download size</span>" "$HERE/site/index.html" \
         && grep -qF "class=\"size\">$iso_gib GiB<" "$HERE/site/index.html"; then
        echo "OK       index page ISO size"
      else
        echo "STALE    index page ISO size"
        echo "         expected: $iso_gib GiB"
        fail=1
      fi
    fi

    # README.md: the Built and Size cells of the ISO row in the image table.
    if [ -f "$HERE/README.md" ]; then
      iso_row=$(grep -m 1 '^| `'"$ISO"'`' "$HERE/README.md")
      if printf '%s\n' "$iso_row" | grep -qF "| $iso_day |" \
         && printf '%s\n' "$iso_row" | grep -qF "$iso_bytes_fmt bytes ($iso_gib GiB)"; then
        echo "OK       README.md ISO size and build date"
      else
        echo "STALE    README.md ISO size or build date"
        echo "         expected: $iso_bytes_fmt bytes ($iso_gib GiB), built $iso_day"
        fail=1
      fi
    fi

    # site/download.html and site/index.html must show the ISO build date.
    # The HTML tags are removed first, so "<span>Built</span><b>25 Dec
    # 2026</b>" reads as "Built 25 Dec 2026".
    local page shown
    for page in site/download.html site/index.html; do
      if [ ! -f "$HERE/$page" ]; then
        echo "MISSING  $page"
        fail=1
        continue
      fi
      shown=$(sed -e 's/<[^>]*>/ /g' "$HERE/$page" \
        | grep -oE 'Built[[:space:]]+[0-9]{1,2}[[:space:]]+[A-Za-z]+([[:space:]]+[0-9]{4})?' \
        | head -n 1 \
        | sed -E 's/^Built[[:space:]]+//; s/[[:space:]]+/ /g')
      if [ -z "$shown" ]; then
        echo "STALE    $page shows no build date"
        echo "         expected: Built $iso_date"
        fail=1
      elif [ "$shown" = "$iso_date" ] || [ "$shown" = "$iso_day" ]; then
        echo "OK       $page build date"
      else
        echo "STALE    $page build date"
        echo "         page:     $shown"
        echo "         built:    $iso_date"
        fail=1
      fi
    done
  fi

  # The source archive size comes from the same automatic block in CHANGES.md.
  local src_line src_bytes_fmt src_gib
  src_line=$(sed -n '/<!-- artifacts:start -->/,/<!-- artifacts:end -->/p' "$HERE/CHANGES.md" 2>/dev/null \
    | grep -m 1 'Source archive:.*bytes')
  src_bytes_fmt=$(printf '%s\n' "$src_line" | grep -oE '[0-9,]+ bytes' | head -n 1 | awk '{print $1}')
  src_gib=$(printf '%s\n' "$src_line" | grep -oE '[0-9]+\.[0-9]+ GiB' | head -n 1 | awk '{print $1}')
  if [ -z "$src_bytes_fmt" ] || [ -z "$src_gib" ]; then
    echo "MISSING  source archive size in the CHANGES.md artifacts block"
    fail=1
  else
    # site/download.html: the source card shows the size in GiB and bytes, and
    # the description shows both numbers.
    if [ -f "$HERE/site/download.html" ]; then
      if grep -qF "$src_gib GiB &middot; $src_bytes_fmt bytes" "$HERE/site/download.html" \
         && grep -qF "The archive is $src_gib GiB ($src_bytes_fmt bytes)" "$HERE/site/download.html"; then
        echo "OK       download page source archive size"
      else
        echo "STALE    download page source archive size"
        echo "         expected: $src_gib GiB ($src_bytes_fmt bytes)"
        fail=1
      fi
    fi

    # README.md: the source archive section shows the size in GiB and bytes.
    if [ -f "$HERE/README.md" ]; then
      if grep -qF "The archive is $src_gib GiB ($src_bytes_fmt bytes)" "$HERE/README.md"; then
        echo "OK       README.md source archive size"
      else
        echo "STALE    README.md source archive size"
        echo "         expected: $src_gib GiB ($src_bytes_fmt bytes)"
        fail=1
      fi
    fi
  fi
}

if [ "$MODE" = "--fix" ]; then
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

if [ "$MODE" = "--ci" ]; then
  # A fresh git checkout has no dist/ and no large archives. Check the files
  # that are in git only, and do not change CHANGES.md.
  check_tracked
  if [ "$fail" -ne 0 ]; then
    echo
    echo "A download file, hash, size or build date in git is out of step."
    echo "Fix the hash files, site/download.html, site/index.html and README.md"
    echo "so they match the current artifacts."
    exit 1
  fi
  echo "The tracked download hashes, sizes and build dates match the artifacts."
  exit 0
fi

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

check_tracked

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
