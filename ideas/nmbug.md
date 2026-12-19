# Ideas from nmbug / notmuch git
## What it is
- **What it is:** Manage notmuch tags with git: tags as empty files under encoded Message-ID dirs; commit/fetch/pull/push tag sets; nmbug mode = shared bug tracker by tag prefix; status shows DB-vs-git divergence; guards against mass tag changes.
- **Principal developer:** notmuch project (Carl Worth and many others).
- **Language:** Unknown. **Licence:** GPL-3.0-or-later.
- **Status:** Shipped with notmuch; format v1 current in manpage. **Platform:** Linux/Unix-like.
- **Source:** <https://git.notmuchmail.org/git/notmuch>
- **Catalogue category:** `search-index-tag` (see `linux-email-programs-research-2026-12-19.md`, § Search / index / tag).

## Ideas worth taking
### 1. Manage notmuch tags with git: tags as empty files under encoded Message-ID dirs — `consider`
- Manage notmuch tags with git: tags as empty files under encoded Message-ID dirs.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Commit/fetch/pull/push tag sets — `consider`
- commit/fetch/pull/push tag sets.
### 3. Nmbug mode = shared bug tracker by tag prefix — `consider`
- nmbug mode = shared bug tracker by tag prefix.
### 4. Status shows DB-vs-git divergence — `consider`
- status shows DB-vs-git divergence.
### 5. Guards against mass tag changes — `consider`
- guards against mass tag changes.
### 6. Tamlinux relevance — `consider`
- Tags as versioned, mergeable data; shared triage without a server; empty-file encoding is inspectable. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 7. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **muchsync**, **notmuch-sync**, **nmbug / notmuch git** — three more answers to "tags must sync or they die": pairwise version vectors (and muchsync never deletes mail files), mbsync-compatible revision sync, and tags stored in git keyed by Message-ID, with guards against mass tag changes.

## Relationship to tam-clif phases
- PH04 (threading/search, done) — reconcile any new idea against what landed; do not re-propose it.
- PH06 (async, ex-commands, binds.ini, help bar, planned) — main home for UI/command ideas.
- PH07 (git-patch workflow, planned) — `:pipe git am` pattern, bounded child output.
- Settled delegation (2026-11-29): `mbsync` syncs, `msmtp` sends, `tam-ring access` supplies credentials; PH06.6 covers setup assets.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **A hard index dependency (Xapian/notmuch/SQLite) in the core binary — `reject`.** External or optional only; mail files remain the truth and the index a rebuildable cache.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://git.notmuchmail.org/git/notmuch>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: nmbug / notmuch git).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Search / index / tag.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial: implementation language and licence not separately verified for this subtool; not run-tested.
