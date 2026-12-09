old: tests/r6/e46/test_e46.py assertions: 25 new: tests/r6/e46/test_e46.cpp
guard: old=if(Python3_EXECUTABLE) new=if(TARGET mg_evidence); dry run if(TARGET midigenesis_ws)

Subject: `mg_evidence entry describe|analyze --entry E46` (subprocess), fed planted run folders written by the test
(RunFolder: steps.json and real-shaped recorded replies with the old simulation's planted values). Counting rule
(FR-003): every `c.expect(` and `assert` site of the old file: 32; this map covers all 32. New sources:
tests/r6/e46/test_e46.cpp (fixture-fed, ids E46-*) and tests/r6/e46/test_e46_dry_run.cpp (T015/T038: the bounded dry
run of the real entry through the repository's runner with `--dev-bin`, research.r6_e46_dry_run under
`if(TARGET midigenesis_ws)`, ids E46D-*; lint with NEW_SOURCE naming both files). The old source edits of the planted
analysis copy (BOUNDS, old 84-93: GRID, ITERATIONS, BARS, TRACKS) are the planted test overrides
scripts/experiments/e46/test-overrides.json of the planted root (all four declared overridable), read back by
`entry describe`. The old file stays on disk as the old side until the gate-round proof (T032).
T039: LOAD, STAGES and NOT_MEASURABLE are `entry describe` reads (the report builder takes the stages from describe
STAGES), as the old test read the module; E46-22 compares them with hand-written expected literals.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 71 | "midigenesis_ws (new: simulated studio assert; the planted run records only release midigenesis_ws calls)" | analysis | E46-03 | equivalent |
| 75 | "--params (new: simulated bench assert on --params; describe holds the grid)" | analysis | E46-01 | equivalent |
| 77 | "iterations (new: simulated bench assert on iterations; describe holds 30 iterations and 2 warm-ups)" | analysis | E46-01 | equivalent |
| 91 | "bounded dry run: the planted analysis has the line to bound" (new: the four bounds from the planted test overrides, read back by describe; the planted root is frozen) | dry-run | E46D-01 | equivalent |
| 96 | "bounded dry run: support on the smoke grid" | dry-run | E46D-02 | exact |
| 100 | "bounded dry run: 4 cells, a pipeline slope" (a float: a JSON number with a fraction or exponent) | dry-run | E46D-03 | exact |
| 103 | "bounded dry run: labelled without load control with the logical processor count" | dry-run | E46D-04 | exact |
| 106 | "bounded dry run: {name} written" (cells.tsv, bench-census-1.json, bench-census-2.json; one loop site, one check) | dry-run | E46D-05 | exact |
| 108 | "bounded dry run: deviations.md lists the bench mismatch" | dry-run | E46D-06 | exact |
| 110 | "never of record: mode" | dry-run | E46D-07 | exact |
| 117 | "E46 grid 7 x 5, 30 iterations, 2 warm-ups, two censuses (new: describe)" | analysis | E46-01 | equivalent |
| 130 | "US1-1 support, pipeline slope 0.95 with its range over both censuses" | analysis | E46-03 | exact |
| 134 | "US1-1 every stage has its slope" | analysis | E46-04 | exact |
| 135 | "cells.tsv (labelled, 420 rows) and both raw reports written" | analysis | E46-05 | exact |
| 139 | "US1-4 labels: no load control, host, build" (lab["load"] == mod.LOAD; new: == describe LOAD, T039) | analysis | E46-06 | exact |
| 141 | "no p, no interval" | analysis | E46-07 | exact |
| 143 | "US2-1 shares of the five component stages sum to 1 per census" | analysis | E46-08 | exact |
| 146 | "US2-1 repeat ratio census 2 / census 1 per stage" (for s in mod.STAGES; new: describe STAGES, T039) | analysis | E46-09 | exact |
| 148 | "no stage above slope 1" | analysis | E46-10 | exact |
| 149 | "US2-3 unmeasurable secondaries not_estimable with reasons" (for k in mod.NOT_MEASURABLE; new: describe NOT_MEASURABLE keys, T039) | analysis | E46-11 | exact |
| 151 | "peak working set per invocation" | analysis | E46-12 | exact |
| 154 | "US2-2 superlinear stage listed, outcome stays support" | analysis | E46-13 | exact |
| 158 | "a slope above 1 in one census only is not listed" | analysis | E46-14 | exact |
| 161 | "a zero median left out of the fit and listed" | analysis | E46-15 | exact |
| 165 | "US1-2 missing stage -> void, named" | analysis | E46-16 | exact |
| 168 | "failed stage -> void" | analysis | E46-17 | exact |
| 170 | "bench stage_failed -> void" | analysis | E46-18 | exact |
| 172 | "absent cell -> void" | analysis | E46-19 | exact |
| 174 | "US1-3 no bench run -> not_estimable with coverage" | analysis | E46-20 | exact |
| 177 | "timeout excluded, listed, void" | analysis | E46-21 | exact |
| 183 | "no network or process module imported (new: the step list's import lines as text)" | analysis | E46-OFFLINE | equivalent |
| 185 | "DEVIATIONS lists the bench mismatch (new: describe)" | analysis | E46-02 | equivalent |

New checks beyond the old file: E46-22 (T039: describe STAGES, LOAD and NOT_MEASURABLE keys equal the hand-written
registered values), the condition-10 missing-key cases (T037, evidence/contract-check.md E46 keys) E46-C10-1 (a catalog
command without its `id`: exit 5 entry.validation.missing_key naming `id` and recorded/call-0001.json) and E46-C10-2 (the
census 1 report's cells without `notes`, read after the void checks: exit 5 naming `notes` and recorded/call-0002.json;
a dropped `cells` key, the case conversions.md names, is a void not_estimable in tools/evidence/entries/e46.cpp
voidReasons, every cell absent, and is not a missing-key exit), the O10 block (E46-O10-*), the C5 raise (E46-C5), the
freeze check (E46-FRZ), E46D-EXC and E46-EXC.

Mutation cases (T036): every planted case of the old test is wired in evidence/test_e46.mutations.txt: the group hooks
e46_primary-inv-1 and e46_offline-inv-1, and the nine planted cases old 153, 157, 159, 164, 167, 169, 171, 173 and 176
with `--mutate E46-13` .. `E46-21` (per-check inversion, tests/harness/entry_run.h). The dry-run rows have no old-side
mutation case: the old side of the mutation run has no studio binaries, so its bounded dry run skips.

## Residual sites (docs/lab/round7/residual-python-baseline.md, e46)

The baseline has no e46 site (row `| e46 | 0 | none | - |`), so governance.r7_residual_python needs no site row and
no tests/r6/e46/residual_e46.py (T026/T027 decision: unneeded). The R-describe reads (old 117, 139, 146, 149, 185) are
`entry describe` reads in test_e46.cpp (E46-01, E46-06, E46-09, E46-11, E46-02, E46-22), the R-source import check
(old 180-183) is the C++ text check E46-OFFLINE, and the U-override planted-copy edits (old 84-93) are the dry run's
planted test overrides (E46D-01).
