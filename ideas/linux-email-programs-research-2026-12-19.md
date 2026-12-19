# Command-line and text-terminal email programs for Linux

**Date:** 2026-12-19
**Companion spreadsheet:** `linux-email-programs-2026-12-19.csv` (134 rows)
**Status of recommendations:** proposals only. No Tamlinux decision is recorded
or implied by this report, and the Tamlinux mail component discussed below is
unnamed.

## Scope and methodology

Fred asked for comprehensive market research on command-line email programs
for Linux, listing the ones with interesting ideas for what an email program
running in a text terminal should do, with name, principal developer,
programming language(s), and source-repo link. Asked the usual scope
questions, Fred answered (2026-12-19): "Nope, just do your research and make
sure you cover the most popular programs." So there is no Tamlinux name or
narrow focus to frame around; the lessons section addresses an unnamed
Tamlinux terminal email program. The most popular programs are covered and
checked first — NeoMutt, Mutt, aerc, Alpine, meli, Himalaya, alot/notmuch,
mu4e, Gnus, s-nail, nmh, Sup, Astroid, isync/mbsync, OfflineIMAP, msmtp, and
their peers — and the long tail is sampled, not a census.

Scope defaults used:

- **Main scope:** email programs that run in a text terminal on Linux and
  carry a distinct idea. Two flagged exceptions sit in `terminal-mua` because
  their design is the point: Astroid (graphical GTK/WebKit notmuch client)
  and Heliotrope (search-centric mail backend with a JSON API, not a TUI).
- **Adjacent, counted separately:** sync/index/search/send/filter/
  address-book/crypto/rendering plumbing where the idea affects client
  design (isync/mbsync, OfflineIMAP, notmuch, mu, msmtp, fdm, imapfilter,
  afew, khard, vdirsyncer, lieer, mujmap, mblaze, urlscan, mailcap tools…).
- **Historical/dead/influential** programs are included and marked as such.
- **GUI-only clients** appear only as a small, explicit boundary set (8 rows),
  each kept for one distinct idea.
- Every row must earn its place with a distinct idea; duplicates and trivial
  wrappers were dropped. The long tail is sampled, not exhaustive.

Research was done in six parallel category slices, then deduplicated and
merged. Developer, language, repo, licence, and status were checked against
primary sources (project site, repository, documentation) where possible;
where a field rests on secondary or distro-packaging sources, the row's
`verification_notes` says so and names the weak field. `source_repo` URLs
were copied verbatim from tool results, never guessed from a name or domain;
where no public repo was found the cell reads exactly `No public repo found`
and the note explains. Nothing was run-tested — no MUA was installed.
Performance wording is upstream claims, unbenchmarked. Status is framed
as-of 2026-12-19; release versions are not asserted unless a source dated
them and they matter.

Seed-list coverage and deliberate omissions:

- **flea** was checked and omitted: historically it is Mutt's bug-report
  script flea(1), and the current prominent `flea` is a file manager. Not an
  MUA.
- **gmailieer** is one row under its successor name, lieer (formerly
  gmailieer) — a rename, not a distinct design.
- **retagger** and **nmdm** were omitted: no mail tool by those names could
  be verified (a Docker-image retagger and a FreeBSD null-modem device,
  respectively).
- **termail / ccmail / mailtui / emv**: `termail` and `mailtui` are real
  names shared by several small unrelated projects; sampled out in favour of
  clearer modern TUIs (TideMail, tuimail, Indicium Mail TUI, Matcha). No
  convincing distinct `ccmail`/`emv` terminal MUA with a repo was found.
- **age** was omitted deliberately: file encryption with no mail/OpenPGP
  relevance.
- **Servers** (Postfix, Exim, Dovecot, Cyrus) are out of scope; OpenSMTPD
  appears once as a labelled boundary row. Sieve/ManageSieve tooling is a
  known gap; imapfilter covers client-driven server filtering. SpamAssassin
  was left out in favour of bogofilter as the local trainable-filter
  representative.
- **mdir-utils/md**: no distinct project by that name was found. The row
  covers skx's maildir-utils → maildir-tools (archived) and is flagged
  partial; if a different `md` was meant, that row needs replacing.

## Counts (verified against the CSV)

| Category | Rows |
|---|---:|
| terminal-mua | 25 |
| editor-embedded | 12 |
| historical | 15 |
| search-index-tag | 18 |
| sync-fetch-filter-send | 25 |
| maildir-tools-addressbook | 23 |
| crypto-privacy | 8 |
| gui-boundary | 8 |
| **Total** | **134** |

