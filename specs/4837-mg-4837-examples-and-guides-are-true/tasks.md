# Tasks: Shipped examples and guides are true

**Input**: Design documents from `/specs/4837-mg-4837-examples-and-guides-are-true/`

**Tests**: asked for by the specification (table of planted faults).

## Phase 1: Setup

- [ ] T001 Register `tests/mgl/mg4837_true_guides_check.cpp` with the cases guides, lint and texts in `tests/mgl/CMakeLists.txt`

## Phase 2: Foundational

- [ ] T002 Put the words " is declared but not realised" into `include/midigenesis/mgl/directives.h` and use them in `src/mgl/compiler.cpp`; the message stays the same

## Phase 3: User Story 1 - An example does what it shows (P1)

**Goal**: every example is true. **Independent test**: `ctest -R mgl.mg4837_true_guides.guides`

- [ ] T003 [US1] Compile every example and count bars in `tests/mgl/mg4837_true_guides_check.cpp`
- [ ] T004 [US1] Correct the header and harmony examples in both copies of `docs/mgl/grammar.md`
- [ ] T005 [US1] Name the one known cadence finding of the served reference in `tests/mgl/guide_examples_lint_check.cpp` and `tests/mgl/served_guide_examples_check.cpp`

## Phase 4: User Story 2 - Lint names a cadence that isn't realised (P1)

**Goal**: one warning. **Independent test**: `ctest -R mgl.mg4837_true_guides.lint`

- [ ] T006 [US2] Add the finding in `src/mgl/lint.cpp` and describe it in `include/midigenesis/mgl/lint.h`
- [ ] T007 [US2] Add it to `src/mgl/diagnostic_registry.cpp`
- [ ] T008 [P] [US2] Say it in `docs/mgl/README.md`, `docs/mgl/grammar.md` and `docs/guides/ai-composer.md`

## Phase 5: User Story 3 - The sentences are right (P2)

**Goal**: VOICING, GENRE and repeats. **Independent test**: `ctest -R mgl.mg4837_true_guides.texts`

- [ ] T009 [P] [US3] Correct GENRE and the repeat limit in `src/mgl/grammar_export.cpp` and the hint in `src/mgl/parser.cpp`
- [ ] T010 [P] [US3] Correct VOICING and the repeat limit in `docs/mgl/grammar.md`

## Phase 6: Polish

- [ ] T011 Write the corrected examples and sentences as a new version of the model reference in `src/mgl/examples.cpp`, unused until the owner's yes (shared commit with MG-4839 and MG-4867)
- [ ] T012 Build, and run the tests of `quickstart.md` green
- [ ] T013 Write the generated files with the built program: `docs/mgl/grammar/`, `resources/mgl/diagnostics.json` with its digest, quality report
- [ ] T014 Run each planted fault of the specification's table red and take it back

## Dependencies

T001 and T002 first. T006 needs T002. T012 needs T001 to T010; T013 and T014 need T012. T011 stands alone.

**Parallel**: T008, T009 and T010. **First useful part**: phases 1 to 3.
