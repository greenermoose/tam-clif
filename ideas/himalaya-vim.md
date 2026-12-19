# Ideas from himalaya-vim
## What it is
- **What it is:** Thin Vim front end over Himalaya CLI: account/folder/envelope pickers, configurable keybinds, compose-in-buffer with exit choices; CLI owns protocol logic.
- **Principal developer:** Pimalaya project (principal individual not verified - flagged); seeking maintainers per README excerpt.
- **Language:** Vim script (language share not verified). **Licence:** Uncertain - not verified.
- **Status:** Maintainer wanted as of search excerpt; status as of 2026-12-19 uncertain. **Platform:** Vim/Neovim with Himalaya CLI installed.
- **Source:** <https://github.com/pimalaya/himalaya-vim>
- **Catalogue category:** `editor-embedded` (see `linux-email-programs-research-2026-12-19.md`, § Editor-embedded).

## Ideas worth taking
### 1. Thin Vim front end over Himalaya CLI: account/folder/envelope pickers, configurable keybin… — `consider`
- Thin Vim front end over Himalaya CLI: account/folder/envelope pickers, configurable keybinds, compose-in-buffer with exit choices.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. CLI owns protocol logic — `consider`
- CLI owns protocol logic.
### 3. Tamlinux relevance — `consider`
- Cleanest thin-front-end pattern: scriptable CLI core + editor UI; picker/keybind customisation surface. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 4. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **notmuch-vim** and **himalaya-vim** — distinct Vim front ends over an indexer and a CLI respectively; both prove the front end can be thin if the core exposes a good command/JSON surface.

## Relationship to tam-clif phases
- PH05 (compose/send, in progress; 0.5.4 msmtp/tam-ring next) — `$EDITOR` handoff, secrets off `argv`.
- PH06 (async, ex-commands, binds.ini, help bar, planned) — main home for UI/command ideas.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **Assuming tam-clif must live inside an editor — `reject`.** The editor is delegated (`$EDITOR` handoff, PH05); editor modes are lessons in threading/search UX, not a host requirement.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/pimalaya/himalaya-vim>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: himalaya-vim).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Editor-embedded.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial verification: licence, language share, individual developer and current status not verified; distinct from Himalaya CLI (slice A territory).
