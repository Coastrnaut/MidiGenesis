# Research: MG-4740

The facts were read in the code at integ/rolling a29f9a7077.

## R1: How the check uses the commit's rule

- **Decision**: trial changes on a copy, each judged by `checkLockRule(before, after, lockDelta(before, after), LockStep::Edit)`. The request is refused
  only when at least one trial could be made and none passed.
- **Rationale**: the rule stays in one place. Time and edit locks (MG-1559), locks of single tracks and locked notes come out right without being
  listed in the check.
- **Alternatives**: a list of "is this track or section locked" tests (a second rule, forbidden by the task); compiling a stand-in answer as MG-4043
  does (fits a plan, not bars and lanes).

## R2: Which trials are enough

- **Decision**: cut the time line at every start and end of a region lock and locked section. Between two cuts nothing changes for the rule. For each track in reach:
  add a note of one tick at the start of each piece; for one note of each kind (piece of its start, piece of its end, whether it touches a cut, one
  tick long or not, locked or not) try remove, pitch, velocity, length and time by one step, and a move to each free piece; add a controller in each piece. Stop at
  the first that passes.
- **Rationale**: two notes of one kind meet the same locks. The copy holds only the note under trial, so 10,000 notes stay fast.
- **Controllers** are asked with `LockStep::GoingBack`, which leaves out "heard as before": an answer may set the value back at the end of the reach,
  which one trial cannot show. So the check never refuses more than the commit would.

## R3: The whole song

- **Decision**: brief, Write and Create replace the song: one trial, the empty song. Any lock refuses it, as at the commit ("lock changes need kind
  lock_change").
- `main` and the run's draft are both asked, and a run is not started on a locked song: its draft would keep the lock after the person takes it away.

## R4: The moment of sending

- **Write**: `refuseBefore` already runs inside the send, just before the sent record. The repair request goes through the run's `confirm` step.
- **Verbs**: the panel already compares the song with the preview at Send. The lock is asked first, so that it is named, and both are asked again after
  the questions of Send, during which the song can change.
- **Contextual**: `create` makes the preview again before anything is stored. The consent questions and the wait for earlier answers come later, so
  the call carries a `stillAllowed` function that the studio's connection asks right before each request.
- **AI song page**: `SongSessionPlanner::receive` records the repair request itself. A check asked there, before the record, keeps the record honest: the
  attempt ends as refused with its reasons and its kept text, one request in all.

## R5: What a lock over a part means for a section

A locked section counts as a region lock of all kinds over its bars (notes, controllers, chords), so a Section edit inside it has no way out.
Faults 2 and 3 of the task are real: `verb_reply.cpp:373-385` and `result_ingestion.cpp:135-137, 640` refuse after the reply.

## R6: MG-4043, MG-4357 and this feature

MG-4043 (pass): the first plan request of the AI song page. MG-1316 (joining): its retry, through `clearedToSend`. MG-4357 (pending): the specialist roles of a
composer session. MG-4740: Write with its brief and repairs, Create, Section edit, Global change, Vary, Regenerate, Revise, and the plan's repair request.
