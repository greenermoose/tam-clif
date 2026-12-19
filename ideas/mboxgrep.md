# Ideas from mboxgrep
## What it is
- **What it is:** Non-interactive scan of mailbox formats for POSIX/PCRE regex matches; select-and-output messages rather than just counting.
- **Principal developer:** Daniel Spiljar.
- **Language:** C. **Licence:** GPL-2.0-or-later.
- **Status:** Maintained revival; 0.7.13 (2024 in FreeBSD port). **Platform:** Linux; BSD; Solaris (SourceForge listing).
- **Source:** <https://github.com/dspiljar/mboxgrep>
- **Catalogue category:** `maildir-tools-addressbook` (see `linux-email-programs-research-2026-12-19.md`, § Maildir tools / address book).

## Ideas worth taking
### 1. Non-interactive scan of mailbox formats for POSIX/PCRE regex matches — `consider`
- Non-interactive scan of mailbox formats for POSIX/PCRE regex matches.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Select-and-output messages rather than just counting — `consider`
- select-and-output messages rather than just counting.
### 3. Tamlinux relevance — `consider`
- Tiny C selector fits <5ms/<3MB utility ethos; pattern-select as pipe stage. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 4. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **grepmail**, **mboxgrep**, **archivemail** — index-free search over mbox/Maildir (including compressed and HTML-as-rendered), a tiny C selector, and retention/compress/delete by age. archivemail is Python-2-era and unmaintained, but the retention lesson stands: dry-run, verify before delete. grepmail's `anonymize_mailbox` for bug reports is a feature worth copying.

## Relationship to tam-clif phases
- PH04 (threading/search, done) — reconcile any new idea against what landed; do not re-propose it.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/dspiljar/mboxgrep>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: mboxgrep).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Maildir tools / address book.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Repo via Gentoo SRC_URI and git.datatipp.se mirror; primary site mboxgrep.org not opened; partial.
