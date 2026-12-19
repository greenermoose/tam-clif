# Ideas from mairix
## What it is
- **What it is:** Word-based incremental index over Maildir/MH/MMDF/mbox (and IMAP in some builds); search materialises a match folder of symlinks/copies other MUAs can open; message scanned once in index lifetime (claim).
- **Principal developer:** Richard P. Curnow (original); Kim Vandry (maintainer since 2017).
- **Language:** C. **Licence:** GPL-2.0.
- **Status:** Maintained, slow-moving; packaged in Arch Extra in 2026. **Platform:** Linux/Unix-like.
- **Source:** <https://github.com/vandry/mairix>
- **Catalogue category:** `search-index-tag` (see `linux-email-programs-research-2026-12-19.md`, § Search / index / tag).

## Ideas worth taking
### 1. Word-based incremental index over Maildir/MH/MMDF/mbox (and IMAP in some builds) — `consider`
- Word-based incremental index over Maildir/MH/MMDF/mbox (and IMAP in some builds).
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Search materialises a match folder of symlinks/copies other MUAs can open — `consider`
- search materialises a match folder of symlinks/copies other MUAs can open.
### 3. Message scanned once in index lifetime (claim) — `consider`
- message scanned once in index lifetime (claim).
### 4. Tamlinux relevance — `consider`
- Virtual-folder-by-symlink bridge lets folder MUAs use search; tiny single-purpose indexer fits old hardware. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 5. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **mairix** — a much smaller word index that materialises search results as a match folder of symlinks, bridging search back into folder-based tools.

## Relationship to tam-clif phases
- PH04 (threading/search, done) — reconcile any new idea against what landed; do not re-propose it.
- Settled delegation (2026-11-29): `mbsync` syncs, `msmtp` sends, `tam-ring access` supplies credentials; PH06.6 covers setup assets.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **A hard index dependency (Xapian/notmuch/SQLite) in the core binary — `reject`.** External or optional only; mail files remain the truth and the index a rebuildable cache.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/vandry/mairix>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: mairix).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Search / index / tag.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial: C inferred from source filenames; IMAP/TLS caveat from distro notes; not run-tested.
