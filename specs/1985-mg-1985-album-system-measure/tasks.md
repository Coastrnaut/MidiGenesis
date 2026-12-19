# Tasks: Section-end cadences read in the key in force (MG-1985)

**Input**: spec.md, plan.md, data-model.md, contracts/section-cadence.md
**Tests**: requested by the acceptance (test `album.cadence_across_key_change`).

## Phase 1: Setup

- [x] T001 Declare the report types and functions of contracts/section-cadence.md in include/midigenesis/analysis/section_cadence.h (Qt-free; schema constant `mg.section_cadence/1`)

## Phase 2: Foundational

- [x] T002 Implement key-in-force lookup (declared key, declared key changes by bar, notes-only estimate when undeclared; sources `declared` | `key_change` | `estimated`) and beat-window harmony reading through mg::theory::labelSpan in src/analysis/section_cadence.cpp

## Phase 3: User Story 1 - half cadence after a modulation (P1)

**Independent test**: constructed C major song with a key change to F major: section ends PAC (C), HC (F), PC (C).

- [x] T003 [US1] Implement final/penultimate selection (last beat; nearest earlier differing chord inside the section; reasons `no_change` | `silent` | `unlabelled` | `no_key`) and the FR-003 classification in src/analysis/section_cadence.cpp
- [x] T004 [US1] Implement canonical JSON `sectionCadencesJson` and `sectionCadenceCloses` in src/analysis/section_cadence.cpp
- [x] T005 [US1] Write tests/album/checks/section_cadence_check.cpp: the three-section song, the planted whole-song-key reading (expects PAC for section 2, rejected), JSON byte-identical on rerun, an undeclared-key song (source `estimated`), a one-chord section (`unknown`/`no_change`)
- [x] T006 [US1] Register the program and test `album.cadence_across_key_change` in tests/composer.cmake

## Phase 4: User Story 2 - authentic cadence in the new key (P2)

- [x] T007 [US2] Add the F major C7 to F section case (PAC in F major) to tests/album/checks/section_cadence_check.cpp

## Phase 5: Polish

- [x] T008 Build the Release preset and run `ctest -R "^album\.cadence_across_key_change$"`; record the result in this file

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008. US2 only adds a test case on US1's code.

## Implementation strategy

MVP is US1 (the acceptance). No parallel work: one source file and one test file.

## Converge (2026-12-19)

Codebase checked against spec, plan and tasks after the build: every task is implemented, no new tasks. Built
targets mg_core_tests, midigenesis_ws, mg_studio_tests (agent-ninja-release). Test result: album.cadence_across_key_change passed.
