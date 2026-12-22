# Tasks: MG-2318 export package disclosure sidecar, tempo lead-in and DAW warnings

**Input**: spec.md, plan.md, data-model.md, contracts/export-package.md in this folder
**Tests**: requested (backlog.r8_045.ac01..ac03, test-first)

## Phase 1: Setup

- [X] T001 Create RESUME.md in specs/2318-mg-2318-extends-mg-101-midi-export-package/RESUME.md

## Phase 2: Foundational

- [X] T002 Write the driver tests/core_standalone/mg2318_export_package_check.cpp (cases ac01, ac02, ac03) and register backlog.r8_045.ac01..ac03 in tests/core/CMakeLists.txt, plus rows in tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 3: User Story 1 - disclosure sidecar (P1)

- [X] T003 [US1] Case ac01: marked package lists every MIDI file with the sha256 of its bytes and carries_mark true, manifest lists ai_disclosure.json; no mark gives "none_recorded" with carries_mark false; option off writes no sidecar (planted) in tests/core_standalone/mg2318_export_package_check.cpp
- [X] T004 [US1] Add `BundleOptions::disclosureSidecar` and write ai_disclosure.json ("ai_involvement" is "ai_assisted" or "none_recorded"; "licence" is "" when none) before manifest.json in include/midigenesis/export/package.h and src/export/package.cpp
- [X] T005 [US1] Add `--ai-disclosure` to `midigenesis export` (flag table, --out refusal, usage) in src/cli/main.cpp

## Phase 4: User Story 2 - tempo lead-in (P2)

- [X] T006 [US2] Case ac02: planted SMF (notes at 0 and 480, first tempo 600000 at tick 960) imported, exported as song.mid (exportProductionMidi) and full_composition.mid (exportBundle); each has one tempo event at 960; the V2 writer writes one at tick 0 (planted contrast) in tests/core_standalone/mg2318_export_package_check.cpp

## Phase 5: User Story 3 - DAW warnings (P3)

- [X] T007 [US3] Case ac03: last note ends in bar 4, tempo change at bar 6 gives the one line of the contract; without it none; change at the end tick none; no notes none; ProductionResult and BundleResult carry it, in tests/core_standalone/mg2318_export_package_check.cpp
- [X] T008 [US3] Add include/midigenesis/export/daw_warnings.h and src/export/daw_warnings.cpp (`DawWarning{code, text}`, `dawExportWarnings`), `ProductionResult::dawWarnings` (production_midi.h/.cpp) and `BundleResult::dawWarnings` (package.h/.cpp)
- [X] T009 [US3] Print "daw_warning: <text>" in `midigenesis export` and `midigenesis midi-export` in src/cli/main.cpp

## Phase 6: Polish

- [ ] T010 Reconfigure, build mg_core_tests and midigenesis, run `^backlog\.r8_045\.`, the export and midi-export CLI tests and the governance index/honesty checks; run planted mutants
- [ ] T011 Remove RESUME.md and commit

## Dependencies

T002 first; US1, US2, US3 independent after it; T010 after all.

## Parallel

T003/T006/T007 are cases of one file (sequential); T004 and T008 touch different files.

## Strategy

MVP is US1; US2 is a proof; US3 adds the warning.
