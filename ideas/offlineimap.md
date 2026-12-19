# Ideas from OfflineIMAP / OfflineIMAP3
## What it is
- **What it is:** IMAP to local Maildir two-way sync; pythonfile hooks and lambda folder filters; own backup independent of provider; OfflineIMAP3 is the Python 3 successor and the Python 2 repo is legacy.
- **Principal developer:** OfflineIMAP contributors (principal not verified in sources opened).
- **Language:** Python 3 (OfflineIMAP3); Python 2 legacy. **Licence:** GPL-2.0-or-later.
- **Status:** Maintained Python 3 line as of 2026-12-19; Python 2 line legacy. **Platform:** Linux; BSD; Unix-like; Cygwin.
- **Source:** <http://github.com/OfflineIMAP/offlineimap3>
- **Catalogue category:** `sync-fetch-filter-send` (see `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send).

## Ideas worth taking
### 1. IMAP to local Maildir two-way sync — `consider`
- IMAP to local Maildir two-way sync.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Pythonfile hooks and lambda folder filters — `consider`
- pythonfile hooks and lambda folder filters.
### 3. Own backup independent of provider — `consider`
- own backup independent of provider.
### 4. OfflineIMAP3 is the Python 3 successor and the Python 2 repo is legacy — `consider`
- OfflineIMAP3 is the Python 3 successor and the Python 2 repo is legacy.
### 5. Tamlinux relevance — `consider`
- Shows scriptable sync policy in a general language vs mbsync declarative channels; heavier runtime on old laptops. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 6. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Sync owner:** **isync/mbsync** or **OfflineIMAP/OfflineIMAP3** owns IMAP↔Maildir state (UID mapping, deletions, flag propagation, partial mirrors). mbsync's design points worth stealing: UID-based identification so conflicts cannot occur, one local text state file per mailbox pair protected against concurrent processes, and mailboxes safely modifiable while sync runs — which is what lets reader, indexer, and syncer coexist without a lock-step daemon.

## Relationship to tam-clif phases
- PH03 (MIME/filters, done) — external `[filters]` pipeline with bounds is the settled shape.
- PH06 (async, ex-commands, binds.ini, help bar, planned) — main home for UI/command ideas.
- Settled delegation (2026-11-29): `mbsync` syncs, `msmtp` sends, `tam-ring access` supplies credentials; PH06.6 covers setup assets.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **A second, competing sync/send owner — `reject` unless it replaces a settled choice.** `mbsync` + `msmtp` + `tam-ring access` are already decided; new tools must show a distinct job, not duplicate them.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <http://github.com/OfflineIMAP/offlineimap3>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: OfflineIMAP / OfflineIMAP3).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): PARTIAL: principal developer not verified; repo README opened; not run-tested.
