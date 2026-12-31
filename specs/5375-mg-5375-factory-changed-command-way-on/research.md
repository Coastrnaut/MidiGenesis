# Research: MG-5375

## Where a person meets the case

| Place | Today | Code |
|---|---|---|
| Right before a start | "read the plan and approve it again" | `src/qt/factory_cli_route.cpp:69-72`, `factory.argv_mismatch`, exit 4 |
| The song's next step in the state of the run | "read the plan and approve it again" | `src/ai/factory/factory_run.cpp:505` |
| Run, rerun or plan in the old folder after an update | "belongs to another factory arm label or pool" | `src/ai/factory/factory_run.cpp:838-839`, `factory.mixed` |
| Guide | the approval covers the command lines | `docs/cli/README.md:751-754` |

- The third place wasn't in the approved text for run and rerun, only for plan. The folder is compared for every run too (`runFactory` calls `planRun` first), so after an update a person meets this one and not the first. The spec
  covers all three commands.

## The code of the refusal in the old folder

- Decision: `factory.argv_mismatch`, with the exit code that the refusal has today at that place.
- Rationale: it is the same reason. `factory.mixed` stays for another arm, pool, pilot, purpose or study.
- Alternatives considered: keep `factory.mixed` with other words (a script that reads the code would still get the wrong reason).

## How "only the command lines differ" is found

- Decision: compare both plans once more without `argv_sha256`, `argv` and `argv_error`. If they are equal then, the command lines alone have changed.
- Rationale: these are the same three fields that the check sum of a plan without a version leaves out.

## Which songs are unsent

- Decision: all attempts of a song are read, from 1 to the last one. The song is unsent when there is none, or when each has a readable record that says that it surely never started. It is sent when a readable record says that one started and ended. Everything else is uncertain.
- The records must be complete. A song without any trace is unsent only when: the start log is readable, ends with a whole line and explains every attempt folder; the last run in it has its end; the state of the run (`status.json`) is readable. A folder that was
  never run has no start log; then the state must be "planned" and there may be no sign of a run (`runner.epoch`, an attempt).
- What `startsUnknown` and `startedLogGone` (`src/ai/factory/factory_guards.cpp`) already tell about a lost or damaged log is used, not made a second time.
- An attempt surely never started when its record is readable, its state is "refused" or "failed", and it has `sent` false or the code `factory.argv_mismatch`, and it has no answer and no amount. That code is written only right before the start, so it proves it in records from before this feature too.
- Rationale: a mistake to this side costs a song that isn't made; a mistake to the other side costs money.
- Alternatives considered: a new option of `factory plan` that takes the unsent songs of an old folder. It would take the numbers out of the person's hands. It is a new command on the money path, so it is left to a decision (Clarifications).

## A missing option of the installed Claude Code (taken out)

- An earlier draft had a second cause: Claude Code's help doesn't list an option, so the option is left out at the send. Read again: the factory passes only one such option, `--effort`, and `factoryProgramRefusal` (`src/qt/factory_cli_route.cpp`) refuses the song before that
  with `factory.cli_effort_unavailable`, before each start. The turn limit isn't used by the factory. So the case can't come to `factory.argv_mismatch`, and a text for it would never be shown.

## The count

- Decision: write cost 0, "settled" and `sent` false for an attempt that surely never started, as `heldBack` does today for a song that waited (`factory_run.cpp:2486`, `:2900-2903`). The rule of `spendSoFar` (`:895-925`) stays.
- Rationale: only the record of a new refusal changes; a missing or unreadable record still counts at the worst case.
- The sum goes over the attempts, so an earlier attempt of the same song keeps its amount or its worst case.
- Surely never started means, when the record is written: the route says that its program did not start, and the failure is one before sending. Unset (nobody knows) isn't sure. The kind of the failure alone proves nothing: Claude Code's turn limit has the same kind as a refusal before sending.
- The factory's route says so for each of its refusals before the start; the two first ones (offline, the check of the program) didn't until now. The older rule for a song that waited (`heldBack`, MG-5245) follows the same reading.
