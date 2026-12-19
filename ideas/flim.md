# Ideas from FLIM
## What it is
- **What it is:** Faithful Library about Internet Message: RFC822 parser (std11), MIME entity parse/encode, mailcap, SASL/SMTP modules; FLIM-LB lexical-binding variant.
- **Principal developer:** MORIOKA Tomohiko (README author); Wanderlust contributors (FLIM-LB).
- **Language:** Emacs Lisp. **Licence:** GPL-2.0-or-later (Fedora/Gentoo metadata; GitHub detection absent).
- **Status:** Maintained in Wanderlust org as of 2026-12-19; not archived. **Platform:** GNU Emacs (24.5+ for FLIM-LB per README).
- **Source:** <https://github.com/wanderlust/flim>
- **Catalogue category:** `editor-embedded` (see `linux-email-programs-research-2026-12-19.md`, § Editor-embedded).

## Ideas worth taking
### 1. Faithful Library about Internet Message: RFC822 parser (std11), MIME entity parse/encode, … — `consider`
- Faithful Library about Internet Message: RFC822 parser (std11), MIME entity parse/encode, mailcap, SASL/SMTP modules.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. FLIM-LB lexical-binding variant — `consider`
- FLIM-LB lexical-binding variant.
### 3. Tamlinux relevance — `consider`
- Protocol/parser library beneath multiple clients; module boundaries (parse vs encode vs transport) for a Tamlinux mail core. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 4. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Wanderlust** and **Mew** — folder specifications unifying IMAP/POP/NNTP/MH/Maildir behind one spec language, virtual folders, disconnected cache, mark-then-execute. Wanderlust sits on **SEMI** (MIME view/compose UI) over **FLIM** (MIME parse/encode library): the cleanest MIME library/client split in the catalog.

## Relationship to tam-clif phases
- PH03 (MIME/filters, done) — external `[filters]` pipeline with bounds is the settled shape.
- PH05 (compose/send, in progress; 0.5.4 msmtp/tam-ring next) — `$EDITOR` handoff, secrets off `argv`.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **Assuming tam-clif must live inside an editor — `reject`.** The editor is delegated (`$EDITOR` handoff, PH05); editor modes are lessons in threading/search UX, not a host requirement.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/wanderlust/flim>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: FLIM).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Editor-embedded.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Primary repo opened 2026-12-19; licence from distro metadata - partial verification.
