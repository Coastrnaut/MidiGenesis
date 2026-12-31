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

- Decision: a song is unsent when it has no attempt folder and no recorded start, or when its last attempt was refused surely before the start and no earlier attempt was sent. Everything else is sent, running or uncertain.
- Rationale: a mistake to this side costs a song that isn't made; a mistake to the other side costs money.
- Alternatives considered: a new option of `factory plan` that takes the unsent songs of an old folder. It would take the numbers out of the person's hands. It is a new command on the money path, so it is left to a decision (Clarifications).

## The two causes of a difference

- MidiGenesis builds another command line (an update): a new plan has the new one, so a new plan helps.
- The installed Claude Code doesn't list an option in its help, so the option is left out at the send (`src/ai/provider/claude_cli_args.cpp:195-212`), while a plan always counts on every option: a new plan has the same check sum and is refused again. There only another
  version of Claude Code helps.
- Decision: compare the command line once more with every option taken as known. If it is equal to the plan then, the second cause applies.

## The count

- Decision: write cost 0 and "settled" for a song that surely never started, as `heldBack` does today for a song that waited (`factory_run.cpp:2486`, `:2900-2903`). The rule of `spendSoFar` (`:895-925`) stays.
- Rationale: only the record of a new refusal changes; a missing or unreadable record still counts at the worst case.
- Surely never started means: the route says that the model wasn't reached and the failure is one before sending. A failure while the program was being started isn't sure.
