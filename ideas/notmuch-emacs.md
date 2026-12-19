# Ideas from notmuch-emacs
## What it is
- **What it is:** Tag-and-search instead of folders; thread view; saved searches; FCC filing by rule; maildir/mh indexed in Xapian.
- **Principal developer:** Carl Worth (notmuch origin); David Bremner and notmuch contributors (Emacs interface authors not individually verified).
- **Language:** Emacs Lisp (interface); C (libnotmuch core, not verified here). **Licence:** GPL-3.0-or-later.
- **Status:** Active as of 2026-12-19 (packaged in Arch/Alpine/BSD ports). **Platform:** GNU Emacs on Linux/macOS/BSD; Windows via WSL per package excerpts.
- **Source:** <https://git.notmuchmail.org/git/notmuch>
- **Catalogue category:** `editor-embedded` (see `linux-email-programs-research-2026-12-19.md`, § Editor-embedded).

## Ideas worth taking
### 1. Tag-and-search instead of folders — `consider`
- Tag-and-search instead of folders.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Thread view — `consider`
- thread view.
### 3. Saved searches — `consider`
- saved searches.
### 4. FCC filing by rule — `consider`
- FCC filing by rule.
### 5. Maildir/mh indexed in Xapian — `consider`
- maildir/mh indexed in Xapian.
### 6. Tamlinux relevance — `consider`
- Tags as first-class visible state echoes Fred's applied-tags need; saved-search folders; indexer/UI split. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 7. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **mu4e** (over mu) and **notmuch-emacs** (over notmuch) — saved searches and bookmarks presented as folders, mark-then-execute batching, compose in the editor with the full text toolchain available. These are the search-first idea with the best compose story in the catalog.

## Relationship to tam-clif phases
- PH04 (threading/search, done) — reconcile any new idea against what landed; do not re-propose it.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **Assuming tam-clif must live inside an editor — `reject`.** The editor is delegated (`$EDITOR` handoff, PH05); editor modes are lessons in threading/search UX, not a host requirement.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://git.notmuchmail.org/git/notmuch>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: notmuch-emacs).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Editor-embedded.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial verification: interface-specific authorship and core language not verified from primary source in this slice.
