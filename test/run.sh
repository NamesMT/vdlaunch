#!/usr/bin/env bash
# vdlaunch test harness.
#
# Runs the Windows binaries from WSL through cmd.exe interop, covering argument
# passthrough, config resolution, and real virtual-desktop placement.
#
# Scenarios that launch a target use a small .bat wrapper so the environment is
# set without the trailing-space trap and so cmd waits for the launcher to end.
set -uo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
MOCKS="$ROOT/.mocks"
WORK_WIN="$(powershell.exe -NoProfile -Command "[Environment]::GetFolderPath('LocalApplicationData')" | tr -d '\r')\\Temp\\vdlaunch-test"
WORK_DIR="$(wslpath -u "$WORK_WIN")"

PASS=0
FAIL=0
SKIP=0
FAILED_NAMES=()

red()   { printf '\033[31m%s\033[0m\n' "$*"; }
green() { printf '\033[32m%s\033[0m\n' "$*"; }
yellow(){ printf '\033[33m%s\033[0m\n' "$*"; }

ok()   { green "  PASS  $1"; PASS=$((PASS+1)); }
bad()  { red   "  FAIL  $1"; [ -n "${2:-}" ] && printf '        %s\n' "$2"; FAIL=$((FAIL+1)); FAILED_NAMES+=("$1"); }
skip() { yellow "  SKIP  $1  ($2)"; SKIP=$((SKIP+1)); }

check() {
  if [ "$2" = "$3" ]; then ok "$1"; else bad "$1" "expected [$3] got [$2]"; fi
}
contains() {
  if printf '%s' "$2" | grep -qF -- "$3"; then ok "$1"; else bad "$1" "missing [$3] in: $(printf '%s' "$2" | head -c 300)"; fi
}

fresh() {
  rm -rf "$WORK_DIR/$1"
  mkdir -p "$WORK_DIR/$1"
}

# write_runner <dir> <exe> <test-out> [args...]
write_runner() {
  local dir="$1" exe="$2" out="$3"; shift 3
  {
    printf '@echo off\r\n'
    printf 'set "VDLAUNCH_TEST_OUT=%s"\r\n' "$out"
    if [ -n "${TESTGUI:-}" ]; then printf 'set "VDLAUNCH_TEST_GUI=1"\r\n'; fi
    if [ -n "${TESTTAG:-}" ]; then printf 'set "VDLAUNCH_TEST_TAG=%s"\r\n' "$TESTTAG"; fi
    if [ -n "${TESTVAR:-}" ]; then printf 'set "VDLAUNCH_TEST_VAR=%s"\r\n' "$TESTVAR"; fi
    if [ -n "${TESTUNSET:-}" ]; then printf 'set "VDLAUNCH_TEST_UNSET=%s"\r\n' "$TESTUNSET"; fi
    printf '%s' "$exe"
    for a in "$@"; do printf ' %s' "$a"; done
    printf '\r\n'
    printf 'echo %%ERRORLEVEL%% > exitcode.txt\r\n'
  } > "$dir/run.bat"
}

# run_scenario <dir> -> echoes the launcher exit code
run_scenario() {
  local dir="$1"
  local sub="${dir#$WORK_DIR/}"
  rm -f "$dir/exitcode.txt"
  ( cd "$dir" && cmd.exe /c "cd /d $WORK_WIN\\$sub && run.bat" ) >/dev/null 2>&1
  tr -d '\r' < "$dir/exitcode.txt" 2>/dev/null || echo "?"
}

# Placement is verified from the launcher's own log. onCurrentDesktop is a
# relative value: if the active desktop changes mid-run (a click elsewhere, an app
# stealing focus) it flips even though vdlaunch behaved correctly. The log line
# "-> desktop N : moved" is absolute evidence.
placed() { grep -qE -- "-> desktop [0-9]+ : moved" "$1/vdlaunch.log" 2>/dev/null; }

run_until_placed() {
  local dir="$1"
  for attempt in 1 2 3; do
    run_scenario "$dir" >/dev/null
    if placed "$dir"; then return 0; fi
    sleep 1
  done
  return 1
}

