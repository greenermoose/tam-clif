# Ideas from VM (View Mail)
## What it is
- **What it is:** Alternative to Rmail inside Emacs; virtual folders; MIME; POP/IMAP; reads Unix mbox and Babyl; highly configurable summary formats.
- **Principal developer:** Kyle Jones (original); VM development team thereafter.
- **Language:** Emacs Lisp. **Licence:** GPL-2.0-or-later (Savannah/SUSE); one secondary source says GPL-3.0 - conflict flagged.
- **Status:** Mature/legacy; development hosted on GitLab per Savannah summary; activity level not verified as of 2026-12-19. **Platform:** GNU Emacs and XEmacs historically.
- **Source:** <https://gitlab.com/emacs-vm/vm>
- **Catalogue category:** `editor-embedded` (see `linux-email-programs-research-2026-12-19.md`, § Editor-embedded).

## Ideas worth taking
### 1. Alternative to Rmail inside Emacs — `consider`
- Alternative to Rmail inside Emacs.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Virtual folders — `consider`
- virtual folders.
### 3. MIME — `consider`
- MIME.
### 4. POP/IMAP — `consider`
- POP/IMAP.
### 5. Reads Unix mbox and Babyl — `consider`
- reads Unix mbox and Babyl.
### 6. Highly configurable summary formats — `consider`
- highly configurable summary formats.
### 7. Tamlinux relevance — `consider`
- Virtual folders over physical mailboxes; summary-format language; Babyl/mbox compatibility bridge. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 8. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **VM (View Mail)** and **MH-E** — VM's virtual folders and digest handling; MH-E as a thin Emacs face over nmh commands, delegating storage and protocol work to the small tools.

## Relationship to tam-clif phases
- PH03 (MIME/filters, done) — external `[filters]` pipeline with bounds is the settled shape.
- Settled delegation (2026-11-29): `mbsync` syncs, `msmtp` sends, `tam-ring access` supplies credentials; PH06.6 covers setup assets.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **Assuming tam-clif must live inside an editor — `reject`.** The editor is delegated (`$EDITOR` handoff, PH05); editor modes are lessons in threading/search UX, not a host requirement.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://gitlab.com/emacs-vm/vm>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: VM (View Mail)).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Editor-embedded.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial verification: licence conflict in sources; current activity not verified.
