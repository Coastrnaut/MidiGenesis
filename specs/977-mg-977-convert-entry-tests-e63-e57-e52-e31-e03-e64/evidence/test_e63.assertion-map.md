old: tests/r6/e63/test_e63.py assertions: 28 new: tests/r6/e63/test_e63.cpp
guard: old=if(Python3_EXECUTABLE) new=if(TARGET mg_evidence); dry run if(TARGET midigenesis_ws)

Subject: `mg_evidence entry describe|analyze --entry E63` (subprocess), fed planted run folders written by the test
(steps.json units of committed held-out prompts and 30 synthetic stand-in sealed briefs by id only, recorded `lab arm`
and `adherence` replies). Counting rule (FR-003): every `c.expect(` and `assert` site of the old file: 28; this map covers all 28. New sources:
tests/r6/e63/test_e63.cpp (fixture-fed, ids E63-*) and tests/r6/e63/test_e63_dry_run.cpp (the bounded dry run on a
synthetic stand-in holdout of briefs brief-01 and brief-02, ids E63D-*; lint with NEW_SOURCE naming both files). The
sealed stand-in units of test_e63.cpp carry the old marker text (`A stand-in brief text N: ...`) in their prompts, so
E63-FR008 reads the analysis' written files for it (old line 156).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 87 | "midigenesis_ws (new: Sim stub release midigenesis_ws; the planted run records only those calls)" | analysis | E63-02 | equivalent |
| 91 | "--genre-hint (new: Sim stub: P-text arm without hints; the scored rows are text-stated only)" | analysis | E63-04 | equivalent |
| 129 | "US1-1 support" | analysis | E63-02 | exact |
| 132 | "SC-001 hand-computed rates and difference" | analysis | E63-03 | exact |
| 136 | "one lab arm and one adherence call per prompt and seed (new: the call plan is the step list's; the analysis reads one lab arm and one adherence reply per prompt and seed)" | analysis | E63-02 | equivalent |
| 138 | "SC-003 hint-only tempo never scored (sealed hints and the P001..P040 tempo hints) (new: the planted hint-only rows)" | analysis | E63-04 | equivalent |
| 142 | "US2-2 miss classes and per-prompt coverage" | analysis | E63-05 | exact |
| 147 | "FR-006 derangement over the ordered held-out ids with no fixed point" | analysis | E63-06 | exact |
| 151 | "FR-006 Holm over three members, sources apart" | analysis | E63-07 | exact |
| 155 | "US2-3 no recorded E57 result" | analysis | E63-08 | exact |
| 156 | "FR-008 the analysis' files name sealed briefs by id only" (new: the analyze output, prompts.json and derangement.json) | analysis | E63-FR008 | equivalent |
| 158 | "the result passes the runner's validation (raw p only, registered keys) (new: the registered p rules through mg_evidence)" | analysis | E63-09 | equivalent |
| 163 | "US1-2 contrary:  ).get('interval')}" | analysis | E63-10 | exact |
| 165 | "US2-2 key miss classes" | analysis | E63-11 | exact |
| 172 | "US1-3 null" | analysis | E63-12 | exact |
| 176 | "US1-4 / SC-002 sealed:   calls" | analysis | E63-13 | exact |
| 181 | "US1-5 Round 1 grammar" | analysis | E63-14 | exact |
| 187 | "edge: a crash is excluded and listed, the prompt keeps its other seeds" | analysis | E63-15 | exact |
| 190 | "edge: a refusal scores 0 on every stated attribute" | analysis | E63-16 | exact |
| 198 | "US2-3 E57 seed-2026 check" | analysis | E63-17 | exact |
| 202 | "US2-3 a dry E57 result is never used" | analysis | E63-18 | exact |
| 207 | "FR-008 offline: no network or process module imported () (new: the step list's import lines as text)" | analysis | E63-OFFLINE | equivalent |
| 216 | "bounded dry run: the planted analysis has the line" (new: the four bounds from the planted test overrides, read back by describe) | dry-run | E63D-01 | equivalent |
| 234 | "bounded dry run: an outcome on the stand-in holdout" | dry-run | E63D-02 | exact |
| 239 | "bounded dry run: 2 committed + 2 stand-in briefs vs 2 tuning prompts, current grammar" | dry-run | E63D-03 | exact |
| 244 | "FR-008 briefs by id only in the analysis' files; no absolute path in the evidence" | dry-run | E63D-04 | exact |
| 247 | "never of record: mode" | dry-run | E63D-05 | exact |
| 254 | "E63 sizes: seeds 20261203..05, margin -0.15, bootstrap seed 20261203, E57 check at seed 2026 (new: describe)" | analysis | E63-01 | equivalent |

## Residual sites (docs/lab/round7/residual-python-baseline.md, e63)

Each baseline site of the old test and why it needs no residual Python (governance.r7_residual_python):

site 36: RESAMPLES unneeded: the RESAMPLES test override (400, kOverrides) is passed to `entry analyze`
