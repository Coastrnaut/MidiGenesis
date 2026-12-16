# Specification Analysis Report: MG-2890

| ID | Category | Severity | Location | Summary | Resolution |
|----|----------|----------|----------|---------|------------|
| - | - | - | - | No finding | - |

| Requirement | Tasks |
|-------------|-------|
| FR-001 to FR-004, SC-001, SC-002 | T001, T002 |
| FR-005 | T004 |

Constitution issues: none. Unmapped tasks: none. Requirements 5, success criteria 2, tasks 4, coverage 100%, critical 0.

## Second analysis 2026-12-13

The first analysis was made before the code and in one go with other steps, so it was made again, with the code at hand.

| Id | Severity | Finding | Result |
|----|----------|---------|--------|
| I1 | Medium | Scenario 2 and the clarification differ about an item that comes back. | Amendment 001. |
| E1 | Medium | FR-002 names the track, but T002 and the test compare pitch, position and length only. | New task. |

5 of 5 requirements have a task. No conflict with the constitution.

## Coverage of every MUST, 2026-12-13

All in `backlog.mg_2890.ac01_stale_item_after_zoom` (slot staleItemNeverNamesAnotherNote). Written and compiled, not run.

| MUST, each half | Where in the test |
|-----------------|-------------------|
| FR-001 remembers identity and name of each item | `remember`, five notes on three tracks |
| FR-001 zoom / time scroll / pitch scroll, each looked up again | the three named changes, plus "no note in view" |
| FR-002 nothing or the same note: pitch, position, length / track | `wrong`: "answers as" / the track in `isNote` |
| FR-002 nothing only for a note out of view | `wrong`: "lost its item" |
| FR-003 goes back / every item names its own note | "back" after each change |
| FR-004 the note with the cursor | the last part, cursor on C4 |
| FR-005 the program does not change | no program file in the code commits of MG-2890 |

Converge with this rule: nothing missing.