winpath() { local p="$1"; printf '%s' "$WORK_WIN\\${p//\//\\}"; }

# run_creator <dir> <args...> -> creator exit code (console build, so synchronous)
run_creator() {
  local dir="$1"; shift
  local sub="${dir#$WORK_DIR/}"
  ( cd "$dir" && cmd.exe /c "cd /d $WORK_WIN\\$sub && vdlaunchCreator.exe $*" ) >/dev/null 2>&1
  echo $?
}

diag() { ( cd "$WORK_DIR" && cmd.exe /c "cd /d $WORK_WIN && vdlaunch64c.exe --diag" 2>&1 | tr -d '\r' ); }
diag_count()   { diag | sed -n 's/^desktop count : //p' | tr -d ' '; }
diag_current() { diag | sed -n 's/^current       : //p' | tr -d ' '; }

source "$ROOT/test/desktops.sh"

trim_desktops() {
  ( cd "$WORK_DIR" && cmd.exe /c "cd /d $WORK_WIN && vdlaunch64c.exe --cleanup-desktops $1" ) >/dev/null 2>&1 || return 1
  sleep 1
}

switch_back() {
  cat > "$WORK_DIR/restore.ini" <<EOF || return 1
[launch]
target = bin64\mock.exe
desktop = $1
create = false
switch = true
quiet = true
EOF
  ( cd "$WORK_DIR" && cmd.exe /c "cd /d $WORK_WIN && vdlaunch64c.exe --ini restore.ini" ) >/dev/null 2>&1 || return 1
  sleep 1
}

verify_restoration() {
  if restore_desktops "$2"; then
    ok "$1"
  else
    bad "$1" "desktop layout changed unexpectedly; inspect the Windows session"
    exit 1
  fi
}

# ---------------------------------------------------------------- setup
command -v cmd.exe >/dev/null || { red "Windows cmd.exe interop is required"; exit 1; }
mkdir -p "$WORK_DIR" "$MOCKS" || exit 1

if [ ! -x "$ROOT/dist-test/vdlaunch64c.exe" ]; then
  echo "building test binaries..." >&2
  (cd "$ROOT" && make console) || { red "build failed"; exit 1; }
fi
if [[ ! -f $MOCKS/mock64.exe || ! -f $MOCKS/mock32.exe ]]; then
  ( cd "$ROOT/test" && \
    x86_64-w64-mingw32-gcc -std=c11 -O2 -o "$MOCKS/mock64.exe" mock.c -lole32 -loleaut32 -luuid && \
    i686-w64-mingw32-gcc   -std=c11 -O2 -o "$MOCKS/mock32.exe" mock.c -lole32 -loleaut32 -luuid ) \
    || { red "mock build failed"; exit 1; }
fi

cp "$ROOT/dist-test/vdlaunch64c.exe" "$WORK_DIR/"
cp "$ROOT/dist-test/vdlaunch32c.exe" "$WORK_DIR/"
cp "$ROOT/dist/vdlaunchCreator.exe" "$WORK_DIR/"
mkdir -p "$WORK_DIR/bin64" "$WORK_DIR/bin32"
cp "$MOCKS/mock64.exe" "$WORK_DIR/bin64/mock.exe"
cp "$MOCKS/mock32.exe" "$WORK_DIR/bin32/mock.exe"

have_snapshot=false
if snapshot_desktops; then
  have_snapshot=true
elif [[ $? != 2 ]]; then
  red "Cannot verify the initial desktop layout"
  exit 1
fi

echo "vdlaunch test harness ($WORK_DIR)"
echo

