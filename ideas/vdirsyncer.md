# Ideas from vdirsyncer
## What it is
- **What it is:** Sync calendars/addressbooks between servers and local filesystem, or server-to-server; aims to be OfflineIMAP for calendars/contacts; local vdir edited by other tools.
- **Principal developer:** Markus Unterwaditzer; pimutils contributors.
- **Language:** Python. **Licence:** BSD-3-Clause.
- **Status:** Active as of 2026-12-19; 0.21.0 Sep 2026 seen; pimsync is its rewrite/successor. **Platform:** Linux; Unix-like; macOS.
- **Source:** <https://github.com/pimutils/vdirsyncer>
- **Catalogue category:** `sync-fetch-filter-send` (see `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send).

## Ideas worth taking
### 1. Sync calendars/addressbooks between servers and local filesystem, or server-to-server — `consider`
- Sync calendars/addressbooks between servers and local filesystem, or server-to-server.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Aims to be OfflineIMAP for calendars/contacts — `consider`
- aims to be OfflineIMAP for calendars/contacts.
### 3. Local vdir edited by other tools — `consider`
- local vdir edited by other tools.
### 4. Tamlinux relevance — `consider`
- Pair-of-storages abstraction and conflict handling transfer to mail; Python original vs Rust rewrite shows maintenance cost. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 5. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Calendar/contacts analogue:** **vdirsyncer** and its Rust rewrite **pimsync** apply the pair-of-storages model to CalDAV/CardDAV/local vdir. pimsync's split (vstorage sync library; CLI only parses config and runs the algorithm) is the cleanest library/CLI separation in the slice. EUPL-1.2 licence and Rust footprint are open questions, not defaults.

## Relationship to tam-clif phases
- Settled delegation (2026-11-29): `mbsync` syncs, `msmtp` sends, `tam-ring access` supplies credentials; PH06.6 covers setup assets.
- No current phase — address-book/calendar federation is an open question in the research report, not PH05–PH07 scope by default.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **A second, competing sync/send owner — `reject` unless it replaces a settled choice.** `mbsync` + `msmtp` + `tam-ring access` are already decided; new tools must show a distinct job, not duplicate them.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/pimutils/vdirsyncer>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: vdirsyncer).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Primary GitHub repo opened; not run-tested.