- Rows with `No public repo found`: **17** (mostly historical programs
  distributed as tarballs, Usenet archives, or commercial products).
- Rows carrying a partial-verification flag in `verification_notes`: **98**.
  The flag is usually narrow — a licence clause, a historical program's
  language, an individual authorship inside a project, a status pace — and
  the note names the weak field. Treat flagged fields as "check before
  relying on it," not as wrong.
- CSV columns: `name, category, principal_developer,
  programming_languages, source_repo, interesting_ideas, platform, status,
  licence, tamlinux_relevance, verification_notes`.

## Terminal MUAs (25)

The living centre of gravity has three shapes: the configurable folder MUA
(Mutt/NeoMutt, Alpine), the multi-backend modern TUI (aerc, meli, Himalaya
and the new Go/Rust TUIs), and the search-first threads-with-tags client
(Sup, alot, Astroid, bower). Underneath all three sits the oldest shape of
all: nmh's small commands, where the shell is the UI.

- **NeoMutt** — the patch-collection fork that became the project: sidebar,
  notmuch integration, NNTP, Lua scripting, visible state everywhere. Its
  deep configuration is both the power and the burden; a new user faces a
  config file before they face their mail.
- **Mutt** — the small MIME core that delegates editor and pager, with
  macros, threading, and regex patterns. The delegation habit (compose in
  `$EDITOR`, page in `$PAGER`, query addresses externally) is the idea that
  outlived every feature.
- **aerc** — tabs with an embedded terminal, so editor, git, and patch
  application happen in situ; IMAP/JMAP/Maildir/notmuch/mbox backends;
  ex-commands and filters. Notably, even with native IMAP, its full-offline
  story is Maildir plus mbsync/OfflineIMAP, triggered via a `check-mail-cmd`
  hook.
- **Alpine** (and **re-alpine**, the community fork that bridged the
  University of Washington era to the current one) — discoverable on-screen
  menus, built-in help and setup, the Pico composer, and roles (identities).
  This is the novice path Pine invented, kept alive; re-alpine is also a
  governance lesson in how a semi-free licence eventually forces a fork.
- **meli** — one Rust TUI over Maildir/mbox/notmuch/IMAP/JMAP/NNTP, TOML
  themes, Cargo feature-gating so backends can be compiled out, and a melib
  library split under the UI. Feature-gating is an old-hardware footprint
  idea; the size claims are claims, to be measured.
- **Himalaya** (Pimalaya) — a stateless CLI with JSON output and schemas,
  unified and protocol-level APIs, a REPL, MCP exposure for agents, I/O-free
  libraries underneath, and an autodiscovery setup wizard. **himalaya-tui**
  and the editor front ends (himalaya-vim, below) share its config and
  libraries: one core, many faces. The agent/script seam is powerful and
  needs explicit permission design — an agent that can read mail can also
  send it.
- **s-nail** — the living POSIX mailx/Berkeley Mail descendant: ed-like
  commands, macros, small enough to be a base-system rescue mailer.
- **nmh** — no single program: `inc`/`scan`/`show`/`comp`/`repl`/`pick`
  over MH file-per-message folders. Sequences and shell pipelines are the
  interface. Every "small tools" design since (mblaze especially) is
  answering nmh.
- **Cone** — mail and news in one console client, built on the LibMAIL API
  shared with Courier: the library/client split again, in C++.
- **Lumail2** — modal Maildir client whose UI and compose logic are written
  in Lua, with Lua-function keybindings. The direct precedent for a Tamlinux
  Lua seam, albeit on old Lua versions.
- **nmail** — Alpine-like UI, single-account focus, SQLite cache that can be
  encrypted. A reminder that "one account, done simply" is a legitimate
  product shape.
- **Sup** — threads-with-tags, archive/tag/mute, full-text search (claim),
  Ruby hooks: search-first before the notmuch clients existed.
- **alot** — notmuch buffers behind a command-prompt interface (Python/urwid).
  **Astroid** is the same idea as a graphical GTK/WebKit client that
  delegates fetch/sync/send entirely; its WebKit weight is the anti-pattern
  for old hardware. **bower** is a curses notmuch front end that can call
  notmuch on a remote mail host over ssh — thin client, remote index.
  **mutt-kz** put libnotmuch inside Mutt (virtual folders as saved queries,
  tag editing, sidebar) and is deprecated in favour of NeoMutt, which
  absorbed the idea. **Heliotrope** (backend, JSON-over-HTTP API) and
  **Turnsole** (its thin curses client) split the search-first design across
  a network seam; both are archived, which is itself data about maintenance
  cost.
