# P5: Composition, templates, and sending

- **Status:** not started (target version 0.5.0)
- **Versions:** 0.5.0

## Goal

Full compose/reply/forward loop integrated with `$EDITOR`, `msmtp`,
`tam-ring`, and safe submission.

## Versions

- **0.5.0:**
  - Compose new, reply, reply-all, forward, and edit draft.
  - Lightweight template substitution (`{{From}}`, `{{Date}}`,
    `{{Subject}}`, quoted body).
  - Clean `$EDITOR` handoff (suspending and restoring `tam_tty` raw
    mode), attachment picker, and Drafts Maildir persistence.
  - Outgoing submission via `tam_exec` (`msmtp`/`sendmail`) paired with
    `tam-ring access <account>` for OAuth2 credentials.
  - Sendmail-compatible submission so scripts and cron can use the same
    path. (s-nail #1)
  - Secrets via password command or `tam-ring`; never on `argv`, in logs,
    or in world-readable config. (Himalaya #2, Matcha #2, nmail #3)
  - Outbound safety: strip CR, LF, and NUL from header values and validate
    attachment filenames before submission. (omamail #1)

## Acceptance

- End-to-end compose/reply/draft/send tests pass against a mock
  submission script.
- Secrets do not appear in `argv`, logs, or config in tests.
- Header injection fixtures are rejected or sanitized.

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