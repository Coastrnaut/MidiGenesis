# Tasks: STACCATO, ACCENT and MARCATO are described as marks for the score

**Input**: Design documents from `/specs/4839-mg-4839-marks-are-for-the-score/`

**Tests**: asked for by the specification (table of planted faults).

## Phase 1: Setup

- [x] T001 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: directives.h:127-130; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 5332-5334 Passed) Add the message code and the one text in `include/midigenesis/mgl/directives.h` and `src/mgl/directives.cpp`

## Phase 2: Foundational

- [x] T002 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 5332-5334 Passed) Register `tests/core_standalone/mg4839_marks_check.cpp` with the cases sound, note and texts in `tests/mgl/CMakeLists.txt`

## Phase 3: User Story 1 - The pages say what a mark does (P1)

**Goal**: no page promises a sound. **Independent test**: `ctest -R mgl.mg4839_marks.texts`

- [x] T003 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: compiler.cpp:1531-1541; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 5332-5334 Passed) Use the text for the five marks, NORMAL and the region operation in `src/mgl/coverage.cpp`
- [x] T004 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 5332-5334 Passed) Use the text in the articulation rule of `src/mgl/grammar_export.cpp`
- [x] T005 [P] [US1] (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d) Say it in both PATCH sections of `docs/mgl/grammar.md`, in `docs/mgl/README.md` and at the transform in `docs/guides/engines.md`

## Phase 4: User Story 2 - Compile says it when it matters (P1)

**Goal**: one note. **Independent test**: `ctest -R mgl.mg4839_marks.note`

- [x] T006 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 5332-5334 Passed) Give the note once, at the first mark, in `src/mgl/compiler.cpp`
- [x] T007 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: diagnostic_registry.cpp:98; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 5332-5334 Passed) Add the message to `src/mgl/diagnostic_registry.cpp` and its example to `src/mgl/diagnostic_census.cpp`

## Phase 5: User Story 3 - The sound stays (P1)

**Goal**: equal notes and files. **Independent test**: `ctest -R mgl.mg4839_marks.sound`

- [x] T008 [US3] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 5332-5334 Passed) Compare notes and MIDI file with and without each mark in `tests/core_standalone/mg4839_marks_check.cpp`

## Phase 6: Polish

T009 moved to MG-4867 on 12-26: the new version of the model reference beside the old one, unused until the owner's yes.
- [x] T010 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 5332-5334 Passed) Build, and run the tests of `quickstart.md` green
- [x] T011 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: coverage.cpp:200-210, grammar_export.cpp:273; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 5332-5334 Passed) Write the generated files with the built program: coverage page, grammar files, `resources/mgl/diagnostics.json` with its digest, quality report
- [x] T012 (independent reader, by reading, no fault was run: C:/GIT/MidiGenesis-tmp/closeout/reads-494-a.md, sha256 c982f70e46; gate 38, run 20261231T112840Z, no. 5354 to 5356 and 375 Passed. Decision 494 (owner, 2026-12-31): outside money, keys, consent, privacy and lost work, a test or a reader's judgement is enough.) Run each planted fault of the specification's table red and take it back

## Dependencies

T001 first. T003, T004 and T006 need T001. T010 needs T001 to T008; T011 and T012 need T010. T009 stands alone.

**Parallel**: T005 beside anything. **First useful part**: phases 1 to 3.
