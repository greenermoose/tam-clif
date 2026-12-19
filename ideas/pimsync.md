# Ideas from pimsync
## What it is
- **What it is:** CalDAV/CardDAV/WebCal/local vdir sync; vstorage library separates sync algorithm from CLI config parsing; libdav/davcli/vparser split; experimental JMAP storage.
- **Principal developer:** Hugo Osvaldo Barrera.
- **Language:** Rust. **Licence:** EUPL-1.2.
- **Status:** Active as of 2026-12-19; 0.7.2 seen in Alpine edge. **Platform:** Linux; Unix-like.
- **Source:** <https://git.sr.ht/~whynothugo/pimsync>
- **Catalogue category:** `sync-fetch-filter-send` (see `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send).

## Ideas worth taking
### 1. CalDAV/CardDAV/WebCal/local vdir sync — `consider`
- CalDAV/CardDAV/WebCal/local vdir sync.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Vstorage library separates sync algorithm from CLI config parsing — `consider`
- vstorage library separates sync algorithm from CLI config parsing.
### 3. Libdav/davcli/vparser split — `consider`
- libdav/davcli/vparser split.
### 4. Experimental JMAP storage — `consider`
- experimental JMAP storage.
### 5. Tamlinux relevance — `consider`
- Calendar/contacts analogue of mbsync and library/CLI split worth copying; EUPL and Rust footprint are decisions, not defaults. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 6. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **Calendar/contacts analogue:** **vdirsyncer** and its Rust rewrite **pimsync** apply the pair-of-storages model to CalDAV/CardDAV/local vdir. pimsync's split (vstorage sync library; CLI only parses config and runs the algorithm) is the cleanest library/CLI separation in the slice. EUPL-1.2 licence and Rust footprint are open questions, not defaults.

## Relationship to tam-clif phases
- Settled delegation (2026-11-29): `mbsync` syncs, `msmtp` sends, `tam-ring access` supplies credentials; PH06.6 covers setup assets.
- No current phase — address-book/calendar federation is an open question in the research report, not PH05–PH07 scope by default.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **A second, competing sync/send owner — `reject` unless it replaces a settled choice.** `mbsync` + `msmtp` + `tam-ring access` are already decided; new tools must show a distinct job, not duplicate them.
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://git.sr.ht/~whynothugo/pimsync>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: pimsync).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Sync / fetch / filter / send.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Primary SourceHut page opened; not run-tested.
