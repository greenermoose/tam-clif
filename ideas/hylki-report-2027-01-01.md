# Hylki — short report

*Prepared 2027-01-01 for Fred. Sources checked that day: the project's
GitHub repository and feature list, its website (v2.4.0, released
2026-12-31), its manifesto, and OMG! Ubuntu's October 2026 write-up.
Nothing was installed or run-tested; feature claims are the project's
own unless noted.*

## What it is

Hylki (pronounced HIL-kee, Icelandic for a case or capsule) is a
GNOME-native graphical email client written in Rust with GTK4 and
libadwaita, maintained by Hyprlab under AGPL-3.0-or-later. It is the
project formerly called Veem, then Vireo; the rename to Hylki came at
v1.35.0 after a naming conflict with a macOS developer.

It aims at the Geary-shaped niche — a modern, conversation-based
client — but with a "feature-rich and choice-forward" philosophy
(manifesto): aesthetics matter as much as features, GNOME-first,
maximally customizable, "tackle every email edge case." In practice
that means it has grown well past mail: calendar, tasks, contacts,
LDAP, translation, mail merge, and cloud attachments are all in the
feature list.

Status signals: the GitHub repository was created 2026-07-03 and by
2027-01-01 showed 3,244 commits, 57 releases, 456 stars, and 71
forks. That is very fast movement for a six-month-old mail client,
and the changelog shows the cost as well as the benefit — v2.4.0
(2026-12-31) fixes several Yahoo/AOL data-loss bugs (parts of big
deletes or moves coming back, Delete Folder losing mail), and v2.3.2
fixed a crafted message link that could change or delete mail in an
IMAP account.

