# Ideas from getmail6
## What it is
- **What it is:** POP3/IMAP retrieval to Maildir/mbox/MDA with filters; single-user and multidrop; password_command; Python 3 fork of getmail 5.14 not sanctioned by original author.
- **Principal developer:** Charles Cazabon (original getmail); getmail6 fork contributors incl. Roland Puntaier.
- **Language:** Python 3. **Licence:** GPL-2.0-only (token helper Apache-2.0).
- **Status:** Active as of 2026-12-19; 6.21.4 Dec 2026 seen. **Platform:** Linux; Unix-like.
- **Source:** <https://github.com/getmail6/getmail6/>
- **Catalogue category:** `sync-fetch-filter-send` (see `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send).

## Ideas worth taking
### 1. POP3/IMAP retrieval to Maildir/mbox/MDA with filters — `consider`
- POP3/IMAP retrieval to Maildir/mbox/MDA with filters.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Single-user and multidrop — `consider`
- single-user and multidrop.
### 3. Password_command — `consider`
- password_command.
### 4. Python 3 fork of getmail 5.14 not sanctioned by original author — `consider`
- Python 3 fork of getmail 5.14 not sanctioned by original author.
### 5. Tamlinux relevance — `consider`
- Retriever/destination/filter as composable config objects; password via external command is a clean secret seam. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 6. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Fetch owner:** **fetchmail**, **getmail6**, **mpop**, **fdm** retrieve and hand off to Maildir/mbox/MDA. Fetch is one-way and destructive-by-default (delete-after-download is a setting, not a law); it is not sync. fetchmail's forwarding into a local SMTP/LMTP server assumes a local mail system exists — an assumption Tamlinux should make explicitly or not at all.

## Relationship to tam-clif phases
- PH03 (MIME/filters, done) — external `[filters]` pipeline with bounds is the settled shape.
- Settled delegation (2026-11-29): `mbsync` syncs, `msmtp` sends, `tam-ring access` supplies credentials; PH06.6 covers setup assets.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **A second, competing sync/send owner — `reject` unless it replaces a settled choice.** `mbsync` + `msmtp` + `tam-ring access` are already decided; new tools must show a distinct job, not duplicate them.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/getmail6/getmail6/>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: getmail6).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Primary GitHub repo opened; not run-tested.
