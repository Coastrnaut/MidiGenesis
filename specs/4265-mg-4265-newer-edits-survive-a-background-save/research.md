# Research: MG-4265

Read at 9ec7005af9 (fix/mg-4132-4133-candidates).

## R1 What today's code does

| Case | Code | Today |
|---|---|---|
| Refused, newer edit | autosave.cpp, `finishAsync`, branch "noop or isRefusal": `pending_.clear()` | newer edit gone, the message is about the older one |
| Nothing to save, newer edit | the same branch, outcome `NoChange`, no error | newer edit gone, no message |
| Arrived, reported as failed, retried in the background | `finishAsync` has no check for `ws.service.stale` | "changed elsewhere, not stored"; everything unsaved is gone |
| The same with a newer edit, retried on the window's thread | `flush` compares the current version only with the newest unsaved edit | the same false message; the newer edit is gone |

Whether each is real is shown by the red run (R7).

## R2 Newer edits after a refusal

- Decision: they stay unsaved. The refused edit isn't kept as a step of its own.
- Rationale: each step holds the whole song, so what is left of the refused change is in the next step. Keeping the refused
  step in the list would block every later save, because the steps are stored all or none.
- Alternatives: taking the refused change out of the newer edit needs a merge (MG-4259); keeping all steps, as before an
  action (MG-4132), leaves the person stuck during normal work.

## R3 When they're saved next

- Decision: timer on after a refusal by the edit itself (lock, text, and so on) and after "nothing to save"; timer off after
  "changed elsewhere".
- Rationale: after "changed elsewhere" the next try is refused for certain. Held edits count as kept (MG-4132), so a later
  save, for example by the timer after one more edit, doesn't take them back.
  The base version of the window isn't read again, so no later save can write the old song over the new one.
- Alternatives: reading the new version and saving on top of it overwrites the other change (forbidden by AC-4).

## R4 Recognising a save that arrived

- Decision: two checks, both only after `ws.service.stale`. (a) MG-563 as it is: the current version holds the music of the
  newest edit. (b) New: the versions that directly follow the edit's base have the content hashes that the save would have
  written, compared step by step.
- Rationale: a save is accepted only when its base is the current version, so an own save that arrived is always the first
  thing after the base. The full content hash also covers the plan and locks, and no song has to be loaded. MG-2447 uses
  the same hash for one version.
- When (b) finds only the first steps, the rest is saved on top if nothing else follows; otherwise it's held.
- The window takes over exactly the version that was compared (`adoptHead`), not a second read. A version stored in between
  is then found by the next save as "changed elsewhere".
- Alternatives: remembering the version token of the failed save: the failure answer carries none; comparing music only:
  misses a song whose plan was detached by the edit, and a version with something stored on top.

## R5 Order of the checks before an action (MG-4132)

- Decision: the arrived check runs first, then the MG-4132 rule for what is left. FR-009 stays.
- The message of `storePendingEdits` named the edits before the save ran. It now names what is unsaved afterwards, so an
  edit that arrived isn't listed.

## R6 Timer after a stopped action

`StudioDocument::flushPending` stops the save timer and returns early when the running save was refused. Before, nothing was
left to save then. Now a newer edit can be left, so the timer is set again.

## R7 Results

Filled in from the logs.
