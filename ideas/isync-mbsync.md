# Ideas from isync / mbsync
## What it is
- **What it is:** Two-way IMAP-Maildir sync by UID; one state file per mailbox pair; partial mirrors; trash-before-delete; pipelining (upstream speed claim, unbenchmarked); mailboxes modifiable while syncing.
- **Principal developer:** Oswald Buddenhagen (originally Michael R. Elkins).
- **Language:** C. **Licence:** GPL-2.0-or-later with OpenSSL linking exception.
- **Status:** Active as of 2026-12-19; SourceForge master commits in 2025-2026 seen. **Platform:** Linux; BSD; Unix-like.
- **Source:** <https://sourceforge.net/p/isync/isync/ci/master/tree/>
- **Catalogue category:** `sync-fetch-filter-send` (see `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send).

## Ideas worth taking
### 1. Two-way IMAP-Maildir sync by UID — `adopt`
- Two-way IMAP-Maildir sync by UID.
- Verdict reason: already the settled delegation choice in ROADMAP.md (2026-11-29); core binary stays local-first and delegates to it.
### 2. One state file per mailbox pair — `consider`
- one state file per mailbox pair.
### 3. Partial mirrors — `consider`
- partial mirrors.
### 4. Trash-before-delete — `consider`
- trash-before-delete.
### 5. Pipelining (upstream speed claim, unbenchmarked) — `consider`
- pipelining (upstream speed claim, unbenchmarked).
### 6. Mailboxes modifiable while syncing — `consider`
- mailboxes modifiable while syncing.
### 7. Tamlinux relevance — `consider`
- Reference model for a separate offline-sync owner: MUA reads Maildir, syncer owns network state; small C tool fits old hardware. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 8. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Sync owner:** **isync/mbsync** or **OfflineIMAP/OfflineIMAP3** owns IMAP↔Maildir state (UID mapping, deletions, flag propagation, partial mirrors). mbsync's design points worth stealing: UID-based identification so conflicts cannot occur, one local text state file per mailbox pair protected against concurrent processes, and mailboxes safely modifiable while sync runs — which is what lets reader, indexer, and syncer coexist without a lock-step daemon.

## Relationship to tam-clif phases
- Settled delegation (2026-11-29): `mbsync` syncs, `msmtp` sends, `tam-ring access` supplies credentials; PH06.6 covers setup assets.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **A second, competing sync/send owner — `reject` unless it replaces a settled choice.** `mbsync` + `msmtp` + `tam-ring access` are already decided; new tools must show a distinct job, not duplicate them.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://sourceforge.net/p/isync/isync/ci/master/tree/>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: isync / mbsync).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Primary SourceForge repo opened 2026-12-19; not run-tested.
