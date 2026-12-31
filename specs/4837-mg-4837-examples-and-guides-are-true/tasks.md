# Tasks: Shipped examples and guides are true

**Input**: Design documents from `/specs/4837-mg-4837-examples-and-guides-are-true/`

**Tests**: asked for by the specification (table of planted faults).

## Phase 1: Setup

- [x] T001 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 5335-5337, 5188, 5189 Passed) Register `tests/mgl/mg4837_true_guides_check.cpp` with the cases guides, lint and texts in `tests/mgl/CMakeLists.txt`

## Phase 2: Foundational

- [x] T002 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: directives.h:133-134; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 5335-5337, 5188, 5189 Passed) Put the words " is declared but not realised" into `include/midigenesis/mgl/directives.h` and use them in `src/mgl/compiler.cpp`; the message stays the same

## Phase 3: User Story 1 - An example does what it shows (P1)

**Goal**: every example is true. **Independent test**: `ctest -R mgl.mg4837_true_guides.guides`

- [x] T003 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 5335-5337, 5188, 5189 Passed) Compile every example and count bars in `tests/mgl/mg4837_true_guides_check.cpp`
- [x] T004 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 5335-5337, 5188, 5189 Passed) Correct the header and harmony examples in both copies of `docs/mgl/grammar.md`
- [x] T005 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 5335-5337, 5188, 5189 Passed) Name the one known cadence finding of the served reference in `tests/mgl/guide_examples_lint_check.cpp` and `tests/mgl/served_guide_examples_check.cpp`

## Phase 4: User Story 2 - Lint names a cadence that isn't realised (P1)

**Goal**: one warning. **Independent test**: `ctest -R mgl.mg4837_true_guides.lint`

- [x] T006 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: lint.cpp:47, 868; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 5335-5337, 5188, 5189 Passed) Add the finding in `src/mgl/lint.cpp` and describe it in `include/midigenesis/mgl/lint.h`
- [x] T007 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: diagnostic_registry.cpp:52; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 5335-5337, 5188, 5189 Passed) Add it to `src/mgl/diagnostic_registry.cpp`
- [x] T008 [P] [US2] (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: docs/mgl/README.md:242) Say it in `docs/mgl/README.md`, `docs/mgl/grammar.md` and `docs/guides/ai-composer.md`

## Phase 5: User Story 3 - The sentences are right (P2)

**Goal**: VOICING, GENRE and repeats. **Independent test**: `ctest -R mgl.mg4837_true_guides.texts`

- [x] T009 [P] [US3] (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: grammar.md:204, 643, ai-composer.md:1769) Correct GENRE and the repeat limit in `src/mgl/grammar_export.cpp` and the hint in `src/mgl/parser.cpp`
- [x] T010 [P] [US3] (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: grammar.md:204, 643, ai-composer.md:1769) Correct VOICING and the repeat limit in `docs/mgl/grammar.md`

## Phase 6: Polish

T011 moved to MG-4867 on 12-26: the corrected examples and sentences as a new version of the model reference, unused until the owner's yes.
- [x] T012 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 5335-5337, 5188, 5189 Passed) Build, and run the tests of `quickstart.md` green
- [x] T013 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 5335-5337, 5188, 5189 Passed) Write the generated files with the built program: `docs/mgl/grammar/`, `resources/mgl/diagnostics.json` with its digest, quality report
- [x] T014 (independent reader, by reading, no fault was run: C:/GIT/MidiGenesis-tmp/closeout/reads-494-a.md, sha256 c982f70e46; gate 38, run 20261231T112840Z, no. 5357 to 5359, 5211 and 375 Passed. Decision 494 (owner, 2026-12-31): outside money, keys, consent, privacy and lost work, a test or a reader's judgement is enough.) Run each planted fault of the specification's table red and take it back

## Dependencies

T001 and T002 first. T006 needs T002. T012 needs T001 to T010; T013 and T014 need T012.

**Parallel**: T008, T009 and T010. **First useful part**: phases 1 to 3.
