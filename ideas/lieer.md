# Ideas from lieer (formerly gmailieer)
## What it is
- **What it is:** Two-way Gmail label <-> notmuch tag sync via Gmail API; pull/push/sync with historyId/lastmod; label translation map and ignore lists; sendmail stand-in; cannot add/delete remote messages except trash/spam labels; gmailieer renamed to lieer (one row, same project).
- **Principal developer:** Gaute Hope.
- **Language:** Python. **Licence:** GPL-3.0-or-later.
- **Status:** Maintained; beta classification historically. **Platform:** Linux/Unix-like; macOS.
- **Source:** <https://github.com/gauteh/lieer>
- **Catalogue category:** `search-index-tag` (see `linux-email-programs-research-2026-12-19.md`, § Search / index / tag).

## Ideas worth taking
### 1. Two-way Gmail label <-> notmuch tag sync via Gmail API — `consider`
- Two-way Gmail label <-> notmuch tag sync via Gmail API.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Pull/push/sync with historyId/lastmod — `consider`
- pull/push/sync with historyId/lastmod.
### 3. Label translation map and ignore lists — `consider`
- label translation map and ignore lists.
### 4. Sendmail stand-in — `consider`
- sendmail stand-in.
### 5. Cannot add/delete remote messages except trash/spam labels — `consider`
- cannot add/delete remote messages except trash/spam labels.
### 6. Gmailieer renamed to lieer (one row, same project) — `consider`
- gmailieer renamed to lieer (one row, same project).
### 7. Tamlinux relevance — `consider`
- Shows tag sync to a label-native provider; translation/ignore-list design; OAuth-client burden warning. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 8. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **lieer (formerly gmailieer)** and **mujmap** — tag synchronisation with Gmail labels and JMAP keywords respectively. Provider labels are tags with foreign vocabularies; mapping tables and ignore lists are part of the design. lieer also shows the deployment cost when a provider requires your own OAuth client, and it cannot delete remote messages — a safety property worth copying deliberately.

## Relationship to tam-clif phases
- PH04 (threading/search, done) — reconcile any new idea against what landed; do not re-propose it.
- PH05 (compose/send, in progress; 0.5.4 msmtp/tam-ring next) — `$EDITOR` handoff, secrets off `argv`.
- PH07 (PGP via external `gpg`, planned) — never embed a crypto stack.
- Settled delegation (2026-11-29): `mbsync` syncs, `msmtp` sends, `tam-ring access` supplies credentials; PH06.6 covers setup assets.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **A hard index dependency (Xapian/notmuch/SQLite) in the core binary — `reject`.** External or optional only; mail files remain the truth and the index a rebuildable cache.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/gauteh/lieer>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: lieer (formerly gmailieer)).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Search / index / tag.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Verified from project site opened 2026-12-19 and package metadata; not run-tested.
