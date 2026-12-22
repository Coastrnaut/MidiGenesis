---
description: "Task list for MG-2707 reclassified-bar explanation in the critique round record"
---

# Tasks: MG-2707 reclassified-bar explanation in the critique round record

**Input**: `specs/2707-mg-2707-extends-mg-749-explanation-consistency/` (plan, spec, research, data model, contract)

**Tests**: requested (backlog.r8_434.ac01; SC-002 plants).

## Phase 1: Setup

- [X] T001 Register `mg_test_program(mg_core_tests mg2707_reclassified_check core_standalone/mg2707_reclassified_check.cpp)` linked to mg_core and test backlog.r8_434.ac01 (PASS_REGULAR_EXPRESSION `mg2707_reclassified_check ac01: OK`, TIMEOUT 600) in tests/core/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Add `ReclassifiedBar` {metric, bar, value, referenceBefore, referenceAfter, flaggedBefore, flaggedAfter, explanation} and `reclassifiedBars(before, after, precision = kConsistencyPrecision)` ("both local values known, |before - after| <= 0.005, flagged_before != flagged_after, both references known"; critic default metrics, threshold 0.15; bar slices only; metric then bar order; explanation "local value unchanged; the song reference moved from %.4f to %.4f") in include/midigenesis/orchestration/critique_check_consistency.h and src/orchestration/critique_check_consistency.cpp

## Phase 3: User Story 1 - the round explains reclassified bars (P1)

**Independent Test**: ac01.

- [X] T003 [US1] Add `reclassified` (at most 64) and `reclassifiedTotal` to CritiqueRoundRecord; compute them per new round from the version before and the round's measured version (transaction applied to a copy; none when it cannot be built) in include/midigenesis/orchestration/durable_critique.h and src/orchestration/durable_critique.cpp
- [X] T004 [US1] Write `reclassified_total` and `reclassified` only when the total is above 0; read them as empty/0 when absent in src/orchestration/durable_critique.cpp
- [X] T005 [US1] Write ac01 in tests/core_standalone/mg2707_reclassified_check.cpp: a pure planted pair (one bar unchanged with a flag flip from a moved reference, one changed bar) lists exactly the unchanged bar with references and text; a durable loop on an inline fixture lists bars in at least one round, every listed bar recomputes as unchanged and flipped; records without bars hold no field (JSON) and an older record without the field loads; write-read round trip equal

## Phase 4: Polish

- [X] T006 Build mg_core_tests; run backlog.r8_434.ac01, core.durable_critique_standalone, core.r6_critique_consistency, governance.interface_index and governance.r6_test_honesty
- [X] T007 Plants: the list never written; bars with changed values listed (each fails ac01); restore after each
- [ ] T008 Remove specs/2707-mg-2707-extends-mg-749-explanation-consistency/RESUME.md in the last commit

## Dependencies

T001, T002 -> US1 (T003 -> T004 -> T005) -> Polish.

## Parallel Example

T002 (consistency module) and T005 (test file) can be written in parallel.

## Implementation Strategy

MVP is US1 (the only story).
