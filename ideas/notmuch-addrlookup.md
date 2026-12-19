# Ideas from notmuch-addrlookup
## What it is
- **What it is:** Address completion from notmuch index: people exchanged mail with, most-used first; searches To/Cc/Bcc/From; mutt-compatible output format; small C tool on libnotmuch+GLib.
- **Principal developer:** Adrian Perez de Castro.
- **Language:** C. **Licence:** MIT.
- **Status:** Maintained, slow-moving. **Platform:** Linux; macOS.
- **Source:** <https://github.com/aperezdc/notmuch-addrlookup-c>
- **Catalogue category:** `search-index-tag` (see `linux-email-programs-research-2026-12-19.md`, § Search / index / tag).

## Ideas worth taking
### 1. Address completion from notmuch index: people exchanged mail with, most-used first — `consider`
- Address completion from notmuch index: people exchanged mail with, most-used first.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Searches To/Cc/Bcc/From — `consider`
- searches To/Cc/Bcc/From.
### 3. Mutt-compatible output format — `consider`
- mutt-compatible output format.
### 4. Small C tool on libnotmuch+GLib — `consider`
- small C tool on libnotmuch+GLib.
### 5. Tamlinux relevance — `consider`
- Tiny single-purpose index consumer; frequency ordering; compatibility output formats matter. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 6. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **maildir-rank-addr** and **notmuch-addrlookup** — addresses derived from the mail itself, ranked by frequency/recency/role, emitted as plain TSV/grep-able text or mutt-query output. No contacts silo required to start. (notmuch-addrlookup's licence is in conflict between sources — MIT vs GPL-3+; verify before reuse.).

## Relationship to tam-clif phases
- PH04 (threading/search, done) — reconcile any new idea against what landed; do not re-propose it.
- No current phase — address-book/calendar federation is an open question in the research report, not PH05–PH07 scope by default.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **A hard index dependency (Xapian/notmuch/SQLite) in the core binary — `reject`.** External or optional only; mail files remain the truth and the index a rebuildable cache.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/aperezdc/notmuch-addrlookup-c>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: notmuch-addrlookup).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Search / index / tag.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial: licence conflict in sources (MIT in Debian/Nix, GPL-3+ in MacPorts) - verify before reuse; not run-tested.
