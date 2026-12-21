# Tasks: MG-3313 usage unknown, not zero

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/wire-row-usage.md](contracts/wire-row-usage.md)

## Phase 1: Setup

None (existing writer, existing test program).

## Phase 2: Foundational

- [X] T001 Add `bool usageReported = false;` to `RequestRecord` with a comment that the counts are read only when it is true, in include/midigenesis/orchestration/fullsong_records.h (FR-001, FR-003)

## Phase 3: User Story 1 - unknown is not zero (P1)

**Independent test**: `ctest -R "^core\.fullsong_records$"`.

- [X] T002 [US1] Write the `usage` object of each `wire.jsonl` row as `reported` true/false with "reported false ⇔ input_tokens null and output_tokens null" in src/orchestration/fullsong_records.cpp (FR-002)
- [X] T003 [US1] Set `usageReported = true` on the planted requests that carry counts, add a reported-zero request case and an unreported case, and check the three rows of the contract table in tests/core_standalone/fullsong_records_check.cpp (FR-005, SC-001)
- [X] T004 [US1] Add the oracle `usageRowsHonest(rows, unreportedIds)` and its planted refusal: a row set where an unreported request carries 0 must be refused, in tests/core_standalone/fullsong_records_check.cpp (FR-005, SC-002)
- [X] T005 [US1] Write the planted run with all usage reported and with none reported; compare every file except `wire.jsonl` and `manifest.json` byte for byte, in tests/core_standalone/fullsong_records_check.cpp (FR-004, SC-003)

## Phase 4: Polish

- [X] T006 Build `fullsong_records_check` and run `^core\.fullsong_records$` through the tokens (quickstart.md); record the result in RESUME.md until the id closes

## Dependencies

T001 → T002 → T003..T005 (same file, in order) → T006. MVP = all of US1.

## Phase 5: Convergence

- [ ] T007 Set `q.usageReported = u.reported` where real_validation's full-song recorder fills each RequestRecord (tests/tools/real_validation.cpp), so a request whose provider reported usage keeps its counts per FR-001 (partial)