# ---------------------------------------------------------------- 1
echo "[1] zero-config: launcher renamed over an existing app"
fresh s1
cp "$ROOT/dist-test/vdlaunch64c.exe" "$WORK_DIR/s1/prog.exe"
cp "$WORK_DIR/bin64/mock.exe"        "$WORK_DIR/s1/_prog.exe"
TESTTAG=s1 write_runner "$WORK_DIR/s1" prog.exe "$(winpath 's1/o.txt')" alpha beta
run_scenario "$WORK_DIR/s1" >/dev/null
OUT=$(tr -d '\r' < "$WORK_DIR/s1/o.txt" 2>/dev/null)
contains "1.1 _name.exe convention resolved" "$OUT" "=== s1 ==="
contains "1.2 first arg passed through"       "$OUT" "arg1=[alpha]"
contains "1.3 second arg passed through"      "$OUT" "arg2=[beta]"
contains "1.4 no ini required"                "$OUT" "argc=3"
contains "1.5 argv[0] is the real target"     "$OUT" "_prog.exe"

if $have_snapshot; then verify_restoration "1.6 zero-config desktop cleanup" 1; fi

# ---------------------------------------------------------------- 2
echo
echo "[2] passthrough of awkward arguments"
fresh s2
cp "$ROOT/dist-test/vdlaunch64c.exe" "$WORK_DIR/s2/launcher.exe"
cp "$WORK_DIR/bin64/mock.exe"        "$WORK_DIR/s2/target.exe"
cat > "$WORK_DIR/s2/vdlaunch.ini" <<'EOF'
[launch]
target = target.exe
desktop_off = 1
EOF
TESTTAG=s2 write_runner "$WORK_DIR/s2" launcher.exe "$(winpath 's2/o.txt')" \
  '"a b"' '"c=d"' "--flag=value" /slash '"quote\"inside"' '日本語' '"--name=trailing space"'
run_scenario "$WORK_DIR/s2" >/dev/null
OUT=$(tr -d '\r' < "$WORK_DIR/s2/o.txt" 2>/dev/null)
contains "2.1 spaces preserved"     "$OUT" 'arg1=[a b]'
contains "2.2 equals preserved"     "$OUT" 'arg2=[c=d]'
contains "2.3 flag preserved"       "$OUT" 'arg3=[--flag=value]'
contains "2.4 slash preserved"      "$OUT" 'arg4=[/slash]'
contains "2.5 embedded quote kept"  "$OUT" 'quote\"inside'
# The console code page may garble it before the launcher sees it, so compare with a direct launch.
sed 's/^launcher\.exe/target.exe/; s/o\.txt/direct.txt/' "$WORK_DIR/s2/run.bat" > "$WORK_DIR/s2/direct.bat"
( cd "$WORK_DIR/s2" && cmd.exe /c "cd /d $WORK_WIN\\s2 && direct.bat" ) >/dev/null 2>&1
check    "2.6 non-ASCII same as a direct launch" "$(grep -a '^arg6=' "$WORK_DIR/s2/o.txt")" "$(grep -a '^arg6=' "$WORK_DIR/s2/direct.txt")"
contains "2.7 inner spaces kept"    "$OUT" 'arg7=[--name=trailing space]'

# ---------------------------------------------------------------- 3
echo
echo "[3] app rules, env overrides and cwd"
fresh s3
cp "$ROOT/dist-test/vdlaunch64c.exe" "$WORK_DIR/s3/launcher.exe"
cp "$WORK_DIR/bin64/mock.exe"        "$WORK_DIR/s3/target.exe"
cat > "$WORK_DIR/s3/vdlaunch.ini" <<'EOF'
[launch]
target = target.exe
desktop_off = 1
env.VDLAUNCH_TEST_VAR = from-ini
env.un.VDLAUNCH_TEST_UNSET = 1
cwd = %EXE_DIR%

[apps.another*]
env.VDLAUNCH_TEST_VAR = from-rule
EOF
TESTTAG=s3a TESTVAR=caller-var TESTUNSET=should-be-removed write_runner "$WORK_DIR/s3" launcher.exe "$(winpath 's3/o.txt')" neutral
run_scenario "$WORK_DIR/s3" >/dev/null
OUT=$(tr -d '\r' < "$WORK_DIR/s3/o.txt" 2>/dev/null)
contains "3.1 ini env overrides caller"   "$OUT" "env.TESTVAR=from-ini"
contains "3.2 env.un removed a variable"  "$OUT" "env.UNSETME=<unset>"
contains "3.3 cwd from %EXE_DIR%"         "$OUT" "cwd=$(winpath s3)"

