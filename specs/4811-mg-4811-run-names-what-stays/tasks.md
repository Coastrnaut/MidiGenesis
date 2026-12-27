# Tasks: A script run says what stays

**Input**: Design documents from `/specs/4811-mg-4811-run-names-what-stays/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/texts.md

## Phase 1: Setup

- [ ] T001 Confirm in src/cli/studio/studio_script.cpp and src/cli/studio/studio_core.cpp where each answer of `studio run` is made

## Phase 2: Foundational

- [ ] T002 The general text of a failed output file names the file and not the song, in src/cli/studio/studio_core.cpp; src/cli/studio/studio_provider.cpp names the file once (FR-007)
- [ ] T003 Count changing lines and note the newest version per changed branch in src/cli/studio/studio_script.cpp (FR-001)

## Phase 3: User Story 1 - A missing transcript doesn't lead to doubled edits (P1)

**Goal**: the answer says what stays. **Independent test**: `names_what_stays`, S1 to S5

- [ ] T004 [US1] Test mode "stays", cases S1 to S5, in tests/cli/studio/script/studio_script_core_check.cpp (SC-001)
- [ ] T005 [US1] The answer and the result of a failed transcript write in src/cli/studio/studio_script.cpp (FR-002, FR-004, FR-005, FR-008)
- [ ] T006 [US1] After a commit no later step ends the run with an error that leaves the commit out, in src/cli/studio/studio_script.cpp (FR-001)

## Phase 4: User Story 2 - A refused line says what the lines before it did (P1)

**Goal**: kept lines are named. **Independent test**: `names_what_stays`, S6 and S7

- [ ] T007 [US2] Cases S6 and S7 in tests/cli/studio/script/studio_script_core_check.cpp (SC-001)
- [ ] T008 [US2] The note about kept lines in src/cli/studio/studio_script.cpp (FR-003, FR-004)

- [ ] T014 [US2] Cases S8 (copy, with and without `--atomic`), S9 (another program saves between two lines) and S10 (it saves before the commit) in tests/cli/studio/script/studio_script_core_check.cpp (SC-001)
- [ ] T015 [US2] On a copy nothing is named as kept, also in the two texts of a refused commit, in src/cli/studio/studio_script.cpp (FR-004, FR-009)
- [ ] T016 [US2] Compare the versions right before and right after each line and name the newest at the end in src/cli/studio/studio_script.cpp (FR-003, FR-010)

## Phase 5: User Story 3 - A transcript that can't be written is found before the first line (P2)

**Goal**: no line runs. **Independent test**: `place_tried_first`

- [ ] T009 [US3] Test mode "place" in tests/cli/studio/script/studio_script_core_check.cpp (SC-002)
- [ ] T010 [US3] `checkReplaceable` in include/midigenesis/core/platform.h, src/platform/platform_windows.cpp and src/platform/platform_posix.cpp; used by `checkOutputPlace` in src/cli/studio/studio_core.cpp and by `studio run` (FR-006)

## Phase 6: Polish

- [ ] T011 Register both tests in tests/core/CMakeLists.txt
- [ ] T012 Build; run `^(backlog\.mg_4811\.|core\.r6_studio_script_|backlog\.mg2669\.)` and the area tests of the studio commands. Logs (C:/GIT/MidiGenesis-tmp/w-4749/logs): test-green454.log, test-join3.log.
- [ ] T013 The planted faults of quickstart.md, each red, then restored (SC-003)

## Dependencies & Execution Order

T001 to T003 first. US1 and US2 share T003; US3 stands alone. T014 to T016 come after T008. T012 and T013 last.

## Parallel Example

T009 and T010 touch other functions than US1 and US2, but the same test file as T004 and T007; write the tests one after another.

## Implementation Strategy

US1 alone already ends the harmful sentence. All three join together.
