# Ideas from OpenKeychain
## What it is
- **What it is:** Separate OpenPGP provider app: mail apps hand crypto work to it via an API/intents, keys and passphrases stay in one audited place; smartcard/NFC support.
- **Principal developer:** OpenKeychain contributors.
- **Language:** Java (Android). **Licence:** GPL-3.0.
- **Status:** Maintenance only: README says no longer actively developed, security fixes and basic maintenance only. **Platform:** Android only.
- **Source:** <https://github.com/open-keychain/open-keychain>
- **Catalogue category:** `crypto-privacy` (see `linux-email-programs-research-2026-12-19.md`, § Crypto / privacy).

## Ideas worth taking
### 1. Separate OpenPGP provider app: mail apps hand crypto work to it via an API/intents, keys a… — `consider`
- Separate OpenPGP provider app: mail apps hand crypto work to it via an API/intents, keys and passphrases stay in one audited place.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Smartcard/NFC support — `consider`
- smartcard/NFC support.
### 3. Tamlinux relevance — `consider`
- Same separation lesson as GPGME on mobile, plus the risk: when the single provider stalls, every dependent mail app stalls with it. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 4. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Mailvelope** and **OpenKeychain** — the same seam in browser and Android form: crypto provider outside the mail UI.

## Relationship to tam-clif phases
- PH07 (PGP via external `gpg`, planned) — never embed a crypto stack.

## Things to avoid
- **Embedding a crypto stack in the TUI — `reject`.** `tam-clif` shells out to bounded external `gpg` (PH07); passphrases never belong to the mail UI.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/open-keychain/open-keychain>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: OpenKeychain).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Crypto / privacy.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): README warning via GitHub search result; licence/language from secondary listings (partial); nothing run-tested.