Provenance: the maintainer states plainly that generative AI (Claude,
per OMG! Ubuntu and the project's own site) wrote the large majority
of the Rust code, under human direction, with every release reviewed
and tested by the maintainer. The app itself contains no AI features
and makes no requests to AI services; artwork is human-made. One
wrinkle: the feature list also offers an MCP interface so an external
AI agent can read and organize mail — that is the user's agent
connecting in, not AI inside the app.

Distribution is Flatpak-first (signed repo, x86_64 and aarch64), with
Fedora RPM, Debian/Ubuntu, and AppImage packages. The site recommends
~4 GB RAM and working GPU drivers, and the Flatpak pulls a ~1.1 GB
shared GNOME runtime. This is a modern-hardware GNOME program, not an
old-computer program, and nothing about its stack fits Tamlinux
directly. Its value to tam-clif is ideas, not code.

## How it handles accounts and authentication

- Multiple accounts over IMAP, POP3, and JMAP (including JMAP push),
  each on its own background worker, with a unified Inboxes view.
  Microsoft 365 over Graph is also supported via GNOME Online
  Accounts (GOA).
- OAuth: Microsoft sign-in uses Hylki's own app registration; Gmail
  sign-in goes through GNOME Online Accounts rather than Hylki's own
  Google app; custom providers can use XOAUTH2. This is a telling
  choice — it sidesteps Google's OAuth app verification burden by
  borrowing GNOME's already-approved client, at the price of
  depending on GNOME being present.
- Credentials and OAuth tokens live in the system keyring (Secret
  Service), never in plain files, and decrypted mail is never written
  to the cache.
- "Awkward servers" are treated as a feature: Proton Bridge, Zimbra,
  iCloud, and Mailfence quirks are named explicitly — STARTTLS with
  locally signed certificates, certificates in the hosting company's
  name, servers without MOVE, non-compliant fetch replies.

## Its best ideas

Ranked by usefulness to a terminal client, not by novelty in a GUI.

1. **Unified boxes and saved searches as the organizing idea.**
   Inboxes, Starred, Sent, Drafts, Archive, Junk, Trash, Snoozed,
   tags, and filtered folders each combine every account into one
   list. Smart folders are saved searches across accounts and
   folders, with unread counts. Tags are stored as IMAP keywords (or
   Graph categories) where the server supports them, with a local
   fallback, and Gmail labels show beside them. This matches the
   search-first, visible-tags direction from the December email
   catalog, with the addition that the tag store degrades gracefully
   per server instead of assuming keywords exist.

2. **Whole-mailbox search that starts instantly.** No message-count
   cap; the first page loads immediately and the rest indexes in the
   background. Search covers message text, on disk and on the server,
   with `from:`, `to:`, `in:`, and `has:attachment` operators. The
   lesson is the ordering — usable now, complete later — not the
   index itself.

3. **Conversations that cross folders.** Threading counts the whole
   conversation and an expanded thread shows your Sent replies and
   archived messages alongside the folder's own; replies can form a
   foldable tree. Earlier messages can start folded so a long thread
   opens on what is new. Most terminal clients thread within one
   folder; crossing folders is the part worth copying.

4. **The Outbox as a first-class place.** Undo Send (3–30 seconds,
   5 by default), failed sends kept and retried when the connection
   returns, Send Later with the queued message still editable, and
   Snooze into a server-side Snoozed folder that returns the message
   unread — or sooner if a reply arrives. For tam-clif, which cannot
   send yet, this is a ready-made specification for what "send"
   should mean: a queue with states the user can inspect and edit,
   not a fire-and-forget SMTP call.

5. **Identity correctness.** Each alias can send through its own SMTP
   server and credentials; any From address can be typed for one
   message, and a reply to a `+tag` address automatically answers
   from that address; JMAP server identities are offered too. Wrong-
   identity sending is a quiet, common mail-client failure, and Hylki
   treats it as a design problem.

6. **Privacy defaults with per-sender memory.** Remote content is
   blocked by default, with per-message load and per-sender allow and
   block lists. Reader View strips layout tables, colours, fonts,
   hidden preview text, and tracking pixels down to uniform text —
   close to what a terminal client does naturally, and a good
   checklist of what HTML mail tries to smuggle in. A sender badge
   shows DKIM/SPF/DMARC results. One-click unsubscribe works without
   a browser where the list allows it, and can delete mail already
   received from that address.

7. **Filters that are honest about when they run.** Multi-condition
   rules (sender, recipient, subject, body, Reply-To, or "sender is
   in my contacts" — explicitly not addresses collected from mail)
   that tag, file (including into another account), or both. Filters
   can be run on demand over a folder or selection, kept for manual
   runs only, reordered by dragging, and stopped mid-chain with Stop
   Processing. The manual-only and stop-processing options are the
   ideas most clients omit.

8. **Local mail as a real account.** "On This Computer" folders are
   stored as Maildir in Dovecot layout, can archive mail copied from
   any account (automatically, if asked), and import from Evolution
   local folders, Dovecot, or mbox. Import generally accepts `.eml`,
   `.msg`, mbox, Maildir trees, and folders of message files into any
   account, preserving dates and read/starred marks. Move and copy
   work between accounts, not just within one.

9. **Attachments as objects, not message parts.** An attachment
   gallery across an account or folder, with a deep archive scan that
   finds old attachments without downloading them; the same file sent
   back and forth can show once with its versions in order; and a
   large attachment can be deleted from the server while keeping the
   rest of the message. The terminal version of this is a list view
   over attachments with sizes, which is also how people actually
   find "that PDF from March."

10. **A bounded agent interface.** An external AI agent can read and
    organize mail and prepare messages over MCP, permissioned per
    account, per action, and per folder — and it cannot send, cannot
    erase mail permanently, and cannot read encrypted mail. Whatever
    one thinks of agents in mail, the boundary is well drawn: draft
    and organize yes, send and destroy no.

11. **Small reading comforts worth stealing.** Back/forward history
    through messages read (Alt+←/→, Recently Read list of twelve);
    grouping the list by date, sender, or participants with the group
    heading acting on all mail under it; quick filters (unread,
    starred, attachments, addressed to you, from contacts, tagged,
    today) combined in one place; quote folding that keeps interleaved
    replies intact; split reply answering one message with the rest
    still on screen; verification codes recognized locally and shown
    with a Copy Code button (useful, but a security-sensitive
    convenience — it trains exactly the reflex phishing wants, so if
    tam-clif does it, the code should never leave the machine and the
    sender should be shown with it).

12. **Onboarding as a feature.** OMG! Ubuntu singled out the
    first-run flow: importing accounts already set up in GNOME
    Settings, with preferences chosen up front. The transferable
    lesson is that account setup is where mail clients lose people,
    and every account already configured somewhere on the system is
    one the user should not have to configure again.

## What not to copy

- **Scope.** Calendar, tasks, contacts, LDAP, translation, mail
  merge, cloud attachments, Zoom meetings: each is defensible alone,
  together they are how a mail client becomes a groupware suite with
  a mail feature. Tamlinux's one-owner-per-job rule points the other
  way.
- **The platform bet.** GNOME-first, GTK4/libadwaita, Flatpak,
  ~4 GB RAM recommended, GPU drivers. Nothing here survives contact
  with a revived old laptop on Alpine, and it is not trying to.
- **Choice-forward as a default.** Five themes, customizable toolbar,
  swipe sensitivity, per-message light/dark rendering, mammoth
  settings (OMG! Ubuntu's word). Some of this is genuine
  accessibility; much of it is surface area that must be tested
  forever. The December catalog's lesson — visible state over
  configurable state — cuts against it.
- **Velocity as proof.** 57 releases in six months with data-loss
  fixes in the latest changelog is a warning about trusting any
  young mail client with the only copy of mail, however good the
  ideas are. Mail is unforgiving: delete/move/sync bugs destroy
  things users cannot recreate.

## Bottom line for tam-clif

Hylki is best read as a catalogue of what a 2026 mail user expects —
unified views, instant whole-mailbox search, cross-folder threads,
an editable outbox, correct identities, privacy defaults, filters
with manual control — assembled by someone willing to implement all
of it. The five ideas with the highest value per unit of work for a
Preview terminal client are the outbox specification, cross-folder
threading, unified/smart views over tags with a local fallback,
per-alias identity handling, and the awkward-servers checklist. Its
Gmail-through-GOA choice also confirms, from the other side, the
authentication report's conclusion: Google OAuth is enough of a
burden that a shipping client preferred to borrow GNOME's client
rather than register its own.

## Sources

- Project repository and README: https://github.com/hyprlab/hylki
- Full feature list: https://github.com/hyprlab/hylki/blob/main/docs/FEATURES.md
- Manifesto: https://github.com/hyprlab/hylki/blob/main/docs/MANIFESTO.md
- Website (v2.4.0 notes, install requirements, AI notice):
  https://www.hylki.app/
- OMG! Ubuntu, "Hylki is a modern, Rust-based email client for
  GNOME," 2026-10-05, updated 2026-10-07:
  https://www.omgubuntu.co.uk/2026/10/hylki-email-client-for-gnome
