# Tasks: kick-lock refuses to change locked notes, tracks, sections and regions

**Input**: Design documents from `specs/3936-mg-3936-kick-lock-respects-locks/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/kick-lock-locks.md, quickstart.md

**Tests**: asked for by the ledger (planted projects, planted faults), written before the code of their story.

## Phase 1: Setup

- [x] T001 Keep a copy of the program built without this change outside the repository, for the comparison of bytes (FR-004)

## Phase 2: Foundational

None: the lock check exists (MG-3558).

## Phase 3: User Story 1 - locked bass notes stay where they are (P1)

**Goal**: kick-lock refuses what the other commands refuse.

**Independent test**: `cli.locks_before_saving_commands`, kick-lock cases.

- [x] T002 [US1] `tests/core_standalone/locks_before_saving_check.cpp`, new `kickLockCases`: locked track, note, section and region, each with
  a bass note that would move (exit 5, the lock named, no file, input unchanged, an earlier output unchanged, no JSON); the same
  locks with a move outside them (written, locked notes identical); a free note that would move into locked bars; locked drums; a
  locked bass without a move; unreadable region locks with and without a move
- [x] T003 [US1] `src/cli/main.cpp`, `cmdKickLock`: copy of the song as read, `refuseLocked` before the output is built

## Phase 4: User Story 2 - no command is forgotten again (P2)

**Goal**: a writing command without the check is noticed.

**Independent test**: `cli.locks_before_saving_writers`.

- [x] T004 [US2] `tests/cli/song_writers.tsv`: the reviewed list, columns as in data-model.md ("`reason` in words; may be empty only
  for `checked`")
- [x] T005 [US2] `tests/core_standalone/locks_before_saving_check.cpp`, part `writers SRC_DIR LIST`: missing line, line too many, unknown kind,
  no reason, checked without a check before the first write; planted sources in the test itself for each of these
- [x] T006 [US2] `tests/cli/CMakeLists.txt`: `cli.locks_before_saving_writers`; a row in
  `tests/governance/gate_core_step/core-step-dropped-tests.tsv`

## Phase 5: Polish

- [x] T007 Configure, build and run the tests of quickstart.md; compare the files, the text and the JSON of an unlocked song and of a chart with
  the copy of T001
- [x] T008 Plant the two faults of quickstart.md, note which tests fail, take them back; write `C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3936-results.md` (result: 5 of 5 tests of quickstart.md passed, planted faults caught: 3936a by locks_before_saving_check; 3936b by locks_before_saving_check; the full record moved out of the repository to C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3936-results.md)

## Dependencies

T001 before T003 is built. T002 → T003. T004 and T005 → T006. T007, T008 last.

## Parallel opportunities

None worth the trouble: two files hold nearly everything.

## Implementation strategy

Story 1 closes the gap; story 2 keeps it closed. MG-3937 adds shape, harmonize and restyle to the same test.
