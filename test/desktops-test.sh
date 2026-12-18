#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "$0")/desktops.sh"

diag() {
  echo "desktop count : $total"
  echo "current       : $active"
  local i
  for ((i=1; i<=total; i++)); do
    printf '  desktop %d : {00000000-0000-0000-0000-%012d}\n' "$i" "$((i+offset))"
  done
}
diag_current() { echo "$active"; }
trim_desktops() { trimmed=$1; total=$1; active=1; }
switch_back() { active=$1; }

offset=0
total=4
active=3
trimmed=0
snapshot_desktops
restore_desktops 0
[[ $trimmed == 0 ]]
total=7
restore_desktops 3
[[ $trimmed == 4 && $total == 4 && $active == 3 ]]
trimmed=0
total=5
if restore_desktops 0; then exit 1; fi
offset=1
if restore_desktops 1; then exit 1; fi
[[ $trimmed == 0 ]]
offset=0
total=1
active=1
snapshot_desktops
total=2
restore_desktops 1
[[ $trimmed == 1 && $total == 1 ]]
active=-1
if snapshot_desktops; then exit 1; fi
total=3
active=2
snapshot_desktops
total=6
switch_back() { return 0; }
if restore_desktops 3; then exit 1; fi
total=4
diag() { echo 'desktop count : 4'; echo 'current       : 2'; }
if snapshot_desktops; then exit 1; fi
diag() { echo 'virtual desktops: UNAVAILABLE'; return 1; }
if snapshot_desktops; then exit 1; else [[ $? == 2 ]]; fi
echo "Desktop cleanup checks passed"
