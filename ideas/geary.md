# Ideas from Geary
## What it is
- **What it is:** Conversation-first, deliberately simple GNOME mail client; WebKitGTK HTML rendering; full-text search; adaptive layout for narrow/phone widths.
- **Principal developer:** GNOME Project (originally Yorba Foundation).
- **Language:** Vala (GTK, WebKitGTK). **Licence:** LGPL-2.1-or-later.
- **Status:** Slow: latest stable in sources is 46.0 (2024-05-20) with later commits reported; pace not verified. **Platform:** Linux (GNOME, incl. mobile Linux).
- **Source:** <https://gitlab.gnome.org/GNOME/geary>
- **Catalogue category:** `gui-boundary` (see `linux-email-programs-research-2026-12-19.md`, § GUI boundary).

## Ideas worth taking
### 1. Conversation-first, deliberately simple GNOME mail client — `reject`
- Conversation-first, deliberately simple GNOME mail client.
- Verdict reason: as a core dependency or model for the TUI; the distinct idea is `consider` only as a lesson.
### 2. WebKitGTK HTML rendering — `consider`
- WebKitGTK HTML rendering.
### 3. Full-text search — `consider`
- full-text search.
### 4. Adaptive layout for narrow/phone widths — `consider`
- adaptive layout for narrow/phone widths.
### 5. Tamlinux relevance — `consider`
- Conversation view and restraint are borrowable; WebKitGTK HTML mail is exactly the heavy, risky part a terminal client avoids. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 6. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **GNOME Evolution** — the data-server split (shared back end, thin clients). **Geary** — conversation view; WebKitGTK HTML mail as anti-pattern. **KMail** — Akonadi daemon: shared indexing versus always-on cost on old hardware.

## Relationship to tam-clif phases
- PH04 (threading/search, done) — reconcile any new idea against what landed; do not re-propose it.
- PH03 (MIME/filters, done) — external `[filters]` pipeline with bounds is the settled shape.
- No phase — GUI boundary row; lesson only, out of scope for the TUI core (ROADMAP.md: out of scope).

## Things to avoid
- **GUI/desktop coupling for the core client — `reject`.** A graphical client, widget, or web view does not fit a pure-C17 `TERM=linux` TUI; take only the named lesson, if any.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://gitlab.gnome.org/GNOME/geary>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: Geary).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § GUI boundary.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial: repo/licence/language from Wikipedia and distro metadata; status from secondary analysis; nothing run-tested.
