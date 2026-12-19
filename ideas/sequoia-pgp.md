# Ideas from Sequoia PGP (sq)
## What it is
- **What it is:** Library-first, policy-light OpenPGP with secure defaults; sq subcommand CLI; certificate store plus sq link trust management; WKD/keyserver/DANE lookup; RFC 9580 (v6) support in current sq.
- **Principal developer:** Sequoia PGP project (started 2017 by former GnuPG developers).
- **Language:** Rust. **Licence:** LGPL-2.0-or-later (most Sequoia projects).
- **Status:** Active (current sq documentation and man pages). **Platform:** Linux and other Unix-like systems; container image offered.
- **Source:** <https://gitlab.com/sequoia-pgp/sequoia-sq.git>
- **Catalogue category:** `crypto-privacy` (see `linux-email-programs-research-2026-12-19.md`, § Crypto / privacy).

## Ideas worth taking
### 1. Library-first, policy-light OpenPGP with secure defaults — `consider`
- Library-first, policy-light OpenPGP with secure defaults.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Sq subcommand CLI — `consider`
- sq subcommand CLI.
### 3. Certificate store plus sq link trust management — `consider`
- certificate store plus sq link trust management.
### 4. WKD/keyserver/DANE lookup — `consider`
- WKD/keyserver/DANE lookup.
### 5. RFC 9580 (v6) support in current sq — `consider`
- RFC 9580 (v6) support in current sq.
### 6. Tamlinux relevance — `consider`
- Best modern plumbing candidate if Tamlinux mail shells out or links: small CLI surface, cert store separate from mail store, no agent daemon required for basic use. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 7. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **GnuPG / GPGME** and **Sequoia PGP (sq)** — the separate crypto seam: GPGME's C API with gpg-agent owning passphrases/smartcards, versus Sequoia's Rust library-first design, certificate store, and RFC 9580/v6 direction against GnuPG's LibrePGP divergence. A terminal client can defer the choice by calling whichever is installed, but key storage and trust display differ enough that the UI should not pretend they are identical. Never hold passphrases in the mail UI; never invent a plugin ABI for crypto.

## Relationship to tam-clif phases
- PH07 (PGP via external `gpg`, planned) — never embed a crypto stack.

## Things to avoid
- **Embedding a crypto stack in the TUI — `reject`.** `tam-clif` shells out to bounded external `gpg` (PH07); passphrases never belong to the mail UI.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://gitlab.com/sequoia-pgp/sequoia-sq.git>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: Sequoia PGP (sq)).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Crypto / privacy.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial: licence from Sequoia contribute page and crate metadata, not sq LICENSE file itself; repo clone URL from sq user guide; nothing run-tested.