TESTTAG=s3b TESTVAR=caller-var write_runner "$WORK_DIR/s3" launcher.exe "$(winpath 's3/o2.txt')" another
run_scenario "$WORK_DIR/s3" >/dev/null
OUT=$(tr -d '\r' < "$WORK_DIR/s3/o2.txt" 2>/dev/null)
contains "3.4 later app rule wins"        "$OUT" "env.TESTVAR=from-rule"

# ---------------------------------------------------------------- 4
echo
echo "[4] cwd modes"
fresh s4
cp "$ROOT/dist-test/vdlaunch64c.exe" "$WORK_DIR/s4/launcher.exe"
mkdir -p "$WORK_DIR/s4/sub"
cp "$WORK_DIR/bin64/mock.exe" "$WORK_DIR/s4/sub/target.exe"
cat > "$WORK_DIR/s4/vdlaunch.ini" <<'EOF'
[launch]
target = sub\target.exe
desktop_off = 1
cwd = target
EOF
TESTTAG=s4 write_runner "$WORK_DIR/s4" launcher.exe "$(winpath 's4/o.txt')" x
run_scenario "$WORK_DIR/s4" >/dev/null
OUT=$(tr -d '\r' < "$WORK_DIR/s4/o.txt" 2>/dev/null)
contains "4.1 cwd=target uses the app folder" "$OUT" "cwd=$(winpath s4)\\sub"

cat > "$WORK_DIR/s4/vdlaunch.ini" <<'EOF'
[launch]
target = sub\target.exe
desktop_off = 1
cwd = inherit
EOF
TESTTAG=s4b write_runner "$WORK_DIR/s4" launcher.exe "$(winpath 's4/o2.txt')" x
run_scenario "$WORK_DIR/s4" >/dev/null
OUT=$(tr -d '\r' < "$WORK_DIR/s4/o2.txt" 2>/dev/null)
contains "4.2 cwd=inherit keeps caller folder" "$OUT" "cwd=$(winpath s4)"

# ---------------------------------------------------------------- 5
echo
echo "[5] args modes"
fresh s5
cp "$ROOT/dist-test/vdlaunch64c.exe" "$WORK_DIR/s5/launcher.exe"
cp "$WORK_DIR/bin64/mock.exe"        "$WORK_DIR/s5/target.exe"
cat > "$WORK_DIR/s5/vdlaunch.ini" <<'EOF'
[launch]
target = target.exe
desktop_off = 1
args = none
EOF
TESTTAG=s5 write_runner "$WORK_DIR/s5" launcher.exe "$(winpath 's5/o.txt')" passed-through
run_scenario "$WORK_DIR/s5" >/dev/null
OUT=$(tr -d '\r' < "$WORK_DIR/s5/o.txt" 2>/dev/null)
contains "5.1 args=none drops target args" "$OUT" "argc=1"

cat > "$WORK_DIR/s5/vdlaunch.ini" <<'EOF'
[launch]
target = target.exe
desktop_off = 1
args = --forced
EOF
TESTTAG=s5b write_runner "$WORK_DIR/s5" launcher.exe "$(winpath 's5/o2.txt')" ignored
run_scenario "$WORK_DIR/s5" >/dev/null
OUT=$(tr -d '\r' < "$WORK_DIR/s5/o2.txt" 2>/dev/null)
contains "5.2 args=<literal> replaces them" "$OUT" "arg1=[--forced]"

