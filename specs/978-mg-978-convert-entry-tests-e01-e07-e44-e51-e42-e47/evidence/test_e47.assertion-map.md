old: tests/r6/e47/test_e47.py assertions: 25 new: tests/r6/e47/test_e47.cpp
guard: old=if(Python3_EXECUTABLE) new=if(TARGET mg_evidence) (dry run: if(TARGET midigenesis_ws))

Subject: `mg_evidence entry describe|step|analyze --entry E47` (subprocess), fed the recorded run folders of
tests/r6/e47/recorded/ (the step list's recording of the old simulated studio through the M6 harness), and the bounded
real dry run in tests/r6/e47/test_e47_dry_run.cpp. New source for map-lint:
`tests/r6/e47/test_e47.cpp;tests/r6/e47/test_e47_dry_run.cpp`. Counting rule (FR-003): every `c.expect(` and `assert` site.
Retired id (kRetired in test_e47.cpp): E47-050, the simulated studio's own program/config assert (fake studio removed).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 51 | "release (new: retired: simulated studio assert, fake studio removed)" | analysis | E47-050 | equivalent |
| 56 | "--seed (new: simulated studio assert on --seed; one counterfactual call per song at the first manifest seed)" | analysis | E47-075 | equivalent |
| 80 | "E47 frozen settings: 24 songs x 6 classes x 2 sizes, primary at 0.15, 10,000 resamples, seed 2026120 (new: describe)" | analysis | E47-001 | equivalent |
| 83 | "the exact-baseline deviation is declared (new: describe)" | analysis | E47-002 | equivalent |
| 93 | "US1-1 perfect critic: 24 differences of 0.75, support:  p" | analysis | E47-070 | exact |
| 96 | "US1-1 exact Wilcoxon raw p and positive shift" | analysis | E47-073 | exact |
| 98 | "one counterfactual call per song at the first manifest seed" | analysis | E47-075 | exact |
| 100 | "mapping pin recorded, 0 USD" | analysis | E47-076 | exact |
| 105 | "US1-2 chance-level critic: null naming the margin" | analysis | E47-080 | exact |
| 110 | "MDE at the achieved n stated" | analysis | E47-084 | exact |
| 114 | "US1-3 blind critic: contrary with the interval below 0" | analysis | E47-088 | exact |
| 118 | "the pre-named fallback (sign test) when the runner refuses the Wilcoxon test" | analysis | E47-091 | exact |
| 141 | "missing counterfactual command -> not_estimable" | analysis | E47-110 | exact |
| 143 | "a changed mapping -> not_estimable" | analysis | E47-113 | exact |
| 150 | "US2-1 a class never found: recall 0 with its Wilson interval, the others unaffected" | analysis | E47-120 | exact |
| 154 | "per-class raw binomial p against the baseline under E47.secondary.* ids (BH runs in R6-090)" | analysis | E47-125 | exact |
| 164 | "the result passes the runner's p-value rules (MG-709)" | analysis | E47-131 | exact |
| 165 | "US2-2 RT-C05-1 upheld when the diagnosis tool points away on more than a quarter of the pairs" | analysis | E47-133 | exact |
| 168 | "mock carry-through counts the dropped class" | analysis | E47-135 | exact |
| 169 | "guard arm over its applicable classes; the mock arm labelled mock" | analysis | E47-137 | exact |
| 175 | "no network or process module imported (new: the step list's import lines as text)" | analysis | E47-180 | equivalent |
| 186 | "bounded dry run: the planted analysis has the line to bound (new: SONGS and RESAMPLES test overrides in place of the source edit)" | analysis | E47-190 | equivalent |
| 199 | "bounded dry run: a valid result" | analysis | E47-196 | exact |
| 204 | "bounded dry run: two songs" | analysis | E47-200 | exact |
| 205 | "the product's mapping equals the pin" | analysis | E47-202 | exact |

## Residual sites (docs/lab/round7/residual-python-baseline.md, e47)

Each baseline site of the old test and why it needs no residual Python (governance.r7_residual_python):

site 82: RESAMPLES unneeded: the RESAMPLES test override (400) is passed to `entry analyze` (E47-R02 shows it refused in registered mode)
