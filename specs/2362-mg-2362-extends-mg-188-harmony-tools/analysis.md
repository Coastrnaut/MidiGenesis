# Analysis: MG-2362 (speckit-analyze, 2026-12-22)

| ID | Category | Severity | Location | Summary | Fix |
|----|----------|----------|----------|---------|-----|
| A1 | Inconsistency | HIGH | spec US1 test, tasks T004 | The planted parts "hold the dominant into the last bar": the MG-1985 reading gives reason no_change (final equals penultimate), not HC, so the test could never see HC. | Fixed: the parts play IV then V over the last two beats (a change into V = HC). |
| U1 | Underspecification | MEDIUM | tasks T008 | "the last goal of the harmony" chosen in a task with no spec rule. | Fixed: edge case added to spec; T007 tests two goals. |
| I1 | Inconsistency | LOW | contract | `candidate_id` and `revision` leave the output schema's required list. | Kept: non-preview results still carry both (T009 descriptions say "present unless preview"); stored candidates unaffected. |

Coverage: FR-001 T004-T006, FR-002 T007-T008, FR-003 T007/T009, FR-004 T007/T009/T011, FR-005 T006 note/T011, FR-006
all tests planted, SC-001 T004/T007, SC-002 T011. 8/8 covered. Constitution: no conflict (MCP stays propose-only, preview
writes nothing, Qt-free helper, offline). Metrics: 6 FR + 2 SC, 11 tasks, coverage 100%, critical 0, high 1 (fixed).
