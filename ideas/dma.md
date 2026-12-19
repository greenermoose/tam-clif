# Ideas from dma (DragonFly Mail Agent)
## What it is
- **What it is:** Small MTA for home/office: accepts from local MUAs, delivers locally or to smarthost with TLS/auth; deliberately does not listen on port 25.
- **Principal developer:** Simon Schubert.
- **Language:** C. **Licence:** BSD-3-Clause (modified BSD; GitHub metadata NOASSERTION).
- **Status:** Maintained/slow as of 2026-12-19; 0.14 seen. **Platform:** Linux; FreeBSD; DragonFly BSD; Unix-like.
- **Source:** <https://github.com/corecode/dma>
- **Catalogue category:** `sync-fetch-filter-send` (see `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send).

## Ideas worth taking
### 1. Small MTA for home/office: accepts from local MUAs, delivers locally or to smarthost with … — `consider`
- Small MTA for home/office: accepts from local MUAs, delivers locally or to smarthost with TLS/auth.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Deliberately does not listen on port 25 — `consider`
- deliberately does not listen on port 25.
### 3. Tamlinux relevance — `consider`
- Explicit non-goals as design: local submission + relay, no inbound server; BSD C fits Tamlinux size goals. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 4. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Send owner:** **msmtp** (immediate SMTP submission behind a sendmail-compatible interface) versus **nullmailer**/**dma** (queued local relay with retry). On a laptop that goes offline, the difference that matters is the visible outbox queue: who holds unsent mail, who retries, and can the user see and cancel it. **sSMTP** and **esmtp** are the cautionary rows — relay-only sendmail clones, both unmaintained, because TLS/auth expectations moved under them.

## Relationship to tam-clif phases
- PH07 (PGP via external `gpg`, planned) — never embed a crypto stack.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **A second, competing sync/send owner — `reject` unless it replaces a settled choice.** `mbsync` + `msmtp` + `tam-ring access` are already decided; new tools must show a distinct job, not duplicate them.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/corecode/dma>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: dma (DragonFly Mail Agent)).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Search-verified repo/licence via ports; GitHub licence metadata unclassified; not run-tested.
