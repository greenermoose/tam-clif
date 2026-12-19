# Ideas from patatt
## What it is
- **What it is:** Patch workflow tool: DKIM-like cryptographic attestation in email headers for patches; sign/validate/genkey/install-hook for git send-email; keys tracked in repo; avoids PGP-MIME breaking review.
- **Principal developer:** Konstantin Ryabitsev.
- **Language:** Python. **Licence:** MIT-0.
- **Status:** Active; integrated with b4. **Platform:** Linux/Unix-like.
- **Source:** <https://git.kernel.org/pub/scm/utils/patatt/patatt.git/>
- **Catalogue category:** `search-index-tag` (see `linux-email-programs-research-2026-12-19.md`, § Search / index / tag).

## Ideas worth taking
### 1. Patch workflow tool: DKIM-like cryptographic attestation in email headers for patches — `consider`
- Patch workflow tool: DKIM-like cryptographic attestation in email headers for patches.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Sign/validate/genkey/install-hook for git send-email — `consider`
- sign/validate/genkey/install-hook for git send-email.
### 3. Keys tracked in repo — `consider`
- keys tracked in repo.
### 4. Avoids PGP-MIME breaking review — `consider`
- avoids PGP-MIME breaking review.
### 5. Tamlinux relevance — `consider`
- Provenance for patch mail without mangling body; header-based signing lesson. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 6. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **b4**, **git send-email**, **patatt**, **Patchwork** — the patch workflow is mail workflow with state: fetch a series by one Message-ID, trailers, PGP attestation, review states. Any Tamlinux mail tool that ignores patches ignores how a large part of Linux development actually moves.

## Relationship to tam-clif phases
- PH03 (MIME/filters, done) — external `[filters]` pipeline with bounds is the settled shape.
- PH05 (compose/send, in progress; 0.5.4 msmtp/tam-ring next) — `$EDITOR` handoff, secrets off `argv`.
- PH07 (PGP via external `gpg`, planned) — never embed a crypto stack.
- PH07 (git-patch workflow, planned) — `:pipe git am` pattern, bounded child output.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **A hard index dependency (Xapian/notmuch/SQLite) in the core binary — `reject`.** External or optional only; mail files remain the truth and the index a rebuildable cache.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://git.kernel.org/pub/scm/utils/patatt/patatt.git/>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: patatt).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Search / index / tag.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Verified licence/repo from manpage/package snippets; language inferred from Python packaging, partial; not run-tested.
