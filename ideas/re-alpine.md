# Ideas from re-alpine
## What it is
- **What it is:** Community continuation/fork of UW Alpine used as patch upstream after UW stopped.
- **Principal developer:** re-alpine group (principal names uncertain).
- **Language:** C and Tcl. **Licence:** Apache-2.0.
- **Status:** Ended; last official release long before 2026-12-19. **Platform:** BSD/Linux/Windows.
- **Source:** <https://sourceforge.net/p/re-alpine/code/>
- **Catalogue category:** `terminal-mua` (see `linux-email-programs-research-2026-12-19.md`, § Terminal MUAs).

## Ideas worth taking
### 1. Community continuation/fork of UW Alpine used as patch upstream after UW stopped — `consider`
- Community continuation/fork of UW Alpine used as patch upstream after UW stopped.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Tamlinux relevance — `consider`
- Fork governance lesson: patch-upstream bridge until new maintainer (Chappa) emerged. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 3. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Alpine** (and **re-alpine**, the community fork that bridged the University of Washington era to the current one) — discoverable on-screen menus, built-in help and setup, the Pico composer, and roles (identities). This is the novice path Pine invented, kept alive; re-alpine is also a governance lesson in how a semi-free licence eventually forces a fork.

## Relationship to tam-clif phases
- PH07 (git-patch workflow, planned) — `:pipe git am` pattern, bounded child output.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://sourceforge.net/p/re-alpine/code/>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: re-alpine).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Terminal MUAs.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial: principal names uncertain; language/OS from SourceForge listing; nothing run-tested.
