# Ideas from grepmail
## What it is
- **What it is:** Regex/date/size/logical search over mbox and Maildir incl. gzip/bzip2/lzip/xz and tar archives; outputs matching mail as mbox; HTML parts searched as rendered text via HTML::Parser; anonymize_mailbox helper.
- **Principal developer:** David Coppit.
- **Language:** Perl. **Licence:** GPL (version not stated in README; partial).
- **Status:** Active; CPAN 5.3300 seen; copyright to 2026 in README. **Platform:** Linux; Unix; Windows (partial).
- **Source:** <https://github.com/coppit/grepmail>
- **Catalogue category:** `maildir-tools-addressbook` (see `linux-email-programs-research-2026-12-19.md`, § Maildir tools / address book).

## Ideas worth taking
### 1. Regex/date/size/logical search over mbox and Maildir incl. gzip/bzip2/lzip/xz and tar arch… — `consider`
- Regex/date/size/logical search over mbox and Maildir incl. gzip/bzip2/lzip/xz and tar archives.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Outputs matching mail as mbox — `consider`
- outputs matching mail as mbox.
### 3. HTML parts searched as rendered text via HTML::Parser — `consider`
- HTML parts searched as rendered text via HTML::Parser.
### 4. Anonymize_mailbox helper — `consider`
- anonymize_mailbox helper.
### 5. Tamlinux relevance — `consider`
- Search without an index; compressed-archive search suits Sustainable Practice old-mail rescue; anonymizer is a good bug-report idea. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 6. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **grepmail**, **mboxgrep**, **archivemail** — index-free search over mbox/Maildir (including compressed and HTML-as-rendered), a tiny C selector, and retention/compress/delete by age. archivemail is Python-2-era and unmaintained, but the retention lesson stands: dry-run, verify before delete. grepmail's `anonymize_mailbox` for bug reports is a feature worth copying.

## Relationship to tam-clif phases
- PH04 (threading/search, done) — reconcile any new idea against what landed; do not re-propose it.
- PH03 (MIME/filters, done) — external `[filters]` pipeline with bounds is the settled shape.
- PH06 (async, ex-commands, binds.ini, help bar, planned) — main home for UI/command ideas.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/coppit/grepmail>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: grepmail).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Maildir tools / address book.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Primary repo opened; licence version partial.
