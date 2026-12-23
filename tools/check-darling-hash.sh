#!/bin/bash
# Check the hash guard: a good file passes, a changed file fails.
set -u
DIR=/root/zanos-build/dl/darling
HASH=27469ef3932da2e91dd7fb34b70e3628a3e54b7af9fb5480051f44af35eca1fd

cd "$DIR" || exit 1

echo "== good file"
printf '%s  %s\n' "$HASH" "$DIR/check.zip" | sha256sum -c - && echo "PASS (accepted)" || echo "FAIL (refused)"

echo "== changed file"
cp -f check.zip tampered.zip
printf 'x' >> tampered.zip
if printf '%s  %s\n' "$HASH" "$DIR/tampered.zip" | sha256sum -c - >/dev/null 2>&1; then
  echo "FAIL (a changed file was accepted)"
else
  echo "PASS (changed file refused)"
fi
rm -f tampered.zip

echo "== packages that would be left out"
rm -rf /tmp/chkx && mkdir -p /tmp/chkx
unzip -q -o check.zip -d /tmp/chkx
for f in /tmp/chkx/*/*.deb; do
  b=$(basename "$f")
  case "$b" in
    darling-perl_*|darling-ruby_*|darling-python2_*|darling-cli-python2-common_*)
      echo "left out: $b";;
    *) echo "unpack:   $b";;
  esac
done
