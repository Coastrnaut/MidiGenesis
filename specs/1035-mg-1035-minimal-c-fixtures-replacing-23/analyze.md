# Specification Analysis Report: MG-1035

Read-only analysis of spec.md, plan.md and tasks.md (2026-12-10), with constitution 2.3.0.

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| F1 | Inconsistency | MEDIUM | tasks.md T005; repo test-honesty rule | A test that may print a skip line (`SKIP_REGULAR_EXPRESSION`) can be flagged by `governance.r6_test_honesty` as may-skip without a reason. | At implement, add a reason row in `tests/r6/end_user_paths/honesty-reasons.json` if the honesty check flags it; never drop the skip (FR-002). |
| F2 | Underspecification | LOW | spec Edge Cases (other entry's files) | No task names the "E07 reads no other entry's file" check. | Covered by construction: the native folder's parent holds no other entry, so any such read fails the native run (T006); note it in native-run evidence. |
| F3 | Coverage | LOW | spec SC-006, tasks T010 | The cost evidence is a driver run, not a CTest. | Accepted (AC05 asks for samples); the map table says so. |
| F4 | Underspecification | LOW | tasks T002 | The generator reads the build-tree extraction; its bytes must be the archive's. | T006 compares every written file with the tracked manifest sha256, which binds the data to the archive. |
| F5 | Constitution | LOW | plan Complexity Tracking | Source form larger than the archive. | Disclosed (Principle VI); no change. |

## Coverage

| Requirement | Tasks | Notes |
|-------------|-------|-------|
| FR-001, FR-002 | T004, T005 | history chain, four failure words, skip |
| FR-003, FR-004 | T002, T003, T006, T007 | byte-identical writer, unchanged E07 program |
| FR-005 | T003, T006, T007 | mutant `lost-note` |
| FR-006 | T003, T009 | faults and missing file |
| FR-007 | T008 | mutation groups |
| FR-008 | T010 | cost samples |
| FR-009, FR-010 | T001, T011, T013 | no-change proof, mapping, open list |
| FR-011 | T005, T007, T008, T009 | exit-code checks; no folder walk added (git and tar listings only) |

Unmapped tasks: none (T012 is the targeted test run).

Metrics: 11 FRs, 7 SCs, 13 tasks, coverage 100%, ambiguity 0, duplication 0, critical 0.

Next actions: no CRITICAL or HIGH findings; proceed to implement, handling F1 if the honesty check flags the skip.
