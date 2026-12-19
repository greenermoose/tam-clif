# Ideas from Mush (Mail User's Shell)
## What it is
- **What it is:** Mail as a shell: csh-like scripting, aliases, file completion, if/else, piping, user-defined commands; line mode + curses full-screen + SunView in one binary; key bindings run command sequences.
- **Principal developer:** Dan Heller; Bart Schaefer (later).
- **Language:** C (source archive excerpt; language inferred from sources - flagged). **Licence:** Copyright Dan Heller; unmodified redistribution permitted, modification restricted (restrictive terms per sources).
- **Status:** Historical; superseded by Z-Mail commercially. **Platform:** Unix variants (Sun/BSD/System V/Xenix per README); DOS port existed.
- **Source:** No public repo found
- **Catalogue category:** `historical` (see `linux-email-programs-research-2026-12-19.md`, § Historical / influential).

## Ideas worth taking
### 1. Mail as a shell: csh-like scripting, aliases, file completion, if/else, piping, user-defin… — `consider`
- Mail as a shell: csh-like scripting, aliases, file completion, if/else, piping, user-defined commands.
- Verdict reason: as a historical lesson only; revival or compatibility is not proposed.
### 2. Line mode + curses full-screen + SunView in one binary — `consider`
- line mode + curses full-screen + SunView in one binary.
### 3. Key bindings run command sequences — `consider`
- key bindings run command sequences.
### 4. Tamlinux relevance — `consider`
- Scriptable mail shell is direct ancestor of Lua-control idea for tam-pane; user commands as library; licence restrictiveness killed community patching. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 5. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Mush (Mail User's Shell)** and its commercial successor **Z-Mail** — a mail shell with scripting, variables, and hooks: the ancestors of Lua-controlled clients (and of exmh's Tcl hooks).

## Relationship to tam-clif phases
- PH06 (async, ex-commands, binds.ini, help bar, planned) — main home for UI/command ideas.
- PH07 (git-patch workflow, planned) — `:pipe git am` pattern, bounded child output.

## Things to avoid
- **Reviving or cloning it — `reject`.** Historical programs are evidence for design lessons, not candidates to resurrect or keep compatible with.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source: No public repo found (no public repository recorded in the catalogue; verify before relying on any detail).
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: Mush (Mail User's Shell)).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Historical / influential.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial verification: exact licence text beyond README excerpt not verified. No-repo: comp.sources Usenet archives (e.g. textfiles mirror); no canonical repo verified.
