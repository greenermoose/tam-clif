# Ideas from procmail
## What it is
- **What it is:** Recipes sort/forward/transform/discard on delivery; formail companion; locking and worst-case delivery design; procmailrc explicitly not GPL by author interpretation.
- **Principal developer:** Stephen R. van den Berg; Philip Guenther.
- **Language:** C. **Licence:** GPL-2.0-or-later OR Artistic-1.0.
- **Status:** Historical, revived maintenance; 3.24 (2022) latest seen as of 2026-12-19. **Platform:** POSIX; Unix-like.
- **Source:** <https://github.com/BuGlessRB/procmail/>
- **Catalogue category:** `sync-fetch-filter-send` (see `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send).

## Ideas worth taking
### 1. Recipes sort/forward/transform/discard on delivery — `consider`
- Recipes sort/forward/transform/discard on delivery.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Formail companion — `consider`
- formail companion.
### 3. Locking and worst-case delivery design — `consider`
- locking and worst-case delivery design.
### 4. Procmailrc explicitly not GPL by author interpretation — `consider`
- procmailrc explicitly not GPL by author interpretation.
### 5. Tamlinux relevance — `consider`
- Recipe language power vs unreadability/security pitfalls: lesson for any Tamlinux filter DSL, prefer visible testable rules. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 6. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Filter owner:** **procmail**/**maildrop**/**fdm** rules at delivery time, **imapfilter** rules on the server before anything downloads, **bogofilter** as a trainable pipe stage. Three places to filter, with different bandwidth and visibility trade-offs. imapfilter is also the Lua data point: Lua as configuration *and* extension language, with Lua 5.5 listed among supported versions — directly checkable against Fred's Lua 5.5-written-5.4-compatible rule.

## Relationship to tam-clif phases
- PH03 (MIME/filters, done) — external `[filters]` pipeline with bounds is the settled shape.
- PH06 (async, ex-commands, binds.ini, help bar, planned) — main home for UI/command ideas.
- PH07 (PGP via external `gpg`, planned) — never embed a crypto stack.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **A second, competing sync/send owner — `reject` unless it replaces a settled choice.** `mbsync` + `msmtp` + `tam-ring access` are already decided; new tools must show a distinct job, not duplicate them.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/BuGlessRB/procmail/>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: procmail).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Primary GitHub repo opened; not run-tested.
