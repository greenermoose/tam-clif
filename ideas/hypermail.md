# Ideas from Hypermail
## What it is
- **What it is:** mbox to cross-referenced HTML archive: author/subject/date/thread indexes, attachment display, incremental addition, HTML5/accessibility and CSP guidance; explicit security warning on SSI/XSS/PHP attachments.
- **Principal developer:** Tom Gruber (original Lisp); Kevin Hughes (C rewrite); hypermail-project maintainers.
- **Language:** C. **Licence:** GPL-3.0 (GitHub; some contrib files differ).
- **Status:** Active, low-maintenance; 3.0.x development, 2.4.2 reported Oct 2026. **Platform:** Linux; Unix; portable C.
- **Source:** <https://github.com/hypermail-project/hypermail>
- **Catalogue category:** `maildir-tools-addressbook` (see `linux-email-programs-research-2026-12-19.md`, § Maildir tools / address book).

## Ideas worth taking
### 1. Mbox to cross-referenced HTML archive: author/subject/date/thread indexes, attachment disp… — `consider`
- mbox to cross-referenced HTML archive: author/subject/date/thread indexes, attachment display, incremental addition, HTML5/accessibility and CSP guidance.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Explicit security warning on SSI/XSS/PHP attachments — `consider`
- explicit security warning on SSI/XSS/PHP attachments.
### 3. Tamlinux relevance — `consider`
- Best safety material: generated HTML from mail is untrusted content - disable SSI/scripts, allowlist attachments, set CSP. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 4. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **MHonArc** and **Hypermail** — mail-to-HTML archiving, with Hypermail's README warning as the clearest statement that mail-generated HTML is untrusted (SSI/XSS/PHP): allowlist attachment types, add a CSP, least privilege. A Tamlinux "export to HTML" must escape and treat embedded HTML as data.

## Relationship to tam-clif phases
- PH04 (threading/search, done) — reconcile any new idea against what landed; do not re-propose it.
- PH03 (MIME/filters, done) — external `[filters]` pipeline with bounds is the settled shape.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/hypermail-project/hypermail>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: Hypermail).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Maildir tools / address book.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Primary repo README opened.
