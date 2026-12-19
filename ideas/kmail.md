# Ideas from KMail
## What it is
- **What it is:** Kontact component on Akonadi storage service; GPGME-based OpenPGP/S/MIME via libkleo; Sieve filtering; shared PIM backend across KMail/KAddressBook/KOrganizer.
- **Principal developer:** KDE PIM team.
- **Language:** C++ (Qt/KDE Frameworks). **Licence:** GPL-2.0-or-later (plus other licences in tree per nixpkgs).
- **Status:** Active (KDE Gear releases in search results; version not asserted). **Platform:** Linux (KDE Plasma).
- **Source:** <https://invent.kde.org/pim/kmail>
- **Catalogue category:** `gui-boundary` (see `linux-email-programs-research-2026-12-19.md`, § GUI boundary).

## Ideas worth taking
### 1. Kontact component on Akonadi storage service — `reject`
- Kontact component on Akonadi storage service.
- Verdict reason: as a core dependency or model for the TUI; the distinct idea is `consider` only as a lesson.
### 2. GPGME-based OpenPGP/S/MIME via libkleo — `consider`
- GPGME-based OpenPGP/S/MIME via libkleo.
### 3. Sieve filtering — `consider`
- Sieve filtering.
### 4. Shared PIM backend across KMail/KAddressBook/KOrganizer — `consider`
- shared PIM backend across KMail/KAddressBook/KOrganizer.
### 5. Tamlinux relevance — `consider`
- Akonadi shows both sides of a mail data daemon: shared indexing/search versus a heavy always-on service Tamlinux on old hardware should avoid or make optional. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 6. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **GNOME Evolution** — the data-server split (shared back end, thin clients). **Geary** — conversation view; WebKitGTK HTML mail as anti-pattern. **KMail** — Akonadi daemon: shared indexing versus always-on cost on old hardware.

## Relationship to tam-clif phases
- PH04 (threading/search, done) — reconcile any new idea against what landed; do not re-propose it.
- PH03 (MIME/filters, done) — external `[filters]` pipeline with bounds is the settled shape.
- PH07 (PGP via external `gpg`, planned) — never embed a crypto stack.
- No current phase — address-book/calendar federation is an open question in the research report, not PH05–PH07 scope by default.
- No phase — GUI boundary row; lesson only, out of scope for the TUI core (ROADMAP.md: out of scope).

## Things to avoid
- **GUI/desktop coupling for the core client — `reject`.** A graphical client, widget, or web view does not fit a pure-C17 `TERM=linux` TUI; take only the named lesson, if any.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://invent.kde.org/pim/kmail>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: KMail).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § GUI boundary.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial: repo URL from Wikidata/Alpine packaging, licence from distro metadata; nothing run-tested.
