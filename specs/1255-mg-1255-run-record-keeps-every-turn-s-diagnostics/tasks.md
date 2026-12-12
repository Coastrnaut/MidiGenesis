# Tasks: Run record keeps every turn's diagnostics (MG-1255)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cell-turns.md, quickstart.md

## Phase 1: Setup

- [X] T001 Read generateRealArm, the local strict check, reportToJson and the report reader in src/evolution/comparative_benchmark.cpp and the Cell struct in include/midigenesis/evolution/comparative_benchmark.h

## Phase 2: Foundational

- [X] T002 Add `TurnRecord {turn, kind, accepted, diagnostics, diagnosticCount}` and `Cell::turns` in include/midigenesis/evolution/comparative_benchmark.h ("diagnostics (array of strings, <= 100, formatted error lines as in `error`)")
- [X] T003 Make the strict check in src/evolution/comparative_benchmark.cpp keep up to 100 formatted errors and the total count, while the repair message still lists its first 20

## Phase 3: User Story 1 - A repaired cell keeps both turns (P1)

**Independent test**: `core.bench_cell_turn_diagnostics`

- [X] T004 [US1] Write tests/evolution/cell_turns_check.cpp: scripted mock invalid then valid -> 2 turns, first with the error (fails before T005); both invalid -> 2 turns with own errors, cell fails; valid first -> 1 accepted turn
- [X] T005 [US1] Append a TurnRecord per checked plan answer in generateRealArm (kind first/repair, accepted, diagnostics, count) in src/evolution/comparative_benchmark.cpp
- [X] T006 [US1] Register `core.bench_cell_turn_diagnostics` in tests/core/CMakeLists.txt (registered in tests/evolution/CMakeLists.txt beside the other evolution checks)

## Phase 4: User Story 2 - The turn list survives a write and a read (P1)

- [X] T007 [US2] Write `turns` in reportToJson only when non-empty and read it back (absent = empty) in src/evolution/comparative_benchmark.cpp
- [X] T008 [US2] Extend the test: round trip equal; an offline cell JSON has no `turns` key; a report without `turns` reads

## Phase 5: Polish

- [ ] T009 Build Release; run `core.bench_cell_turn_diagnostics`, `test_comparative_real_arms`, `benchmark.*` (build token, QUIET check)

## Dependencies

T002 -> T003 -> T005 -> T007.

## Implementation strategy

MVP US1; US2 required for durability; both land together.
