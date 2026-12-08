old: tests/r6/e65/test_e65.py assertions: 13 new: tests/r6/e65/test_e65.cpp
guard: old=if(Python3_EXECUTABLE) new=if(TARGET mg_evidence)

Subject: `mg_evidence entry describe|analyze --entry E65` (subprocess), fed planted run folders written by the test
(RunFolder: steps.json and real-shaped recorded replies with the old simulation's planted values). Counting rule
(FR-003): every `c.expect(` and `assert` site of the old file: 22. This map covers 13. Not converted on this branch (the
old file is kept on disk and registered):
- lines 93, 101, 107, 109, 112, 183 and 186: the bounded dry runs (research.r6_e65_dry_run under
  `if(TARGET midigenesis_ws)`, MG_R7_LEGACY_DRY_RUNS);
- lines 146 and 149: the step list's brief re-targeting (genre only) and its `song create` arguments (one seed of the
  20261203 family, realised to generate) are Python step-list code in scripts/experiments/e65/analysis.py that no new
  check reads; open gap, reported (T030 stays open).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 50 | "release (new: simulated studio assert; the planted run records only release midigenesis_ws calls)" | analysis | E65-02 | equivalent |
| 120 | "E65 sizes and seed (new: describe)" | analysis | E65-01 | equivalent |
| 132 | "US1-1 support, 0 silent, 2 x 2 cells" | analysis | E65-02 | exact |
| 134 | "per-preset.json: default first, then the non-default presets" | analysis | E65-03 | exact |
| 137 | "a preset count other than 23 is a deviation" | analysis | E65-04 | exact |
| 138 | "check: no interval, no p" | analysis | E65-05 | exact |
| 153 | "US1-2 silent fallback named" | analysis | E65-07 | exact |
| 157 | "US1-3 announced fallback counted, not silent" | analysis | E65-08 | exact |
| 160 | "a preset below the default's rate is named" | analysis | E65-09 | exact |
| 162 | "US1-4 no genre block -> not_estimable" | analysis | E65-10 | exact |
| 165 | "crash excluded and listed" | analysis | E65-11 | exact |
| 167 | "no song create -> not_estimable after the catalog" | analysis | E65-12 | exact |
| 172 | "no network or process module imported (new: the step list's import lines as text)" | analysis | E65-OFFLINE | equivalent |

## Residual sites (docs/lab/round7/residual-python-baseline.md, e65)

Each baseline site of the old test and why it needs no residual Python (governance.r7_residual_python):

site 119: BRIEFS unneeded: the BRIEFS test override (main-01, main-02, kOverrides) is passed to `entry analyze`