- Newer TUIs sampled: **TideMail** (Go/Bubble Tea, one-screen
  accounts/labels/list/reader, unified inbox, OAuth, headless JSON sharing
  the same cache/outbox), **Matcha** (Go/Bubble Tea, IMAP/JMAP/POP3/Maildir,
  plugin marketplace and daemon per secondary claims), **tuimail**
  (Rust/ratatui, autodiscovery, keychain, offline cache, a `--demo`
  fake-mail mode and setup diagnostics, MCP agent access), **Indicium Mail
  TUI** (Rust three-pane, SQLite/FTS, IMAP IDLE, in-TUI OAuth, single-binary
  claim), **Vmail** (Vim itself as a Gmail UI — the editor-as-MUA extreme).
  The recurring new ideas are autodiscovery wizards, demo/diagnostic modes,
  and agent access; the recurring risk is single-maintainer churn.

## Editor-embedded (12)

Emacs and Vim clients treat mail as text in the editor the user already
lives in, and they are where several modern ideas were prototyped first.

- **Gnus** — mail and news as groups with scoring, splitting, and back ends
  for almost everything; the maximalist pole. **Rmail** is the minimalist
  pole, with the cautionary Babyl-format conversion trap (see Historical).
- **mu4e** (over mu) and **notmuch-emacs** (over notmuch) — saved searches
  and bookmarks presented as folders, mark-then-execute batching, compose in
  the editor with the full text toolchain available. These are the
  search-first idea with the best compose story in the catalog.
- **Wanderlust** and **Mew** — folder specifications unifying
  IMAP/POP/NNTP/MH/Maildir behind one spec language, virtual folders,
  disconnected cache, mark-then-execute. Wanderlust sits on **SEMI**
  (MIME view/compose UI) over **FLIM** (MIME parse/encode library): the
  cleanest MIME library/client split in the catalog.
- **VM (View Mail)** and **MH-E** — VM's virtual folders and digest handling;
  MH-E as a thin Emacs face over nmh commands, delegating storage and
  protocol work to the small tools.
- **notmuch-vim** and **himalaya-vim** — distinct Vim front ends over an
  indexer and a CLI respectively; both prove the front end can be thin if
  the core exposes a good command/JSON surface.

## Historical / influential (15)

- **MH (original)** — file-per-message folders and one command per job, from
  RAND and UC Irvine; nmh is the living descendant. The idea that a mailbox
  is a directory of plain files still underpins Maildir practice.
- **Elm** and **Pine** — on-screen menus and single-key commands for
  novices; Pine's Pico composer and roles. Pine's semi-free University of
  Washington licence barred modified redistribution and eventually produced
  Alpine — licensing as a design force.
