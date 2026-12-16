# Specification Analysis Report: MG-2495

| ID | Category | Severity | Location | Summary | Resolution |
|----|----------|----------|----------|---------|------------|
| I1 | Inconsistency | LOW | spec FR-005, existing edit code | The existing refusal for a too short note names the note by its number | The text is shared with drag and keyboard and stays; changing it is outside this feature |
| U1 | Underspecification | MEDIUM | spec US1 scenario 5 | A locked note cannot be selected by a click, so a click on a button never meets one selected that way | Found while implementing; scenario 5 reworded, scenario 6 added for a note locked after it was selected |

| Requirement | Tasks |
|-------------|-------|
| FR-001 to FR-003, FR-005, SC-001 to SC-003 | T001, T002, T003 |
| FR-004, FR-006, FR-008 | T002, T004, T005 |
| FR-007 | T005, T006 |
| SC-004 | T007 |

Constitution issues: none. Unmapped tasks: none (T008 documents the new names). Requirements 8, success criteria 4, tasks 10,
coverage 100%, critical 0, open findings 0.

## Coverage of every MUST, 2026-12-13

R = the slot `clickResizeMatchesSnappedDrag` (`backlog.r8_222.ac01`), C = `escapeAndFocusLossRestoreOriginal`, both in
tests/gui/test_layered_roll_move.cpp; P = the slot `resizeButtonsInTheEditPage`, B = `rollRefusalInTheStatusBar`, both in
tests/gui/test_studio_pages.cpp. Written and compiled, not run.

| MUST, each half | Where in the test |
|---|---|
| FR-001 four buttons / one grid step / one beat without snapping | P / R: the four cases / R: "Snapping off" (T011) |
| FR-002 the edit of the keyboard / its limits and locks | written (T012) (R compares with the drag) / R: the note locked afterwards, the shortest length |
| FR-003 one history step / the same note numbers | R: undo steps, one undo / R: the set of ids |
| FR-004 unavailable with nothing selected / hidden with the single-track roll | R, P / P: the second tab |
| FR-005 nothing changes / the reason is in the window | R: song and steps / R: the status text; B: the line in the window |
| FR-006 own name with edge and direction / Tab | P / P |
| FR-007 no more height / 1280x720 | P: above the roll, in the tab row / P |
| FR-008 no shortcut / no access key | written (T013) |
| SC-004 three ways to cancel | C: ids and undo steps |

Two tasks added (T012, T013).

Compiled on 2026-12-14 (build of cd4aae52f, exit 0): the tasks above are written and compiled, not run. Nothing missing.
