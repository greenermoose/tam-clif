# Accounts, mail transfer, and credentials

How mail gets from a provider into a Maildir that tam-clif reads, and
back out again. tam-clif itself never opens a network connection; this
document names the tools that do and how they fit together.

Status: 0.2.0 implements local account and folder discovery. Mail
download-only transfer is set up in [examples](../examples/README-examples)
(0.5.8); two-way sync and sending are not built. Provider facts were noted on 2026-11-29 and
must be checked against each provider's own help pages when an account
is set up.

## Decision: existing tools move the mail

tam-clif does not download or send mail. Three separate programs do,
each run only when needed:

| Job | Tool | Arch package | Why this one |
| --- | --- | --- | --- |
| Download and two-way sync | `mbsync` | `isync` (extra) | C, small, mature; writes Maildir directly; syncs both ways, so flags, deletions and moves made in tam-clif reach the server and changes made elsewhere come back; runs once and exits |
| Send | `msmtp` | `msmtp` (extra) | C; sendmail-compatible; OAuth2 (`xoauth2`, `oauthbearer`) built in |
| Credentials | `tam-ring` | Tamlinux | prints a fresh OAuth2 token or stored password on stdout; no daemon |

OAuth2 sign-in through `mbsync` also needs a Cyrus SASL plug-in for
`XOAUTH2`. tam-clif has its own (`src/xoauth2.c`, 0.6.5), installed as
`lib/tam-clif/sasl2/libtam-xoauth2.so` beside `bin/`. `tam-clif-fetch`
adds that folder to `SASL_PATH` for `mbsync`, so nothing is installed in
the system's folders. `mbsync` must be built with SASL; Gentoo's needs the
`sasl` flag. Accounts that use an app password do not need the plug-in.

Why not `cyrus-sasl-xoauth2`: it is unchanged since 2021, only Void has it
in a stable release, and it sends the token together with the command.
`mbsync` shows a refused command, so an ended sign-in would put the token
in its error message. Ours waits until the server asks, and
`tam-clif-fetch` hides whatever follows the method's name in case the
other plug-in is used.

Rejected:

- **Our own IMAP and SMTP code.** It needs TLS (OpenSSL or similar,
  against the libtam-only rule) and a large parser for untrusted server
  input, and it would redo what `mbsync` and `msmtp` already do well.
  ROADMAP.md already decides "no in-process network".
- **OfflineIMAP.** Python, and slow on large folders.
- **getmail, fetchmail.** Download only: flags and deletions never go
  back to the server, so the phone and webmail drift out of step.
- **An IMAP IDLE daemon (goimapnotify and similar).** A process awake
  all day for every account costs power. A timer is enough.

## Download only, first

Mail goes in three steps: download only, then marks and moves, then
sending. Step one is [examples/mbsyncrc](../examples/mbsyncrc): `Sync
Pull New Old`, `Create Near`, `Remove None`, `Expunge None`. `tests/sync.sh`
runs it against the made-up server and checks that no command changes
mail there, that a deletion on the server neither erases nor marks the
local copy, and that a lost connection or refused sign-in loses and
doubles nothing. The two-way sync below is step two.

