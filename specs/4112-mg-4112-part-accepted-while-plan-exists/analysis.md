# Specification Analysis Report: MG-4112

Artifacts: spec.md, plan.md, tasks.md (with research.md, data-model.md, contracts/plan-comparison.md, quickstart.md),
constitution 3.1.0. Read-only analysis, 2026-12-22, slot 7 at e566bca3b8.

## Findings

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| C1 | Coverage | MEDIUM | spec FR-006; tasks | Locks and a stale reviewed head have no task of their own. | In T004 add `studio proposals accept` with an older `--base`: exit 7, ws.service.stale, nothing written. Locks are guarded by the unchanged lock checks of step 5 (selective_merge.cpp:844-847) and their existing tests. |
| C2 | Coverage | LOW | spec Edge Cases ("plan removed") | No test makes an incoming side with no plan from a planned base; the product has no command that removes a plan. | Accept: the key "none" differs from any plan hash by construction; name it in converge. |
| C3 | Coverage | LOW | plan Summary ("Merge from branch") | The studio's Merge from branch dialog is not exercised; it stages through the same stageMerge. | Accept: T006 covers the studio's promotion path; the dialog shares the function. |
| U1 | Underspecification | LOW | tasks T003 | The stock song's track 4 (BASS) and bars 0-2 come from the reproduction (research R1); a change of the stock song could move them. | Pick the first track with notes in bars 0-2 from the snapshot instead of a fixed id. |

No duplication, no unresolved placeholder, no constitution conflict (the change is in the Qt-free workspace layer; plans
are still never merged; the conflict values and the question are unchanged).

## Coverage Summary

| Requirement Key | Has Task? | Task IDs | Notes |
|-----------------|-----------|----------|-------|
| FR-001 (plan compared by content) | Yes | T008, T004, T005, T006, T009 | |
| FR-002 (accepted on the command line and in the studio) | Yes | T004, T005, T006 | |
| FR-003 (plan shown detached) | Yes | T004, T005, T006, T009(d) | |
| FR-004 (real changes stay conflicts, one answer) | Yes | T009 | |
| FR-005 (listed as accepted) | Yes | T004, T011 | |
| FR-006 (locks, stale) | Partly | T004 (after C1) | see C1 |
| FR-007 (person's way, planted fault) | Yes | T002, T003-T006, T012 | |
| SC-001 (3 of 3 ways) | Yes | T004, T005, T006 | |
| SC-002 (detached, accepted) | Yes | T004, T006 | |
| SC-003 (2 of 2 real changes) | Yes | T009(b), T009(c) | |
| SC-004 (plant fails a test) | Yes | T012 | |
| US1/AC1 | Yes | T004 | |
| US1/AC2 | Yes | T006 | |
| US1/AC3 | Yes | T005 | |
| US2/AC1 | Yes | T009(b) | |
| US2/AC2 | Yes | T009(c) | |
| US3/AC1 | Yes | T004, T011 | |

Unmapped tasks: none (T001, T012, T013 are setup and verification).

## Metrics

- Requirements: 7 FR, 4 SC, 6 acceptance scenarios (17 keys)
- Tasks: 13
- Coverage: 17 of 17 keys have at least one task (FR-006 partly, closed by C1 in T004)
- Ambiguities: 0; duplications: 0; critical issues: 0

## Next Actions

No critical issue. Proceed to implement, applying C1 and U1 inside T004/T003, and name C2/C3 in converge.
