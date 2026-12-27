# Tasks: shape, harmonize and restyle refuse a change that alters how region-locked bars sound

**Input**: Design documents from `specs/3937-mg-3937-shape-checks-heard-locks/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/lock-violation.md, quickstart.md

**Tests**: asked for by the ledger, written before the code of their story.

## Phase 1: Setup

None: MG-3936 (the kept copy of the program and the list of song writers) comes first.

## Phase 2: Foundational

- [x] T001 `src/cli/main.cpp`: `refuseLocked(before, after, code)`; without a code it prints that of the check

## Phase 3: User Story 1 - locked bars are heard as before (P1)

**Goal**: shape refuses a tempo, pedal or expression that would be heard in region-locked bars.

**Independent test**: `cli.locks_before_saving_commands`, shape cases.

- [x] T002 [US1] `tests/core_standalone/locks_before_saving_check.cpp`, new `shapeCases`: tempo, pedal and expression refused as in research D2
  (exit 5, `shape.lock_violation`, the lock and the thing named, no file, input unchanged); accepted: a lock on bars that the slowing does not reach,
  a lock on another track, a lock on notes only with a pedal, no option; an old pedal that the run replaces; unreadable region
  locks; the first refusals keep their codes
- [x] T003 [US1] `src/cli/main.cpp`, `cmdShape`: the shared check with `shape.lock_violation`

## Phase 4: User Story 2 - the same rule for harmonize and restyle (P2)

**Goal**: both commands use the shared check.

**Independent test**: `cli.locks_before_saving_commands`, harmonize and restyle cases; planted changes.

- [x] T004 [US2] `tests/core_standalone/locks_before_saving_check.cpp`, new `harmonizeAndRestyleCases`: a region lock in the changed bars refused with the
  command's code; one on other bars let through; a locked track, section and note as today
- [x] T005 [US2] `src/cli/main.cpp`, `cmdHarmonize` and `cmdRestyle`: the shared check with their codes; `refuseLockViolations` removed

## Phase 5: Polish

- [x] T006 Build and run the tests of quickstart.md; compare the files and the text of the three commands on songs without locks with the kept
  copy of the program (MG-3936 T001)
- [x] T007 Plant the faults of quickstart.md, note which tests fail, take them back; write `C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3937-results.md` (result: 13 of 13 tests of quickstart.md passed, planted faults caught: 3937a by locks_before_saving_check; 3937b by locks_before_saving_check; 3937bo by locks_before_saving_check; 3937c by locks_before_saving_check; 3937co by locks_before_saving_check; the full record moved out of the repository to C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3937-results.md)

## Dependencies

T001 → T003, T005. T002 → T003. T004 → T005. T006, T007 last. MG-3936 before all of them (same files).

## Parallel opportunities

None: two files.

## Implementation strategy

Story 1 closes the gap; story 2 removes the second rule.
