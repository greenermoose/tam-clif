# P5: Composition, templates, and sending

- **Status:** 0.5.9 done; first interactive submission proposed for 0.6.11
- **Versions:** 0.5.0–0.5.9 and proposed 0.6.11

## Goal

Full compose/reply/forward loop integrated with `$EDITOR`, `msmtp`,
`tam-ring`, and safe submission.

## Versions

- **0.5.0:**
  - Compose new, reply, reply-all, and forward (edit-draft waits
    for Drafts in 0.5.1, since there is nothing to edit from yet).
  - Lightweight template substitution (`{{From}}`, `{{Date}}`,
    `{{Subject}}`, quoted body).
  - `[compose]` keys are accepted in this version: `editor`,
    `quote_prefix`, `signature_file` and `templates_dir`.
- **0.5.1:**
  - Clean `$EDITOR` handoff (suspending and restoring `tam_tty` raw
    mode), with `$EDITOR` falling back to `tam-edit`.
  - Drafts Maildir persistence: atomic writes, resume and edit-draft.
    Quitting with an open draft is still refused (the 0.5.0 rule); a
    real before-close prompt waits for later work.
- **0.5.2:**
  - Attachment picker and detach (`a` / `d`), with validated paths.
  - Outbound safety: strip CR, LF, and NUL from header values, enforce
    line and size bounds, and validate attachment filenames before
    submission. (omamail #1)
- **0.5.7:**
  - A made-up IMAP and SMTP server for tests, so download, marks and
    sending can be tested without a real account
    ([README](../tests/mail-server/README-mail-server)).
- **0.6.11 (proposed, after the 0.6.10 marks and moves trial):**
  - Outgoing submission via `tam_exec` (`msmtp`/`sendmail`) paired with
    `tam-ring access <account>` for OAuth2 credentials or app passwords.
  - Secrets via password command or `tam-ring`; never on `argv`, in logs,
    or in world-readable config. (Himalaya #2, Matcha #2, nmail #3)
  - Bounded `msmtp` stderr, one-line status per failure and
    `copy_to_sent` behavior from `accounts.ini`
    ([arch/accounts-and-sync.md](../arch/accounts-and-sync.md)).
  - Show the configured From and submission account at confirmation.
    Resolve sender, credential reference and Sent destination together.
    Preserve that identity through draft reopen. If a selected identity
    is unavailable, require a new explicit choice before sending.
    Hylki extends the roles and account hooks found in Alpine and NeoMutt.
  - Save a recoverable draft before starting the background send. Keep
    it on a definite failure. Surface uncertain delivery if the child
    stops after submission may have started. If submission succeeds
    and the Sent copy fails, report both outcomes and offer to repair
    the copy without sending again.

## Acceptance

- **0.5.0:** generated new/reply/reply-all/forward headers and quoted
  bodies match fixtures under ASan/UBSan. (Edit-draft moved to
  0.5.1 with Drafts; see Versions.)
- **0.5.1:** a fake editor round trip restores the terminal on success
  and failure; an interrupted draft resumes from Drafts.
- **0.5.2:** header-injection fixtures are rejected or sanitized, and
  unsafe attachment paths never reach submission.
- **0.5.7:** the server's own tests pass, and the real `mbsync` syncs with it
  both ways and one way.
- **0.6.11:** mock submission covers draft reopen, account switches,
  credential failure, timeout after possible acceptance, and Sent-copy
  failure after successful submission. Check that identity and transport
  agree, recovery never silently resubmits, and captured arguments and
  diagnostics contain no secret.
  Fred tries the build before the phase is done.

## Dependencies

`libtam` (static); external `$EDITOR`, `msmtp`/`sendmail`, and
`tam-ring` invoked via `tam_exec`.

## Risks

- Accidental sends or lost drafts; always save drafts atomically before
  submission and never access Fred's live mail in tests.
- Header injection from untrusted message data.
- The survey notes are starter notes; verify adopted ideas against source
  before code lands.

## Open points

- Script and cron submission would need a separate decision on send
  permissions. The first milestone is interactive. (s-nail #1)
- Configured aliases, per-alias routes and matching a plus-address on
  replies need a policy for which From values each route can send.
- [P15](P15-outbox-and-local-views.md) proposes a persistent Outbox.

- First-run setup wizard and provider detection. (nmail #1, alpine #2,
  Himalaya #4, Matcha #1)
- Provider capability model for send-disabled or read-only accounts.
  (omamail #7)
- Contact sources and recent correspondents. (meli #3, Sup #3)
- Markdown compose and HTML-to-Markdown view. (nmail #4)
- Calendar invites (`.ics` RSVP) are out of scope. (Matcha #3)

## Ideas applied

- aerc (template-driven composition and `$EDITOR`)
- mblaze #4 (external `$EDITOR` handoff)
- Himalaya #2 (secrets via external command)
- Matcha #2 (`pass_cmd` for secrets)
- nmail #3 (cache encryption and password storage warnings)
- s-nail #1 (sendmail-compatible submission, considered for adoption)
- omamail #1 (security boundaries for untrusted mail bytes)
