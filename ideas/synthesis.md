# Synthesis of CLI email client ideas

Gathers the best ideas from the per-project files in this folder and
judges them against tam-clif's settled constraints (pure C17, `libtam`
only, local-first Maildir, no in-process network, `TERM=linux` parity).
This is the place to start when looking for things to borrow.

## Scope and method (updated 2027-01-01)

- Covers **all 134 programs** in
  `linux-email-programs-2026-12-19.csv`, reported in detail in
  `linux-email-programs-research-2026-12-19.md`: 25 terminal MUAs,
  12 editor-embedded, 15 historical, 18 search/index/tag,
  25 sync/fetch/filter/send, 23 maildir-tools/addressbook,
  8 crypto/privacy, and 8 GUI-boundary rows. Each has its own
  `ideas/<name>.md` file; the index at the end links them all.
- The December catalogue has two supplemental desktop studies,
  [Omamail](omamail.md) and [Hylki](https://github.com/hyprlab/hylki).
  Hylki was reviewed at documentation and release-note depth.
- **Evidence depth, honestly stated.** The 2026-12-19 artwork is
  primary-docs depth (project site, README, manpages, repo metadata),
  upgraded from the 2026-11-29 starter notes — not a source read of
  134 codebases and not run-testing; nothing was installed. 98 rows
  carry a partial-verification flag naming a weak field, and 17 have
  no public repo. Per-file Notes repeat the flag. An `adopt` still
  requires a source check (and `UPSTREAM.md` recording if code is
  taken) before it becomes code, per README-ideas.
- PH01–PH04 are done. PH05 and PH06 are in progress at 0.6.9.
  The [roadmap](../ROADMAP.md) gives proposed numbers to the remaining
  work and the new candidate phases.

## Already landed — do not re-propose

These ideas from the survey are in tam-clif already (PH02–PH04,
PH05 in part); per-project files keep them for provenance.

- **Local-first, delegate the network.** Read local Maildir/Maildir++
  directly; `mbsync` syncs, `msmtp` sends, `tam-ring access` supplies
  credentials (decided 2026-11-29). (mblaze, nmh, s-nail, isync/mbsync,
  msmtp)
- **One file per message; mail files are truth.** Plain files make
  `grep`/`find`/`git` work on mail; any index is a rebuildable cache.
  (nmh, mblaze, notmuch, mu)
- **Stable identity, not row index.** Cursor/marks/collapse key off
  Maildir filenames and `Message-ID`, so a background rescan cannot
  shift selections. (omamail; reinforced by notmuch/alot)
- **Bounded MIME parsing and the `[filters]` pipeline.** Depth/size
  caps, raw source retained, MIME parts piped through external
  commands with `%1`-style escaped arguments, deadlines and output
  caps, no shell interpolation. (aerc, omamail, nmail, mblaze `mshow`)
- **JWZ threading, incremental search, undoable flag mutations,
  virtual views** over folders, multi-select. (aerc, mblaze
  `mthread`/`mflag`, notmuch/alot/Sup as the tag/search model)
- **`$EDITOR` handoff and template substitution.** Suspend/restore
  instead of an embedded terminal or composer. (aerc avoided,
  mblaze/meli/nmail/Mutt all delegate editing)
- **Intent-based actions with context guards** and the universal
  key map landed in PH04. Shared bindings landed in 0.6.4.

## Best remaining ideas, by phase

### PH05 remaining (proposed 0.6.11 submission)

- **Submit through `msmtp`/sendmail with secrets off `argv` —
  `adopt` (already decided).** `tam-ring access <account>` hands
  tokens over indirectly; stderr bounded; `copy_to_sent` atomic.
  (msmtp, s-nail, nmail, himalaya, omamail)
- **Outbound header safety.** Strip CR/LF/NUL, validate before
  submission, sanitise attachment names (landed in 0.5.2 for the
  compose side; finish it on the submission path). (omamail)
- **Visible identity, switched as a whole set.** The current From,
  signature, FCC/outbox, and crypto key should be visible in list
  and compose views and impossible to send from by accident.
  (Alpine roles, NeoMutt account hooks)
- **Provider setup help stays a helper, not core.** nmail's
  address-driven wizard and Himalaya's autodiscovery are the model
  for optional setup assets (full assets are proposed for 0.6.12). (nmail,
  himalaya)

### PH06 (async, ex-commands, keybinds, parity — in progress)

- **Never block the UI.** Non-blocking event loop pairing input
  with child pipes; `Ctrl+U` sync, async filters/sends, cancel,
  bounded pipes. (aerc's defining principle)
- **Context-aware keybindings files.** `[default]`, `[messages]`,
  `[view]`, `[compose]` tables routed through the one PH04 intent
  dispatch. (aerc, omamail)
- **The `:` ex-command bar** with history and completion, verbs
  guarded by context. alot's command-prompt buffer model and
  Lumail2's Lua-function keybindings are the wider precedents.
  (aerc, alot, lumail2)
- **On-screen help and discoverability first.** Alpine's
  always-visible command list, Elm/MM context help and completion,
  tuimail's `--demo` fake-mail mode and setup diagnostics.
  (alpine, elm, mm, tuimail) — the single best beginner affordance
  in this survey, with remaining coverage proposed for 0.6.14.
- **Per-account tabs with isolated state** (folder, cursor, search,
  draft, sync status). (aerc, meli; nmail shows the simpler
  single-account trade-off)
- **Terminal parity as a matrix, not a hope.** `NO_COLOR`,
  ASCII-only fallback, synchronized output, conditional OSC-8/52.
  (meli documents all of it)
- **Config with built-in defaults** so first mail needs no file.
  (NeoMutt is the cautionary tale: config before mail)

### PH07 (PGP, patches, hardening — planned)

- **PGP via external `gpg`, both directions.** Verify/decrypt on
  read, sign/encrypt on send, status in the viewer, no passphrase
  on `argv`. (aerc, s-nail; PH07.0/PH07.1)
- **Autocrypt state as a plain file plus a traffic-light display —
  `consider`, open question below.** Parse/emit the Autocrypt
  header, keep peer state visible; defer GnuPG-vs-Sequoia by
  shelling out. (autocrypt, pep, sequoia-pgp, gnupg-gpgme)
- **Patch workflow is mail workflow.** `:pipe git am` /
  `git apply --check`, patch-series threading and trailers,
  Message-ID as the durable handle for fetch-by-ID. (aerc, meli,
  b4, lei, public-inbox, patatt, patchwork, git-send-email)
- **Adversarial fixtures and benchmarks.** CRLF/charset/attachment
  edge cases, fuzz corpus, cold-start and large-Maildir numbers
  actually measured. (omamail; PH07.4)
- **Read-only mbox viewer last**, actions hidden there. (PH07.3)

## What Hylki adds

The [Hylki feature list](https://github.com/hyprlab/hylki/blob/main/docs/FEATURES.md)
and [v2.4.0 release notes](https://github.com/hyprlab/hylki/releases/tag/v2.4.0)
support the design review. No source audit or runtime verification was
performed.

- **Visible sender and route — proposed for 0.6.11.** Hylki makes
  aliases explicit. Alpine roles and NeoMutt hooks already point in
  that direction. Confirm the configured identity with the first
  interactive send. Per-alias routes and plus-address matching remain
  open in [P05](../plans/P05-compose-and-send.md).
- **Failure recovery belongs in the first send path.** Keep the draft
  recoverable and distinguish uncertain SMTP delivery from a failed
  Sent copy. An editable Outbox is required for 1.0.0. Pre-dispatch
  Undo Send has its own proposed milestone in [P15](../plans/P15-outbox-and-local-views.md).
  Scheduling and automatic retry need a dispatcher and explicit policy.
- **Show Sent and Archive replies in the same conversation.** This is
  a useful extension of the existing JWZ threads. P15 proposes it
  within one account, followed by a unified Inbox and named searches
  built on P04's virtual views and notmuch/alot's query model. Start
  with local headers and flags. Provider tag sync stays open.
- **Turn server quirks into test cases.** The release notes describe
  incomplete moves and deletion-related mail loss. Alongside the
  Yahoo download failures tam-clif has already seen, this supports
  exercising interrupted and rejected writes before enabling two-way
  sync. See proposed 0.6.10 in [P06](../plans/P06-async-and-commands.md).
- **Keep open** manual-only filing rules with a stop rule. Reader
  privacy also belongs in the hardening fixtures. Built-in groupware,
  GOA, new protocol engines and automatic remote-content fetches are
  outside the roadmap.

## Cross-cutting lessons (no phase owns them yet)

- **Search-first with visible tags vs folders is still Fred's call.**
  notmuch/mu/Sup/alot/Astroid converge on one pool, overlapping
  tag/query views, folders as saved searches — but PH04 landed
  folders plus virtual views. The reports add evidence (tag sync
  is the hard part folders hid: lieer, mujmap, muchsync, nmbug;
  mairix's symlink match-folder bridges folders and search), they
  do not reopen the decision.
- **Every UI action should have a command form** — mblaze
  sequences, notmuch CLI+library, Himalaya's JSON/schema CLI.
  Agent/MCP seams (himalaya, tuimail, indicium-mail-tui) need
  explicit grants: read, tag, and send are different permissions,
  and sending needs confirmation.
- **HTML mail is hostile input.** Prefer text/plain; render HTML
  as a no-JavaScript text dump via `[filters]` (w3m pattern);
  decode MIME before extracting URLs; argv-style handlers from one
  auditable mailcap-style registry. (metamail, mime-support/mailcap,
  w3m, urlscan, extract_url, omamail)
- **Address book: harvest first, federate later.** Complete from
  mail history ranked by frequency/recency (lbdb pattern,
  maildir-rank-addr, notmuch-addrlookup), then vdir contacts
  (khard, pycarddav) synced by vdirsyncer/pimsync. Calendar
  invites hand off instead of growing a calendar. (Open question.)
- **Notifications without a daemon empire.** Polling now; IDLE
  notifiers (goimapnotify, python-imapnotify) only behind measured
  need. KMail/Akonadi is the warning against buying indexing with
  an always-on daemon on old hardware. (kmail, goimapnotify)
- **Separate owners, separate failures.** Sync, fetch, filter,
  send, notify, and auth fail differently; keep them distinct
  processes with distinct reports. Fetch (fetchmail, getmail6,
  mpop, fdm) is one-way and destructive-by-default — not sync.
  (isync-mbsync, offlineimap, fdm, imapfilter, procmail, maildrop,
  bogofilter)
- **Old-hardware budgets must be measured, not claimed.** Every
  footprint/speed claim in the catalogue (Sup, meli, Indicium,
  mpop pipelining) is an upstream claim. A small mailx-style rescue
  mode (s-nail, bsd-mailx, heirloom-mailx) belongs in the rootstock
  thinking. (Open question: the numbers.)
- **A Lua seam, Fred's way — open question.** Lumail2 (Lua-owned
  UI), NeoMutt Lua hooks, imapfilter (Lua config + extension),
  syncmaildir's C-mechanism/Lua-policy split. Any seam is written
  for Lua 5.5 in 5.4-compatible style; LuaJIT/5.1-only designs
  conflict with the house rule. Depth (config only vs hooks vs
  Lua-owned views) is Fred's call.

## Ideas to reject outright

- Embedding TLS/IMAP/SMTP/JMAP/NNTP inside the TUI binary.
  (aerc, himalaya, nmail, matcha, alpine, meli)
- Embedded terminal emulator (PTY) inside tabs. (aerc, meli)
- `ncurses`/`tcell`/`terminfo` dependency, or a heavy runtime
  (Rust+tokio, Go, Python, Ruby) as a core dependency.
  (neomutt/alpine/nmail/matcha; himalaya, alot, sup, meli, matcha)
- Xapian/notmuch/SQLite index as a hard dependency of the core
  binary. External or optional only. (notmuch, alot, sup, mu)
- GUI, bar-widget, calendar, or AI coupling in the core client.
  (omamail as a whole; the 8 GUI-boundary clients as models)
- Our own sync engine, OAuth2 client, or crypto stack. Delegate:
  mbsync, msmtp, tam-ring, gpg. (offlineimap as a second owner,
  davmail/proton-bridge as core assumptions)
- HTML compose, JavaScript rendering, auto-opening attachments
  or URLs. (omamail pipeline; mailpile's default-on crypto in an
  unmaintained client is the cautionary form)

## Cross-cutting cautions

- **Vendor bias.** The earlier catalogue was Forward Email's;
  the 2026-12-19 research checked primary sources where flagged.
  Unflagged does not mean certain.
- **Arch packaging.** Much of the long tail is AUR or unpackaged;
  tam-clif delegates only to tools it can name in the base install
  or a decided optional set (mbsync, msmtp, gpg, w3m).
- **OAuth2 friction.** Leave provider sign-in to `tam-ring
  authorize` once + `tam-ring access` per use. See
  `arch/accounts-and-sync.md`.

## Fred’s 1.0.0 decisions and remaining questions

On 2027-01-01 Fred made the editable Outbox and conversations
spanning Inbox, Sent and Archive requirements for 1.0.0. The
unified Inbox follows both. See [P15](../plans/P15-outbox-and-local-views.md).

Earlier open questions include local tags and their persistence, Autocrypt in v1
or deferred; Lua seam depth; agent/script grants and confirmation;
old-hardware budget numbers and the rescue-mailer question;
harvest-only address book vs vdir from the start; patch workflow
first-class vs threading-plus-pipes.

## Per-program index (134 catalogue programs + Hylki and Omamail)

- [abook](abook.md) — `maildir-tools-addressbook`
- [aerc](aerc.md) — `terminal-mua`
- [afew](afew.md) — `search-index-tag`
- [alot](alot.md) — `terminal-mua`
- [Alpine](alpine.md) — `terminal-mua`
- [alterMIME](altermime.md) — `maildir-tools-addressbook`
- [Andrew Messages / AMS](ams.md) — `historical`
- [archivemail](archivemail.md) — `maildir-tools-addressbook`
- [Astroid](astroid.md) — `terminal-mua`
- [Autocrypt](autocrypt.md) — `crypto-privacy`
- [b4](b4.md) — `search-index-tag`
- [Babyl](babyl.md) — `historical`
- [bogofilter](bogofilter.md) — `sync-fetch-filter-send`
- [bower](bower.md) — `terminal-mua`
- [BSD mail/mailx](bsd-mailx.md) — `historical`
- [Claws Mail](claws-mail.md) — `gui-boundary`
- [Cone](cone.md) — `terminal-mua`
- [DavMail](davmail.md) — `sync-fetch-filter-send`
- [Delta Chat (Desktop)](delta-chat.md) — `gui-boundary`
- [dma (DragonFly Mail Agent)](dma.md) — `sync-fetch-filter-send`
- [Elm](elm.md) — `historical`
- [Enigmail](enigmail.md) — `crypto-privacy`
- [esmtp](esmtp.md) — `sync-fetch-filter-send`
- [exmh](exmh.md) — `historical`
- [extract_url](extract-url.md) — `maildir-tools-addressbook`
- [fdm](fdm.md) — `sync-fetch-filter-send`
- [fetchmail](fetchmail.md) — `sync-fetch-filter-send`
- [FLIM](flim.md) — `editor-embedded`
- [Geary](geary.md) — `gui-boundary`
- [getmail6](getmail6.md) — `sync-fetch-filter-send`
- [git send-email](git-send-email.md) — `search-index-tag`
- [GNOME Evolution](gnome-evolution.md) — `gui-boundary`
- [GnuPG / GPGME](gnupg-gpgme.md) — `crypto-privacy`
- [Gnus](gnus.md) — `editor-embedded`
- [goimapnotify](goimapnotify.md) — `sync-fetch-filter-send`
- [goobook](goobook.md) — `maildir-tools-addressbook`
- [grepmail](grepmail.md) — `maildir-tools-addressbook`
- [Hagrid (keys.openpgp.org)](hagrid.md) — `crypto-privacy`
- [Heirloom mailx](heirloom-mailx.md) — `historical`
- [Heliotrope](heliotrope.md) — `terminal-mua`
- [himalaya-tui](himalaya-tui.md) — `terminal-mua`
- [himalaya-vim](himalaya-vim.md) — `editor-embedded`
- [Himalaya](himalaya.md) — `terminal-mua`
- [Hylki](https://github.com/hyprlab/hylki) — supplemental desktop review
- [Hypermail](hypermail.md) — `maildir-tools-addressbook`
- [imap-backup](imap-backup.md) — `sync-fetch-filter-send`
- [imapfilter](imapfilter.md) — `sync-fetch-filter-send`
- [imapsync](imapsync.md) — `sync-fetch-filter-send`
- [Indicium Mail TUI](indicium-mail-tui.md) — `terminal-mua`
- [isync / mbsync](isync-mbsync.md) — `sync-fetch-filter-send`
- [khal](khal.md) — `maildir-tools-addressbook`
- [khard](khard.md) — `maildir-tools-addressbook`
- [KMail](kmail.md) — `gui-boundary`
- [lbdb](lbdb.md) — `maildir-tools-addressbook`
- [lei](lei.md) — `search-index-tag`
- [lieer (formerly gmailieer)](lieer.md) — `search-index-tag`
- [Lumail2](lumail2.md) — `terminal-mua`
- [mime-support / mailcap (run-mailcap)](mailcap.md) — `maildir-tools-addressbook`
- [maildir-rank-addr](maildir-rank-addr.md) — `search-index-tag`
- [maildir-tools (formerly maildir-utils; requested as mdir-utils/md)](maildir-tools.md) — `maildir-tools-addressbook`
- [maildrop](maildrop.md) — `sync-fetch-filter-send`
- [Mailpile](mailpile.md) — `historical`
- [Mailvelope](mailvelope.md) — `crypto-privacy`
- [mairix](mairix.md) — `search-index-tag`
- [Matcha](matcha.md) — `terminal-mua`
- [mblaze](mblaze.md) — `maildir-tools-addressbook`
- [mboxgrep](mboxgrep.md) — `maildir-tools-addressbook`
- [meli](meli.md) — `terminal-mua`
- [metamail](metamail.md) — `historical`
- [Mew](mew.md) — `editor-embedded`
- [MH-E](mh-e.md) — `editor-embedded`
- [MH (original)](mh.md) — `historical`
- [MHonArc](mhonarc.md) — `maildir-tools-addressbook`
- [MM (Columbia MM)](mm.md) — `historical`
- [Mozilla Thunderbird](mozilla-thunderbird.md) — `gui-boundary`
- [mpop](mpop.md) — `sync-fetch-filter-send`
- [msmtp](msmtp.md) — `sync-fetch-filter-send`
- [mu](mu.md) — `search-index-tag`
- [mu4e](mu4e.md) — `editor-embedded`
- [muchsync](muchsync.md) — `search-index-tag`
- [mujmap](mujmap.md) — `search-index-tag`
- [Mush (Mail User's Shell)](mush.md) — `historical`
- [mutt-kz](mutt-kz.md) — `terminal-mua`
- [Mutt](mutt.md) — `terminal-mua`
- [muttprint](muttprint.md) — `maildir-tools-addressbook`
- [NeoMutt](neomutt.md) — `terminal-mua`
- [nmail](nmail.md) — `terminal-mua`
- [nmbug / notmuch git](nmbug.md) — `search-index-tag`
- [nmh](nmh.md) — `terminal-mua`
- [notmuch-addrlookup](notmuch-addrlookup.md) — `search-index-tag`
- [notmuch-emacs](notmuch-emacs.md) — `editor-embedded`
- [notmuch-sync](notmuch-sync.md) — `search-index-tag`
- [notmuch-vim](notmuch-vim.md) — `editor-embedded`
- [notmuch](notmuch.md) — `search-index-tag`
- [nullmailer](nullmailer.md) — `sync-fetch-filter-send`
- [oama (successor to mailctl)](oama.md) — `sync-fetch-filter-send`
- [OfflineIMAP / OfflineIMAP3](offlineimap.md) — `sync-fetch-filter-send`
- [omamail](omamail.md) — `not in catalogue (desktop/AI)`
- [OpenKeychain](openkeychain.md) — `crypto-privacy`
- [OpenSMTPD (boundary row)](opensmtpd.md) — `sync-fetch-filter-send`
- [patatt](patatt.md) — `search-index-tag`
- [Patchwork](patchwork.md) — `search-index-tag`
- [pEp (pretty Easy privacy)](pep.md) — `crypto-privacy`
- [pimsync](pimsync.md) — `sync-fetch-filter-send`
- [Pine](pine.md) — `historical`
- [procmail](procmail.md) — `sync-fetch-filter-send`
- [Proton Mail Bridge](proton-mail-bridge.md) — `gui-boundary`
- [public-inbox](public-inbox.md) — `search-index-tag`
- [pycarddav (pyCardDAV)](pycarddav.md) — `maildir-tools-addressbook`
- [python-imapnotify](python-imapnotify.md) — `sync-fetch-filter-send`
- [re-alpine](re-alpine.md) — `terminal-mua`
- [Recoll](recoll.md) — `search-index-tag`
- [reformime (maildrop tools)](reformime.md) — `maildir-tools-addressbook`
- [ripMIME](ripmime.md) — `maildir-tools-addressbook`
- [Rmail](rmail.md) — `editor-embedded`
- [S-nail](s-nail.md) — `terminal-mua`
- [SEMI](semi.md) — `editor-embedded`
- [Sequoia PGP (sq)](sequoia-pgp.md) — `crypto-privacy`
- [sSMTP](ssmtp.md) — `sync-fetch-filter-send`
- [Sup](sup.md) — `terminal-mua`
- [Sylpheed](sylpheed.md) — `gui-boundary`
- [syncmaildir (smd)](syncmaildir.md) — `sync-fetch-filter-send`
- [TideMail](tidemail.md) — `terminal-mua`
- [tnef](tnef.md) — `maildir-tools-addressbook`
- [tuimail](tuimail.md) — `terminal-mua`
- [Turnsole](turnsole.md) — `terminal-mua`
- [UCB Mail / Berkeley Mail](ucb-mail.md) — `historical`
- [urlscan](urlscan.md) — `maildir-tools-addressbook`
- [urlview (urlview-ng upstream)](urlview.md) — `maildir-tools-addressbook`
- [vdirsyncer](vdirsyncer.md) — `sync-fetch-filter-send`
- [VM (View Mail)](vm.md) — `editor-embedded`
- [Vmail](vmail.md) — `terminal-mua`
- [w3m](w3m.md) — `maildir-tools-addressbook`
- [Wanderlust](wanderlust.md) — `editor-embedded`
- [xmh](xmh.md) — `historical`
- [Z-Mail](z-mail.md) — `historical`
