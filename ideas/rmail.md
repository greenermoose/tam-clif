# Ideas from Rmail
## What it is
- **What it is:** Babyl single-file mailbox with labels/attributes; summary buffer synchronised with message buffer; keywords and selection by attribute.
- **Principal developer:** Free Software Foundation / GNU Emacs project (Richard Stallman origin per Gnus manual excerpt); emacs-devel maintainers.
- **Language:** Emacs Lisp. **Licence:** GPL-3.0-or-later.
- **Status:** Maintained in GNU Emacs as of 2026-12-19; legacy format. **Platform:** GNU Emacs (cross-platform).
- **Source:** <https://browse.dgit.debian.org/emacs.git/tree/lisp/mail/rmail.el?id=38166443c06b23a6d260c7d443077fe843dfce92>
- **Catalogue category:** `editor-embedded` (see `linux-email-programs-research-2026-12-19.md`, § Editor-embedded).

## Ideas worth taking
### 1. Babyl single-file mailbox with labels/attributes — `consider`
- Babyl single-file mailbox with labels/attributes.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Summary buffer synchronised with message buffer — `consider`
- summary buffer synchronised with message buffer.
### 3. Keywords and selection by attribute — `consider`
- keywords and selection by attribute.
### 4. Tamlinux relevance — `consider`
- Lesson: labels inside mailbox file predate tags; anti-lesson: converting mbox to private format traps users. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 5. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Gnus** — mail and news as groups with scoring, splitting, and back ends for almost everything; the maximalist pole. **Rmail** is the minimalist pole, with the cautionary Babyl-format conversion trap (see Historical).

## Relationship to tam-clif phases
- PH04 (threading/search, done) — reconcile any new idea against what landed; do not re-propose it.
- Settled delegation (2026-11-29): `mbsync` syncs, `msmtp` sends, `tam-ring access` supplies credentials; PH06.6 covers setup assets.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **Assuming tam-clif must live inside an editor — `reject`.** The editor is delegated (`$EDITOR` handoff, PH05); editor modes are lessons in threading/search UX, not a host requirement.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://browse.dgit.debian.org/emacs.git/tree/lisp/mail/rmail.el?id=38166443c06b23a6d260c7d443077fe843dfce92>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: Rmail).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Editor-embedded.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial verification: repo link is Debian dgit view of Emacs tree, not upstream Savannah path verified verbatim; developer origin from secondary excerpt.