- **Mush (Mail User's Shell)** and its commercial successor **Z-Mail** —
  a mail shell with scripting, variables, and hooks: the ancestors of
  Lua-controlled clients (and of exmh's Tcl hooks).
- **UCB Mail / Berkeley Mail**, **BSD mail/mailx**, **Heirloom mailx** — one
  family tree: origin, living base-system lineage, and the portable branch
  s-nail descends from. A small always-present mailx is feasible in a base
  system; Tamlinux's rootstock could carry the equivalent rescue mailer.
- **metamail** — mailcap dispatch of MIME parts to external viewers: the
  small-core version of the FLIM/SEMI split, and the ancestor of xdg-open
  style handler registries.
- **exmh** and **xmh** — graphical faces over MH commands; exmh's Tcl hooks
  and background inc are early "thin front end, scriptable" evidence.
- **Babyl** — MIT ITS/TOPS-20 Emacs mail with labels and survey mode
  (recursive edit, Dired-style) in the 1970s: tags and mark-then-execute
  before folders won. Its private format is the anti-lesson Rmail inherited.
- **MM (Columbia MM)** — context-sensitive help, completion, and command
  history in a mail shell; discoverability ideas Alpine later popularised.
- **Andrew Messages / AMS** — rich structured mail with custom formats that
  lost to MIME: interoperability beats expressiveness.
- **Mailpile** — web/GUI boundary case counted here: tags, fast search
  (claim), PGP key generated by default — then the v1 codebase halted
  pending a Python 3 rewrite (Moggie). Default-on crypto in an unmaintained
  client is worse than opt-in crypto in a maintained one.

## Search / index / tag (18)

- **notmuch** and **mu** — one Maildir pool, Xapian index, tags and fielded
  queries (`from:`/`tag:`/`date:`) instead of folders; CLI plus library plus
  hooks, with alot/aerc/Emacs/mu4e as replaceable front ends. The mail files
  are the truth; the index is a rebuildable cache. Backup means backing up
  mail, not the index.
- **mairix** — a much smaller word index that materialises search results as
  a match folder of symlinks, bridging search back into folder-based tools.
- **afew** — auto-tagging rules over notmuch: header/folder rules, list-id
  tags, killed threads, spam flush, thread propagation, and a mover with
  dry-run. Rules plus dry-run is the safe shape for automation that moves
  mail.
- **lieer (formerly gmailieer)** and **mujmap** — tag synchronisation with
  Gmail labels and JMAP keywords respectively. Provider labels are tags with
  foreign vocabularies; mapping tables and ignore lists are part of the
  design. lieer also shows the deployment cost when a provider requires
  your own OAuth client, and it cannot delete remote messages — a safety
  property worth copying deliberately.
- **muchsync**, **notmuch-sync**, **nmbug / notmuch git** — three more
  answers to "tags must sync or they die": pairwise version vectors (and
  muchsync never deletes mail files), mbsync-compatible revision sync, and
  tags stored in git keyed by Message-ID, with guards against mass tag
  changes.
- **public-inbox** and **lei** — mailing-list archives as git repositories,
  Message-ID permalinks, and local search over fetched mail. Message-ID as
  a durable handle is the transferable idea.
- **b4**, **git send-email**, **patatt**, **Patchwork** — the patch workflow
  is mail workflow with state: fetch a series by one Message-ID, trailers,
  PGP attestation, review states. Any Tamlinux mail tool that ignores
  patches ignores how a large part of Linux development actually moves.
- **maildir-rank-addr** and **notmuch-addrlookup** — addresses derived from
  the mail itself, ranked by frequency/recency/role, emitted as plain
  TSV/grep-able text or mutt-query output. No contacts silo required to
  start. (notmuch-addrlookup's licence is in conflict between sources —
  MIT vs GPL-3+; verify before reuse.)
- **Recoll** — one labelled boundary row: relevance-ranked general desktop
  search that indexes mail. Mail wants boolean fielded precision more than
  ranking.

## Sync / fetch / filter / send (25)

The strongest pattern in this slice: **one named component owns each network
job, and the mail reader owns none of them.**

- **Sync owner:** **isync/mbsync** or **OfflineIMAP/OfflineIMAP3** owns
  IMAP↔Maildir state (UID mapping, deletions, flag propagation, partial
  mirrors). mbsync's design points worth stealing: UID-based identification
  so conflicts cannot occur, one local text state file per mailbox pair
  protected against concurrent processes, and mailboxes safely modifiable
  while sync runs — which is what lets reader, indexer, and syncer coexist
  without a lock-step daemon.
- **Fetch owner:** **fetchmail**, **getmail6**, **mpop**, **fdm** retrieve
  and hand off to Maildir/mbox/MDA. Fetch is one-way and
  destructive-by-default (delete-after-download is a setting, not a law);
  it is not sync. fetchmail's forwarding into a local SMTP/LMTP server
  assumes a local mail system exists — an assumption Tamlinux should make
  explicitly or not at all.
- **Filter owner:** **procmail**/**maildrop**/**fdm** rules at delivery
  time, **imapfilter** rules on the server before anything downloads,
  **bogofilter** as a trainable pipe stage. Three places to filter, with
  different bandwidth and visibility trade-offs. imapfilter is also the Lua
  data point: Lua as configuration *and* extension language, with Lua 5.5
  listed among supported versions — directly checkable against Fred's
  Lua 5.5-written-5.4-compatible rule.
- **Send owner:** **msmtp** (immediate SMTP submission behind a
  sendmail-compatible interface) versus **nullmailer**/**dma** (queued local
  relay with retry). On a laptop that goes offline, the difference that
  matters is the visible outbox queue: who holds unsent mail, who retries,
  and can the user see and cancel it. **sSMTP** and **esmtp** are the
  cautionary rows — relay-only sendmail clones, both unmaintained, because
  TLS/auth expectations moved under them.
- **Notify owner:** **goimapnotify** (and its inactive predecessor
  **python-imapnotify**) holds the IMAP IDLE connection and runs a script on
  change, making sync event-driven instead of polled.
- **Auth owner:** **oama** (successor to mailctl) authorises and renews
  OAuth2 tokens for clients that can use a token but cannot run a browser
  flow; sync/send tools call a token command instead of each embedding
  OAuth. getmail6's `password_command` and goimapnotify's `passwordCMD`
  show the same seam from the consumer side. Deaths in this slice come from
  auth/TLS churn, not features — OAuth token ownership is now a first-class
  component.
- **Backup/migration owner:** **imapsync** (IMAP→IMAP, one-way, no
  duplicates) and **imap-backup** (keep-all vs mirror) are not daily sync.
  Keep-all protects against server-side deletion; a mirror faithfully
  propagates it. Conflating backup with sync is how people lose mail
  confidently.
- **Calendar/contacts analogue:** **vdirsyncer** and its Rust rewrite
  **pimsync** apply the pair-of-storages model to CalDAV/CardDAV/local vdir.
  pimsync's split (vstorage sync library; CLI only parses config and runs
  the algorithm) is the cleanest library/CLI separation in the slice.
  EUPL-1.2 licence and Rust footprint are open questions, not defaults.
- **Adapter owner:** **DavMail** translates Exchange/Office 365 into local
  POP/IMAP/SMTP/CalDAV/CardDAV/LDAP so the MUA never learns Exchange. The
  pattern transfers even if a Java daemon does not fit old hardware.
- **syncmaildir (smd)** — archived, but its shape is Tamlinux-like: C
  mechanism computing a Maildir delta (`mddiff`), Lua/shell policy on top.
  It exists because Maildir state is filenames: flags live in renames, so
  naive file sync misreads state changes as delete+create.
- **OpenSMTPD** — boundary row only: a full SMTP server. If Tamlinux ever
  needs a local submission daemon, the lessons are readable config rules,
  privilege separation, and `smtpctl` impersonating the historical sendmail
  commands — not "ship a mail server by default."

Cross-cutting: single-maintainer longevity is the norm (imapsync, DavMail,
fdm, dma, getmail6's fork), several decades old and still the right tool.
Plan for auth/TLS churn, not feature competition.

## Maildir tools / address book (23)

- **mblaze** — the reference design: MH-inspired one-job C tools
  (mlist/mscan/mshow/mthread/mpick/mcom), no cache or database, sequences
  as newline-separated file lists, current message as a symlink, explicit
  arguments for scripting versus defaults interactively.
- **maildir-tools** (formerly maildir-utils) — three format-string
  primitives (folders/messages/message) with a read-only client built on
  them; `#{from.name}`-style formatting as a seam. Archived; see the
  naming caveat in Methodology.
- **grepmail**, **mboxgrep**, **archivemail** — index-free search over
  mbox/Maildir (including compressed and HTML-as-rendered), a tiny C
  selector, and retention/compress/delete by age. archivemail is
  Python-2-era and unmaintained, but the retention lesson stands: dry-run,
  verify before delete. grepmail's `anonymize_mailbox` for bug reports is a
  feature worth copying.
- **ripMIME**, **tnef**, **reformime**, **alterMIME** — attachment handling:
  list parts with type/size/name first, extract with unique names, no
  overwrite, path-traversal defence, recursion limits; tnef for winmail.dat
  containers; reformime as a stdin/stdout MIME transformer seam; alterMIME
  for the inverse operation — strip the payload, keep the message. These
  parsers are security-critical; their CVE histories say so.
- **urlscan**, **urlview**, **extract_url** — decode MIME *before*
  extracting URLs (quoted-printable/base64 and format=flowed break naive
  regexes), show each URL with surrounding context, reveal the full
  unshortened target, edit before open, copy to clipboard (wl-copy), and
  run handlers via argv/pipe (`--run-safe`) instead of shell interpolation.
  Never auto-open; never build a shell command string out of a URL from
  mail.
- **w3m** — the safe end of HTML rendering: text dump, no JavaScript, tables
  rendered to plain text, its own mailcap. Still a C parser of hostile
  HTML; charset/width handling and external-viewer invocation are attack
  surface.
- **mime-support / mailcap (run-mailcap)** — one auditable registry mapping
  MIME types to view/edit/compose/print commands with user override. Policy
  is code: every entry is a command template fed attacker-controlled
  filenames and types, so quote/validate, prefer argv-style handlers, and
  show the user what will run.
- **MHonArc** and **Hypermail** — mail-to-HTML archiving, with Hypermail's
  README warning as the clearest statement that mail-generated HTML is
  untrusted (SSI/XSS/PHP): allowlist attachment types, add a CSP, least
  privilege. A Tamlinux "export to HTML" must escape and treat embedded
  HTML as data.
- **muttprint** — printing/PDF as a formatter pipe with mail content escaped
  before typesetting, not a reader feature.
- Address book: **lbdb** federates — one query protocol, many small backends
  (harvested `From:` addresses, abook, goobook, khard, mu, notmuch, LDAP,
  vCard files, mutt aliases). **abook** shows a single-user C/ncurses book
  with mutt query mode needs no server or database engine. **khard** keeps
  one `.vcf` per contact in a vdir and **khal** does the same with `.ics`
  events; sync is vdirsyncer's job and the cache DB is disposable. khard's
  warning matters: vCard interoperability is inconsistent, read-only use is
  safest, preserve unknown fields on edit. **goobook** shows the OAuth/setup
  cost of a proprietary contacts backend; **pycarddav** was declared dead by
  its author in favour of vdirsyncer+khard. Harvested addresses are a
  first-class source everywhere: offer add-sender and
  complete-from-history before asking users to maintain a contacts database.

## Crypto / privacy (8)

- **Autocrypt** — the design to copy, not a library to adopt. Level 1 is a
  small state machine: an `Autocrypt:` header carrying the sender's public
  key, a `prefer-encrypt` preference, peer state with timestamps, and a
  setup message (36-digit code) for moving a secret key to a second device.
  It defends against passive collection only, and says so. For Tamlinux:
  parse/emit the header, keep peer state in a plain file, and show
  encryption state visibly — never make the user remember which
  correspondents are encryptable.
- **GnuPG / GPGME** and **Sequoia PGP (sq)** — the separate crypto seam:
  GPGME's C API with gpg-agent owning passphrases/smartcards, versus
  Sequoia's Rust library-first design, certificate store, and RFC 9580/v6
  direction against GnuPG's LibrePGP divergence. A terminal client can
  defer the choice by calling whichever is installed, but key storage and
  trust display differ enough that the UI should not pretend they are
  identical. Never hold passphrases in the mail UI; never invent a plugin
  ABI for crypto.
- **Enigmail** — the failure mode: crypto bolted onto a host's legacy
  add-on API died when Thunderbird removed that API, and Thunderbird then
  absorbed OpenPGP (RNP library, chosen largely on licensing grounds).
- **Mailvelope** and **OpenKeychain** — the same seam in browser and
  Android form: crypto provider outside the mail UI.
- **pEp (pretty Easy privacy)** — automatic key management plus a
  traffic-light privacy rating instead of fingerprints is the most
  borrowable UX in the slice; the organisation ceased development (Jan 2024,
  secondary source), so it is a design reference and a single-vendor
  warning only.
- **Hagrid (keys.openpgp.org)** — consent-verified key discovery: identities
  published only after email consent, third-party signatures stripped.
  Either that or in-band Autocrypt keys is defensible; silently trusting
  unverified keyserver data is not.

## GUI boundary (8)

Kept small and explicit; each row exists for one distinct idea.

- **Delta Chat (Desktop)** — chat-over-email with Autocrypt at consumer
  scale; the Electron cost is the counter-lesson.
- **Proton Mail Bridge** — verified 2026-12-19: the repo is public and
  GPL-3.0; the lock-in is the paid Proton account, not closed code. The
  reusable idea is the localhost IMAP/SMTP bridge in front of an ordinary
  client.
- **Claws Mail** — C/GTK, plugins, MH folders: the closest GUI analogue to
  the terminal designs. **Sylpheed** — the LibSylph library/app split.
- **Mozilla Thunderbird** — autoconfig and integrated OpenPGP set user
  expectations a terminal client will be measured against.
- **GNOME Evolution** — the data-server split (shared back end, thin
  clients). **Geary** — conversation view; WebKitGTK HTML mail as
  anti-pattern. **KMail** — Akonadi daemon: shared indexing versus
  always-on cost on old hardware.

## Lessons for a Tamlinux terminal email program

Proposals only; no decision claimed. Frame: an unnamed mail component
running in tam-last (Fred's terminal) on Tamlinux, a Wayland desktop for
Arch on old computers (tam-pane compositor, Ta framework), alongside the
tam-clam shell. Fred's Lua rule applies throughout: new scripts in Lua 5.5
written 5.4-compatible; LuaJIT/5.1-only seams conflict with that rule.

1. **Search-first, tags visible, folders as saved queries.** notmuch/mu/
   Sup/alot/mu4e converge: one mail pool, overlapping tag/query views, a
   message in home+business+Rotary at once — the same whole-set problem
   Fred has with window tags in tam-pane. The non-negotiable UI requirement
   is visible applied tags (and visible account/identity, below), not
   remembering which folder or tag a message lives under. Folders force
   one home per message and filing labour up front; tags defer organisation
   to retrieval time but demand a fast, trustworthy index or mail feels
   lost. mairix's symlink match-folder is the bridge if folder tools must
   also work.
2. **Mail files are truth; the index is a rebuildable cache.** Maildir (or
   MH-style) files plus a derived Xapian/SQLite index; backup and migration
   copy mail, never depend on the index. That also keeps the door open to
   grep/mblaze-style tools that need no index at all.
3. **Separate the network jobs; the reader owns none of them.** Sync
   (mbsync/OfflineIMAP3), fetch, filter, send (msmtp-style immediate or a
   queued visible outbox), notify (IDLE), and auth (OAuth token command)
   are distinct owners with distinct failure modes. Even aerc and meli,
   with native IMAP, treat Maildir plus an external syncer as the offline
   story. A Tamlinux reader that reads Maildir and pipes sending to a
   sendmail interface follows the ecosystem's centre of gravity. If native
   IMAP/JMAP is ever added, meli/aerc feature-gating and Himalaya's I/O-free
   libraries show how to keep it compilable-out for old hardware. JMAP
   support in aerc/meli/Himalaya and mujmap's keyword sync say JMAP is a
   backend to add behind the same seam, not a reason to redesign around a
   server.
4. **Tag sync is the hard part folders hid.** IMAP folders sync by
   construction; local tags need lieer/mujmap/muchsync/nmbug-style
   machinery, provider label translation, and ignore lists. Budget for it
   from day one, with safety properties copied deliberately: never delete
   mail files on sync, dry-run before bulk moves, guards on mass tag
   changes.
5. **Compose in `$EDITOR`, always.** Mutt's delegation, mu4e's editor
   compose, and aerc's embedded terminal agree: the user's editor is better
   than any built-in composer. The mail program owns headers, identity,
   attachments list, and the send decision; the editor owns the text.
   Plain-text-first compose with format=flowed awareness; HTML compose is
   out of scope for a terminal client.
6. **HTML mail and attachments are hostile input.** Prefer the text/plain
   part; render HTML as a no-JavaScript text dump (w3m pattern) or not at
   all; decode MIME before extracting URLs; show links with context and
   edit-before-open; run handlers argv-style, never shell-interpolated;
   list attachments before extracting, extract to a fresh place with unique
   names and path defence, never auto-open. mailcap/xdg-open handler policy
   should be one auditable registry that shows the user what will run.
7. **Identities and accounts must be visible, like tags.** Alpine roles,
   NeoMutt account hooks, and Fred's home/business/Rotary window sets point
   the same way: the current identity (From, signature, FCC/outbox, crypto
   key) should be displayed in the compose and list views, switched as a
   whole set, and impossible to send from by accident. Whole-set switching
   across accounts is the mail analogue of whole-set window switching.
8. **Crypto: Autocrypt state machine plus an external seam.** Parse/emit
   the Autocrypt header, keep peer state in a plain file, show a
   traffic-light encryption state (pEp's UX) in list and compose views, and
   call GPGME or Sequoia `sq` for the actual cryptography — passphrases
   belong to the agent, never the mail UI. Defer the GnuPG-vs-Sequoia fork
   by shelling out; do not pretend their trust displays are identical.
9. **Patch and git workflow is mail workflow.** Message-ID as durable
   handle (public-inbox permalinks, b4 fetch-by-ID), thread view that
   understands patch series and trailers, apply-patch via pipe to git
   (aerc's embedded terminal), and send via git send-email conventions.
   A Tamlinux mail tool used by its own developers will meet patches
   immediately.
10. **Address book: federate and harvest.** One query seam (lbdb pattern)
    over harvested-from-mail addresses ranked by frequency/recency/role,
    a small local book (abook pattern), and khard vdir contacts; sync stays
    vdirsyncer/pimsync's job. Calendar invites (`.ics` parts) hand off to a
    khal-style vdir tool rather than growing an embedded calendar.
    Complete-from-history before asking anyone to maintain contacts.
11. **Notifications without a daemon empire.** IDLE-driven notify
    (goimapnotify pattern) or simple polling, surfaced through tam-pane;
    per-account/per-tag counts visible at a glance. KMail/Akonadi is the
    warning: shared indexing bought with an always-on daemon is a bad trade
    on old hardware unless measured otherwise.
12. **Old-hardware budgets, stated and measured.** Startup time, RSS, index
    size per 10k messages, and sync CPU on a revived laptop are design
    constraints, not afterthoughts. Every performance claim in this catalog
    (Sup search, meli footprint, Indicium single binary, mpop pipelining)
    is an upstream claim, unbenchmarked here. Feature-gating backends,
    header-only caches, and index-free fallbacks (grepmail/mblaze) are the
    tools; a small always-present mailx-style rescue mode (s-nail/BSD mail
    pattern) belongs in the rootstock.
13. **Lua extension seam, Fred's way.** Lumail2 (Lua-owned UI), NeoMutt Lua
    hooks, imapfilter (Lua config+extension, 5.5 listed), and
    syncmaildir's C-mechanism/Lua-policy split are the precedents. Write
    the seam for Lua 5.5 in 5.4-compatible style; a LuaJIT/5.1-only seam
    (as in some existing tools) conflicts with Fred's rule and locks out
    testers on 5.4. Mush/Z-Mail/exmh show scripting is where mail clients
    have always wanted a control language.
14. **Control socket and scriptability, with safety gates.** Himalaya's
    JSON/schema CLI, mblaze sequences as file lists, and notmuch's CLI+
    library shape all say: every UI action should have a command form, and
    a varlink-style control socket (already a Tamlinux candidate) could
    expose list/search/tag/send to tam-clam and other tools. The new
    MCP/agent seams (Himalaya, tuimail, Indicium) need explicit permission
    design: read, tag, and send are different grants, and sending should
    require confirmation. Mark-then-execute batching (Mew/Wanderlust/mu4e)
    with a visible pending-marks state is the interactive form of the same
    idea.
15. **Discoverability and plain-text-first accessibility.** Elm/Pine/Alpine
    menus, MM's completion and context help, tuimail's `--demo` fake-mail
    mode and setup diagnostics, and Himalaya's autodiscovery wizard are
    how non-experts survive first contact — the Sustainable Practice
    audience. Visible keys, built-in help, no config file required before
    first mail, and a text interface that works with a screen reader and
    over ssh are features, not nostalgia.

## Open questions for Fred

1. Search-first over a local Maildir pool (notmuch/mu shape), folder-first
   (Mutt/Alpine shape), or folder UI over search underneath (mutt-kz/
   NeoMutt shape)?
2. Does the Tamlinux mail component own any network job, or is it strictly
   Maildir-in/sendmail-out with mbsync + msmtp (or equivalents) as separate
   owners? Is a queued, visible outbox required, or is immediate submission
   acceptable?
3. IMAP and JMAP: native backends behind a feature gate, or Maildir-only
   with syncers translating? Which providers must work on day one
   (Gmail OAuth? Exchange via a DavMail-style adapter? Proton via bridge?)?
4. Tag sync across machines/providers: in scope for v1, or local tags only
   with folders as the sync substrate?
5. Crypto in v1: Autocrypt header/state plus external GPGME/`sq`, plain
   OpenPGP sign/encrypt on demand, or deferred entirely?
6. Lua seam depth: configuration and keybindings only, hooks/filters, or
   Lumail2-style Lua-owned views?
7. Agent/script access: JSON CLI, control socket, MCP — which grants
   (read/tag/send) and what confirmation?
8. Old-hardware budget numbers: acceptable startup/RSS/index size on the
   slowest Sustainable Practice laptop, and is a mailx-style rescue mode
   part of the rootstock?
9. Address book and calendar invites: harvest-only to start, or khard/khal
   vdir from the beginning?
10. Patch workflow: first-class (series view, apply, trailers) or just
    good threading plus pipes to git?

## Honest limits

- The long tail is sampled, not a census: 134 rows chosen for distinct
  ideas, with the most popular programs covered first. Whole sub-families
  (notmuch helper scripts, provider-specific fetchers, Emacs/Vim add-ons,
  Sieve tooling) were sampled or omitted as noted.
- 98 of 134 rows carry a partial-verification flag naming a weak field
  (licence clause, historical language/authorship, status pace, developer
  inference). Primary repos/docs were opened for the popular programs and
  many others; the rest rest on search results, project pages, manpages,
  and distro metadata. Verify flagged fields before relying on them —
  especially notmuch-addrlookup's conflicting licence and the
  maildir-tools naming caveat.
- Nothing was run-tested. No MUA, syncer, or indexer was installed or
  executed for this report.
- All performance and footprint claims are upstream claims, unbenchmarked.
- Status is as-of 2026-12-19 from sources consulted that day; single-
  maintainer projects in this space change pace without announcement.
- No Tamlinux decision is recorded here. The lessons are proposals for an
  unnamed component, and the open questions are Fred's to answer.
