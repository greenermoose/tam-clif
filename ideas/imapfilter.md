# Ideas from imapfilter
## What it is
- **What it is:** Server-side IMAP search then delete/copy/move/flag across mailboxes/servers; Lua is both config and extension language; no local Maildir needed.
- **Principal developer:** Eleftherios Chatzimparmpas (lefcha).
- **Language:** C; Lua (configuration/extension). **Licence:** MIT/X11.
- **Status:** Active as of 2026-12-19; 2.8.7 seen. **Platform:** Linux; Unix-like; macOS.
- **Source:** <https://github.com/lefcha/imapfilter>
- **Catalogue category:** `sync-fetch-filter-send` (see `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send).

## Ideas worth taking
### 1. Server-side IMAP search then delete/copy/move/flag across mailboxes/servers — `consider`
- Server-side IMAP search then delete/copy/move/flag across mailboxes/servers.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Lua is both config and extension language — `consider`
- Lua is both config and extension language.
### 3. No local Maildir needed — `consider`
- no local Maildir needed.
### 4. Tamlinux relevance — `consider`
- Directly relevant to Fred Lua rule: check Lua 5.5/5.4-compatible scripting seam for filters; filtering on server avoids syncing junk. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 5. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Filter owner:** **procmail**/**maildrop**/**fdm** rules at delivery time, **imapfilter** rules on the server before anything downloads, **bogofilter** as a trainable pipe stage. Three places to filter, with different bandwidth and visibility trade-offs. imapfilter is also the Lua data point: Lua as configuration *and* extension language, with Lua 5.5 listed among supported versions — directly checkable against Fred's Lua 5.5-written-5.4-compatible rule.

## Relationship to tam-clif phases
- PH04 (threading/search, done) — reconcile any new idea against what landed; do not re-propose it.
- PH03 (MIME/filters, done) — external `[filters]` pipeline with bounds is the settled shape.
- Settled delegation (2026-11-29): `mbsync` syncs, `msmtp` sends, `tam-ring access` supplies credentials; PH06.6 covers setup assets.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **A second, competing sync/send owner — `reject` unless it replaces a settled choice.** `mbsync` + `msmtp` + `tam-ring access` are already decided; new tools must show a distinct job, not duplicate them.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/lefcha/imapfilter>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: imapfilter).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Search-verified repo/licence/Lua versions incl. 5.5; not run-tested.