# ---------------------------------------------------------------- 6
echo
echo "[6] cross-bitness: one launcher, either target architecture"
fresh s6
cp "$ROOT/dist-test/vdlaunch64c.exe" "$WORK_DIR/s6/launcher.exe"
cp "$WORK_DIR/bin32/mock.exe"        "$WORK_DIR/s6/target32.exe"
cp "$WORK_DIR/bin64/mock.exe"        "$WORK_DIR/s6/target64.exe"
cat > "$WORK_DIR/s6/vdlaunch.ini" <<'EOF'
[launch]
target = target32.exe
desktop_off = 1
EOF
TESTTAG=s6a write_runner "$WORK_DIR/s6" launcher.exe "$(winpath 's6/o32.txt')" from-32bit
run_scenario "$WORK_DIR/s6" >/dev/null
OUT=$(tr -d '\r' < "$WORK_DIR/s6/o32.txt" 2>/dev/null)
contains "6.1 x64 launcher runs a 32-bit target" "$OUT" "=== s6a ==="
contains "6.2 args reach the 32-bit target"      "$OUT" "arg1=[from-32bit]"

cat > "$WORK_DIR/s6/vdlaunch.ini" <<'EOF'
[launch]
target = target64.exe
desktop_off = 1
EOF
TESTTAG=s6b write_runner "$WORK_DIR/s6" launcher.exe "$(winpath 's6/o64.txt')" from-64bit
run_scenario "$WORK_DIR/s6" >/dev/null
OUT=$(tr -d '\r' < "$WORK_DIR/s6/o64.txt" 2>/dev/null)
contains "6.3 x64 launcher runs a 64-bit target" "$OUT" "=== s6b ==="

# ---------------------------------------------------------------- 7
echo
echo "[7] error handling"
fresh s7
cp "$ROOT/dist-test/vdlaunch64c.exe" "$WORK_DIR/s7/launcher.exe"
cat > "$WORK_DIR/s7/vdlaunch.ini" <<'EOF'
[launch]
target = does-not-exist.exe
quiet = true
EOF
TESTTAG=s7 write_runner "$WORK_DIR/s7" launcher.exe "$(winpath 's7/o.txt')"
RC=$(run_scenario "$WORK_DIR/s7")
check    "7.1 missing target exits non-zero" "$([ "${RC:-0}" -ne 0 ] && echo yes || echo no)" "yes"
contains "7.2 missing target is logged" "$(tr -d '\r' < "$WORK_DIR/s7/vdlaunch.log" 2>/dev/null)" "target not found"

fresh s8
cp "$ROOT/dist-test/vdlaunch64c.exe" "$WORK_DIR/s8/launcher.exe"
cat > "$WORK_DIR/s8/vdlaunch.ini" <<'EOF'
[launch]
target = launcher.exe
quiet = true
EOF
TESTTAG=s8 write_runner "$WORK_DIR/s8" launcher.exe "$(winpath 's8/o.txt')"
RC=$(run_scenario "$WORK_DIR/s8")
check    "7.3 self-target refused" "$([ "${RC:-0}" -ne 0 ] && echo yes || echo no)" "yes"
contains "7.4 self-target logged" "$(tr -d '\r' < "$WORK_DIR/s8/vdlaunch.log" 2>/dev/null)" "launcher itself"

# ---------------------------------------------------------------- 8
echo
echo "[8] virtual desktop placement (needs a real desktop session)"
if ! $have_snapshot; then
  skip "8.x desktop placement" "no reliable desktop snapshot"
else
  COUNTV=$original_count
  CURRENT=$original_current
  echo "  (host: $COUNTV desktop(s), currently on $CURRENT)"

  fresh s8a
  cp "$ROOT/dist-test/vdlaunch64c.exe" "$WORK_DIR/s8a/launcher.exe"
  cp "$WORK_DIR/bin64/mock.exe"        "$WORK_DIR/s8a/target.exe"
  cat > "$WORK_DIR/s8a/vdlaunch.ini" <<'EOF'
