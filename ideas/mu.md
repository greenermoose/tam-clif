# Ideas from mu
## What it is
- **What it is:** Maildir-only indexer into Xapian; custom query language over fields/body/flags/tags; CLI tools for find/view/extract/contacts; Guile bindings (mu-scm); mu4e is separate slice.
- **Principal developer:** Dirk-Jan C. Binnema.
- **Language:** C++. **Licence:** GPL-3.0-or-later.
- **Status:** Active (1.14 series on master per README snippet). **Platform:** Linux/Unix-like.
- **Source:** <https://github.com/djcb/mu>
- **Catalogue category:** `search-index-tag` (see `linux-email-programs-research-2026-12-19.md`, § Search / index / tag).

## Ideas worth taking
### 1. Maildir-only indexer into Xapian — `consider`
- Maildir-only indexer into Xapian.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Custom query language over fields/body/flags/tags — `consider`
- custom query language over fields/body/flags/tags.
### 3. CLI tools for find/view/extract/contacts — `consider`
- CLI tools for find/view/extract/contacts.
### 4. Guile bindings (mu-scm) — `consider`
- Guile bindings (mu-scm).
### 5. Mu4e is separate slice — `consider`
- mu4e is separate slice.
### 6. Tamlinux relevance — `consider`
- Alternative indexer core; scripting bindings idea for Lua seam; contacts from index. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 7. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **notmuch** and **mu** — one Maildir pool, Xapian index, tags and fielded queries (`from:`/`tag:`/`date:`) instead of folders; CLI plus library plus hooks, with alot/aerc/Emacs/mu4e as replaceable front ends. The mail files are the truth; the index is a rebuildable cache. Backup means backing up mail, not the index.

## Relationship to tam-clif phases
- PH04 (threading/search, done) — reconcile any new idea against what landed; do not re-propose it.
- No current phase — address-book/calendar federation is an open question in the research report, not PH05–PH07 scope by default.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **A hard index dependency (Xapian/notmuch/SQLite) in the core binary — `reject`.** External or optional only; mail files remain the truth and the index a rebuildable cache.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/djcb/mu>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: mu).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Search / index / tag.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Verified developer/language/licence/repo from search snippets of upstream README/manpages; not run-tested.
