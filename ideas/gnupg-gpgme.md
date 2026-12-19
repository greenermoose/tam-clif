# Ideas from GnuPG / GPGME
## What it is
- **What it is:** GPGME is a stable C API so MUAs never parse gpg output; gpg-agent owns passphrases and smartcards; dirmngr owns keyserver/WKD lookups; status-fd machine-readable protocol underneath.
- **Principal developer:** GnuPG project (Werner Koch and g10 Code).
- **Language:** C. **Licence:** GnuPG GPL-3.0-or-later; GPGME LGPL-2.1-or-later with GPL parts (packaging metadata).
- **Status:** Active; the incumbent OpenPGP plumbing on Arch. **Platform:** Linux, BSD, macOS, Windows.
- **Source:** <https://dev.gnupg.org/source/gpgme.git>
- **Catalogue category:** `crypto-privacy` (see `linux-email-programs-research-2026-12-19.md`, § Crypto / privacy).

## Ideas worth taking
### 1. GPGME is a stable C API so MUAs never parse gpg output — `consider`
- GPGME is a stable C API so MUAs never parse gpg output.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Gpg-agent owns passphrases and smartcards — `consider`
- gpg-agent owns passphrases and smartcards.
### 3. Dirmngr owns keyserver/WKD lookups — `consider`
- dirmngr owns keyserver/WKD lookups.
### 4. Status-fd machine-readable protocol underneath — `consider`
- status-fd machine-readable protocol underneath.
### 5. Tamlinux relevance — `consider`
- Distinct lesson is separation: mail client talks to an agent/API, never holds passphrases; but footprint and LibrePGP-vs-RFC9580 divergence argue for evaluating Sequoia alongside. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 6. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **GnuPG / GPGME** and **Sequoia PGP (sq)** — the separate crypto seam: GPGME's C API with gpg-agent owning passphrases/smartcards, versus Sequoia's Rust library-first design, certificate store, and RFC 9580/v6 direction against GnuPG's LibrePGP divergence. A terminal client can defer the choice by calling whichever is installed, but key storage and trust display differ enough that the UI should not pretend they are identical. Never hold passphrases in the mail UI; never invent a plugin ABI for crypto.

## Relationship to tam-clif phases
- PH06 (async, ex-commands, binds.ini, help bar, planned) — main home for UI/command ideas.
- PH07 (PGP via external `gpg`, planned) — never embed a crypto stack.

## Things to avoid
- **Embedding a crypto stack in the TUI — `reject`.** `tam-clif` shells out to bounded external `gpg` (PH07); passphrases never belong to the mail UI.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://dev.gnupg.org/source/gpgme.git>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: GnuPG / GPGME).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Crypto / privacy.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial: repo clone pattern from gnupg.org git page and gpgme clone URL from mailing list; licence split from distro packaging; nothing run-tested.
