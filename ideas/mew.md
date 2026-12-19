# Ideas from Mew
## What it is
- **What it is:** Integrated text/MIME/news/PGP/S/MIME/TLS in Emacs; folder specs and mark processing that influenced Wanderlust; privacy: no tracking per README.
- **Principal developer:** Kazu Yamamoto.
- **Language:** Emacs Lisp (plus helper programs; details not verified). **Licence:** BSD-3-Clause.
- **Status:** Active/not archived as of 2026-12-19; MELPA distribution. **Platform:** GNU Emacs (cross-platform).
- **Source:** <https://github.com/kazu-yamamoto/Mew/>
- **Catalogue category:** `editor-embedded` (see `linux-email-programs-research-2026-12-19.md`, § Editor-embedded).

## Ideas worth taking
### 1. Integrated text/MIME/news/PGP/S/MIME/TLS in Emacs — `consider`
- Integrated text/MIME/news/PGP/S/MIME/TLS in Emacs.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Folder specs and mark processing that influenced Wanderlust — `consider`
- folder specs and mark processing that influenced Wanderlust.
### 3. Privacy: no tracking per README — `consider`
- privacy: no tracking per README.
### 4. Tamlinux relevance — `consider`
- Mark-then-execute and folder-spec ideas; single-author longevity; permissive licence contrast with GPL Emacs clients. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 5. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Wanderlust** and **Mew** — folder specifications unifying IMAP/POP/NNTP/MH/Maildir behind one spec language, virtual folders, disconnected cache, mark-then-execute. Wanderlust sits on **SEMI** (MIME view/compose UI) over **FLIM** (MIME parse/encode library): the cleanest MIME library/client split in the catalog.

## Relationship to tam-clif phases
- PH03 (MIME/filters, done) — external `[filters]` pipeline with bounds is the settled shape.
- PH07 (PGP via external `gpg`, planned) — never embed a crypto stack.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **Assuming tam-clif must live inside an editor — `reject`.** The editor is delegated (`$EDITOR` handoff, PH05); editor modes are lessons in threading/search UX, not a host requirement.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/kazu-yamamoto/Mew/>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: Mew).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Editor-embedded.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Primary repo opened 2026-12-19; helper-program languages partial verification.
