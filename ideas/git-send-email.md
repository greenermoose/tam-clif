# Ideas from git send-email
## What it is
- **What it is:** Patch workflow tool: send patch collection/series as threaded email from files/dirs/revision list; format-patch integration; cover letter, annotate/confirm, to/cc-cmd hooks, sendmail-cmd or SMTP; threading headers explicit.
- **Principal developer:** Greg Kroah-Hartman and Ryan Anderson (original script); Git project.
- **Language:** Perl. **Licence:** GPL-2.0.
- **Status:** Active, part of Git. **Platform:** Cross-platform (Git).
- **Source:** git://git.kernel.org/pub/scm/git/git.git/
- **Catalogue category:** `search-index-tag` (see `linux-email-programs-research-2026-12-19.md`, § Search / index / tag).

## Ideas worth taking
### 1. Patch workflow tool: send patch collection/series as threaded email from files/dirs/revisi… — `consider`
- Patch workflow tool: send patch collection/series as threaded email from files/dirs/revision list.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Format-patch integration — `consider`
- format-patch integration.
### 3. Cover letter, annotate/confirm, to/cc-cmd hooks, sendmail-cmd or SMTP — `consider`
- cover letter, annotate/confirm, to/cc-cmd hooks, sendmail-cmd or SMTP.
### 4. Threading headers explicit — `consider`
- threading headers explicit.
### 5. Tamlinux relevance — `consider`
- Baseline patch-by-mail sender; hooks (validate/sendmail-cmd) are integration seams Tamlinux mail should not break. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 6. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **b4**, **git send-email**, **patatt**, **Patchwork** — the patch workflow is mail workflow with state: fetch a series by one Message-ID, trailers, PGP attestation, review states. Any Tamlinux mail tool that ignores patches ignores how a large part of Linux development actually moves.

## Relationship to tam-clif phases
- PH04 (threading/search, done) — reconcile any new idea against what landed; do not re-propose it.
- PH05 (compose/send, in progress; 0.5.4 msmtp/tam-ring next) — `$EDITOR` handoff, secrets off `argv`.
- PH07 (git-patch workflow, planned) — `:pipe git am` pattern, bounded child output.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **A hard index dependency (Xapian/notmuch/SQLite) in the core binary — `reject`.** External or optional only; mail files remain the truth and the index a rebuildable cache.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source: git://git.kernel.org/pub/scm/git/git.git/ (no public repository recorded in the catalogue; verify before relying on any detail).
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: git send-email).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Search / index / tag.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial: repo URL copied verbatim from lore.kernel.org Git maintainer message listing git.git mirrors; licence from script header snippets; not run-tested.
