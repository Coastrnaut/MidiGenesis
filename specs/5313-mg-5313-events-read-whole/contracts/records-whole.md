# Contract: was everything read to its end?

`StoreReader::whole()` (include/midigenesis/workspace/store.h)

- Answers for everything that was read through this reader (or this write transaction) up to now.
- Yes: every list was read to its last row.
- No: `ws.store.part_read`, "part of the song's records could not be read (<code>: <reason>)". The reason is the store's own text for the failed
  step; it holds no song text, path, key or account. The message says nothing about sending: each window and command adds its own ending, once.
- Reads nothing itself, writes nothing, repairs nothing.
- Every kind of reader must implement it; there is no default answer, so a new kind can't forget it. The memory store always answers yes.

## Who must ask

A function that lets something go on: a request to a model, a start or a Resume. It asks **after its last read and before it decides**, on the same
reader, and returns the error as its own. A cancel or a pause that it did find counts first. The list is table 5 of [research.md](../research.md), rows 1 to 11.

A shared reader that views or stops use too doesn't refuse. It hands the note on beside its answer, and the one that lets something go on refuses.

## Who must not refuse

- **A stop**: Cancel, Pause, "Save and close", closing a request without an answer. They store what they store today.
- **Work without a model**: approving a plan that was made offline, starting an approved plan while no model is connected, the steps and the Resume of a run that is known to
  use no model. Where nobody can tell, a saved run counts as one with a model; so does a record without the field `use_provider`. A run that is going on is asked for its provider
  at the moment of the question. Only this one error is passed over; every other question of the gate is still asked.
- **A view**: opening a song, Undo, saving, export, history, storage, the run controls, the "Next step" card, the panels.

A change that arrives under a permission that can't be read waits for the person's approval; it isn't refused. Its cause is `records_unread`, not `policy_hold_all`.

Showing or hiding a button asks the person nothing, accepts no model and counts no request.

## What the person sees

%1 is the code `ws.store.part_read`, %2 the message above.

| Place | Words | New? |
|---|---|---|
| Start of an AI run | "Not started: the records of an earlier AI run in this song can't be read (%1) … You can still start offline." | no |
| Resume | "Nothing to resume: the run's records cannot be read (%1)." or "… the run's session cannot be read (%1)." | no |
| Run that is going on, before a request | "The saved session of this run could not be read (%1), so nothing more was sent." | no |
| Role whose own records break off | the run ends at this role with the same sentence as above | no |
| Resume in the run controls, a run that is paused in this window | "Not done: %2. The run stays paused. Nothing more was sent." | **yes** |
| Resume in the run controls, a saved run | "Not done: %2. Nothing more was sent." | **yes** |
| Start of an autonomous run in the run controls | "Not done: %2. Nothing was sent." | **yes** |
| A change of a run's rules (Run policy panel) | "Not applied: %2. The rules stay as they are. Make the change again when the records can be read; Cancel and Pause work." | **yes** |
| The inbox, a change that waits because the permission can't be read | "Result … : held for review, because part of the song's records can't be read and your permission for this run isn't known: waits in the inbox." Without the number of a policy version, because that may be too old | **yes** |
| Plan, AI song window | "Nothing was sent: part of the song's records can't be read (%1)." | **yes** |
| Plan tried again | "Nothing was sent: %2" | message new |
| Approving a plan | "Not approved: %2 (%1). Nothing was stored or sent; the plan is kept, approve it again." | message new |
| "Start generation" isn't offered: in its place, in the step's status line and above the sections | "Start generation isn't offered: part of the song's records can't be read (%1), so nobody can tell whether this plan's generation has already run. Nothing was sent. Choose File > Compose with AI to look again." | **yes** |
| "Start generation" pressed, and the list breaks off at that moment | "Not started: %2. Nothing was sent." | message new |
| Song from one sentence, first request | "Could not start the run (%1): ", "AI brief refused (%1): " or "Write refused (%1): ", then "%2. Nothing was sent" | message new |
| The same, after an earlier request of this song had left | the same, with "%2. Nothing more was sent" | message new |
| The same, the request that corrects the chart | "Repair: refused, because %2. The repair request was not sent." | **yes** |
| `studio song` | the error's code, and "%2; nothing was sent"; exit code 3, as for every store error that the table does not name | message new |
