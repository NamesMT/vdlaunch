# AGENTS.md

Guardrails for working in this repo. Depth lives in [`docs/`](docs/README.md),
which is the source of truth when this file and the code disagree.

## Docs

Where knowledge lives, and when to reach for each:

| tier | what it holds | when you use it |
| --- | --- | --- |
| `AGENTS.md` — this file | orientation and the rules that prevent defects | read every session; write when a rule is learned the hard way |
| `.agentDocs/` | depth: module rationale, traps with their causes, compatibility | read on demand, before touching that area; write when a rule needs its reasoning kept |
| `docs/` | how-to and reference for a person using this package | read when the task is user-facing; write in the same commit as the change |
| `README.md` | the first read, for a person | write alongside `docs/` |

- **One home per fact.** State the rule here, keep the reasoning in `.agentDocs/` and link it — never both.
- **A dead pointer is a bug.** If the target is gone, delete the pointer rather than leave it.
- Move depth behind a pointer once a section outgrows a screen or two; keep the rule inline.

| file | what it covers |
| --- | --- |
| [`docs/README.md`](docs/README.md) | the entry point |
| [`docs/COM.md`](docs/COM.md) | the Windows virtual-desktop COM contract |
| [`docs/CONFIG.md`](docs/CONFIG.md) | the ini keys |
| [`docs/BUILD-AND-TEST.md`](docs/BUILD-AND-TEST.md) | cross-compiling and the suite |
| [`docs/DESIGN.md`](docs/DESIGN.md) | why the launcher is built the way it is |

## Essentials

- Build: `make` → `dist/vdlaunch64.exe`, `vdlaunch32.exe`. `make test` builds and runs the suite.
- Three binaries: `vdlaunch64.exe` / `vdlaunch32.exe` (the launchers) and `vdlaunchCreator.exe` (wrap-in-place tool).
- Launchers need **no helper files**: placement runs on explorer's side, so either bitness wraps either target. The creator embeds both launchers as RCDATA and picks by the target's PE machine.
- Layout: `src/*.cpp`, tests in `test/run.sh`, probes in `tools/`, depth in `docs/` (keys: [CONFIG.md](docs/CONFIG.md)).
- The engine's slot numbers live only in `src/desktop.cpp`; never duplicate them elsewhere.

## Windows COM (see [docs/COM.md](docs/COM.md))

- Never trust an `HRESULT` from the internal manager: a wrong slot **faults silently** or no-ops. Confirm by effect (desktop count, current desktop).
- Acquire the manager with `IServiceProvider::QueryService`, never `CoCreateInstance` (returns `E_NOINTERFACE`).
- Slots count `IUnknown`'s three entries, so the first own method is slot 3.
- Revisions differ in IID **and** layout, and the IID is not a reliable version signal. Never trust a table alone: accept a mutating slot only by its effect, and go through `src/guard.cpp` so a wrong slot returns E_UNEXPECTED instead of killing the process.
- A rejected candidate can still have side effects (switching the desktop); save the current desktop first and restore it after a failed probe.

## The creator

- It renames a user's app, so keep the order: validate → stage the launcher → rename → write the ini → roll back on any failure.
- Match the `vdlaunch-wrapper` marker with `std::string::find`, never `strstr` (PE files are full of NULs).
- Refuse to wrap a wrapper, and refuse to clobber an existing `_name.exe` without `--force` — that backup is the user's real app.
- Blank prompt answers omit the key so the launcher default applies.

## Behaviour you must not regress

- Passthrough is byte-exact: never re-quote, reorder or re-encode the app's arguments.
- Default is a silent background launch (`switch = false`); the user must not be dragged to the target desktop.
- `desktop` is 1-based; missing indexes are created when `create = true`.
- A failure must degrade, not crash: log the reason, launch anyway, and keep `--diag`/`--print-config` honest.

## Building and testing (see [docs/BUILD-AND-TEST.md](docs/BUILD-AND-TEST.md))

- mingw-w64 cross-compile from Linux/WSL; `make console` adds stdout-capable twins used only by tests.
- `cmd.exe` cannot take a WSL working directory — always `cd /d C:\…` inside the call, and keep test files under `/mnt/c/`.
- GUI-subsystem exes do not block `cmd`, so use `start /wait` or a console twin when you need output.
- Prefer a `.bat` wrapper over chained `set "V=x"&& prog` one-liners; the trailing space corrupts the value.
- The suite drives the real host's desktops: restore the count before finishing, and set `quiet = true` so a refusal is not a modal hang.
- Mock builds live in `.mocks/` (gitignored); do not rely on `/tmp`, it does not survive.
- Test only what can fail: don't add assertions that pass whether or not the code works.

## Editing

- Minimal and short comments: only non-obvious intent, no narration, and never a block arguing for
  the change — that is the commit message.
- The Makefile tracks `src/*.h`; if a build still looks stale, `make clean`.
- When you learn a new COM constant or host gotcha, update `docs/` — an empty-context agent should not have to rediscover it.

## How to work here

- **Check the callers before you change anything.** Grep who uses it and which tests name it. If the
  impact is unclear, say so — do not guess.
- **Never overwrite or delete a large section you have not understood.** Read it, or say what you could
  not determine and ask.
- **Do not invent requirements.** Build what was asked; surface what else you notice and let it be
  decided.
- **Fix the class, not the instance.** A copied helper, a rule stated twice, a guard bypassed by a
  second path is one problem: one implementation, one guard. That is the work, not a follow-up to ask
  for. Stay inside the task rather than refactoring the world.
- **Verify before claiming, and say what you checked.** A passing test is not evidence it pins
  anything — **break the thing it guards and watch it fail.** If it still passes, either the test is
  decoration or a different guard is running; find out which. Where a stub cannot answer the question,
  drive the real thing.
- **Never write an identifier from memory.** A commit hash, path, line number or version must be quoted
  from the source; a plausible-looking invented one is worse than none.
- **A stated blocker is a hypothesis, not a fact.** Re-test "cannot install X" / "tool unavailable"
  before inheriting it, and never report a failure your own flag forced.
- **Report the risk with the change** — correctness, security, operational and integration; plus what
  you could not verify and every assumption you made. An unverified claim marked as such beats a
  confident one that is wrong.
- **Missing recall of this repo?** Read this file, `.agentDocs/` and `git log` before acting, then ask
  1–3 focused questions rather than guessing at intent.

## Conciseness

**Prune verbose, keep correctness** — code, comments, docs alike.

- Code: a comment only for non-obvious *intent*, never to restate the line, and never long. A block
  arguing for its own change is a commit message.
- Docs: one idea per sentence. Cut anything that would not change what a reader does.
- Delete history `git log` already holds — keep the *rule* that came out of it, not the story.
- **Never drop a caveat to save a line.** Concise means no filler, not fewer facts.
