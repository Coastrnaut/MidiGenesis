# Specification Analysis Report: MG-2936

| ID | Category | Severity | Location | Summary | Resolution |
|----|----------|----------|----------|---------|------------|
| T1 | Terminology | LOW | spec Input, panel | The record says Apply, the button says Commit | Stated in the Input line and in Clarifications |

| Requirement | Tasks |
|-------------|-------|
| FR-001, FR-002, SC-001 | T001, T002 |
| FR-003, FR-004, SC-002, SC-003 | T001, T003 |
| FR-005 | T004, T006 |

Constitution issues: none. Unmapped tasks: none. Requirements 5, success criteria 3, tasks 6, coverage 100%, critical 0,
open findings 0.

## Second analysis 2026-12-13

The first analysis was made before the code and in one go with other steps, so it was made again, with the code at hand. No new finding. 5 of 5
requirements have a task; the checks at 150 and 200 percent come from the existing runs test_responsive_layout_150 and _200 of the whole program.

Converge, 2026-12-13: FR-001 to FR-005 and SC-001 to SC-003 read against the two slots and the panel: no gap, only the test run (T006) is open.

## Coverage of every MUST, 2026-12-13

Test A is `backlog.mg_2936.ac01_duplicate_with_locked_drums`, test B is `backlog.mg_2936.ac01_section_panel_at_1280x720`. Written and compiled, not run.

| MUST, each half | Where |
|-----------------|-------|
| FR-001 refusal / the drum track named, the other one not / Commit not available | A, first part: no preview, 'Kit' and not 'lead', button off and commit() refused |
| FR-001 song unchanged / number of history steps unchanged | A: same song / exactly one step after the later commit |
| FR-002 notes stay in place: allowed / no note changes | A, second part |
| FR-002 without the lock: preview changes nothing / Commit adds one step | A, last part |
| FR-003 1280x720 / both buttons in full / folded / both again | B: window size three times, `reachable` four times, folded |
| FR-004 preview survives folding / nothing changed before Commit / Commit applies it | B: same text and valid / same revision / song equals the planned result |
| FR-005 the program does not change | only the remark in src/gui/section_edit_panel.h |

Converge with this rule: nothing missing.
