---
description: "Tasks for MG-1477 harmonicity dial"
---

# Tasks: Harmonicity dial on the melody generator

**Input**: `specs/1477-mg-1477-evaluation-melody-and-motif-musician-interact-part-2/`

**Tests**: requested by the ledger AC (`core.melody.harmonicity_dial`). The code was written in 1ff08e86cf; these tasks
verify, build and run it.

## Phase 1: Setup

- [X] T001 Re-read the `chord_tone_weighted` entry in src/generators/catalog.cpp and confirm the parameter is `harmonicity`, "min 1, max 16, default 4", opt-in, and that a missing value means 4

## Phase 2: Foundational

- [X] T002 Confirm tests/catalog/parameter-contracts.tsv, tests/catalog/metadata.json and tests/resources/generated/reference/catalog/strategies.md list the parameter as in T001

## Phase 3: User Story 1 - Turn the melody more consonant (P1)

**Independent test**: `core.melody.harmonicity_dial`.

- [X] T003 [US1] Confirm tests/core_standalone/harmonicity_dial_check.cpp checks per-seed 16 > 1, pooled 1 < 4 < 16, default = 4, and refusal of 17, on the catalog fixture with register 60..84
- [X] T004 [US1] Build `harmonicity_dial_check` and run `ctest -R "^core\.melody\.harmonicity_dial$"`; fix the code or the test if it fails (the test was never run)

## Phase 4: User Story 2 - MGL and catalog (P2)

- [X] T005 [US2] Run the catalog tests that read the parameter lists (`ctest -R "^catalog\."`) and fix any listing drift in tests/catalog/

## Phase 5: Polish

- [X] T006 Record the run results in the group report

## Dependencies

T001 → T002 → T003 → T004 → T005.

## Implementation strategy

Verification only unless a run fails.
