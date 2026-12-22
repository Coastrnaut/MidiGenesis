# Specification Analysis Report: MG-4067

Read-only pass over spec.md, plan.md, tasks.md, data-model.md and contracts/kept-reply.md (2026-12-22).

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| E1 | Coverage | LOW | spec.md Edge Cases (error result stays a failure); tasks.md | No test slot for a complete result that the stream marks as an error | Covered by the condition `stream.response.ok` in T003; the existing CLI tests (error fixtures) run in T012 |
| U1 | Underspecification | LOW | spec.md US2/2 | "Cancel before the result line" is shown with a stream cut off before its result (the stand-in writes its lines at once) | Keep; name it in T008 |
| I1 | Inconsistency | LOW | contracts row "cancelled + complete" | the stream file is also written there (the response is not ok) | Consistent with FR-004; keep |

**Coverage Summary Table**

| Requirement Key | Has Task? | Task IDs | Notes |
|---|---|---|---|
| FR-001 complete reply kept after the limit | yes | T003, T004, T005 | |
| FR-002 Cancel after the result: cancelled, saved unused | yes | T006, T007, T008 | |
| FR-003 no complete result: failure as today | yes | T003, T010 | |
| FR-004 raw stream saved for a send without a usable reply | yes | T009, T010 | |
| FR-005 nothing sent again (one start) | yes | T005, T008, T010 | each slot asserts 1 start |
| FR-006 route test with the stand-in, planted fault | yes | T005, T011 | |
| SC-001 | yes | T005 | |
| SC-002 | yes | T008 | |
| SC-003 | yes | T010 | |
| SC-004 | yes | T005, T008, T010 | |
| AC-1 (ledger) | yes | T003-T005, T011 | |
| AC-2 (ledger) | yes | T006-T008 | U1 |
| AC-3 (ledger) | yes | T009, T010 | |
| AC-4 (ledger) | yes | T005, T008, T010 | |

**Constitution Alignment Issues**: none (CLI exception conditions unchanged; nothing resent; records honest; core untouched).

**Unmapped Tasks**: none (T001, T002, T012 are setup and verification).

**Metrics**: requirements 10 (6 FR, 4 SC) plus 4 ledger ACs; tasks 12; coverage 100%; ambiguities 0; duplications 0;
critical 0.

## Next Actions

No critical or medium issue; proceed to implement. E1, U1 and I1 stay as noted.
