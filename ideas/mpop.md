# Ideas from mpop
## What it is
- **What it is:** POP3 retrieval with header filtering before download; delivery to mbox/Maildir/MDA; multiple accounts; pipelining (upstream fast claim, unbenchmarked); mpopd minimal POP3 server.
- **Principal developer:** Martin Lambers.
- **Language:** C. **Licence:** GPL-3.0-or-later.
- **Status:** Active as of 2026-12-19; 1.4.23 seen. **Platform:** Linux; Unix-like; macOS.
- **Source:** <https://git.marlam.de/gitweb/?p=mpop.git;a=blob;f=doc/mpop.texi;h=25043ea9a7858a03685626faa567e5ba9ef78d45>
- **Catalogue category:** `sync-fetch-filter-send` (see `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send).

## Ideas worth taking
### 1. POP3 retrieval with header filtering before download — `consider`
- POP3 retrieval with header filtering before download.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Delivery to mbox/Maildir/MDA — `consider`
- delivery to mbox/Maildir/MDA.
### 3. Multiple accounts — `consider`
- multiple accounts.
### 4. Pipelining (upstream fast claim, unbenchmarked) — `consider`
- pipelining (upstream fast claim, unbenchmarked).
### 5. Mpopd minimal POP3 server — `consider`
- mpopd minimal POP3 server.
### 6. Tamlinux relevance — `consider`
- POP3 still matters for simple accounts; header-first filtering saves bandwidth on slow links; sibling design to msmtp. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 7. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Fetch owner:** **fetchmail**, **getmail6**, **mpop**, **fdm** retrieve and hand off to Maildir/mbox/MDA. Fetch is one-way and destructive-by-default (delete-after-download is a setting, not a law); it is not sync. fetchmail's forwarding into a local SMTP/LMTP server assumes a local mail system exists — an assumption Tamlinux should make explicitly or not at all.

## Relationship to tam-clif phases
- PH03 (MIME/filters, done) — external `[filters]` pipeline with bounds is the settled shape.
- PH05 (compose/send, in progress; 0.5.4 msmtp/tam-ring next) — `$EDITOR` handoff, secrets off `argv`.
- PH07 (PGP via external `gpg`, planned) — never embed a crypto stack.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **A second, competing sync/send owner — `reject` unless it replaces a settled choice.** `mbsync` + `msmtp` + `tam-ring access` are already decided; new tools must show a distinct job, not duplicate them.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://git.marlam.de/gitweb/?p=mpop.git;a=blob;f=doc/mpop.texi;h=25043ea9a7858a03685626faa567e5ba9ef78d45>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: mpop).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): PARTIAL: repo URL is tool-returned form with @; primary repo page opened via that link; not run-tested.
