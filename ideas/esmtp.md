# Ideas from esmtp
## What it is
- **What it is:** Relay-only MTA with sendmail-compatible syntax based on libESMTP; AUTH and STARTTLS; user-configurable identities.
- **Principal developer:** Principal developer not verified.
- **Language:** C (partial, via libESMTP). **Licence:** GPL-2.0.
- **Status:** Unmaintained as of 2026-12-19; FreeBSD port deprecated/expired 2023, upstream says no longer maintained. **Platform:** Linux; Unix-like.
- **Source:** No public repo found
- **Catalogue category:** `sync-fetch-filter-send` (see `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send).

## Ideas worth taking
### 1. Relay-only MTA with sendmail-compatible syntax based on libESMTP — `consider`
- Relay-only MTA with sendmail-compatible syntax based on libESMTP.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. AUTH and STARTTLS — `consider`
- AUTH and STARTTLS.
### 3. User-configurable identities — `consider`
- user-configurable identities.
### 4. Tamlinux relevance — `consider`
- Historical sendmail-clone lesson alongside sSMTP: relay-only surface still needs maintained TLS/auth. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 5. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Send owner:** **msmtp** (immediate SMTP submission behind a sendmail-compatible interface) versus **nullmailer**/**dma** (queued local relay with retry). On a laptop that goes offline, the difference that matters is the visible outbox queue: who holds unsent mail, who retries, and can the user see and cancel it. **sSMTP** and **esmtp** are the cautionary rows — relay-only sendmail clones, both unmaintained, because TLS/auth expectations moved under them.

## Relationship to tam-clif phases
- PH05 (compose/send, in progress; 0.5.4 msmtp/tam-ring next) — `$EDITOR` handoff, secrets off `argv`.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **A second, competing sync/send owner — `reject` unless it replaces a settled choice.** `mbsync` + `msmtp` + `tam-ring access` are already decided; new tools must show a distinct job, not duplicate them.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source: No public repo found (no public repository recorded in the catalogue; verify before relying on any detail).
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: esmtp).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): PARTIAL: developer/language/repo not verified; no canonical public repo found; not run-tested.
