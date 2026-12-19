# Ideas from Autocrypt
## What it is
- **What it is:** Autocrypt header piggybacks the sender public key on ordinary mail; prefer-encrypt state machine; opportunistic encryption against passive collection; setup message with numeric code for a second device; no keyserver dependency.
- **Principal developer:** Autocrypt team (loose group of mail-app developers; no single company).
- **Language:** Specification (reStructuredText/Sphinx; not a program). **Licence:** CC0.
- **Status:** Level 1 in wide active use; Level 2 evolution discussed for 2024/2025 with only a loose set of maintainers (repo README, June 2024 consensus). **Platform:** Any MUA (specification).
- **Source:** <https://github.com/autocrypt/autocrypt/>
- **Catalogue category:** `crypto-privacy` (see `linux-email-programs-research-2026-12-19.md`, § Crypto / privacy).

## Ideas worth taking
### 1. Autocrypt header piggybacks the sender public key on ordinary mail — `consider`
- Autocrypt header piggybacks the sender public key on ordinary mail.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Prefer-encrypt state machine — `consider`
- prefer-encrypt state machine.
### 3. Opportunistic encryption against passive collection — `consider`
- opportunistic encryption against passive collection.
### 4. Setup message with numeric code for a second device — `consider`
- setup message with numeric code for a second device.
### 5. No keyserver dependency — `consider`
- no keyserver dependency.
### 6. Tamlinux relevance — `consider`
- Highest-value crypto lesson: implement header parsing, peer state and a visible encryption-state indicator before any key-manager UI; opportunistic-by-default fits old-hardware mail. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 7. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Autocrypt** — the design to copy, not a library to adopt. Level 1 is a small state machine: an `Autocrypt:` header carrying the sender's public key, a `prefer-encrypt` preference, peer state with timestamps, and a setup message (36-digit code) for moving a secret key to a second device. It defends against passive collection only, and says so. For Tamlinux: parse/emit the header, keep peer state in a plain file, and show encryption state visibly — never make the user remember which correspondents are encryptable.

## Relationship to tam-clif phases
- PH05 (compose/send, in progress; 0.5.4 msmtp/tam-ring next) — `$EDITOR` handoff, secrets off `argv`.
- PH07 (PGP via external `gpg`, planned) — never embed a crypto stack.

## Things to avoid
- **Embedding a crypto stack in the TUI — `reject`.** `tam-clif` shells out to bounded external `gpg` (PH07); passphrases never belong to the mail UI.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/autocrypt/autocrypt/>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: Autocrypt).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Crypto / privacy.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Primary repo opened 2026-12-19; spec text via docs.autocrypt.org search result; nothing run-tested.
