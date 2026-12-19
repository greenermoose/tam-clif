# Ideas from Pine
## What it is
- **What it is:** Menu-driven novice-friendly TUI; Pico editor born from its composer; roles/collections later in Alpine lineage; IMAP focus.
- **Principal developer:** University of Washington (Laurence Lundblade among original authors per excerpt).
- **Language:** C (not verified from primary source - flagged). **Licence:** Freeware/source-available UW licence; modified redistribution barred from 3.92 per secondary source.
- **Status:** Discontinued; replaced by Alpine (slice A). **Platform:** Unix; PC-Pine for DOS/Windows historically.
- **Source:** No public repo found
- **Catalogue category:** `historical` (see `linux-email-programs-research-2026-12-19.md`, § Historical / influential).

## Ideas worth taking
### 1. Menu-driven novice-friendly TUI — `consider`
- Menu-driven novice-friendly TUI.
- Verdict reason: as a historical lesson only; revival or compatibility is not proposed.
### 2. Pico editor born from its composer — `consider`
- Pico editor born from its composer.
### 3. Roles/collections later in Alpine lineage — `consider`
- roles/collections later in Alpine lineage.
### 4. IMAP focus — `consider`
- IMAP focus.
### 5. Tamlinux relevance — `consider`
- On-screen key menus lower learning cost; anti-lesson: restrictive licence spawned nano/MANA forks and ill will. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 6. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Elm** and **Pine** — on-screen menus and single-key commands for novices; Pine's Pico composer and roles. Pine's semi-free University of Washington licence barred modified redistribution and eventually produced Alpine — licensing as a design force.

## Relationship to tam-clif phases
- PH05 (compose/send, in progress; 0.5.4 msmtp/tam-ring next) — `$EDITOR` handoff, secrets off `argv`.
- PH06 (async, ex-commands, binds.ini, help bar, planned) — main home for UI/command ideas.
- Settled delegation (2026-11-29): `mbsync` syncs, `msmtp` sends, `tam-ring access` supplies credentials; PH06.6 covers setup assets.

## Things to avoid
- **Reviving or cloning it — `reject`.** Historical programs are evidence for design lessons, not candidates to resurrect or keep compatible with.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source: No public repo found (no public repository recorded in the catalogue; verify before relying on any detail).
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: Pine).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Historical / influential.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial verification: language not primary-verified. No-repo: source-available Unix tarballs under UW licence; successor Alpine is slice A.
