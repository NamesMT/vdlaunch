# vdlaunch

**Start any Windows app on a chosen virtual desktop — by renaming it.**

Rename your app to `_app.exe`, put `vdlaunch64.exe` in its place, and it launches on
the desktop you configure. Arguments pass through untouched, so shortcuts and
file associations keep working. If an update replaces `app.exe`, the wrapper is gone: run
the creator again with `--name app --force -y`, which keeps your settings.

```
app.exe          ->  _app.exe          the real app
vdlaunch64.exe   ->  app.exe           the wrapper
app.vdlaunch.ini                       your desktop choice
```

## Set up

**Easiest** — put `vdlaunchCreator.exe` in the app's folder and run it:

```
Name your program (without .exe): myapp
Desktop to launch on [2, +1, -1, current, new, blank = leave desktops alone]: 2
Switch the visible desktop first? [y/N]: n
Create the desktop if it does not exist? [Y/n]:
Wait for the app to exit? [auto/always/never]: 
```

It renames `myapp.exe` → `_myapp.exe`, writes the matching-bitness launcher as
`myapp.exe`, and writes `myapp.vdlaunch.ini`. Blank answers keep the launcher defaults.
Add `--dry-run` to preview, `-y` to skip confirmation.

**Manual** — no tooling, four steps:

1. Download `vdlaunch64.exe` from [Releases](../../releases).
2. Rename `app.exe` → `_app.exe`.
3. Copy `vdlaunch64.exe` in and rename it to `app.exe`.
4. Optional: `app.vdlaunch.ini` beside it chooses the desktop. A plain `vdlaunch.ini` also
   works and is shared by every launcher in the folder without its own.

```ini
[launch]
target  = auto   ; auto = _<this exe>.exe in the same folder
desktop = 2      ; 1-based, so this is "Desktop 2" in Task View
switch  = false  ; launch in the background without leaving your desktop
create  = true   ; create the desktop if it does not exist
```

No ini at all also works — it falls back to `_app.exe` on the current desktop.

## Check it

```
app.exe --diag          build, COM interface, desktop list — send this when reporting a problem
app.exe --print-config  what vdlaunch resolved, before launching anything
```

Every run appends to `vdlaunch.log` beside the launcher.

## Options

Everything else — desktop selectors, background vs. switch, per-app rules, environment
overrides, cwd and argument modes — is in **[docs/CONFIG.md](docs/CONFIG.md)**.

## Which file

| File | Use |
| --- | --- |
| `vdlaunchCreator.exe` | Wrap an app in place, interactively |
| `vdlaunch64.exe` | Use this unless you have a reason not to |
| `vdlaunch32.exe` | Same features, x86 host |

Either build wraps 32-bit and 64-bit targets alike, and neither needs a helper file.

## Windows support

| Build | Behaviour |
| --- | --- |
| 26100+ (11 24H2 / 25H2) | Verified on hardware |
| 22621 / 22631, 21313 / 22449, 20231, 19041+ | Best effort: published slot tables, not tested on real machines |

On the best-effort builds the launcher tries the known slots and checks their effect. If
none works, your app still starts, on the current desktop. See
[docs/COM.md](docs/COM.md) for the tables and the discovery mechanism.

## Development

```sh
sudo pacman -S mingw-w64-gcc     # or: apt install g++-mingw-w64-x86-64 g++-mingw-w64-i686
make                             # dist/vdlaunch64.exe, vdlaunch32.exe
make console                     # stdout-capable twins for scripting
bash test/desktops-test.sh       # offline cleanup checks
make test-unit                   # offline config, launch and creator checks
make test                        # changes real desktops in an idle Windows session
```

- [AGENTS.md](AGENTS.md) — guardrails
- [docs/](docs/README.md) — COM contract, build/test host gotchas, test map, design

## Credits

Built on [eksime/VDesk](https://github.com/eksime/VDesk), the original `vdesk run:`
tool whose config-driven, drop-in idea this reworks — and the reason this is GPL-3.0.
Slot data cross-checked against [Ciantic/VirtualDesktopAccessor](https://github.com/Ciantic/VirtualDesktopAccessor)
and [mirober/pyvda](https://github.com/mirober/pyvda).

GPL-3.0-or-later · see [LICENSE](LICENSE).
