# Ideas from Mozilla Thunderbird
## What it is
- **What it is:** Built-in OpenPGP since version 78 using RNP library instead of GnuPG (licensing-driven); S/MIME built in; account autoconfiguration; absorbed Enigmail's role and its developer.
- **Principal developer:** Mozilla / Thunderbird project.
- **Language:** C, C++, JavaScript, Rust (Gecko). **Licence:** MPL-2.0.
- **Status:** Active. **Platform:** Linux, macOS, Windows.
- **Source:** <https://hg-edge.mozilla.org/releases/comm-release/>
- **Catalogue category:** `gui-boundary` (see `linux-email-programs-research-2026-12-19.md`, § GUI boundary).

## Ideas worth taking
### 1. Built-in OpenPGP since version 78 using RNP library instead of GnuPG (licensing-driven) — `reject`
- Built-in OpenPGP since version 78 using RNP library instead of GnuPG (licensing-driven).
- Verdict reason: as a core dependency or model for the TUI; the distinct idea is `consider` only as a lesson.
### 2. S/MIME built in — `consider`
- S/MIME built in.
### 3. Account autoconfiguration — `consider`
- account autoconfiguration.
### 4. Absorbed Enigmail's role and its developer — `consider`
- absorbed Enigmail's role and its developer.
### 5. Tamlinux relevance — `consider`
- Boundary reference for mainstream expectations (autoconfig, integrated crypto) and for choosing a crypto library on licence grounds; far too large to imitate directly. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 6. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Mozilla Thunderbird** — autoconfig and integrated OpenPGP set user expectations a terminal client will be measured against.

## Relationship to tam-clif phases
- PH03 (MIME/filters, done) — external `[filters]` pipeline with bounds is the settled shape.
- PH07 (PGP via external `gpg`, planned) — never embed a crypto stack.
- No phase — GUI boundary row; lesson only, out of scope for the TUI core (ROADMAP.md: out of scope).

## Things to avoid
- **GUI/desktop coupling for the core client — `reject`.** A graphical client, widget, or web view does not fit a pure-C17 `TERM=linux` TUI; take only the named lesson, if any.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://hg-edge.mozilla.org/releases/comm-release/>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: Mozilla Thunderbird).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § GUI boundary.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial: repo/licence/language from Wikipedia and Mozilla wiki search results; nothing run-tested.
