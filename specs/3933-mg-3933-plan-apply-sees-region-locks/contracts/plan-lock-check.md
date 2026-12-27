# Contract: the lock check of plans and proposals

## `mgl::compositionHasLocks(song)`

True when a track, note, chord or section is locked, when the song has a region lock, or when its stored region locks cannot be
read. The one question for "compile over the open song?".

## Plan editor

| Step | With locks in the open song | Result of a refusal |
| --- | --- | --- |
| typing | plan check over the song, as before | as before |
| Preview | plan check, then compile with the chosen seed and ask the rule | problem `locks.refused` with the text of the rule; the outline of the plan is still shown; Apply off; preview returns "no" |
| Apply | the same again, before the song or a version changes | problem `locks.refused`; nothing changes |

If the compile itself refuses, its own problems are shown, as Apply does today.

## Workbench, Load plan

After the compile and before the song changes: a refusal sets the error code `workbench.bad_plan`, the status text gives the
text of the rule, and the list of problems shows it with the code `locks.refused`.

## Workbench, compare and approve

Code `workbench.lock_changed`. Message: the text of the rule, or "the proposal would change locked material" when only the
record of locked material differs.

## The rule

`orch::checkLocksBeforeSaving` (MG-3558). Plans: `ControllerSource::PlanOnly`. Proposals: `ControllerSource::Song`.
