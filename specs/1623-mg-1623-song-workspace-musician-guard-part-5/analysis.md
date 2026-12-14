# Specification Analysis Report: MG-1623

| ID | Category | Severity | Location | Summary | Resolution |
|----|----------|----------|----------|---------|------------|
| U1 | Underspecification | LOW | spec Edge Cases | The read-only case needs no own task | The refusal path is the existing one; no code touches it |
| I1 | Inconsistency | LOW | plan, MG-1238 | The key rule of MG-1238 also names bars before the part | Research R3 and the clarification limit the bars to the part |

| Requirement | Tasks |
|-------------|-------|
| FR-001, FR-002, FR-006, SC-002, SC-003 | T002, T003 |
| FR-003, FR-004, SC-001 | T002, T004, T005 |
| FR-005, SC-004 | T004, T006, T007, T008 |
| FR-007 | T004, T006, T007 (existing status labels) |

Constitution issues: none. Unmapped tasks: none. Requirements 7, success criteria 4, tasks 10, coverage 100%, critical 0,
open findings 0.

Converge, 2026-12-13: read again against stale_edit, the four windows that refuse an out-of-date part and their tests; 7 requirements, 4 success criteria, 8 scenarios and 5 edge cases are in the code. No gap; only the test run (T010) is open.

## Coverage of every MUST, 2026-12-13

H = `backlog.cap_0225.ac05_stale_harmony_warning` (tests/workspace/stale_edit/stale_harmony_check.cpp); D = `staleHarmonyNamed` in
tests/gui/test_develop_idea_task_path.cpp; S = `staleHarmonyNamed` in tests/gui/test_session_workspace.cpp; R = `staleHarmonyIsNamed` in
tests/gui/test_register_planner_dialog.cpp; A = tests/core_standalone/approval_inbox_check.cpp. Written and compiled, not run.

| MUST, each half | Where in the test |
|---|---|
| FR-001 chords compared / key compared / in the bars of the part only | H `warnings`: chord in bar 5 / key from bar 5 / bars 1 and 8 changed and not named |
| FR-002 says what changed / every changed bar, from 1 | H: "chords" and "key" / bars 3 and 5, 5-6, 3-6 |
| FR-003 no difference: the refusal as before | D outside, R title edit, A bar 5 not yet changed: the old text and no word of harmony |
| FR-004 stores nothing / code stays / still refused | H `refusalStoresNothing`, D: same number of versions, same token / `ws.service.stale` in H, S, A / D state `out_of_date` |
| FR-005 five ways | Develop idea D; running and restored session S; register layout R; Approvals tab A, item and refusal |
| FR-006 the rules of the existing check | by construction: `harmonyFindings` calls `contextFindings`; H checks its kinds |
| FR-007 part of the status text | D `statusLabel()`, S `statusText()`, R `summaryText()`, A `text()` |

Converge with this rule: nothing missing.
