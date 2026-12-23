#!/usr/bin/env bash
# Runs the launcher's and creator's logic on Linux against a small Win32 stand-in.
# Never touches Windows. HOSTCXX picks the compiler, e.g. HOSTCXX="zig c++".
set -euo pipefail
cd "$(dirname "$0")/../.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

# shellcheck disable=SC2086
${HOSTCXX:-c++} -std=c++17 -O1 -g -Wno-format -Dmain=vdlaunch_main -Itest/unit/inc -Isrc -c src/main.cpp -o "$tmp/main.o"
# shellcheck disable=SC2086
${HOSTCXX:-c++} -std=c++17 -O1 -g -Wno-format -Itest/unit/inc -Isrc -o "$tmp/unit" "$tmp/main.o" \
  src/{config,ini,util,switches,launch,creator}.cpp test/unit/*.cpp

failed=0
for name in $("$tmp/unit"); do
  mkdir -p "$tmp/$name/app"
  if REPO=$PWD timeout 20 "$tmp/unit" "$tmp/$name" "$name" </dev/null >"$tmp/out" 2>"$tmp/err"; then
    echo "  PASS  $name"
  else
    echo "  FAIL  $name"; head -c 2000 "$tmp/err"; failed=1
  fi
done
exit $failed
