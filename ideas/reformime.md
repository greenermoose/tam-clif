# Ideas from reformime (maildrop tools)
## What it is
- **What it is:** Reformat/inspect MIME from stdin: extract parts, decode, parse DSN (RFC 3464), rebuild messages; companion reformail for headers; maildrop itself is slice D.
- **Principal developer:** Sam Varshavchik (Courier/maildrop).
- **Language:** C++ (partial). **Licence:** GPL-3.0 with OpenSSL exception (maildrop package copyright).
- **Status:** Active as part of Courier/maildrop (4.0.5 in OpenBSD ports). **Platform:** Linux; Unix.
- **Source:** <https://github.com/svarshavchik/courier.git>
- **Catalogue category:** `maildir-tools-addressbook` (see `linux-email-programs-research-2026-12-19.md`, § Maildir tools / address book).

## Ideas worth taking
### 1. Reformat/inspect MIME from stdin: extract parts, decode, parse DSN (RFC 3464), rebuild mes… — `consider`
- Reformat/inspect MIME from stdin: extract parts, decode, parse DSN (RFC 3464), rebuild messages.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Companion reformail for headers — `consider`
- companion reformail for headers.
### 3. Maildrop itself is slice D — `consider`
- maildrop itself is slice D.
### 4. Tamlinux relevance — `consider`
- A stdin/stdout MIME transformer is the right seam between delivery, display and attachment handling. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 5. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **ripMIME**, **tnef**, **reformime**, **alterMIME** — attachment handling: list parts with type/size/name first, extract with unique names, no overwrite, path-traversal defence, recursion limits; tnef for winmail.dat containers; reformime as a stdin/stdout MIME transformer seam; alterMIME for the inverse operation — strip the payload, keep the message. These parsers are security-critical; their CVE histories say so.

## Relationship to tam-clif phases
- PH03 (MIME/filters, done) — external `[filters]` pipeline with bounds is the settled shape.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/svarshavchik/courier.git>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: reformime (maildrop tools)).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Maildir tools / address book.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial: manpage and package copyright via search; repo is Courier monorepo, language not directly verified.
