# Studio 2.0 error and trust language (MG-313)

Status: design copy; the GUI does not show these messages yet. Source: [messages.json](messages.json). Checker:
`mg_repo_check ux-trust check` (CTest `ux.trust_language`). The wording was not tested with people
(owner decision: no participant study).

## Rules

1. Every message says what happened, what is safe, what is not saved, and what to do (one to three actions that
   start with a verb). Plain glossary words, no error codes in the title, no blame (S396, S397, S380).
2. Never claim more than the state shows:
   - "Saved" only after the save has completed; a message may name an earlier saved revision ("Revision 41 is safe").
   - "Completed", "finished" or "done" only for a task whose result passed the checks.
   - The studio never claims to have listened to or heard the music; metrics are symbolic estimates.
   - Money: an amount only when the provider reported usage, always labelled as an estimate; otherwise "Cost
     unknown". Never "free" or "no cost" when a provider may be used.
   - No promise that a provider deleted data, and no promise that data stays on the computer when a local server is
     used (it can forward data).
   - No automatic resend: uncertain requests wait for Retry or Discard (S310, AutoCreator sections 5 and 6).
3. Placement: background and task problems appear in the header status and task list (banner); dialogs only when
   work is blocked (consent, a song open in another window, recovery choice, unsaved close) (S397, S398).
4. Message text never contains keys, e-mail addresses or user-profile paths.
5. Save failures are sticky until resolved and pause paid requests; nothing is sent on reopen until you choose
   Resume.

## State labels

| Domain | Labels |
|---|---|
| Save | Saved, Saving, Not saved, Save failed |
| Network | Offline, Connecting, Provider unavailable, Consent needed, Budget reached |
| Task | queued, running, waiting for review, approved, failed, interrupted, uncertain |
| Cost | Estimated cost, Cost unknown |

Meanings, allowed actions and forbidden claims per label are in messages.json (`labels`). Labels match the MG-310
glossary and the MG-312 status tokens.

## Messages

<!-- messages:begin -->

Generated from messages.json by `mg_repo_check ux-trust render`; do not edit by hand.

#### save-failed-disk-full

- Title: "Save failed: the disk is full" (banner; state save=failed, task=none, usage=none, network=offline)
- What happened: Your latest change could not be written because the disk has no free space.
- What is safe: Revision 41 and everything before it are safe. The latest change is kept in memory.
- Not saved: The change you made after revision 41. Paid requests are paused until saving works.
- Actions: "Free disk space, then retry" (Retries the same save); "Save a copy elsewhere" (Writes the song to another folder you choose)

#### save-failed-permission

- Title: "Save failed: no permission to write to the project folder" (banner; state save=failed, task=none, usage=none, network=offline)
- What happened: Windows refused to let the studio write to the project folder.
- What is safe: Revision 41 is safe. Your change is kept in memory while the studio stays open.
- Not saved: The change you made after revision 41.
- Actions: "Save a copy elsewhere" (Writes the song to a folder you can write to); "Retry saving" (Tries again after you change the folder permission)

#### save-failed-locked

- Title: "This song is open in another window" (dialog; state save=none, task=none, usage=none, network=offline)
- What happened: Only one window can change a song at a time, so this window opened it read-only.
- What is safe: The song is unchanged. The other window keeps editing it.
- Not saved: Nothing is unsaved. Changes in this window are not possible until you switch.
- Actions: "Switch to the other window" (Brings the editing window to the front); "Open a copy" (Creates a new song from the current revision)

#### recovery-after-crash

- Title: "The studio closed unexpectedly" (dialog; state save=none, task=interrupted, usage=unknown, network=offline)
- What happened: The studio stopped while you were working. It reopened the song at revision 41, the last one written to disk.
- What is safe: Revision 41 is the last saved revision and is safe. Nothing is sent to any provider until you choose.
- Not saved: A note drag that was in progress when the studio stopped.
- Actions: "Inspect unfinished tasks" (Opens the recovery list in History); "Restore as a new song" (Copies revision 41 into a new song folder)
- Today: Today the studio asks: A recovery journal was found. Restore the last autosaved state? (Yes restores, No keeps it for later, Discard asks to confirm)

#### reopen-pending-tasks

- Title: "2 tasks are waiting" (banner; state save=committed, task=interrupted, usage=none, network=remote)
- What happened: This song has 2 tasks that did not run before it was closed.
- What is safe: All work you accepted is saved. Nothing is sent to any provider until you choose Resume.
- Not saved: Nothing is unsaved.
- Actions: "Review the tasks" (Shows role, provider and limits for each task); "Resume" (Asks for consent where needed, then sends); "Discard the tasks" (Removes the waiting tasks; the song is unchanged)

#### provider-unreachable

- Title: "Provider unavailable" (banner; state save=committed, task=failed, usage=none, network=remote)
- What happened: The studio could not reach Claude. The request was not sent.
- What is safe: Your song is saved and unchanged. The studio will not retry automatically.
- Not saved: Nothing is unsaved.
- Actions: "Retry" (Sends the same request once, after the same consent); "Work offline" (Runs the task with built-in algorithms)

#### provider-timeout

- Title: "No answer from the provider in time" (banner; state save=committed, task=uncertain, usage=unknown, network=remote)
- What happened: The request was sent, but no answer arrived within 60 seconds.
- What is safe: Your song is saved and unchanged. Cost unknown: the provider may still have processed the request.
- Not saved: Nothing is unsaved.
- Actions: "Retry (may cost again)" (Sends a new request after you confirm); "Discard" (Marks the task as discarded)

#### auth-failed

