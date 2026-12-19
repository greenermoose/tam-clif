# Ideas from pEp (pretty Easy privacy)
## What it is
- **What it is:** Fully automatic key management and key discovery; privacy rating traffic-light instead of raw key IDs; header protection by wrapping; peer-to-peer private-key sync across devices; trustwords-style verification.
- **Principal developer:** pEp Foundation (Switzerland) and pEp Security companies.
- **Language:** C (engine) with many language adapters (partial list). **Licence:** GPL-3.0 (engine code; docs CC-BY-SA per Guix packaging).
- **Status:** Historical/ceased: company not operational and development ceased as of January 2024 (secondary source). **Platform:** Libraries/adapters for mail apps on desktop and mobile.
- **Source:** <https://gitea.pep.foundation/pEp.foundation/pEpEngine>
- **Catalogue category:** `crypto-privacy` (see `linux-email-programs-research-2026-12-19.md`, § Crypto / privacy).

## Ideas worth taking
### 1. Fully automatic key management and key discovery — `consider`
- Fully automatic key management and key discovery.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Privacy rating traffic-light instead of raw key IDs — `consider`
- privacy rating traffic-light instead of raw key IDs.
### 3. Header protection by wrapping — `consider`
- header protection by wrapping.
### 4. Peer-to-peer private-key sync across devices — `consider`
- peer-to-peer private-key sync across devices.
### 5. Trustwords-style verification — `consider`
- trustwords-style verification.
### 6. Tamlinux relevance — `consider`
- Rating display and automation-first UX are worth copying; the heavy multi-adapter engine and dead organisation are a warning against depending on one vendor engine. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 7. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **pEp (pretty Easy privacy)** — automatic key management plus a traffic-light privacy rating instead of fingerprints is the most borrowable UX in the slice; the organisation ceased development (Jan 2024, secondary source), so it is a design reference and a single-vendor warning only.

## Relationship to tam-clif phases
- Settled delegation (2026-11-29): `mbsync` syncs, `msmtp` sends, `tam-ring access` supplies credentials; PH06.6 covers setup assets.

## Things to avoid
- **Embedding a crypto stack in the TUI — `reject`.** `tam-clif` shells out to bounded external `gpg` (PH07); passphrases never belong to the mail UI.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://gitea.pep.foundation/pEp.foundation/pEpEngine>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: pEp (pretty Easy privacy)).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Crypto / privacy.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial: status and licence from secondary/packaging sources; repo URL from IETF list and Guix source; primary site defunct; nothing run-tested.
