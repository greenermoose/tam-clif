# Ideas from Himalaya

## What it is

- **What it is:** A command-line (not full-screen) mail client: each
  action is a shell command with optional JSON output.
- **Developers:** Pimalaya (soywod) and contributors.
- **License:** MIT or Apache-2.0.
- **Language:** Rust.
- **Version:** 2.2.1 (Arch package).
- **Source:** <https://github.com/pimalaya/himalaya>.
- **Arch:** official package (`himalaya`).

## Ideas worth taking

### 1. Uniform command surface — `adopt`
- `envelope list`, `message read`, `message reply ... --send`. A
  predictable verb/object/flag grammar is worth mirroring for any
  tam-clif scripting mode or `:` ex-commands.
- Maps to P6.

### 2. Secrets via external command — `adopt`
- `password.command = ["pass", "show", ...]`. Never put secrets on
  `argv`; this pattern is already tam-clif's plan via `tam-ring`.
- Maps to P5.

### 3. MCP server and JSON output — `consider`
- Exposing mail operations over MCP/JSON is attractive for tooling, but
  it is an optional layer; the core MUA must not depend on it.
- Maps to P7 or later.

### 4. Provider-specific config blocks — `consider`
- TOML blocks per provider (Gmail, Outlook, Fastmail) with alias folders.
  tam-clif's `accounts.ini` should support the same overrides.
- Maps to P5/P6.

## Things to avoid

- **No interactive UI.** Himalaya is a CLI, not a TUI; tam-clif is a
  TUI first.
- **Rust runtime + in-process IMAP/JMAP/SMTP/Graph.** Off-limits for the
  core binary.
- **Version 2 dropped notmuch and sendmail backends.** Removing local
  backends is a regression; tam-clif keeps Maildir first.
- **Rich MIME/PGP needs a separate `mml` tool.** Acceptable, but tam-clif
  should keep composition in one place.

## Where to look

- `README.md` and `config.sample.toml`.
- `himalaya json-schema` output for the command model.
- Provider blocks in the README.

## Notes

Starter notes from the project site and README; not source-reviewed.
Verify before acting.

## Catalogue cross-check (2026-12-19)

- **Catalogue category:** terminal-mua; detailed entry in `linux-email-programs-research-2026-12-19.md`.
- **Principal developer:** Pimalaya project (principal developer uncertain).
- **Language(s):** Rust. **Licence:** MIT OR Apache-2.0. **Status:** Active as of 2026-12-19. **Platform:** Linux/macOS/Windows; BSD from source.
- **Source:** <https://github.com/pimalaya/himalaya>
- **Interesting ideas (catalogue):** Stateless CLI, not TUI: JSON output/schema, unified plus protocol-specific APIs, REPL/MCP modes, I/O-free libraries, account autodiscovery wizard.
- **Tamlinux relevance (catalogue):** Script/agent seam for Tamlinux: mail as composable commands with JSON, shared config with TUI.
- **Verification:** Partial: principal developer not named in sources consulted; repo/licence/language verified; nothing run-tested. Upgraded 2026-12-19 by cross-checking the existing notes above against the catalogue and research report; an `adopt` here still requires a source check before code lands (see README-ideas).
- **Research summary:** **Himalaya** (Pimalaya) — a stateless CLI with JSON output and schemas, unified and protocol-level APIs, a REPL, MCP exposure for agents, I/O-free libraries underneath, and an autodiscovery setup wizard. **himalaya-tui** and the editor front ends (himalaya-vim, below) share its config and libraries: one core, many faces. The agent/script seam is powerful and needs explicit permission design — an agent that can read mail can also send it.
