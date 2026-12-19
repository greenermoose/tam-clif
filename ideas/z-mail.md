# Ideas from Z-Mail
## What it is
- **What it is:** Commercial superset of Mush: same command/scripting core with Motif/OpenLook/curses/Windows UIs; portable forms; PGP integration; bundled with IRIX.
- **Principal developer:** Dan Heller and Bart Schaefer (Z-Code Software); later NCD, then NetManage.
- **Language:** C (uncertain - flagged). **Licence:** Proprietary commercial.
- **Status:** Historical/commercial, defunct as product line. **Platform:** Unix/X11, Windows, Mac historically (cross-platform per sources).
- **Source:** No public repo found
- **Catalogue category:** `historical` (see `linux-email-programs-research-2026-12-19.md`, § Historical / influential).

## Ideas worth taking
### 1. Commercial superset of Mush: same command/scripting core with Motif/OpenLook/curses/Window… — `consider`
- Commercial superset of Mush: same command/scripting core with Motif/OpenLook/curses/Windows UIs.
- Verdict reason: as a historical lesson only; revival or compatibility is not proposed.
### 2. Portable forms — `consider`
- portable forms.
### 3. PGP integration — `consider`
- PGP integration.
### 4. Bundled with IRIX — `consider`
- bundled with IRIX.
### 5. Tamlinux relevance — `consider`
- One core, many front ends (TUI/GUI) sharing scripting language - Tamlinux compositor/terminal/GUI parity idea. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 6. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Mush (Mail User's Shell)** and its commercial successor **Z-Mail** — a mail shell with scripting, variables, and hooks: the ancestors of Lua-controlled clients (and of exmh's Tcl hooks).

## Relationship to tam-clif phases
- PH06 (async, ex-commands, binds.ini, help bar, planned) — main home for UI/command ideas.
- PH07 (PGP via external `gpg`, planned) — never embed a crypto stack.

## Things to avoid
- **Reviving or cloning it — `reject`.** Historical programs are evidence for design lessons, not candidates to resurrect or keep compatible with.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source: No public repo found (no public repository recorded in the catalogue; verify before relying on any detail).
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: Z-Mail).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Historical / influential.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial verification: language, exact platform list and end date not primary-verified. No-repo: commercial product; no public source repo found.