- Title: "The provider did not accept the key" (banner; state save=committed, task=failed, usage=none, network=remote)
- What happened: Claude rejected the request because the key is not valid for this account.
- What is safe: Your song is saved. The key itself is not shown or written to the song.
- Not saved: Nothing is unsaved.
- Actions: "Open provider settings" (Opens Provider settings to check the key); "Work offline" (Runs the task with built-in algorithms)

#### consent-declined

- Title: "Nothing was sent" (inline; state save=committed, task=cancelled, usage=none, network=remote)
- What happened: You declined to send this request.
- What is safe: Your song is saved and nothing left this computer for this request. No other provider is tried.
- Not saved: Nothing is unsaved.
- Actions: "Work offline" (Runs the task with built-in algorithms); "Review what would be sent" (Shows the payload preview again)

#### budget-reached

- Title: "Budget reached for this session" (banner; state save=committed, task=queued, usage=unknown, network=remote)
- What happened: The session reached its request limit. 3 tasks are still queued.
- What is safe: Your song and all accepted work are saved. No new paid requests are sent.
- Not saved: Nothing is unsaved.
- Actions: "Raise the limit" (Opens Provider settings; queued tasks wait); "Work offline" (Runs queued tasks with built-in algorithms)

#### uncertain-dispatch

- Title: "Uncertain: the request may have reached the provider" (banner; state save=none, task=uncertain, usage=unknown, network=remote)
- What happened: The studio stopped while sending the bass task for the chorus.
- What is safe: Revision 41 is safe. The studio will not resend this request by itself. Cost unknown.
- Not saved: Any answer to that request, if one was produced.
- Actions: "Retry (may cost again)" (Sends a new request after consent); "Discard" (Keeps everything else and marks the task discarded)

#### invalid-response

- Title: "The answer could not be used" (banner; state save=committed, task=failed, usage=reported, network=remote)
- What happened: Claude answered, but the answer was not valid music for the requested bars.
- What is safe: Your song is saved and unchanged. Nothing from the answer was applied.
- Not saved: Nothing is unsaved. Estimated cost of the answer is shown in the task details.
- Actions: "Retry (may cost again)" (Sends the request again after you confirm); "Work offline" (Runs the task with built-in algorithms)

#### candidate-failed-checks

- Title: "This candidate did not pass the checks" (inline; state save=committed, task=failed, usage=none, network=offline)
- What happened: The melody candidate goes above the instrument range in bar 40.
- What is safe: Your song is saved and unchanged. The candidate is kept for reference.
- Not saved: Nothing is unsaved.
- Actions: "Open bar 40" (Shows the problem in the Edit workspace); "Retry the task" (Runs the role again with the same limits)

#### stale-proposal

- Title: "This proposal is out of date" (inline; state save=committed, task=running, usage=none, network=offline)
- What happened: You edited bars 17 to 24 after this proposal was made for them.
- What is safe: Your edits are saved. The proposal was not applied.
- Not saved: Nothing is unsaved.
- Actions: "Compare again" (Shows the proposal against the current song); "Discard the proposal" (Keeps your edits)

#### lock-conflict

- Title: "The drum track is locked" (inline; state save=committed, task=none, usage=none, network=offline)
- What happened: This change would alter the locked drum track, so it was not applied.
- What is safe: The locked track and the rest of your song are saved and unchanged.
- Not saved: Nothing is unsaved.
- Actions: "Unlock the drum track" (Removes the lock, then you can apply again); "Keep the lock" (Closes this message)

#### cancel-requested

- Title: "Session cancelled" (banner; state save=committed, task=cancelled, usage=unknown, network=remote)
- What happened: No new requests will be sent. One request that was already sent may still answer.
- What is safe: Your song and all accepted work are saved. Proposals you have not reviewed are kept.
- Not saved: Nothing is unsaved.
- Actions: "Review kept proposals" (Opens the proposal list); "Close" (Closes this message)

#### late-result-after-cancel

- Title: "An answer arrived after you cancelled" (inline; state save=committed, task=cancelled, usage=reported, network=remote)
- What happened: Claude answered the request that was already sent before you cancelled.
- What is safe: Your song is unchanged. The answer was checked and kept as a candidate only; it was not applied.
- Not saved: Nothing is unsaved.
- Actions: "Review the candidate" (Opens it as a proposal you can compare); "Discard it" (Removes the candidate)

#### offline-mode

- Title: "Offline" (inline; state save=committed, task=queued, usage=none, network=offline)
- What happened: Every role uses the built-in algorithms for this session.
- What is safe: Nothing is sent to any provider. Offline work is for free.
- Not saved: Nothing is unsaved.
- Actions: "Start session" (Runs the queued tasks); "Set up a provider" (Opens Provider settings)

#### local-endpoint-warning

- Title: "Local model server" (dialog; state save=committed, task=none, usage=none, network=local)
- What happened: This role will send requests to a model server on this computer at a loopback address.
- What is safe: Your song is saved. The studio sends only what the payload preview shows.
- Not saved: Nothing is unsaved. Note: a local server can forward data elsewhere; check its settings.
- Actions: "Review what is sent" (Shows the payload preview); "Allow for this session" (Grants consent for this session only)

#### export-failed

- Title: "Export did not complete" (banner; state save=committed, task=none, usage=none, network=offline)
- What happened: The MIDI file could not be written to the folder you chose.
- What is safe: Your song is saved. Exports are copies; the song itself is not affected.
- Not saved: Nothing is unsaved. No partial file was left in the folder.
- Actions: "Choose another folder" (Opens the folder chooser); "Retry export" (Tries the same folder again)

<!-- messages:end -->