[launch]
target = target.exe
desktop = current
switch = false
EOF
  TESTTAG=s8a TESTGUI=1 write_runner "$WORK_DIR/s8a" launcher.exe "$(winpath 's8a/o.txt')"
  run_scenario "$WORK_DIR/s8a" >/dev/null
  OUT=$(tr -d '\r' < "$WORK_DIR/s8a/o.txt" 2>/dev/null)
  contains "8a.1 GUI target launched"             "$OUT" "=== s8a ==="
  contains "8a.2 window on the current desktop"   "$OUT" "onCurrentDesktop=1"
  check    "8a.3 launch did not switch desktop"   "$(diag_current)" "$CURRENT"

  fresh s8b
  cp "$ROOT/dist-test/vdlaunch64c.exe" "$WORK_DIR/s8b/launcher.exe"
  cp "$WORK_DIR/bin64/mock.exe"        "$WORK_DIR/s8b/target.exe"
  cat > "$WORK_DIR/s8b/vdlaunch.ini" <<'EOF'
[launch]
target = target.exe
desktop = new
switch = false
EOF
  TESTTAG=s8b TESTGUI=1 write_runner "$WORK_DIR/s8b" launcher.exe "$(winpath 's8b/o.txt')"
  run_until_placed "$WORK_DIR/s8b"
  OUT=$(tr -d '\r' < "$WORK_DIR/s8b/o.txt" 2>/dev/null)
  NEWCOUNT=$(diag_count)
  contains "8b.1 GUI target launched"                 "$OUT" "=== s8b ==="
  check    "8b.2 a new desktop was created"           "${NEWCOUNT:-x}" "$((COUNTV+1))"
  check    "8b.3 launch stayed in the background"     "$(diag_current)" "$CURRENT"
  check    "8b.4 launcher moved the window to the new desktop" "$(placed "$WORK_DIR/s8b" && echo yes || echo no)" "yes"

  # 8b2: a 32-bit target's window must land on the requested desktop too
  fresh s8b2
  cp "$ROOT/dist-test/vdlaunch64c.exe" "$WORK_DIR/s8b2/launcher.exe"
  cp "$WORK_DIR/bin32/mock.exe"        "$WORK_DIR/s8b2/target32.exe"
  cat > "$WORK_DIR/s8b2/vdlaunch.ini" <<'EOF'
[launch]
target = target32.exe
desktop = new
switch = false
EOF
  TESTTAG=s8b2 TESTGUI=1 write_runner "$WORK_DIR/s8b2" launcher.exe "$(winpath 's8b2/o.txt')"
  run_until_placed "$WORK_DIR/s8b2"
  OUT=$(tr -d '\r' < "$WORK_DIR/s8b2/o.txt" 2>/dev/null)
  contains "8b2.1 32-bit GUI target launched"        "$OUT" "=== s8b2 ==="
  check    "8b2.2 launcher moved the 32-bit window" "$(placed "$WORK_DIR/s8b2" && echo yes || echo no)" "yes"
  check    "8b2.3 launcher stayed in background"     "$(diag_current)" "$CURRENT"

  fresh s8c
  cp "$ROOT/dist-test/vdlaunch64c.exe" "$WORK_DIR/s8c/launcher.exe"
  cp "$WORK_DIR/bin64/mock.exe"        "$WORK_DIR/s8c/target.exe"
  WANT=$(( ${NEWCOUNT:-$COUNTV} + 2 ))
  cat > "$WORK_DIR/s8c/vdlaunch.ini" <<EOF
[launch]
target = target.exe
desktop = $WANT
create = true
switch = false
EOF
  TESTTAG=s8c TESTGUI=1 write_runner "$WORK_DIR/s8c" launcher.exe "$(winpath 's8c/o.txt')"
  run_until_placed "$WORK_DIR/s8c"
  OUT=$(tr -d '\r' < "$WORK_DIR/s8c/o.txt" 2>/dev/null)
  check    "8c.1 missing index auto-created"    "$(diag_count)" "$WANT"
  check    "8c.2 launcher moved the window to the created desktop" "$(placed "$WORK_DIR/s8c" && echo yes || echo no)" "yes"

  fresh s8d
  cp "$ROOT/dist-test/vdlaunch64c.exe" "$WORK_DIR/s8d/launcher.exe"
  cp "$WORK_DIR/bin64/mock.exe"        "$WORK_DIR/s8d/target.exe"
  cat > "$WORK_DIR/s8d/vdlaunch.ini" <<'EOF'
