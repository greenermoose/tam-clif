# Ideas from alterMIME
## What it is
- **What it is:** Inverse of ripMIME: alter mailpacks in a pipeline - add disclaimer/X-headers, remove or replace attachments by name/type (attachment nullification).
- **Principal developer:** Paul L. Daniels.
- **Language:** C. **Licence:** Custom alterMIME licence / BSD-like (partial; not plain BSD).
- **Status:** 0.3.12 (2023 reported); newer source headers seen. **Platform:** Linux; Unix.
- **Source:** <https://github.com/inflex/alterMIME>
- **Catalogue category:** `maildir-tools-addressbook` (see `linux-email-programs-research-2026-12-19.md`, § Maildir tools / address book).

## Ideas worth taking
### 1. Inverse of ripMIME: alter mailpacks in a pipeline - add disclaimer/X-headers, remove or re… — `consider`
- Inverse of ripMIME: alter mailpacks in a pipeline - add disclaimer/X-headers, remove or replace attachments by name/type (attachment nullification).
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Tamlinux relevance — `consider`
- Shows a safe 'strip attachment, keep message' operation for Tamlinux mail; licence needs care before reuse. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 3. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **ripMIME**, **tnef**, **reformime**, **alterMIME** — attachment handling: list parts with type/size/name first, extract with unique names, no overwrite, path-traversal defence, recursion limits; tnef for winmail.dat containers; reformime as a stdin/stdout MIME transformer seam; alterMIME for the inverse operation — strip the payload, keep the message. These parsers are security-critical; their CVE histories say so.

## Relationship to tam-clif phases
- PH03 (MIME/filters, done) — external `[filters]` pipeline with bounds is the settled shape.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/inflex/alterMIME>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: alterMIME).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Maildir tools / address book.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Search sources only; licence conflict BSD vs custom flagged partial.
