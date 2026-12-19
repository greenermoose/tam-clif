# Ideas from msmtp
## What it is
- **What it is:** Sendmail-compatible SMTP client; multiple accounts; TLS/client certs; DSN; pipelining (upstream claim, unbenchmarked); msmtpq queue scripts and msmtpd companion.
- **Principal developer:** Martin Lambers.
- **Language:** C. **Licence:** GPL-3.0-or-later.
- **Status:** Active as of 2026-12-19; 1.8.34 (2026) seen. **Platform:** Linux; Unix-like; macOS; Windows ports.
- **Source:** <https://github.com/marlam/msmtp>
- **Catalogue category:** `sync-fetch-filter-send` (see `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send).

## Ideas worth taking
### 1. Sendmail-compatible SMTP client — `adopt`
- Sendmail-compatible SMTP client.
- Verdict reason: already the settled delegation choice in ROADMAP.md (2026-11-29); core binary stays local-first and delegates to it.
### 2. Multiple accounts — `consider`
- multiple accounts.
### 3. TLS/client certs — `consider`
- TLS/client certs.
### 4. DSN — `consider`
- DSN.
### 5. Pipelining (upstream claim, unbenchmarked) — `consider`
- pipelining (upstream claim, unbenchmarked).
### 6. Msmtpq queue scripts and msmtpd companion — `consider`
- msmtpq queue scripts and msmtpd companion.
### 7. Tamlinux relevance — `consider`
- Canonical separate send owner: MUA pipes to sendmail interface, msmtp owns SMTP/auth/TLS; queue is add-on, not core. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 8. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Send owner:** **msmtp** (immediate SMTP submission behind a sendmail-compatible interface) versus **nullmailer**/**dma** (queued local relay with retry). On a laptop that goes offline, the difference that matters is the visible outbox queue: who holds unsent mail, who retries, and can the user see and cancel it. **sSMTP** and **esmtp** are the cautionary rows — relay-only sendmail clones, both unmaintained, because TLS/auth expectations moved under them.

## Relationship to tam-clif phases
- PH05 (compose/send, in progress; 0.5.4 msmtp/tam-ring next) — `$EDITOR` handoff, secrets off `argv`.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **A second, competing sync/send owner — `reject` unless it replaces a settled choice.** `mbsync` + `msmtp` + `tam-ring access` are already decided; new tools must show a distinct job, not duplicate them.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/marlam/msmtp>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: msmtp).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Primary GitHub repo opened; not run-tested.
