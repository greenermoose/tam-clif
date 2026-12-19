# Ideas from Sylpheed
## What it is
- **What it is:** Original lightweight GTK mail/news client; reusable LibSylph mail library under LGPL separate from the GPL app; MH folders; fast startup on old hardware.
- **Principal developer:** Hiroyuki Yamamoto.
- **Language:** C (GTK); LibSylph library. **Licence:** GPL-2.0-or-later (LibSylph LGPL-2.1-or-later).
- **Status:** Slow-moving; README copyright to 2022, current pace not verified. **Platform:** Linux/BSD, macOS, Windows.
- **Source:** <https://github.com/sylpheed-mail/sylpheed>
- **Catalogue category:** `gui-boundary` (see `linux-email-programs-research-2026-12-19.md`, § GUI boundary).

## Ideas worth taking
### 1. Original lightweight GTK mail/news client — `reject`
- Original lightweight GTK mail/news client.
- Verdict reason: as a core dependency or model for the TUI; the distinct idea is `consider` only as a lesson.
### 2. Reusable LibSylph mail library under LGPL separate from the GPL app — `consider`
- reusable LibSylph mail library under LGPL separate from the GPL app.
### 3. MH folders — `consider`
- MH folders.
### 4. Fast startup on old hardware — `consider`
- fast startup on old hardware.
### 5. Tamlinux relevance — `consider`
- Library/app licence split is the lesson: a reusable mail core other Tamlinux tools can link, with the client as one front end. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 6. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Claws Mail** — C/GTK, plugins, MH folders: the closest GUI analogue to the terminal designs. **Sylpheed** — the LibSylph library/app split.

## Relationship to tam-clif phases
- No phase — GUI boundary row; lesson only, out of scope for the TUI core (ROADMAP.md: out of scope).

## Things to avoid
- **GUI/desktop coupling for the core client — `reject`.** A graphical client, widget, or web view does not fit a pure-C17 `TERM=linux` TUI; take only the named lesson, if any.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/sylpheed-mail/sylpheed>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: Sylpheed).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § GUI boundary.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Repo README via GitHub search result; status pace unverified (partial); nothing run-tested.