[launch]
target = target.exe
desktop = 77
create = false
switch = false
quiet = true
EOF
  TESTTAG=s8d write_runner "$WORK_DIR/s8d" launcher.exe "$(winpath 's8d/o.txt')"
  run_scenario "$WORK_DIR/s8d" >/dev/null
  OUT=$(tr -d '\r' < "$WORK_DIR/s8d/o.txt" 2>/dev/null)
  check    "8d.1 create=false added no desktop" "$(diag_count)" "$WANT"
  contains "8d.2 app still launched anyway"     "$OUT" "=== s8d ==="

  fresh s8e
  cp "$ROOT/dist-test/vdlaunch64c.exe" "$WORK_DIR/s8e/launcher.exe"
  cp "$WORK_DIR/bin64/mock.exe"        "$WORK_DIR/s8e/target.exe"
  TARGETIDX=$(( ${NEWCOUNT:-$COUNTV} + 1 ))
  cat > "$WORK_DIR/s8e/vdlaunch.ini" <<EOF
[launch]
target = target.exe
desktop = $TARGETIDX
switch = true
EOF
  TESTTAG=s8e write_runner "$WORK_DIR/s8e" launcher.exe "$(winpath 's8e/o.txt')"
  run_scenario "$WORK_DIR/s8e" >/dev/null
  check "8e.1 switch=true moved the visible desktop" "$(diag_current)" "$TARGETIDX"

  verify_restoration "8f.1 original desktops and selection restored" 3
fi

# ---------------------------------------------------------------- 9
echo
echo "[9] vdlaunchCreator: wrap an app in place"
fresh s9
cp "$ROOT/dist/vdlaunchCreator.exe" "$WORK_DIR/s9/"
cp "$WORK_DIR/bin64/mock.exe"       "$WORK_DIR/s9/chat.exe"

# 9a: dry run must change nothing
run_creator "$WORK_DIR/s9" "--name chat --desktop 2 -y --dry-run" >/dev/null
[ -f "$WORK_DIR/s9/_chat.exe" ] && bad "9a.1 dry run renamed nothing" "_chat.exe exists" || ok "9a.1 dry run renamed nothing"

# 9b: real wrap
TESTTAG=s9 write_runner "$WORK_DIR/s9" "chat.exe" "$(winpath 's9/o.txt')" hi
# the runner must be written after wrapping (chat.exe becomes the launcher)
run_creator "$WORK_DIR/s9" "--name chat --desktop 2 --switch false --create true -y" >/dev/null
[ -f "$WORK_DIR/s9/_chat.exe" ] && ok "9b.1 original renamed to _chat.exe" || bad "9b.1 original renamed" "missing"
[ -f "$WORK_DIR/s9/chat.exe" ]  && ok "9b.2 wrapper written as chat.exe"   || bad "9b.2 wrapper written" "missing"
INI=$(tr -d '\r' < "$WORK_DIR/s9/chat.vdlaunch.ini" 2>/dev/null)
contains "9b.3 ini targets the backup"   "$INI" "target = _chat.exe"
contains "9b.4 ini records the desktop"  "$INI" "desktop = 2"
contains "9b.5 wrapper is the x64 build" "$(python3 -c "
import struct,sys
try:
    d=open(r'$WORK_DIR/s9/chat.exe','rb').read(); pe=struct.unpack_from('<I',d,0x3c)[0]
    print('x64' if struct.unpack_from('<H',d,pe+4)[0]==0x8664 else 'x86')
except Exception: print('none')")" "x64"

# 9c: the wrapped app actually runs and receives arguments
TESTTAG=s9 write_runner "$WORK_DIR/s9" "chat.exe" "$(winpath 's9/o.txt')" hi there
run_scenario "$WORK_DIR/s9" >/dev/null
OUT=$(tr -d '\r' < "$WORK_DIR/s9/o.txt" 2>/dev/null)
contains "9c.1 wrapped app runs"          "$OUT" "=== s9 ==="
contains "9c.2 arguments still pass through" "$OUT" "arg1=[hi]"
contains "9c.3 argv[0] is the real app"   "$OUT" "_chat.exe"

