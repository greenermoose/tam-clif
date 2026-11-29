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
