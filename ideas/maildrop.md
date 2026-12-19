# Ideas from maildrop
## What it is
- **What it is:** Structured maildrop filter language with variables/conditions; Maildir delivery and quota; usable standalone or with Courier; Dovecot auth extension.
- **Principal developer:** Sam Varshavchik.
- **Language:** C++ (partial). **Licence:** GPL-3.0 with OpenSSL exception.
- **Status:** Active within Courier as of 2026-12-19; maildrop 3.2.1 tree seen 2025. **Platform:** Linux; Unix-like.
- **Source:** <https://github.com/svarshavchik/courier.git>
- **Catalogue category:** `sync-fetch-filter-send` (see `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send).

## Ideas worth taking
### 1. Structured maildrop filter language with variables/conditions — `consider`
- Structured maildrop filter language with variables/conditions.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Maildir delivery and quota — `consider`
- Maildir delivery and quota.
### 3. Usable standalone or with Courier — `consider`
- usable standalone or with Courier.
### 4. Dovecot auth extension — `consider`
- Dovecot auth extension.
### 5. Tamlinux relevance — `consider`
- More legible filter language than procmail; but tied to a full mail-server family, footprint question for Tamlinux. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 6. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Filter owner:** **procmail**/**maildrop**/**fdm** rules at delivery time, **imapfilter** rules on the server before anything downloads, **bogofilter** as a trainable pipe stage. Three places to filter, with different bandwidth and visibility trade-offs. imapfilter is also the Lua data point: Lua as configuration *and* extension language, with Lua 5.5 listed among supported versions — directly checkable against Fred's Lua 5.5-written-5.4-compatible rule.

## Relationship to tam-clif phases
- PH03 (MIME/filters, done) — external `[filters]` pipeline with bounds is the settled shape.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **A second, competing sync/send owner — `reject` unless it replaces a settled choice.** `mbsync` + `msmtp` + `tam-ring access` are already decided; new tools must show a distinct job, not duplicate them.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/svarshavchik/courier.git>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: maildrop).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): PARTIAL: language not verified on primary page opened; repo is Courier monorepo, maildrop is a subdirectory; not run-tested.
