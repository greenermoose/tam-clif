# Ideas from khard
## What it is
- **What it is:** Console vCard address book over a vdir of one .vcf per contact; mutt/alot query compatibility; explicit warning that vCard interoperability is inconsistent and read-only use is safest.
- **Principal developer:** Eric Scheibler (started); Lucas Hoffmann / lucc (maintainer).
- **Language:** Python. **Licence:** GPL-3.0-only.
- **Status:** Active; 0.22.0 packaged 2026. **Platform:** Linux; Unix; macOS.
- **Source:** <https://github.com/lucc/khard>
- **Catalogue category:** `maildir-tools-addressbook` (see `linux-email-programs-research-2026-12-19.md`, § Maildir tools / address book).

## Ideas worth taking
### 1. Console vCard address book over a vdir of one .vcf per contact — `consider`
- Console vCard address book over a vdir of one .vcf per contact.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Mutt/alot query compatibility — `consider`
- mutt/alot query compatibility.
### 3. Explicit warning that vCard interoperability is inconsistent and read-only use is safest — `consider`
- explicit warning that vCard interoperability is inconsistent and read-only use is safest.
### 4. Tamlinux relevance — `consider`
- Contacts as plain files syncable by vdirsyncer (slice D); preserve unknown vCard fields; warn on edit. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 5. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **muttprint** — printing/PDF as a formatter pipe with mail content escaped before typesetting, not a reader feature. - Address book: **lbdb** federates — one query protocol, many small backends (harvested `From:` addresses, abook, goobook, khard, mu, notmuch, LDAP, vCard files, mutt aliases). **abook** shows a single-user C/ncurses book with mutt query mode needs no server or database engine. **khard** keeps one `.vcf` per contact in a vdir and **khal** does the same with `.ics` events; sync is vdirsyncer's job and the cache DB is disposable. khard's warning matters: vCard interoperability is inconsistent, read-only use is safest, preserve unknown fields on edit. **goobook** shows the OAuth/setup cost of a proprietary contacts backend; **pycarddav** was declared dead by its author in favour of vdirsyncer+khard. Harvested addresses are a first-class source everywhere: offer add-sender and complete-from-history before asking users to maintain a contacts database.

## Relationship to tam-clif phases
- PH04 (threading/search, done) — reconcile any new idea against what landed; do not re-propose it.
- Settled delegation (2026-11-29): `mbsync` syncs, `msmtp` sends, `tam-ring access` supplies credentials; PH06.6 covers setup assets.
- No current phase — address-book/calendar federation is an open question in the research report, not PH05–PH07 scope by default.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source repository: <https://github.com/lucc/khard>
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: khard).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Maildir tools / address book.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Primary repo README opened.
