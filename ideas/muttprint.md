# Ideas from muttprint
## What it is
- **What it is:** Pretty-print mail via LaTeX typesetting from mutt/other CLI clients; header selection and layout for paper/PDF instead of raw dump.
- **Principal developer:** Unknown (partial).
- **Language:** Perl; LaTeX. **Licence:** GPL-2.0-or-later (distro metadata; FAQ says GPL).
- **Status:** Old; 0.73 packaged; AUR build problems reported. **Platform:** Linux; Unix; any Perl+LaTeX system (partial).
- **Source:** No public repo found
- **Catalogue category:** `maildir-tools-addressbook` (see `linux-email-programs-research-2026-12-19.md`, § Maildir tools / address book).

## Ideas worth taking
### 1. Pretty-print mail via LaTeX typesetting from mutt/other CLI clients — `consider`
- Pretty-print mail via LaTeX typesetting from mutt/other CLI clients.
- Verdict reason: promising; judge against pure C17, libtam-only, local-first and TERM=linux constraints before any plan adopts it.
### 2. Header selection and layout for paper/PDF instead of raw dump — `consider`
- header selection and layout for paper/PDF instead of raw dump.
### 3. Tamlinux relevance — `consider`
- Print/PDF export should be a formatter pipe, not built into the reader; escape mail content before LaTeX. Judged against pure C17, `libtam` only, local-first Maildir, delegation of sync/send/auth, and `TERM=linux` parity; a `consider` becomes a plan item only after a source check.
### 4. Research context — `consider`
- From the 2026-12-19 research report (grouped entry): **muttprint** — printing/PDF as a formatter pipe with mail content escaped before typesetting, not a reader feature. - Address book: **lbdb** federates — one query protocol, many small backends (harvested `From:` addresses, abook, goobook, khard, mu, notmuch, LDAP, vCard files, mutt aliases). **abook** shows a single-user C/ncurses book with mutt query mode needs no server or database engine. **khard** keeps one `.vcf` per contact in a vdir and **khal** does the same with `.ics` events; sync is vdirsyncer's job and the cache DB is disposable. khard's warning matters: vCard interoperability is inconsistent, read-only use is safest, preserve unknown fields on edit. **goobook** shows the OAuth/setup cost of a proprietary contacts backend; **pycarddav** was declared dead by its author in favour of vdirsyncer+khard. Harvested addresses are a first-class source everywhere: offer add-sender and complete-from-history before asking users to maintain a contacts database.

## Relationship to tam-clif phases
- PH06/PH07 at earliest — no landed phase claims this idea; treat as `consider` until a plan names it.

## Things to avoid
- **In-process network protocols (TLS/IMAP/SMTP/JMAP) in the core binary — `reject`.** Settled decision: local Maildir in, delegated sync/send/auth out (`mbsync`, `msmtp`, `tam-ring`).
- **Config-before-first-mail and hidden state — `reject`.** Built-in defaults, visible account/identity and visible applied tags/searches (see synthesis).

## Where to look
- Source: No public repo found (no public repository recorded in the catalogue; verify before relying on any detail).
- Catalogue row: `linux-email-programs-2026-12-19.csv` (name: muttprint).
- Research entry: `linux-email-programs-research-2026-12-19.md`, § Maildir tools / address book.
- Project site, README and manpages linked from the source above; read the source only where a `consider` is promoted toward `adopt`.

## Notes
- Upgraded 2026-12-19 from the catalogue CSV and research report, which checked primary sources where its `verification_notes` allow. Evidence depth: primary-docs summary, not source-read and not run-tested, unless a later source check says so.
- Verification notes (catalogue): Partial: project FAQ and distro metadata only; author and repo not verified.
