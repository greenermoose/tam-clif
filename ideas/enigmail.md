# Ideas from Enigmail
## What it is
- **What it is:** Brought OpenPGP to Thunderbird by driving external GnuPG; per-recipient rules; key management UI inside the MUA; migration assistant when Thunderbird absorbed OpenPGP.
- **Principal developer:** Patrick Brunschwig (from 2003; originally Ramalingam Saravanan).
- **Language:** JavaScript. **Licence:** MPL-2.0.
- **Status:** Historical for Thunderbird: support ended 2021-10-01 after Thunderbird 78 integrated OpenPGP; continued only for Postbox/Interlink per enigmail.net. **Platform:** Thunderbird/Postbox/Interlink add-on (historical).
- **Source:** <https://gitlab.com/enigmail/enigmail.git>
- **Catalogue category:** `crypto-privacy` (see `linux-email-programs-research-2026-12-19.md`, § Crypto / privacy).

## Ideas worth taking
### 1. Brought OpenPGP to Thunderbird by driving external GnuPG — `consider`
- Brought OpenPGP to Thunderbird by driving external GnuPG.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Per-recipient rules — `consider`
- per-recipient rules.
### 3. Key management UI inside the MUA — `consider`
- key management UI inside the MUA.
### 4. Migration assistant when Thunderbird absorbed OpenPGP — `consider`
- migration assistant when Thunderbird absorbed OpenPGP.
### 5. Tamlinux relevance — `consider`
- Cautionary tale: crypto as a legacy add-on dies when the host changes APIs; Tamlinux should own the crypto seam or use a stable external API (GPGME/Sequoia), not a plugin ABI. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 6. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Enigmail** — the failure mode: crypto bolted onto a host's legacy add-on API died when Thunderbird removed that API, and Thunderbird then absorbed OpenPGP (RNP library, chosen largely on licensing grounds).

## Relationship to tam-clif phases
- PH06 (async, ex-commands, binds.ini, help bar, planned) — main home for UI/command ideas.
- PH07 (PGP via external `gpg`, planned) — never embed a crypto stack.

## Things to avoid
- **Embedding a crypto stack in the TUI — `reject`.** `tam-clif` shells out to bounded external `gpg` (PH07); passphrases never belong to the mail UI.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://gitlab.com/enigmail/enigmail.git>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: Enigmail).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Crypto / privacy.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial: repo URL via Open Hub/Wikipedia, licence via secondary listings; end-of-support from enigmail.net and Thunderbird blog; nothing run-tested.
