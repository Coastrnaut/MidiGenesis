# Specification Analysis Report: MG-3076

| ID | Category | Severity | Location | Summary | Resolution |
|----|----------|----------|----------|---------|------------|
| I1 | Inconsistency | LOW | MG-217 spec, spec Assumptions | MG-217 accepts a distance of 0.1; the computed value for 9 of 10 is just below and refused | Pinned and reported, not changed |

| Requirement | Tasks |
|-------------|-------|
| FR-001, FR-002, FR-003, SC-001 | T001, T003 |
| FR-004, FR-005 | T001, T004 |
| FR-006 | T002 |
| SC-002 | T003, T004 |

Constitution issues: none. Unmapped tasks: T005, T006 (compile, run). Requirements 6, success criteria 2, tasks 6, coverage 100%,
critical 0, open findings 0.

## Second analysis 2026-12-13

The first analysis was made before the code and in one go with other steps, so it was made again, with the code and amendment 001 at hand. One low
finding: FR-007 of the amendment has no line in tasks.md; its code is commit ff0923906 and its test is the slot of T004. Nothing to change.
7 of 7 requirements have code and a written test, FR-004 at the level of the function only (amendment 001).

Converge, 2026-12-13: FR-001 to FR-007, SC-001 and SC-002 (as corrected) read against the role, its checks and the two slots: no gap, only the test run (T006) is open.

## Coverage of every MUST, 2026-12-13

Both tests are slots of tests/unit/test_orch_revision.cpp: A = `rejectsPlantedVariants` (`backlog.mg_3076.ac01_planted_rejections`), B =
`outsideAndDistance` (`backlog.mg_3076.ac01_outside_and_distance`). Written and compiled, not run.

| MUST, each half | Where in the test |
|---|---|
| FR-001 equal to the current bars: refused / its reason | A case 1: no candidate, 8 of 8 / the text |
| FR-002 equal to one already kept: refused / its reason | A case 2: one kept, 7 of 7 others / the text |
| FR-003 problem not reduced: refused / its reason | A case 3: 8 of 8 / the text with the metric |
| FR-004 each change outside refused | B: before the bars, after them, another track, articulation, a track less; a track more: written (T007) |
| FR-004 a change inside accepted | B: `inside` |
| FR-005 distance at the limit / around it | B: 1/10 / 1/9, 1/11, 1/20, also 0 and 1 and two empty windows |
| FR-006 results, reasons, seeds as before | the older slots of the file for the results, A for the reasons; seeds: written (T008) |
| FR-007 the limit itself is far enough | B: 1/10 accepted |
| FR-007 the same rule for the current and the kept notes | by reading: both call `tooClose`. A variant at exactly one tenth cannot be planted through the role: the engine writes the same notes on every attempt |

Two tasks added (T007, T008).

Compiled on 2026-12-14 (build of cd4aae52f, exit 0): the tasks above are written and compiled, not run. Nothing missing.
