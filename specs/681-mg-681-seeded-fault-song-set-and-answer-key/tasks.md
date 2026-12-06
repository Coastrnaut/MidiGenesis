# Tasks: Seeded-fault song set and answer key (MG-681)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/fault-labels.md
**Tests**: test-first; the named test is `governance.r6_fault_set_manifest`.

## Phase 1: Setup

- [X] T001 Write the frozen class definitions, seed rule, refusal codes and regeneration command in tests/r6/faults/README.md (before any consumer runs; FR-001)

## Phase 2: Foundational

- [X] T002 Declare `faultClasses`, `FaultRequest`, `FaultResult`, `plantFault`, `verifyFault` and the schema constants in include/midigenesis/analysis/fault_suite.h (contract)

## Phase 3: User Story 1 - One labelled fault set (P1)

**Independent test**: the regenerated key equals the committed one; every fault verifies; every fault song round-trips.

- [X] T003 [US1] Write the test tool tests/core_standalone/r6_fault_set_check.cpp (compile the 24 songs with seed 20261203, plant 24 x 5 with the D4 seeds, recurrence before/after via `evo::exactRecurrence`, SMF write/read round trip, compare answer-key.json and manifest.json byte for byte, `--write`, `--midi-out`) and register `governance.r6_fault_set_manifest` in tests/core/CMakeLists.txt
- [X] T004 [US1] Implement the five classes in src/analysis/fault_suite.cpp (research D3; locks and drum tracks never edited; refusals with `fault.*` codes)
- [X] T005 [US1] Implement `verifyFault` in src/analysis/fault_suite.cpp from the label alone (rebuild notes, tempos, sections; class relations)
- [X] T006 [US1] Reconfigure, build, run the tool with `--write`, inspect counts (SC-001), commit tests/r6/faults/answer-key.json and tests/r6/faults/manifest.json

## Phase 4: User Story 2 - Detectable tampering (P1)

- [X] T007 [US2] Add tampering cases to tests/core_standalone/r6_fault_set_check.cpp: label bar range, track, pitch, class, an extra output note, and a manifest hash that no longer matches (named file)

## Phase 5: Polish

- [X] T008 Run `ctest -R "^(governance\.r6_fault_set_manifest)"` twice (byte-identical), record .autonomy/evidence/MG-681/evidence.txt
- [X] T009 Update the plan's Known issues with the measured counts and any refusal pattern

## Dependencies

T001 -> T002 -> T003 (fails: no library) -> T004 -> T005 -> T006 -> T007 -> T008 -> T009. No parallel tasks (one
library file and one tool file).

## Implementation strategy

MVP = US1 (T001..T006); US2 adds the tampering cases to the same tool.

## Converge (2026-12-05)

Assessed spec FR-001..FR-010 and SC-001..SC-004 against the code: all built. Converge aligned FR-006 with the
implemented acceptance order for the recurrence class (no new task needed). Status: converged.
