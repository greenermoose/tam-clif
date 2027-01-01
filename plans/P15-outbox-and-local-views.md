# P15: Recoverable sending and local mail views

**Status** — Fred confirmed the scope and ordering below on 2027-01-01.
The implementation details and component versions are provisional.

The editable Outbox and cross-folder conversations are required for
1.0.0. The unified Inbox follows both. Its placement relative to
1.0.0 remains open.

## PH08 — Outbox

**0.8.0 — Recoverable Outbox.** Build on P05's interactive submission.
Persist a private local queue with visible ready, submitting, failed,
delivery unknown and sent states. Freeze the chosen route and message
contents, including attachments, before submission. Allow edits and
discard before submission. Retry a definite failure explicitly. After a
crash or connection loss with uncertain delivery, ask the user to check
Sent or confirm a resend. A Message-ID helps reconciliation but offers
no delivery guarantee. Use one queue owner at a time and keep Sent-copy
repair separate from SMTP submission.

**Acceptance** — Mock SMTP and temporary stores cover concurrent launches,
restart during submission, attachment changes, credential failures and
Sent-copy failures. Only one attempt starts for a queued item. An
uncertain item stays visible across restart and duplicate delivery is
never risked by an automatic retry.

**0.8.1 — Undo Send.** Offer an optional delay before dispatch and return
a cancelled item to editable state. Show when the delay ends and give
the dispatcher and cancel action one shared state transition.

**Acceptance** — A simulated clock proves early cancellation never
starts SMTP. At the deadline, concurrent cancellation and dispatch
produce one outcome and the UI reports it accurately. Cover restart
during the delay and document what happens when the client is closed.

## PH09 — Local mail views

**0.9.0 — Cross-folder conversations.** Extend P04's thread view to
include locally available Inbox, Sent and Archive messages from the
same account. Use existing reference threading and stable message
identity. Keep each displayed copy's source folder and route actions
to that copy. Specify a deterministic display rule for duplicates.

**Acceptance** — Fixtures cover a received message, Sent reply, archived
ancestor, duplicate copy, missing ancestor and the same Message-ID
in two accounts. Account boundaries and mutation targets remain
correct across rescans and folder moves.

**0.9.1 — Unified Inbox.** Start after 0.8.0, 0.9.0 and P06
account isolation. Add a
virtual Inbox with account and folder provenance and stable selection.
Reuse the original account's action context, including for replies.

**Acceptance** — Two synthetic accounts with overlapping filenames show
correct unread counts and stable selections during a rescan. Reply and
archive target the selected message's account. Loading a large account
leaves navigation responsive.

**0.9.2 — Saved local searches.** Persist named queries using the local
matcher, with explicit folder/account scope and unread counts. Display
current results as work progresses and indicate when results or counts
are incomplete. Preserve selection and allow cancellation.

**Acceptance** — A large synthetic Maildir gives an interactive first
page while the query completes. Check final results and unread counts
against a full reference scan and verify cancellation and rescans.

## Dependencies and open points

- Reuse Maildir, libtam and the external submission path. An index, if
  needed later, is a rebuildable cache.
- Hylki's Send Later and reconnect retry are follow-ups. Decide whether
  either needs an opt-in background dispatcher, and define who owns it
  before assigning a version.
- Keep tag persistence and provider keyword sync open. Saved searches
  can use existing headers, flags and folder scope.
- Consider manual-only filing rules with a stop rule after two-way
  sync has been proven. Define a preview for batch moves before rollout.
- Undo Send and saved searches have provisional slots. Daily-driver
  acceptance requires the editable Outbox and cross-folder conversations.

## Inspiration

[Hylki](https://github.com/hyprlab/hylki/blob/main/docs/FEATURES.md) for visible queue states,
cross-folder conversations and progressive views. Compare [Alpine](../ideas/alpine.md)
and [NeoMutt](../ideas/neomutt.md) for identity, [msmtp](../ideas/msmtp.md)
for transport and [notmuch](../ideas/notmuch.md) and [alot](../ideas/alot.md)
for saved searches. Verify source details before implementation.
