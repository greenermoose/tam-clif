# Ideas from Cone
## What it is
- **What it is:** Console newsreader+emailer; LibMAIL generic C++ mail API shared with Courier server, POP3/IMAP/Maildir/NNTP, SOCKS5.
- **Principal developer:** Sam Varshavchik.
- **Language:** C++. **Licence:** GPL-3.0.
- **Status:** Active as part of Courier as of 2026-12-19. **Platform:** Linux/Unix.
- **Source:** <https://github.com/svarshavchik/courier.git>
- **Catalogue category:** `terminal-mua` (see `linux-email-programs-research-2026-12-19.md`, § Terminal MUAs).

## Ideas worth taking
### 1. Console newsreader+emailer — `consider`
- Console newsreader+emailer.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. LibMAIL generic C++ mail API shared with Courier server, POP3/IMAP/Maildir/NNTP, SOCKS5 — `consider`
- LibMAIL generic C++ mail API shared with Courier server, POP3/IMAP/Maildir/NNTP, SOCKS5.
### 3. Tamlinux relevance — `consider`
- Shared client/server mail library and news+mail unification; heavy Courier coupling is caution. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 4. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Cone** — mail and news in one console client, built on the LibMAIL API shared with Courier: the library/client split again, in C++.

## Relationship to tam-clif phases
- Settled delegation (2026-11-29): `mbsync` syncs, `msmtp` sends, `tam-ring access` supplies credentials; PH06.6 covers setup assets.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/svarshavchik/courier.git>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: Cone).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Terminal MUAs.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial: Cone is subdir of Courier repo; language from secondary sources; nothing run-tested.
