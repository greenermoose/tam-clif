# Ideas from himalaya-tui
## What it is
- **What it is:** Full-screen TUI front end sharing Himalaya config/libraries; cargo-feature backends, theme presets as Rust files.
- **Principal developer:** Pimalaya project (principal developer uncertain).
- **Language:** Rust. **Licence:** MIT OR Apache-2.0.
- **Status:** Pre-release/active development as of 2026-12-19. **Platform:** Linux/macOS/Windows (presumed from Himalaya; partial).
- **Source:** <https://github.com/pimalaya/himalaya-tui.git>
- **Catalogue category:** `terminal-mua` (see `linux-email-programs-research-2026-12-19.md`, § Terminal MUAs).

## Ideas worth taking
### 1. Full-screen TUI front end sharing Himalaya config/libraries — `consider`
- Full-screen TUI front end sharing Himalaya config/libraries.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Cargo-feature backends, theme presets as Rust files — `consider`
- cargo-feature backends, theme presets as Rust files.
### 3. Tamlinux relevance — `consider`
- One config/library, CLI+TUI front ends; stabilisation risk explicit. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 4. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Himalaya** (Pimalaya) — a stateless CLI with JSON output and schemas, unified and protocol-level APIs, a REPL, MCP exposure for agents, I/O-free libraries underneath, and an autodiscovery setup wizard. **himalaya-tui** and the editor front ends (himalaya-vim, below) share its config and libraries: one core, many faces. The agent/script seam is powerful and needs explicit permission design — an agent that can read mail can also send it.

## Relationship to tam-clif phases
- PH06 (async, ex-commands, binds.ini, help bar, planned) — main home for UI/command ideas.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/pimalaya/himalaya-tui.git>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: himalaya-tui).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Terminal MUAs.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial: platform/principal uncertain; repo/licence/language verified; nothing run-tested.
