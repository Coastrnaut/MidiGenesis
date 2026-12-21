# Tasks: Theme and hook recurrence read from the notes (MG-3831)

**Input**: Design documents from `specs/3831-mg-3831-theme-recurrence-from-notes/`

**Tests**: asked for: one test per acceptance point, each shown to fail with its planted failure.

## Phase 1: Setup

- [ ] T001 Register `hook_recurrence_check` with five cases as `backlog.r8_316.ac02` to `backlog.r8_316.ac06` in tests/core/CMakeLists.txt

## Phase 2: Foundational

- [ ] T002 Declare the report, the mark and the errors of contracts/hook-recurrence.md in include/midigenesis/analysis/hook_recurrence.h
- [ ] T003 Implement the melody line of a part, the place search with the interval and rhythm rule (FR-003) and the JSON in src/analysis/hook_recurrence.cpp

## Phase 3: User Story 1 - a theme that comes back untagged (P1)

**Goal**: places of every recorded theme from the notes. **Independent test**: all tags removed, three sections found.

- [ ] T004 [US1] Write the ac02 case (tags removed; three returns; one section tagged with another figure not counted) in tests/core_standalone/hook_recurrence_check.cpp
- [ ] T005 [US1] Write the ac04 case (return moved a fourth, return moved along the scale) in tests/core_standalone/hook_recurrence_check.cpp
- [ ] T006 [US1] Theme values: places, sections, `realised_interval_recurrence` (FR-002, FR-004) in src/analysis/hook_recurrence.cpp

## Phase 4: User Story 2 - the hook marked by hand (P1)

**Goal**: set, use and remove the mark. **Independent test**: hook values follow the mark and return when it is removed.

- [ ] T007 [US2] Write the ac03 case (unmarked, marked, removed, four refusals, notes and existing metrics unchanged) in tests/core_standalone/hook_recurrence_check.cpp
- [ ] T008 [US2] `markHook`, `clearHookMark`, `hookMarkOf`: "Valid when the part exists, is not drums or percussion, the range is not empty and inside the song, and the range holds at least three note starts of the part" in src/analysis/hook_recurrence.cpp
- [ ] T009 [US2] Command `studio edit hook` in src/cli/studio/studio_edit.cpp
- [ ] T010 [US2] Menu commands "Mark selection as hook" and "Remove hook mark" in src/gui/mainwindow.cpp and src/gui/mainwindow.h
- [ ] T011 [US2] Window test of the two menu commands in tests/gui

## Phase 5: User Story 3 - the declared hook only (P2)

**Goal**: the count is the declared hook's. **Independent test**: hook twice, other figure eight times, count two.

- [ ] T012 [US3] Write the ac05 case in tests/core_standalone/hook_recurrence_check.cpp
- [ ] T013 [US3] Declared hook: order of FR-007, values of FR-008 in src/analysis/hook_recurrence.cpp

## Phase 6: User Story 4 - an import without tags (P2)

**Goal**: repeated, not repeated or unknown. **Independent test**: the file with the figure and the control, both read back from MIDI bytes.

- [ ] T014 [US4] Write the ac06 case in tests/core_standalone/hook_recurrence_check.cpp
- [ ] T015 [US4] Unnamed figures and the outcome (FR-009) in src/analysis/hook_recurrence.cpp
- [ ] T016 [US4] Command `studio melody recurrence` in src/cli/studio/studio_song_measure.cpp

## Phase 7: Polish

- [ ] T017 Studio command test of `melody recurrence` and `edit hook` in tests/cli/studio
- [ ] T018 [P] Describe both commands in docs/cli/README.md
- [ ] T019 Regenerate the interface index and the action and command inventories under tests/resources/generated and tests/cli/studio
- [ ] T020 Put each old behaviour back and see the matching test fail (five planted failures); record in quickstart.md
- [ ] T021 Run the five tests, the studio command suite, the window test and the governance checks

## Dependencies

T001-T003 first. US1 before US2 and US3 (both use the place search). US4 needs T003 only. Polish last.

## Parallel example

T004, T007, T012 and T014 are one file, so they are written one after another; T018 can go beside any of them.

## Implementation strategy

First US1 with T001 to T006, which is useful alone; then the mark, the declared hook and the import outcome.

## Phase 8: Convergence

- [ ] T022 Show the bars and the part of a stored hook mark in the Edit menu of the window in src/gui/mainwindow.cpp, with a check in tests/gui/test_develop_idea_task_path.cpp per FR-005 (partial)
