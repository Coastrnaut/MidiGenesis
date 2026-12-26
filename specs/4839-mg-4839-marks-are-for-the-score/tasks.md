# Tasks: STACCATO, ACCENT and MARCATO are described as marks for the score

**Input**: Design documents from `/specs/4839-mg-4839-marks-are-for-the-score/`

**Tests**: asked for by the specification (table of planted faults).

## Phase 1: Setup

- [ ] T001 Add the message code and the one text in `include/midigenesis/mgl/directives.h` and `src/mgl/directives.cpp`

## Phase 2: Foundational

- [ ] T002 Register `tests/core_standalone/mg4839_marks_check.cpp` with the cases sound, note and texts in `tests/mgl/CMakeLists.txt`

## Phase 3: User Story 1 - The pages say what a mark does (P1)

**Goal**: no page promises a sound. **Independent test**: `ctest -R mgl.mg4839_marks.texts`

- [ ] T003 [US1] Use the text for the five marks, NORMAL and the region operation in `src/mgl/coverage.cpp`
- [ ] T004 [US1] Use the text in the articulation rule of `src/mgl/grammar_export.cpp`
- [ ] T005 [P] [US1] Say it in both PATCH sections of `docs/mgl/grammar.md`, in `docs/mgl/README.md` and at the transform in `docs/guides/engines.md`

## Phase 4: User Story 2 - Compile says it when it matters (P1)

**Goal**: one note. **Independent test**: `ctest -R mgl.mg4839_marks.note`

- [ ] T006 [US2] Give the note once, at the first mark, in `src/mgl/compiler.cpp`
- [ ] T007 [US2] Add the message to `src/mgl/diagnostic_registry.cpp` and its example to `src/mgl/diagnostic_census.cpp`

## Phase 5: User Story 3 - The sound stays (P1)

**Goal**: equal notes and files. **Independent test**: `ctest -R mgl.mg4839_marks.sound`

- [ ] T008 [US3] Compare notes and MIDI file with and without each mark in `tests/core_standalone/mg4839_marks_check.cpp`

## Phase 6: Polish

- [ ] T009 Write the new version of the model reference beside the old one in `src/mgl/examples.cpp`, unused until the owner's yes (shared commit with MG-4837 and MG-4867)
- [ ] T010 Build, and run the tests of `quickstart.md` green
- [ ] T011 Write the generated files with the built program: coverage page, grammar files, `resources/mgl/diagnostics.json` with its digest, quality report
- [ ] T012 Run each planted fault of the specification's table red and take it back

## Dependencies

T001 first. T003, T004 and T006 need T001. T010 needs T001 to T008; T011 and T012 need T010. T009 stands alone.

**Parallel**: T005 beside anything. **First useful part**: phases 1 to 3.