`Old` is needed (0.6.8). When a server refuses single messages but the run
reaches its end, `mbsync` 1.5.1 notes the folder as done up to its newest
message, and `PullNew` never asks for the refused ones again. Yahoo refused
messages this way on 2027-01-01, in the first download from a real account,
after `mbsync` had asked for the whole inbox at once. The example therefore
also sets `PipelineDepth 1` for Yahoo, as `mbsync`'s author
[suggests](https://sourceforge.net/p/isync/mailman/message/36754532/).
Another Yahoo user was still
[cut off with it](https://sourceforge.net/p/isync/bugs/87/), so a large
mailbox may take several runs.

Yahoo also ended every connection after five minutes, in the middle of a
message, which `mbsync` reports as `IMAP error: unexpected tag` and a scrap
of the message. About 415 messages arrived each time. `tam-clif-fetch once`
(0.6.9) therefore starts `mbsync` again when all of these hold: it lost the
connection, it saved new mail, and the server refused nothing. Each new
connection needs new mail from the last one, so this always ends.
`mbsync` counts refused messages as saved, so a refusal is looked for in
its messages and not in its count.

## The pipeline

```
provider IMAP  --mbsync-->  Maildir per account  --reads-->  tam-clif
tam-clif  --sendmail interface-->  msmtp  -->  provider SMTP
mbsync PassCmd and msmtp passwordeval  -->  tam-ring access <account>
```

- **Maildir layout.** One Maildir++ tree per account, for example
  `~/Mail/<account>/`. `accounts.ini` names the tree; tam-clif reads it
  and never writes outside it except through atomic flag renames and
  moves.
- **When sync runs.** `tam-clif-fetch` (0.5.9) runs `mbsync -a` every
  15 minutes once turned on, under any init system. `Ctrl+U` in tam-clif runs `mbsync <account>` for the
  current account at once, as a background child (P6), with a deadline.
  tam-clif rescans after a sync and keeps cursor and marks through stable
  identity (P2).
- **Sent mail.** Some providers save a copy of mail sent through SMTP
  and some do not. `accounts.ini` says which (`copy_to_sent`). When
  tam-clif copies, it writes to the account's Sent Maildir and the next
  sync uploads it.
- **Errors.** tam-clif reads `mbsync`'s and `msmtp`'s exit status and a
  bounded slice of stderr, and shows one line per failed account. Two
  cases differ: a temporary failure (network down) retries next time; a
  credential failure (`tam-ring` asks for a new sign-in) tells the user
  to run `tam-ring authorize <account>`.

## accounts.ini in 0.2.0

Place the file under `$XDG_CONFIG_HOME/tamlinux/tam-clif/`. For a
synthetic-store trial, use one section per fixture:

```ini
[account.fixture]
maildir = /tmp/tam-clif-fixture
```

An account name is case-sensitive, up to 64 ASCII letters, digits or
`@._+-`, and starts with a character other than a period. The only
key is `maildir`, an absolute path or a path starting with `~/`.
Each root needs `cur/`, `new/` and `tmp/`. Put flat Maildir++ folders
such as `.Projects.Linux` directly under the root with their own
`cur/`, `new/` and `tmp/`. Discovery refuses symlinked root components
and mailbox directories. It uses Linux procfs to keep the scan anchored
to the opened root.

The terminal shows the account names in file order and the first
account's folders with INBOX first. From 0.2.1 the message pane lists
the first account's INBOX as names only; the session describes visible
rows with date, sender and subject. Links, non-regular files and names
that are not printable ASCII are left out. Enter in the Folders pane
opens another folder under the same account. A missing or empty account
file still opens the demo.

## Credentials

Every tool gets its secret from one command, never from a file it reads
itself and never on a command line:

```
mbsync  (.mbsyncrc):    PassCmd "tam-ring access <account>"
msmtp   (msmtprc):      passwordeval "tam-ring access <account>"
```

tam-ring handles two kinds of account (decided 2026-11-29):

- **OAuth2** (google and microsoft presets, tam-ring PH04): signed in
  once with `tam-ring authorize <account>`; `access` prints a fresh
  token.
- **App password** (`kind = password`, tam-ring 0.4.6): most other
  providers use an app password, a separate password made in the
  provider's security settings for one mail program. It is stored once
  with `tam-ring password <account>`, kept gpg-encrypted, and printed by
  `access`.

So `mbsync` and `msmtp` use the same command for every account.

## Providers

Check each row against the provider's help pages when setting it up.

| Provider | Sign-in | Notes |
| --- | --- | --- |
| Gmail | OAuth2 (tam-ring google preset, 0.4.7), or an app password (needs 2-Step Verification) | OAuth2 needs your own Google client of type "Desktop app". Google's [Personal mode](https://support.google.com/cloud/answer/15544987) makes one on a single page, without a review or a 7-day limit. Exclude `[Gmail]/All Mail` from sync (it repeats every labelled message). Gmail saves sent mail itself (`copy_to_sent = no`). |
| Outlook.com, Hotmail | OAuth2 only (tam-ring microsoft preset) | Password sign-in is turned off for these accounts. Needs the plug-in above; not tried. |
| Yahoo | App password | Yahoo's IMAP OAuth2 is limited to approved apps, so use an app password. |
| Zoho | App-specific password (when two-factor sign-in is on) | IMAP must be turned on in Zoho Mail settings, and some plans do not include IMAP. Host names depend on the data centre (`imap.zoho.com`, `imap.zoho.eu`, `imap.zoho.in`, and so on). |
| Fastmail, iCloud and most others | App password | |
| Proton | Needs Proton Mail Bridge | Out of scope. |

## What tam-clif ships for this

- [`mbsyncrc` and `accounts.ini`](../examples/README-examples) for
  download-only Gmail and Yahoo, with placeholders (0.5.8). `msmtprc` and
  other providers come later (P6).
- `tam-clif-fetch`, the timer for `mbsync -a` (0.5.9), and its `check`,
  which signs in and lists folders without downloading (0.6.5).
- The `XOAUTH2` plug-in for `mbsync` (0.6.5).
- Handling of `mbsync` and `msmtp` exit status and errors (P5, P6).
- Possibly later, a `tam-clif setup` helper that writes those templates
  for a known provider (P5 open point "first-run setup wizard").

## Testing against a made-up server

`tests/mail-server` is a small IMAP and SMTP server over a folder of
made-up mail ([README](../tests/mail-server/README-mail-server)). `mbsync`
starts it through `Tunnel`, so no port or certificate is needed. Its log
shows whether a client changed anything. Tried with `mbsync` 1.5.1 on
2026-12-26:

- `Sync PullNew`, `Create Near` and `Expunge None` sent no command that
  changes mail, although a local message was marked read and trashed. A
  message deleted on the server stayed in the local Maildir.
- `SubFolders Maildir++` cannot be used together with `Path`; set only
  `Inbox`.
- After a dropped connection or a lost `APPEND` reply, the next two-way run
  finished with no message lost or doubled.

Tests use made-up Maildir stores and fake `mbsync`, `msmtp` and
`tam-ring` scripts. No test or agent ever touches a real account.
