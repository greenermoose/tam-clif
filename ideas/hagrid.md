# Ideas from Hagrid (keys.openpgp.org)
## What it is
- **What it is:** Verifying keyserver: identities published only with email consent, non-identity key material distributed freely, third-party signatures stripped, abuse-resistant replacement for the SKS pool.
- **Principal developer:** Hagrid team (Sequoia-affiliated; Vincent Breitmoser et al.).
- **Language:** Rust. **Licence:** AGPL-3.0-or-later.
- **Status:** Running public instance since 2019; current development pace not verified. **Platform:** Server (keys.openpgp.org instance).
- **Source:** <https://gitlab.com/hagrid-keyserver/hagrid>
- **Catalogue category:** `crypto-privacy` (see `linux-email-programs-research-2026-12-19.md`, § Crypto / privacy).

## Ideas worth taking
### 1. Verifying keyserver: identities published only with email consent, non-identity key materi… — `consider`
- Verifying keyserver: identities published only with email consent, non-identity key material distributed freely, third-party signatures stripped, abuse-resistant replacement for the SKS pool.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Tamlinux relevance — `consider`
- Key discovery lesson: consent-verified lookup by email address is the sane default a terminal client can query; never scrape unverified keyservers silently. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 3. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Hagrid (keys.openpgp.org)** — consent-verified key discovery: identities published only after email consent, third-party signatures stripped. Either that or in-band Autocrypt keys is defensible; silently trusting unverified keyserver data is not.

## Relationship to tam-clif phases
- PH04 (threading/search, done) — reconcile any new idea against what landed; do not re-propose it.
- PH07 (PGP via external `gpg`, planned) — never embed a crypto stack.
- No current phase — address-book/calendar federation is an open question in the research report, not PH05–PH07 scope by default.

## Things to avoid
- **Embedding a crypto stack in the TUI — `reject`.** `tam-clif` shells out to bounded external `gpg` (PH07); passphrases never belong to the mail UI.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://gitlab.com/hagrid-keyserver/hagrid>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: Hagrid (keys.openpgp.org)).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Crypto / privacy.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial: repo moved from sequoia-pgp/hagrid to hagrid-keyserver/hagrid per later sources; status pace unverified; nothing run-tested.
