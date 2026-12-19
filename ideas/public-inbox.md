# Ideas from public-inbox
## What it is
- **What it is:** Mailing-list archive as git repos (v2 epochs ~1GB, all.git alternates); Xapian search shards + SQLite overview/threading, indexes rebuildable from git; HTTP/NNTP/IMAP read-only serving; permalinks by Message-ID; patch workflow archive (lore).
- **Principal developer:** Eric Wong.
- **Language:** Perl. **Licence:** AGPL-3.0-or-later.
- **Status:** Active/maintained; powers lore.kernel.org. **Platform:** Linux/Unix-like server.
- **Source:** <https://80x24.org/public-inbox.git>
- **Catalogue category:** `search-index-tag` (see `linux-email-programs-research-2026-12-19.md`, § Search / index / tag).

## Ideas worth taking
### 1. Mailing-list archive as git repos (v2 epochs ~1GB, all.git alternates) — `consider`
- Mailing-list archive as git repos (v2 epochs ~1GB, all.git alternates).
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Xapian search shards + SQLite overview/threading, indexes rebuildable from git — `consider`
- Xapian search shards + SQLite overview/threading, indexes rebuildable from git.
### 3. HTTP/NNTP/IMAP read-only serving — `consider`
- HTTP/NNTP/IMAP read-only serving.
### 4. Permalinks by Message-ID — `consider`
- permalinks by Message-ID.
### 5. Patch workflow archive (lore) — `consider`
- patch workflow archive (lore).
### 6. Tamlinux relevance — `consider`
- Archive-as-git + derived index split; mirror = git fetch; Message-ID as durable address. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 7. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **public-inbox** and **lei** — mailing-list archives as git repositories, Message-ID permalinks, and local search over fetched mail. Message-ID as a durable handle is the transferable idea.

## Relationship to tam-clif phases
- PH04 (threading/search, done) — reconcile any new idea against what landed; do not re-propose it.
- PH07 (git-patch workflow, planned) — `:pipe git am` pattern, bounded child output.
- Settled delegation (2026-11-29): `mbsync` syncs, `msmtp` sends, `tam-ring access` supplies credentials; PH06.6 covers setup assets.
- No current phase — address-book/calendar federation is an open question in the research report, not PH05–PH07 scope by default.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **A hard index dependency (Xapian/notmuch/SQLite) in the core binary — `reject`.** External or optional only; mail files remain the truth and the index a rebuildable cache.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://80x24.org/public-inbox.git>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: public-inbox).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Search / index / tag.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial: language mix beyond Perl not verified; design from format docs/LWN; not run-tested.
