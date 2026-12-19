# Ideas from Lumail2
## What it is
- **What it is:** Modal Maildir client where drawing/compose/reply logic pushed into Lua; everything an object accessible to Lua, keybindings are Lua functions.
- **Principal developer:** Steve Kemp.
- **Language:** C++ and Lua. **Licence:** GPL-2.0-or-later.
- **Status:** Dormant/archived as of 2026-12-19; author called it complete/orphaned in secondary reports. **Platform:** GNU/Linux; macOS/FreeBSD claimed.
- **Source:** <https://github.com/lumail/lumail2/>
- **Catalogue category:** `terminal-mua` (see `linux-email-programs-research-2026-12-19.md`, § Terminal MUAs).

## Ideas worth taking
### 1. Modal Maildir client where drawing/compose/reply logic pushed into Lua — `consider`
- Modal Maildir client where drawing/compose/reply logic pushed into Lua.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Everything an object accessible to Lua, keybindings are Lua functions — `consider`
- everything an object accessible to Lua, keybindings are Lua functions.
### 3. Tamlinux relevance — `consider`
- Direct Lua-seam precedent for Tamlinux (but old Lua versions); modal views and Lua-owned UI. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 4. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Lumail2** — modal Maildir client whose UI and compose logic are written in Lua, with Lua-function keybindings. The direct precedent for a Tamlinux Lua seam, albeit on old Lua versions.

## Relationship to tam-clif phases
- PH05 (compose/send, in progress; 0.5.4 msmtp/tam-ring next) — `$EDITOR` handoff, secrets off `argv`.
- PH06 (async, ex-commands, binds.ini, help bar, planned) — main home for UI/command ideas.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/lumail/lumail2/>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: Lumail2).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Terminal MUAs.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial: lumail2 later folded into lumail repo/binary lumail2 and archived; status from secondary reports; nothing run-tested.
