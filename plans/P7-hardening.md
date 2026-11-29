# P7: PGP, patch workflows, and v1.0.0 hardening

- **Status:** not started (target version 1.0.0)
- **Versions:** 1.0.0

## Goal

Production-ready daily-driver terminal mail client for Tamlinux.

## Versions

- **1.0.0:**
  - PGP/MIME signature verification, decryption, and signing via
    `tam_exec` calling `gpg`.
  - First-class git patch workflow (`:pipe git am`,
    `:pipe git apply --check`, quick diff inspection).
  - Read-only `mbox` viewer support for archives.
  - Fuzz/sanitizer coverage on RFC 5322, MIME, and Maildir parsers plus
    published cold-start and large-Maildir benchmarks.
  - Adversarial fixtures for CRLF, charset, attachment, and MIME edge
    cases. (omamail #5)
  - Capability model for read-only `mbox` archives and send-disabled
    accounts, so unsupported actions are omitted rather than failing after
    activation. (omamail #7, considered)
  - External indexers and search tools remain optional and external:
    `notmuch`, SQLite, and Xapian never become hard dependencies.
    (notmuch, alot, Sup, meli #5)
  - S/MIME only through external tools if ever needed; no built-in
    crypto stack. (s-nail #2, Matcha, rejected as built-in)
  - JSON/MCP or other scriptable command layer is deferred beyond 1.0
    unless Fred asks for it. (Himalaya #3, considered)
  - Bidi/RTL subject handling for mixed-direction subjects. (omamail #6,
    considered)

## Acceptance

- Full unit, fuzz, and sanitizer suites pass.
- Adversarial fixtures and benchmarks are recorded.
- Optional external tools are documented and never required for core use.
- Fred accepts daily use.

## Dependencies

`libtam` (static); optional `gpg` and `git` invoked via `tam_exec`.

## Risks

- Untrusted PGP/MIME payloads; isolate `gpg` invocation and never pass
  passphrases on argv.
- Adversarial fixtures may expose parser assumptions; fix or bound them.
- The survey notes are starter notes; verify adopted ideas against source
  before code lands.

## Open points

- JSON/MCP layer beyond 1.0. (Himalaya #3)
- Bidi/RTL subject handling. (omamail #6)
- S/MIME external support. (s-nail #2)
- Capability model details. (omamail #7)

## Ideas applied

- alot #2 (full PGP/MIME signing and encryption via external tooling)
- meli #4 (git patch email workflows)
- mutt #3 (PGP/MIME via external `gpg`)
- omamail #5 (corpus-driven mail benchmarks and adversarial fixtures)
- omamail #6 (RTL/bidi subject handling, considered)
- omamail #7 (provider capability model, considered)