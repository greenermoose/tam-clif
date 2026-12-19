# Ideas from notmuch-vim
## What it is
- **What it is:** Full mail client inside Vim over notmuch index: search/tag/thread buffers using editor motions; compose in editor buffer.
- **Principal developer:** Felipe Contreras (felipec fork); upstream notmuch vim plugin authors not individually verified - flagged.
- **Language:** Vim script + Ruby (vim +ruby, ruby mail gem, libnotmuch bindings). **Licence:** GPL-3.0-or-later (Arch/Alpine package metadata).
- **Status:** Packaged with notmuch as of 2026-12-19; fork activity not verified. **Platform:** Vim on Unix-like systems (packaged Arch/Alpine notmuch-vim).
- **Source:** <https://git.notmuchmail.org/git/notmuch>
- **Catalogue category:** `editor-embedded` (see `linux-email-programs-research-2026-12-19.md`, § Editor-embedded).

## Ideas worth taking
### 1. Full mail client inside Vim over notmuch index: search/tag/thread buffers using editor mot… — `consider`
- Full mail client inside Vim over notmuch index: search/tag/thread buffers using editor motions.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Compose in editor buffer — `consider`
- compose in editor buffer.
### 3. Tamlinux relevance — `consider`
- Editor-as-client without Emacs: buffers as search results; warning: +ruby dependency fragility (Fedora note: NeoVim would need Lua rewrite). Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 4. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **notmuch-vim** and **himalaya-vim** — distinct Vim front ends over an indexer and a CLI respectively; both prove the front end can be thin if the core exposes a good command/JSON surface.

## Relationship to tam-clif phases
- PH04 (threading/search, done) — reconcile any new idea against what landed; do not re-propose it.
- PH05 (compose/send, in progress; 0.5.4 msmtp/tam-ring next) — `$EDITOR` handoff, secrets off `argv`.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **Assuming tam-clif must live inside an editor — `reject`.** The editor is delegated (`$EDITOR` handoff, PH05); editor modes are lessons in threading/search UX, not a host requirement.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://git.notmuchmail.org/git/notmuch>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: notmuch-vim).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Editor-embedded.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial verification: authorship split upstream vs felipec fork not fully verified; distinct from notmuch-emacs.
