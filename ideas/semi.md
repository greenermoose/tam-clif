# Ideas from SEMI
## What it is
- **What it is:** MIME viewing (mime-view-mode) and composing (mime-edit-mode) as reusable library, not a client; separates MIME UI from MUA.
- **Principal developer:** Morioka Tomohiko and others (copyright lines); principal developer uncertain - flagged.
- **Language:** Emacs Lisp. **Licence:** GPL-2.0-or-later (distro metadata).
- **Status:** Maintained in Wanderlust org snapshots/distro packages as of 2026-12-19. **Platform:** GNU Emacs.
- **Source:** <https://github.com/wanderlust/semi>
- **Catalogue category:** `editor-embedded` (see `linux-email-programs-research-2026-12-19.md`, § Editor-embedded).

## Ideas worth taking
### 1. MIME viewing (mime-view-mode) and composing (mime-edit-mode) as reusable library, not a cl… — `consider`
- MIME viewing (mime-view-mode) and composing (mime-edit-mode) as reusable library, not a client.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Separates MIME UI from MUA — `consider`
- separates MIME UI from MUA.
### 3. Tamlinux relevance — `consider`
- Library/client split for MIME rendering+composition; Tamlinux could have one MIME part-viewer service reused by mail/news. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 4. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Wanderlust** and **Mew** — folder specifications unifying IMAP/POP/NNTP/MH/Maildir behind one spec language, virtual folders, disconnected cache, mark-then-execute. Wanderlust sits on **SEMI** (MIME view/compose UI) over **FLIM** (MIME parse/encode library): the cleanest MIME library/client split in the catalog.

## Relationship to tam-clif phases
- PH03 (MIME/filters, done) — external `[filters]` pipeline with bounds is the settled shape.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **Assuming tam-clif must live inside an editor — `reject`.** The editor is delegated (`$EDITOR` handoff, PH05); editor modes are lessons in threading/search UX, not a host requirement.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/wanderlust/semi>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: SEMI).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Editor-embedded.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial verification: principal developer uncertain; distinct from FLIM (UI vs representation/encoding).
