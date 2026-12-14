# Specification Analysis Report: MG-1614

| ID | Category | Severity | Location | Summary | Resolution |
|----|----------|----------|----------|---------|------------|
| I1 | Inconsistency | LOW | spec Assumptions, MG-1073 | A new one-variant job reads "distinct" although its notes may repeat another job's | Research R4: after a same result the earlier job is shown and the status says so; the mark's rule must not change (FR-008) |

| Requirement | Tasks |
|-------------|-------|
| FR-001 to FR-004, FR-008, FR-009, SC-001, SC-004 | T002, T003 |
| FR-005 to FR-007, SC-002, SC-003 | T004, T005 |

Constitution issues: none. Unmapped tasks: none. Requirements 9, success criteria 4, tasks 7, coverage 100%, critical 0,
open findings 0.

## Coverage of every MUST, 2026-12-13

T = the slot `tryAnotherSeed`, N = the slot that reads the names of all controls, both in tests/gui/test_variant_generation_panel.cpp. Written and
compiled, not run.

| MUST, each half | Where in the test |
|---|---|
| FR-001 offered for a duplicate / for nothing else | T: row 3 / nothing selected, row 2 |
| FR-002 unused seed / tracks of the job / engine and limits of the window | T: seeds 5, 6 to 8, 0, 102 / written (T009) / written (T009) |
| FR-003 requested, stored, counted like Generate | T: one job with one stored variant in the same list, made by the same generator |
| FR-004 different / the same, as which / not comparable | T "gave a different variant" / T "variant 1 of job 1" / written (T010) |
| FR-005 goes on / three at most / says so / not offered again | T: seeds 6, 7, 8 / the text / the button and the call |
| FR-006 one request with a provider | T: seeds {102} |
| FR-007 not when Generate is not / not while a job runs | T: consent denied, read-only / T: after the click |
| FR-008 nothing old changes | T: results of the first job compared |
| FR-009 keyboard / name and description | N |

Two tasks added (T009, T010).

Compiled on 2026-12-14 (build of cd4aae52f, exit 0): the tasks above are written and compiled, not run. Nothing missing.
