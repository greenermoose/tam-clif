# P7: PGP, patch workflows, and v1.0.0 hardening

- **Status:** not started (target versions 0.7.0–0.7.4, 1.0.0; 0.7.0 next)
- **Versions:** 0.7.0–0.7.4, 1.0.0

## Goal

Production-ready daily-driver terminal mail client for Tamlinux.

## Versions

- **0.7.0:**
  - PGP/MIME signature verification and decryption through bounded
    external `gpg` via `tam_exec`, with status shown in the viewer.
  - No passphrase on `argv`; child stdin, stdout and stderr are bounded
    and deadline-driven. (mutt #3, alot #2)
- **0.7.1:**
  - PGP/MIME signing and encryption through the same external `gpg`
    boundary, integrated with the P5 send pipeline and mock submission
    tests. No embedded crypto stack.
- **0.7.2:**
  - First-class git patch workflow (`:pipe git am`,
    `:pipe git apply --check`, quick diff inspection) and diff color
    through the P3 filter pipeline. (meli #4)
  - Child working directory and patch paths are validated; output is
    bounded.
- **0.7.3:**
  - Read-only `mbox` viewer support for archives; send and move actions
    are hidden in that view instead of failing after activation.
  - The full provider capability model remains an open point, so no
    general capability system is committed here. (omamail #7, considered)
- **0.7.4:**
  - Fuzz/sanitizer coverage on RFC 5322, MIME and Maildir parsers plus
    published cold-start and large-Maildir benchmarks.
  - Adversarial fixtures for CRLF, charset, attachment and MIME edge
    cases. Include remote images and tracking URLs. Verify default
    read paths make no remote requests. (omamail #5, Hylki)
- **1.0.0:**
  - Fixes from the corpus, final documentation and daily-driver
    acceptance. Complete the editable Outbox and conversations spanning
    Inbox, Sent and Archive in [P15](P15-outbox-and-local-views.md), then
    repeat regression checks.
  - Optional external tools are documented and never required for core
    use; `notmuch`, SQLite and Xapian never become hard dependencies.
    (notmuch, alot, Sup, meli #5)
  - S/MIME only through external tools if ever needed; no built-in
    crypto stack. (s-nail #2, Matcha, rejected as built-in)
  - JSON/MCP or other scriptable command layer is deferred beyond 1.0
    unless Fred asks for it. (Himalaya #3, considered)
  - Bidi/RTL subject handling remains an open point. (omamail #6,
    considered)

## Acceptance

- **0.7.0:** fake `gpg` fixtures verify and decrypt signed/encrypted
  parts; no passphrase appears in `argv`, logs or config under
  ASan/UBSan.
- **0.7.1:** mock send tests cover signing and encryption with bounded
  child output and deadlines.
- **0.7.2:** `:pipe` patch fixtures run against a temporary git repo;
  unsafe paths and oversized output are refused.
- **0.7.3:** a synthetic `mbox` archive renders read-only; unsupported
  actions do not appear in that view.
- **0.7.4:** full unit, fuzz and sanitizer suites pass; adversarial
  fixtures and benchmarks are recorded in the repository.
- **1.0.0:** the editable Outbox and cross-folder conversation acceptance
  checks in P15 pass. Optional external tools are documented and never
  required for core use. Fred accepts daily use.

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
