# Composer session panel (MG-221)

The studio's **Composer session** dock is the front end of the MG-218 coordinator. Its source is in
`src/gui/composer_session.h` and `src/gui/composer_session.cpp`.

For song sessions of a workspace project (modes, role routing, what is saved when, interrupted work), see the
[AI composer guide](../../../guides/ai-composer.md).

## Starting a session

You can start a session in two ways:

- **Start from brief**: choose a genre ("lead composer chooses" or a catalog genre), a duration of 10 to 1200 seconds
  and a seed.
  1. The lead composer's plan is staged first. Approve or reject it.
  2. The session then runs the analysts, the proposing roles, the independent critic, the revision specialist and the
     reviewer.
- **Start from MGL plan**: the session works on the plan in the MGL plan panel, compiled with its own seed.

A session runs in the background. Every run uses its own composition state; the studio composition is updated only when
you approve a change.

## What the panel shows

- **Plan**: the role order, the session status and the provider mode.
- **Proposed changes**: one row per change, with:
  - the id, role and stage;
  - the merge decision (kept, conflict, invalid, over budget);
  - the status (staged, re-staged, applied, rejected, withdrawn) and the pending id;
  - the bars and tracks it touches (its footprint);
  - the summary, and the reason when a change was not kept.
- **Role findings**: one row per finding, with its role, code, severity, bars, tracks and text.
- **Budget usage**: role steps, provider calls, output tokens ("not reported" when the provider gave no counts) and
  proposals.
- **Run log**: the coordinator's bounded, redacted log of role steps, decisions, staging, provider calls and the final
  status.

## Approve, reject, cancel

- **Approve**: select a staged or re-staged row and press Approve. The change is applied through the composition state
  and the studio composition is replaced as one undo step ("Composer session: approve sN (role)"). The other staged
  changes are then re-staged on the new score, or withdrawn when they overlap the approved change.
- **Reject**: removes the change. Nothing is applied.
- **Cancel**: stops the session before the next role, including while the plan awaits your decision. Staged changes
  stay pending until you decide them.

## Offline by default; provider use only with consent

"Use the selected provider" is off by default, and the session then runs fully offline. When you tick it, the provider
selected in the Models panel (*AI providers > Setup*) is used as follows:

- **Approved local endpoint**: used directly.
- **Claude**: used only after you allow network use in the MG-171 consent dialog, for that destination and model. If
  you do not allow it, the session runs offline and nothing is sent.
- **Provider calls**: limited by the session call budget, and all calls go through the consent gate.
- **Mock providers**: labelled "protocol test, not a real model".

## Accessibility

Every control has an accessible name, and the panel lives in a dock that also has an accessible name.

## Tests

`tests/gui/test_composer_session.cpp` runs offscreen only. No window or dialog is shown, and a test prompter replaces
the consent dialog. It covers:

- the offline journeys, from a plan and from a brief;
- reject and cancel;
- the mock remote workflow with consent denied and with consent granted;
- accessible names;
- the studio dock.
