# Ideas from w3m
## What it is
- **What it is:** Text browser/pager rendering HTML tables/frames without JavaScript/CSS; -dump to plain text at a chosen width, -T text/html, -m internet-message mode, own mailcap for external viewers.
- **Principal developer:** Akinori Ito; tats fork; newer rkta fork reported (partial).
- **Language:** C. **Licence:** MIT.
- **Status:** Maintained forks; 0.5.3+git packaged. **Platform:** Linux; Unix; macOS.
- **Source:** <https://github.com/tats/w3m>
- **Catalogue category:** `maildir-tools-addressbook` (see `linux-email-programs-research-2026-12-19.md`, § Maildir tools / address book).

## Ideas worth taking
### 1. Text browser/pager rendering HTML tables/frames without JavaScript/CSS — `consider`
- Text browser/pager rendering HTML tables/frames without JavaScript/CSS.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. -dump to plain text at a chosen width, -T text/html, -m internet-message mode, own mailcap… — `consider`
- -dump to plain text at a chosen width, -T text/html, -m internet-message mode, own mailcap for external viewers.
### 3. Tamlinux relevance — `consider`
- HTML mail renderer candidate: dump-to-text with links numbered, no JS, explicit mailcap; still a parser of hostile HTML so sandbox/width/charset handling matters. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 4. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **w3m** — the safe end of HTML rendering: text dump, no JavaScript, tables rendered to plain text, its own mailcap. Still a C parser of hostile HTML; charset/width handling and external-viewer invocation are attack surface.

## Relationship to tam-clif phases
- PH03 (MIME/filters, done) — external `[filters]` pipeline with bounds is the settled shape.
- PH06 (async, ex-commands, binds.ini, help bar, planned) — main home for UI/command ideas.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/tats/w3m>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: w3m).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Maildir tools / address book.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Manpages/package metadata via search; fork status partial.
