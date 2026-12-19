# Ideas from Wanderlust
## What it is
- **What it is:** Direct IMAP/POP/NNTP/MH/Maildir in pure elisp; folder specifications; virtual/compressed folders; disconnected cache; auto-expire/refile; Mew-like marks.
- **Principal developer:** Yuuichi Teranishi (original); Wanderlust contributors.
- **Language:** Emacs Lisp only. **Licence:** GPL-2.0-or-later (distro metadata; GitHub licence detection: Other).
- **Status:** Maintained via GitHub snapshots/MELPA as of 2026-12-19; no formal release in many years per secondary source. **Platform:** Emacs/XEmacs historically; GNU Emacs current.
- **Source:** <https://github.com/wanderlust/wanderlust/>
- **Catalogue category:** `editor-embedded` (see `linux-email-programs-research-2026-12-19.md`, § Editor-embedded).

## Ideas worth taking
### 1. Direct IMAP/POP/NNTP/MH/Maildir in pure elisp — `consider`
- Direct IMAP/POP/NNTP/MH/Maildir in pure elisp.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Folder specifications — `consider`
- folder specifications.
### 3. Virtual/compressed folders — `consider`
- virtual/compressed folders.
### 4. Disconnected cache — `consider`
- disconnected cache.
### 5. Auto-expire/refile — `consider`
- auto-expire/refile.
### 6. Mew-like marks — `consider`
- Mew-like marks.
### 7. Tamlinux relevance — `consider`
- Folder-spec mini-language unifying protocols/stores; offline cache + virtual folders; dependency stack (APEL/FLIM/SEMI) as caution. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 8. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Wanderlust** and **Mew** — folder specifications unifying IMAP/POP/NNTP/MH/Maildir behind one spec language, virtual folders, disconnected cache, mark-then-execute. Wanderlust sits on **SEMI** (MIME view/compose UI) over **FLIM** (MIME parse/encode library): the cleanest MIME library/client split in the catalog.

## Relationship to tam-clif phases
- Settled delegation (2026-11-29): `mbsync` syncs, `msmtp` sends, `tam-ring access` supplies credentials; PH06.6 covers setup assets.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **Assuming tam-clif must live inside an editor — `reject`.** The editor is delegated (`$EDITOR` handoff, PH05); editor modes are lessons in threading/search UX, not a host requirement.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/wanderlust/wanderlust/>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: Wanderlust).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Editor-embedded.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Primary repo opened 2026-12-19; licence from distro metadata, GitHub shows NOASSERTION - partial verification.
