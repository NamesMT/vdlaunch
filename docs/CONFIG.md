# Config reference

## Creating a config (vdlaunchCreator.exe)

Put the creator in the app's folder and run it. It prompts for the program name, desktop
and the optional keys, then renames `name.exe` → `_name.exe`, writes the matching-bitness
launcher as `name.exe`, and writes `name.vdlaunch.ini`. Blank answers omit the key, so the
launcher default applies.

```sh
vdlaunchCreator.exe --name myapp --desktop 2 --switch false --create true -y
vdlaunchCreator.exe --name myapp --desktop +1 --dry-run    # preview only
```

| Switch | Effect |
| --- | --- |
| `--name <name>` | program name without `.exe` (prompted if absent) |
| `--desktop <spec>` | `2`, `+1`, `-1`, `current`, `new` |
| `--switch <bool>` / `--create <bool>` | as in the ini; omit to leave the key out |
| `--wait <mode>` | `auto`, `always`, `never` |
| `--dir <path>` | folder to work in (default: this exe's folder) |
| `--dry-run` | show the plan, change nothing |
| `--force` | replace an existing `_name.exe`, e.g. after an update overwrote the launcher |
| `-y`, `--yes` | skip the confirmation prompt |

Refuses to wrap an app that is already a launcher, and keeps a previous
`name.vdlaunch.ini` as `name.vdlaunch.ini.bak`. A shared `vdlaunch.ini` is left alone. If any write fails it restores the original name.

## The file

`app.exe` reads `app.vdlaunch.ini` beside it. If that is missing it reads `vdlaunch.ini`,
which every launcher in the folder shares. Only one of the two is used; they are never
merged. Every key is optional; the shortest working file is in [`../vdlaunch.ini.example`](../vdlaunch.ini.example).

Keys written before any `[section]` header count as `[launch]`, so a one-line
`desktop = 2` is enough on its own.

Lines starting with `;` or `#` are comments. So is anything after a `;` that follows a
space, unless it is inside quotes: write `args = "a ; b"` to keep one. Doubled outer quotes do not
protect it.

One pair of quotes around a whole value is removed, so `args = "--a --b"` passes two
arguments. To pass a single quoted argument, double the outer pair:
`args = ""C:\my docs\a.txt""`.

## `[launch]`

| Key | Values | Default |
| --- | --- | --- |
| `target` | `auto`, a path, or a file name | `auto` = `_<this exe>.exe` beside the launcher |
| `desktop` | `2`, `+1`, `-1`, `current`, `new`; a blank value means `new` | no key: desktops are left alone |
| `desktop_off` | `true` to leave virtual desktops alone | off |
| `switch` | `true` switches your visible desktop first | `false` (background) |
| `create` | create the desktop when the index is out of range | `true` |
| `wait` | `auto`, `always`, `never` | `auto` |
| `cwd` | `target`, `inherit`, or a path | `target` |
| `window_timeout` | milliseconds to wait for the window; ends early when the app has exited | `15000` |
| `args` | `all`, `none`, or a literal string | pass the caller's arguments |
| `log` | `false` skips the version and config lines; launch lines, with the full command line, are always logged | `true` |
| `quiet` | suppress dialogs | off |
| `env.NAME` | sets `NAME` | |
| `env.un.NAME` | removes `NAME` (any value but `0`) | |

Relative `target` and `cwd` paths start at the launcher's folder, wherever it is called
from. Use `%CWD%` for the caller's folder.

A target that needs administrator rights shows the usual UAC prompt. Windows does not hand
our environment to it, so `env.*` keys have no effect on such an app.

`desktop` is 1-based, matching Task View. `+n`/`-n` are relative to the desktop you
are on. Out-of-range indexes grow by creating desktops when `create = true`.

## `[apps.<glob>]`

Matched against this exe's file name and against the raw command line; **later
matches win**, so put `[launch]` first.

```ini
[apps.chrome.exe]
target  = C:\Program Files\Google\Chrome\Application\chrome.exe
desktop = 3

[apps.*--new-window*]
desktop = +1
```

## Values

`%EXE_DIR%`, `%EXE%`, `%TARGET%`, `%TARGET_DIR%`, `%CWD%`, `%APPDATA%`,
`%LOCALAPPDATA%`, `%DESKTOP%` and ordinary `%VARS%` expand in `target`, `cwd`, `args`
and `env.NAME`. Unknown names are left as written.

## Launcher switches

Leading position only; everything else goes to the app.

| Switch | Effect |
| --- | --- |
| `--print-config` | print the resolved configuration and exit |
| `--diag` | print build, COM interface and desktop state |
| `--ini <path>` | use another ini file |
| `--cleanup-desktops [n]` | remove extra desktops down to `n` (default 1) |
| `--log` | print to the attaching console |
| `--version`, `--help` | |
