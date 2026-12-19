# Ideas from MH-E
## What it is
- **What it is:** Visual Emacs front end over MH/nmh command suite; scan lines; sequences; folder completion with abbreviations; delegates storage/ops to external MH commands.
- **Principal developer:** Brian Reid (original Gosling Emacs); James Larus (GNU Emacs rewrite); Bill Wohler (later maintainer).
- **Language:** Emacs Lisp. **Licence:** GPL (Emacs; exact version not verified in excerpt).
- **Status:** Bundled with GNU Emacs as of 2026-12-19; slow-moving. **Platform:** GNU Emacs (requires MH/nmh/GNU mailutils).
- **Source:** <https://browse.dgit.debian.org/emacs.git/tree/lisp/mh-e/mh-e.el?id=d5e2f8fe885e7da9e70ae055e20f4e674a678138>
- **Catalogue category:** `editor-embedded` (see `linux-email-programs-research-2026-12-19.md`, § Editor-embedded).

## Ideas worth taking
### 1. Visual Emacs front end over MH/nmh command suite — `consider`
- Visual Emacs front end over MH/nmh command suite.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Scan lines — `consider`
- scan lines.
### 3. Sequences — `consider`
- sequences.
### 4. Folder completion with abbreviations — `consider`
- folder completion with abbreviations.
### 5. Delegates storage/ops to external MH commands — `consider`
- delegates storage/ops to external MH commands.
### 6. Tamlinux relevance — `consider`
- Thin visual layer over composable CLI core - direct Tamlinux pattern: tam-pane/tam-last over small tools; sequences as named message sets. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 7. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **VM (View Mail)** and **MH-E** — VM's virtual folders and digest handling; MH-E as a thin Emacs face over nmh commands, delegating storage and protocol work to the small tools.

## Relationship to tam-clif phases
- PH06/PH07 at earliest — no landed phase claims this idea; treat as `consider` until a plan names it.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **Assuming tam-clif must live inside an editor — `reject`.** The editor is delegated (`$EDITOR` handoff, PH05); editor modes are lessons in threading/search UX, not a host requirement.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://browse.dgit.debian.org/emacs.git/tree/lisp/mh-e/mh-e.el?id=d5e2f8fe885e7da9e70ae055e20f4e674a678138>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: MH-E).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Editor-embedded.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial verification: repo link is Debian dgit view; licence version not verified.
