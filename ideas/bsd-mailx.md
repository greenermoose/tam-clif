# Ideas from BSD mail/mailx
## What it is
- **What it is:** Base-system mail: ed-like command syntax, tilde escapes, aliases, folders; mailx extensions (header editing, pager, pipe) in ports variant; always-present rescue mailer.
- **Principal developer:** Kurt Shoens origin; FreeBSD/NetBSD/OpenBSD project contributors thereafter (individuals not verified).
- **Language:** C. **Licence:** BSD-3-Clause (FreeBSD usr.bin/mail main.c SPDX header excerpt; ports mailx listed BSD4CLAUSE - variant-dependent).
- **Status:** Active as part of BSD base systems as of 2026-12-19. **Platform:** FreeBSD/NetBSD/OpenBSD base systems.
- **Source:** <https://github.com/freebsd/freebsd-src>
- **Catalogue category:** `historical` (see `linux-email-programs-research-2026-12-19.md`, § Historical / influential).

## Ideas worth taking
### 1. Base-system mail: ed-like command syntax, tilde escapes, aliases, folders — `consider`
- Base-system mail: ed-like command syntax, tilde escapes, aliases, folders.
- Verdict reason: as a historical lesson only; revival or compatibility is not proposed.
### 2. Mailx extensions (header editing, pager, pipe) in ports variant — `consider`
- mailx extensions (header editing, pager, pipe) in ports variant.
### 3. Always-present rescue mailer — `consider`
- always-present rescue mailer.
### 4. Tamlinux relevance — `consider`
- Guaranteed-present minimal mailer in base system - Tamlinux rootstock should ship equivalent; scriptable stdin/stdout behaviour. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 5. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **UCB Mail / Berkeley Mail**, **BSD mail/mailx**, **Heirloom mailx** — one family tree: origin, living base-system lineage, and the portable branch s-nail descends from. A small always-present mailx is feasible in a base system; Tamlinux's rootstock could carry the equivalent rescue mailer.

## Relationship to tam-clif phases
- PH06 (async, ex-commands, binds.ini, help bar, planned) — main home for UI/command ideas.

## Things to avoid
- **Reviving or cloning it — `reject`.** Historical programs are evidence for design lessons, not candidates to resurrect or keep compatible with.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/freebsd/freebsd-src>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: BSD mail/mailx).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Historical / influential.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial verification: licence varies by variant/file; NetBSD/OpenBSD specifics not checked.
