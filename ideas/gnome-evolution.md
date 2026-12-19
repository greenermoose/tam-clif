# Ideas from GNOME Evolution
## What it is
- **What it is:** PIM suite split into Evolution UI plus Evolution Data Server session services (Camel mail library, address book, calendar) other GNOME apps share; Exchange modules as separate repos.
- **Principal developer:** GNOME Evolution team.
- **Language:** C (GTK). **Licence:** LGPL-2.1-only and others (secondary listing).
- **Status:** Active (Arch package build 2026-11-27 in search results). **Platform:** Linux (GNOME).
- **Source:** <https://gitlab.gnome.org/GNOME/evolution.git>
- **Catalogue category:** `gui-boundary` (see `linux-email-programs-research-2026-12-19.md`, § GUI boundary).

## Ideas worth taking
### 1. PIM suite split into Evolution UI plus Evolution Data Server session services (Camel mail … — `reject`
- PIM suite split into Evolution UI plus Evolution Data Server session services (Camel mail library, address book, calendar) other GNOME apps share.
- Verdict reason: as a core dependency or model for the TUI; the distinct idea is `consider` only as a lesson.
### 2. Exchange modules as separate repos — `consider`
- Exchange modules as separate repos.
### 3. Tamlinux relevance — `consider`
- Data-server split is the idea: one session service owns mail/contacts/calendar, many small front ends; the GNOME dependency stack is the cost. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 4. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **GNOME Evolution** — the data-server split (shared back end, thin clients). **Geary** — conversation view; WebKitGTK HTML mail as anti-pattern. **KMail** — Akonadi daemon: shared indexing versus always-on cost on old hardware.

## Relationship to tam-clif phases
- No current phase — address-book/calendar federation is an open question in the research report, not PH05–PH07 scope by default.
- No phase — GUI boundary row; lesson only, out of scope for the TUI core (ROADMAP.md: out of scope).

## Things to avoid
- **GUI/desktop coupling for the core client — `reject`.** A graphical client, widget, or web view does not fit a pure-C17 `TERM=linux` TUI; take only the named lesson, if any.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://gitlab.gnome.org/GNOME/evolution.git>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: GNOME Evolution).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § GUI boundary.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial: clone URL from GNOME wiki; licence from secondary listing; nothing run-tested.
