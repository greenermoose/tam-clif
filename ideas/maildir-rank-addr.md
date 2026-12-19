# Ideas from maildir-rank-addr
## What it is
- **What it is:** Ranked addressbook generated from local mail: classify by header role (sent-to > cc > from), rank by frequency+recency, most frequent display name; TSV output grepped by aerc/mutt completion.
- **Principal developer:** Bence Ferdinandy.
- **Language:** Go. **Licence:** MIT.
- **Status:** Maintained; packaged (Alpine/AUR). **Platform:** Linux/Unix-like.
- **Source:** <https://github.com/ferdinandyb/maildir-rank-addr>
- **Catalogue category:** `search-index-tag` (see `linux-email-programs-research-2026-12-19.md`, § Search / index / tag).

## Ideas worth taking
### 1. Ranked addressbook generated from local mail: classify by header role (sent-to > cc > from… — `consider`
- Ranked addressbook generated from local mail: classify by header role (sent-to > cc > from), rank by frequency+recency, most frequent display name.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. TSV output grepped by aerc/mutt completion — `consider`
- TSV output grepped by aerc/mutt completion.
### 3. Tamlinux relevance — `consider`
- Address completion derived from mail itself, no separate contacts silo; plain TSV + grep interface. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 4. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **maildir-rank-addr** and **notmuch-addrlookup** — addresses derived from the mail itself, ranked by frequency/recency/role, emitted as plain TSV/grep-able text or mutt-query output. No contacts silo required to start. (notmuch-addrlookup's licence is in conflict between sources — MIT vs GPL-3+; verify before reuse.).

## Relationship to tam-clif phases
- No current phase — address-book/calendar federation is an open question in the research report, not PH05–PH07 scope by default.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **A hard index dependency (Xapian/notmuch/SQLite) in the core binary — `reject`.** External or optional only; mail files remain the truth and the index a rebuildable cache.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/ferdinandyb/maildir-rank-addr>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: maildir-rank-addr).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Search / index / tag.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Verified from README/package snippets; speed comparisons are author claims; not run-tested.
