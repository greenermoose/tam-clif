# Ideas from Mailvelope
## What it is
- **What it is:** OpenPGP inside webmail via browser extension; keys stay local in the browser; optional local GnuPG keyring integration; works with arbitrary webmail providers.
- **Principal developer:** Mailvelope GmbH (Thomas Oberndorfer).
- **Language:** JavaScript. **Licence:** AGPL-3.0.
- **Status:** Active (repo updated 2026 per search results). **Platform:** Chrome/Chromium, Firefox, Edge browser extension.
- **Source:** <https://github.com/mailvelope/mailvelope>
- **Catalogue category:** `crypto-privacy` (see `linux-email-programs-research-2026-12-19.md`, § Crypto / privacy).

## Ideas worth taking
### 1. OpenPGP inside webmail via browser extension — `consider`
- OpenPGP inside webmail via browser extension.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Keys stay local in the browser — `consider`
- keys stay local in the browser.
### 3. Optional local GnuPG keyring integration — `consider`
- optional local GnuPG keyring integration.
### 4. Works with arbitrary webmail providers — `consider`
- works with arbitrary webmail providers.
### 5. Tamlinux relevance — `consider`
- Boundary proof that encryption can live outside the mail client entirely; for Tamlinux the analogue is a small standalone crypto helper the terminal client calls, not built-in key handling. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 6. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Mailvelope** and **OpenKeychain** — the same seam in browser and Android form: crypto provider outside the mail UI.

## Relationship to tam-clif phases
- PH06 (async, ex-commands, binds.ini, help bar, planned) — main home for UI/command ideas.
- PH07 (PGP via external `gpg`, planned) — never embed a crypto stack.

## Things to avoid
- **Embedding a crypto stack in the TUI — `reject`.** `tam-clif` shells out to bounded external `gpg` (PH07); passphrases never belong to the mail UI.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/mailvelope/mailvelope>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: Mailvelope).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Crypto / privacy.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Repo and licence from GitHub search result; developer from secondary listing (partial); nothing run-tested.