# 9d: refuse to double-wrap
RC=$(run_creator "$WORK_DIR/s9" "--name chat --desktop 3 -y")
check "9d.1 refuses to wrap a wrapper" "$([ "${RC:-0}" -ne 0 ] && echo yes || echo no)" "yes"

# 9e: omit switch/create/wait -> keys absent, launcher defaults apply
fresh s9e
cp "$ROOT/dist/vdlaunchCreator.exe" "$WORK_DIR/s9e/"
cp "$WORK_DIR/bin64/mock.exe"       "$WORK_DIR/s9e/app.exe"
run_creator "$WORK_DIR/s9e" "--name app --desktop 4 -y" >/dev/null
INI=$(tr -d '\r' < "$WORK_DIR/s9e/app.vdlaunch.ini" 2>/dev/null)
contains "9e.1 omitted keys stay out of the ini" "$INI" "desktop = 4"
check    "9e.2 switch omitted"  "$(printf '%s' "$INI" | grep -c '^switch')" "0"
check    "9e.3 create omitted"  "$(printf '%s' "$INI" | grep -c '^create')" "0"
check    "9e.4 wait omitted"    "$(printf '%s' "$INI" | grep -c '^wait')"   "0"

# 9f: a 32-bit target gets the 32-bit launcher
fresh s9f
cp "$ROOT/dist/vdlaunchCreator.exe" "$WORK_DIR/s9f/"
cp "$WORK_DIR/bin32/mock.exe"       "$WORK_DIR/s9f/app32.exe"
run_creator "$WORK_DIR/s9f" "--name app32 --desktop +1 -y" >/dev/null
check "9f.1 x86 target gets the x86 launcher" "$(python3 -c "
import struct
d=open(r'$WORK_DIR/s9f/app32.exe','rb').read(); pe=struct.unpack_from('<I',d,0x3c)[0]
print('x86' if struct.unpack_from('<H',d,pe+4)[0]==0x14c else 'x64')")" "x86"

# 9g: an existing ini is preserved as .bak
fresh s9g
cp "$ROOT/dist/vdlaunchCreator.exe" "$WORK_DIR/s9g/"
cp "$WORK_DIR/bin64/mock.exe"       "$WORK_DIR/s9g/app.exe"
printf 'desktop = 9\r\n' > "$WORK_DIR/s9g/app.vdlaunch.ini"
run_creator "$WORK_DIR/s9g" "--name app --desktop 2 -y" >/dev/null
contains "9g.1 previous ini kept as .bak" "$(tr -d '\r' < "$WORK_DIR/s9g/app.vdlaunch.ini.bak" 2>/dev/null)" "desktop = 9"
contains "9g.2 new ini written"           "$(tr -d '\r' < "$WORK_DIR/s9g/app.vdlaunch.ini" 2>/dev/null)" "desktop = 2"

# 9h: a missing program is reported, not guessed
RC=$(run_creator "$WORK_DIR/s9g" "--name nosuchapp --desktop 2 -y")
check "9h.1 missing program refused" "$([ "${RC:-0}" -ne 0 ] && echo yes || echo no)" "yes"

if $have_snapshot; then
  verify_restoration "9i.1 creator desktop cleanup" "$((original_count == 1))"
else
  skip "9i.1 creator desktop cleanup" "no reliable desktop snapshot"
fi

# ---------------------------------------------------------------- summary
echo
echo "----------------------------------------"
printf 'passed %d, failed %d, skipped %d\n' "$PASS" "$FAIL" "$SKIP"
if [ "$FAIL" -ne 0 ]; then
  echo "failed checks:"
  for n in "${FAILED_NAMES[@]}"; do echo "  - $n"; done
  exit 1
fi
rm -rf "${WORK_DIR:?}"
