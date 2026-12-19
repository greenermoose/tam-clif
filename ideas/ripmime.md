# Ideas from ripMIME
## What it is
- **What it is:** Extracts attachments even from broken/multiple-MUA MIME; nested/RFC822, uuencode, quoted-printable, TNEF and OLE (ripOLE) in one pipeline tool; filename filtering/normalisation; recursion/CPU limits reported.
- **Principal developer:** Paul L. Daniels.
- **Language:** C. **Licence:** BSD-style / custom (partial; GitHub licence NOASSERTION).
- **Status:** Low activity; 1.4.1.0 (2022 reported). **Platform:** Linux; Unix; macOS.
- **Source:** <https://github.com/inflex/ripMIME>
- **Catalogue category:** `maildir-tools-addressbook` (see `linux-email-programs-research-2026-12-19.md`, § Maildir tools / address book).

## Ideas worth taking
### 1. Extracts attachments even from broken/multiple-MUA MIME — `consider`
- Extracts attachments even from broken/multiple-MUA MIME.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Nested/RFC822, uuencode, quoted-printable, TNEF and OLE (ripOLE) in one pipeline tool — `consider`
- nested/RFC822, uuencode, quoted-printable, TNEF and OLE (ripOLE) in one pipeline tool.
### 3. Filename filtering/normalisation — `consider`
- filename filtering/normalisation.
### 4. Recursion/CPU limits reported — `consider`
- recursion/CPU limits reported.
### 5. Tamlinux relevance — `consider`
- Hostile-attachment extraction must be a sandboxed, no-overwrite, unique-names step, never auto-open. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 6. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **ripMIME**, **tnef**, **reformime**, **alterMIME** — attachment handling: list parts with type/size/name first, extract with unique names, no overwrite, path-traversal defence, recursion limits; tnef for winmail.dat containers; reformime as a stdin/stdout MIME transformer seam; alterMIME for the inverse operation — strip the payload, keep the message. These parsers are security-critical; their CVE histories say so.

## Relationship to tam-clif phases
- PH03 (MIME/filters, done) — external `[filters]` pipeline with bounds is the settled shape.
- PH06 (async, ex-commands, binds.ini, help bar, planned) — main home for UI/command ideas.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/inflex/ripMIME>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: ripMIME).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Maildir tools / address book.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Primary repo opened; licence exact terms partial.
