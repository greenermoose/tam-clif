# Ideas from mu4e
## What it is
- **What it is:** Search-first Maildir client: Xapian index (mu) + Emacs front end; bookmarks/queries as folders; marks then execute; contexts for multiple accounts.
- **Principal developer:** Dirk-Jan C. Binnema and contributors.
- **Language:** Emacs Lisp (mu4e); C++ (mu indexer). **Licence:** GPL-3.0-or-later.
- **Status:** Active as of 2026-12-19. **Platform:** GNU Emacs on Unix-like systems; Windows experimental per mu docs excerpt.
- **Source:** <https://github.com/djcb/mu>
- **Catalogue category:** `editor-embedded` (see `linux-email-programs-research-2026-12-19.md`, § Editor-embedded).

## Ideas worth taking
### 1. Search-first Maildir client: Xapian index (mu) + Emacs front end — `consider`
- Search-first Maildir client: Xapian index (mu) + Emacs front end.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Bookmarks/queries as folders — `consider`
- bookmarks/queries as folders.
### 3. Marks then execute — `consider`
- marks then execute.
### 4. Contexts for multiple accounts — `consider`
- contexts for multiple accounts.
### 5. Tamlinux relevance — `consider`
- Strong model: fast local index + query-as-folder + mark/execute batching; separate indexer from UI (cf. slice A notmuch/alot). Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 6. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **mu4e** (over mu) and **notmuch-emacs** (over notmuch) — saved searches and bookmarks presented as folders, mark-then-execute batching, compose in the editor with the full text toolchain available. These are the search-first idea with the best compose story in the catalog.

## Relationship to tam-clif phases
- PH04 (threading/search, done) — reconcile any new idea against what landed; do not re-propose it.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **Assuming tam-clif must live inside an editor — `reject`.** The editor is delegated (`$EDITOR` handoff, PH05); editor modes are lessons in threading/search UX, not a host requirement.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/djcb/mu>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: mu4e).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Editor-embedded.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Search excerpts from project/GitHub mirror and LinuxLinks; nothing run-tested.
