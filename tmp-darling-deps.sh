#!/bin/bash
# Which Darling package carries JavaScriptCore and Tcl, and how big are they?
set -u
cd /root/zanos-build/dl/darling/debs_20260609 || exit 1
for f in *.deb; do
  n=0
  if dpkg-deb -c "$f" 2>/dev/null | grep -q 'JavaScriptCore.framework'; then n=$((n+1)); fi
  if dpkg-deb -c "$f" 2>/dev/null | grep -q 'Tcl.framework'; then n=$((n+2)); fi
  [ "$n" -ne 0 ] && echo "$f  code=$n"
done
echo "=== metadata"
for f in *.deb; do
  printf '%-42s ' "$f"
  dpkg-deb -f "$f" Package Version Installed-Size 2>/dev/null | tr '\n' ' '
  echo
done
