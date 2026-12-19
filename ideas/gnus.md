# Ideas from Gnus
## What it is
- **What it is:** Unified mail/news/RSS in Emacs; pluggable back ends (nnimap/nnml/nnbabyl etc.); scoring; group/topic hierarchy; extreme Lisp extensibility.
- **Principal developer:** Lars Magne Ingebrigtsen (rewrite); Masanobu Umeda (original GNUS); Gnus team.
- **Language:** Emacs Lisp. **Licence:** GPL-3.0-or-later.
- **Status:** Active as part of GNU Emacs as of 2026-12-19. **Platform:** GNU Emacs (cross-platform).
- **Source:** <http://git.savannah.gnu.org/cgit/emacs.git/tree/lisp/gnus>
- **Catalogue category:** `editor-embedded` (see `linux-email-programs-research-2026-12-19.md`, § Editor-embedded).

## Ideas worth taking
### 1. Unified mail/news/RSS in Emacs — `consider`
- Unified mail/news/RSS in Emacs.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Pluggable back ends (nnimap/nnml/nnbabyl etc.) — `consider`
- pluggable back ends (nnimap/nnml/nnbabyl etc.).
### 3. Scoring — `consider`
- scoring.
### 4. Group/topic hierarchy — `consider`
- group/topic hierarchy.
### 5. Extreme Lisp extensibility — `consider`
- extreme Lisp extensibility.
### 6. Tamlinux relevance — `consider`
- Lesson: one message model across mail/news/feeds; scoring and virtual groups; warning: power via config complexity. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 7. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Gnus** — mail and news as groups with scoring, splitting, and back ends for almost everything; the maximalist pole. **Rmail** is the minimalist pole, with the cautionary Babyl-format conversion trap (see Historical).

## Relationship to tam-clif phases
- Settled delegation (2026-11-29): `mbsync` syncs, `msmtp` sends, `tam-ring access` supplies credentials; PH06.6 covers setup assets.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **Assuming tam-clif must live inside an editor — `reject`.** The editor is delegated (`$EDITOR` handoff, PH05); editor modes are lessons in threading/search UX, not a host requirement.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <http://git.savannah.gnu.org/cgit/emacs.git/tree/lisp/gnus>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: Gnus).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Editor-embedded.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Primary: FSF directory + Emacs source header via search; nothing run-tested.
