old: tests/r6/e43/test_e43.py assertions: 28 new: tests/r6/e43/test_e43.cpp
guard: old=if(Python3_EXECUTABLE) new=if(TARGET mg_evidence); dry run if(TARGET midigenesis_ws)

Subject: `mg_evidence entry describe|analyze --entry E43` (subprocess), fed planted run folders written by the test
(RunFolder: steps.json strata, recorded `validity levels` replies, a planted MG-717 level-set root); never the real holdout.
Counting rule (FR-003): every `c.expect(` and `assert` site of the old file: 28; this map covers all 28. New sources:
tests/r6/e43/test_e43.cpp (fixture-fed, ids E43-*) and tests/r6/e43/test_e43_dry_run.cpp (the bounded dry run on a
synthetic stand-in holdout, ids E43D-*; lint with NEW_SOURCE naming both files). Line 163 (US1-4 void): the old test
patched the module's control_value; the analysis now computes the control values itself (src/analysis/level_summary.cpp
controlValue: a constant and a PyRandom draw on song, construct, seed and level, equal to Python
`random.Random("E43-control-<song>-<construct>-<seed>-<level>")`), so the new case plants twelve songs whose
loop_form/control.random draws meet the monotonicity rule (median signed rho >= 0.8 with bootstrap lower bound > 0) and
reads the void outcome. The names were found by evaluating that draw, not by running the new side.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 89 | Sim studio stub: release `midigenesis_ws validity levels` only (new: the planted run records only those calls, read by the primary case) | calls | E43-02 | equivalent |
| 116 | "US1-1 song values 0.2, exact p 1/4096, shift 0.2" | primary | E43-02 | exact |
| 120 | "one levels call per (song, seed)" (new: the call plan is the step list's; 36 songs x 3 seeds planted and read, n_units 12) | primary | E43-02 | equivalent |
| 121 | "evidence files: levels-manifest-h.json, metrics.json, songs.json" | primary | E43-04 | exact |
| 123 | "US2-1 M level set equals the planted frozen manifest" | levels | E43-05 | exact |
| 127 | "US2-1 every declared metric holds in both strata with AUC 1, no isotonic violation and a BH p" | levels | E43-06 | exact |
| 132 | "controls fail in both strata" | levels | E43-07 | exact |
| 133 | "US2-3 agreement" | levels | E43-08 | exact |
| 134 | "RT-C15-2 and RT-C16-1 not estimable" | levels | E43-09 | exact |
| 136 | "H level-set manifest written and hashed" | levels | E43-10 | exact |
| 139 | "US1-2 contrary" | outcomes | E43-11 | exact |
| 143 | "US1-2 mixed songs -> null" | outcomes | E43-12 | exact |
| 147 | "US1-3 no verified holdout -> not_estimable, no studio call" | holdout | E43-13 | exact |
| 154 | "US1-3 sealed holdout -> not_estimable naming the state" | holdout | E43-14 | exact |
| 163 | "US1-4 void" (new: twelve planted song names whose control.random draws respond, instead of a patched control_value) | void | E43-VOID | equivalent |
| 167 | "US2-2 a differing level-set entry refuses M, the primary unchanged" | levels | E43-15 | exact |
| 172 | "a crashed song is excluded and listed (n 11)" | outcomes | E43-16 | exact |
| 178 | "chore C20: dry mode writes no raw.json and no raw_tables" | raw | E43-17 | exact |
| 192 | "fallback: exact sign test" | outcomes | E43-19 | exact |
| 198 | "no network or process module imported" (new: the step list's import lines as text) | source | E43-OFFLINE | equivalent |
| 208 | "bounded dry run: the planted analysis has the line" (new: the four bounds from the planted test overrides, read back by describe) | dry-run | E43D-01 | equivalent |
| 226 | "bounded dry run: an outcome on the stand-in holdout" | dry-run | E43D-02 | exact |
| 231 | "bounded dry run: two holdout songs; one seed cannot reproduce the 3-seed frozen M set" | dry-run | E43D-03 | exact |
| 234 | "bounded dry run: per-metric rows from the real command" | dry-run | E43D-04 | exact |
| 237 | "FR-009 no holdout content and no absolute path in the evidence" | dry-run | E43D-05 | exact |
| 239 | "never of record: mode" | dry-run | E43D-06 | exact |
| 240 | "chore C20: the dry run writes no raw.json and lists no raw_tables" | dry-run | E43D-07 | exact |
| 248 | "E43 sizes: seeds 20261203..05, levels 0..5, threshold 0.8, 9 constructs with 2-4 declared metrics" (describe) | sizes | E43-01 | equivalent |

New checks beyond the old file: E43-18 (C13 raw.json of a run of record), E43-C10 (missing `song` key, exit 5), the O10
block (E43-O10-*), the C5 raise (E43-C5), the freeze check (E43-FRZ).

## Residual sites (docs/lab/round7/residual-python-baseline.md, e43)

Each baseline site of the old test and why it needs no residual Python (governance.r7_residual_python):

site 33: RESAMPLES unneeded: the RESAMPLES test override (200, kOverrides) is passed to `entry analyze`
site 156: control_value unneeded: the control values come from the `validity levels` replies of the run folders the test builds in the step list's call order; E43-07 checks the controls from the result
site 160: control_value unneeded: restores site 156; nothing to restore
