# Ideas from MHonArc
## What it is
- **What it is:** Convert MH folders/mbox/news to HTML archives with indexes, threading and MIME handling; also single message to HTML; resource-file customisation.
- **Principal developer:** Earl Hood.
- **Language:** Perl. **Licence:** GPL-2.0-or-later.
- **Status:** Dormant; 2.6.19-era, docs from 2011. **Platform:** Any Perl system (partial).
- **Source:** No public repo found
- **Catalogue category:** `maildir-tools-addressbook` (see `linux-email-programs-research-2026-12-19.md`, § Maildir tools / address book).

## Ideas worth taking
### 1. Convert MH folders/mbox/news to HTML archives with indexes, threading and MIME handling — `consider`
- Convert MH folders/mbox/news to HTML archives with indexes, threading and MIME handling.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Also single message to HTML — `consider`
- also single message to HTML.
### 3. Resource-file customisation — `consider`
- resource-file customisation.
### 4. Tamlinux relevance — `consider`
- Mail-to-HTML archive must escape message HTML/headers; useful for publishing list archives, risky as a reader. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 5. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **MHonArc** and **Hypermail** — mail-to-HTML archiving, with Hypermail's README warning as the clearest statement that mail-generated HTML is untrusted (SSI/XSS/PHP): allowlist attachment types, add a CSP, least privilege. A Tamlinux "export to HTML" must escape and treat embedded HTML as data.

## Relationship to tam-clif phases
- PH04 (threading/search, done) — reconcile any new idea against what landed; do not re-propose it.
- PH03 (MIME/filters, done) — external `[filters]` pipeline with bounds is the settled shape.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source: No public repo found (no public repository recorded in the catalogue; verify before relying on any detail).
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: MHonArc).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Maildir tools / address book.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Project FAQ/manpage via search; no repo found; partial.
