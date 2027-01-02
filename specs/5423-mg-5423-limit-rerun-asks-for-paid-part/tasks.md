# Tasks: factory rerun asks before it pays again for a song that a usage limit stopped (MG-5423)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/rerun-refusal.md, quickstart.md in this folder

**Prerequisites**: plan.md, spec.md; MG-4745 and MG-4409 on the same branch

**Tests**: requested; written first.

**Organization**: by user story. A box is ticked only from a reader's report or a log.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [ ] T001 Add the words of this feature to C:/GIT/MidiGenesis-tmp/closeout/night-new-texts.md and one sentence to the note for Music, note-music-4409.md in the same folder

## Phase 2: Foundational

- [ ] T002 Declare `limitNeedsYes(const CellState&)` and rename `checkUncertainRerun` to `checkSecondPayment` in include/midigenesis/ai/factory.h; say at `RunOptions::acceptUncertain` that it is the yes for both; renew the planted patch of MG-4409 for the new name

## Phase 3: User Story 1 - A song with a paid part is not sent again unasked (P1)

**Goal**: the refusal, its message, exactly one send after the yes.

**Independent Test**: cli.factory_rerun_uncertain and the new cases of core.factory_run.

- [ ] T003 [US1] tests/core_standalone/factory_run_check.cpp: songs stopped after one answer with text, after three answers without text, and with an unknown number: refused with `factory.rerun_paid_part`, the words of the contract, 0 sends, no route asked for, no new try; the folder that gets such a record between the two looks is refused after the lock; with the yes one send and the event line `paid_part_accepted`
- [ ] T004 [US1] tests/cli/factory/test_factory_rerun_uncertain.cpp: the command typed in both programs on a planted song with one answer and on one with an unknown number: exit 2, the message with `--pay-again`, no start noted, no program looked for; the dry-run line; with the option one send, the first try byte for byte; `--detach` refuses before a runner starts
- [ ] T005 [US1] src/ai/factory/factory_limit.cpp and src/ai/factory/factory_run.cpp: `limitNeedsYes`, the message, the widened check at both looks, the event line
- [ ] T006 [US1] src/cli/factory_batch_cli.cpp: the sentence with the option for the new code, at the terminal and with `--detach`; the help

## Phase 4: User Story 2 - The studio and the command line behave alike (P1)

**Goal**: one yes, one send, one rule.

**Independent Test**: test_factory_panel.

- [ ] T007 [US2] tests/gui/test_factory_panel.cpp: Yes for a song with one answer and for an unknown number: one question, one new try, no refusal; a table older than the folder: the page looks at the folder and asks (a change after that look is the case between the two looks in T003)
- [ ] T008 [US2] src/gui/factory_run_page.cpp: ask by `limitNeedsYes` and hand the yes to `launch`

## Phase 5: User Story 3 - Everything else starts as before (P1)

**Goal**: no question where nothing was paid.

**Independent Test**: the cases below.

- [ ] T009 [US3] tests/core_standalone/factory_run_check.cpp and tests/cli/factory/test_factory_rerun_uncertain.cpp: a song refused before any answer is sent once without the option in both programs; a later `factory run` leaves a song with a paid part alone, with the exit code and words of MG-4745; an accepted yes on a song that needs none writes no event line

## Phase 6: Polish

- [ ] T010 [P] docs/cli/README.md: the usage-limit passage, the rerun passage and `--pay-again` name the refusal (FR-010); specs/4409-mg-4409-factory-rerun-asks-before-an-uncertain-cell/spec.md: the difference it wrote down is closed by this feature
- [ ] T011 Planted faults of the table in spec.md as patches in this folder, listed in C:/GIT/MidiGenesis-tmp/closeout/plants-ready.md; one build each after the owner's yes, each turns its test red
- [ ] T012 Run quickstart.md, step 2

## Dependencies

T002 before all code. T003 and T004 before T005 and T006. T005 before T006 and T008. T007 before T008. T009 with T003 and T004. T011 after T008. T012 last.

## Parallel Example

T003 and T004 (two files); T010 beside the code.

## Implementation Strategy

Stories 1 and 2 land together: without story 2 the studio's yes would be refused.
