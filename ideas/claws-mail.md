# Ideas from Claws Mail
## What it is
- **What it is:** Lightweight, highly configurable GTK client forked from Sylpheed; plugin architecture (PGP, S/MIME, spam, calendar); MH-style local folders; actions and filtering rules.
- **Principal developer:** The Claws Mail Team.
- **Language:** C (GTK). **Licence:** GPL-3.0-or-later.
- **Status:** Active (recent releases in search results; version not asserted). **Platform:** Linux/BSD/Solaris, Windows.
- **Source:** <https://git.claws-mail.org/readonly/claws.git>
- **Catalogue category:** `gui-boundary` (see `linux-email-programs-research-2026-12-19.md`, § GUI boundary).

## Ideas worth taking
### 1. Lightweight, highly configurable GTK client forked from Sylpheed — `reject`
- Lightweight, highly configurable GTK client forked from Sylpheed.
- Verdict reason: as a core dependency or model for the TUI; the distinct idea is `consider` only as a lesson.
### 2. Plugin architecture (PGP, S/MIME, spam, calendar) — `consider`
- plugin architecture (PGP, S/MIME, spam, calendar).
### 3. MH-style local folders — `consider`
- MH-style local folders.
### 4. Actions and filtering rules — `consider`
- actions and filtering rules.
### 5. Tamlinux relevance — `consider`
- Closest GUI analogue to a Tamlinux mail tool: C, small, plugin seams, plain folder storage; still X11/GTK-era assumptions to check under Wayland. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 6. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Claws Mail** — C/GTK, plugins, MH folders: the closest GUI analogue to the terminal designs. **Sylpheed** — the LibSylph library/app split.

## Relationship to tam-clif phases
- PH03 (MIME/filters, done) — external `[filters]` pipeline with bounds is the settled shape.
- PH07 (PGP via external `gpg`, planned) — never embed a crypto stack.
- No current phase — address-book/calendar federation is an open question in the research report, not PH05–PH07 scope by default.
- No phase — GUI boundary row; lesson only, out of scope for the TUI core (ROADMAP.md: out of scope).

## Things to avoid
- **GUI/desktop coupling for the core client — `reject`.** A graphical client, widget, or web view does not fit a pure-C17 `TERM=linux` TUI; take only the named lesson, if any.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://git.claws-mail.org/readonly/claws.git>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: Claws Mail).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § GUI boundary.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial: clone URL and licence from README mirror and distro packaging; nothing run-tested.
