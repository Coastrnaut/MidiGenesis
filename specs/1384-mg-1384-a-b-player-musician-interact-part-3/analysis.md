# Analysis: spec, plan and tasks of MG-1384

| ID | Category | Severity | Location | Summary | Disposition |
| --- | --- | --- | --- | --- | --- |
| C1 | Coverage | LOW | acceptance test name | the name starts with `cli.` but no command is added | accepted; the check runs the same Qt-free function; a command is a separate request |
| U1 | Underspecification | LOW | research.md | a pair cut short by a stop of the program | accepted; a new pair is made, the old candidate stays |

Coverage: FR-001 T005; FR-002 T004; FR-003 T002, T003; FR-004 T004; FR-005 T002, T007; FR-006 T006, T007; FR-007 T004, T005;
FR-008 T004, T005. 8 of 8 requirements have a task. No conflict with the constitution. 0 critical, 0 high, 0 medium, 2 low.

## 2026-12-13

Checked again after the code was written.

Checklist: all ticks read against the spec and confirmed. Analysis: 8 of 8 requirements have a task; no contradiction.
Code: both sides come from one starting version with one seed, the claim is read back from the stored records, and
every refusal of the spec is found in `fair_ab.cpp` or the panel. No open gap was found on this first reading.

The lists of keys and controls have moved to `tools/repo_check/data/ux/`. T012 stays open: the tests were never run
and nobody has tried the window by hand.

Converge, run once more on its own: one gap that the first reading missed, and the notes of the first code never
showed it. The store keeps equal notes once. When the setting changed nothing, side B was therefore the same stored
candidate as side A, and the request ended with "both sides were made the same way" instead of the sentence that the
spec asks for. For the motif, a fair pair could be called unfair in the same way. Fixed as T018: all job records of a
candidate are read, and the panel says that the setting changed nothing. The check covers the records; the sentence in
the window has no test of its own. Not run.
