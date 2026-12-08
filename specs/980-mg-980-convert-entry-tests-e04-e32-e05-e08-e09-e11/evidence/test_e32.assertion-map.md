old: tests/r6/e32/test_e32.py assertions: 43 new: tests/r6/e32/test_e32.cpp
guard: old=if(Python3_EXECUTABLE) new=if(TARGET mg_evidence)

Subject: `mg_evidence entry describe|analyze --entry E32` (subprocess, `--stage route` for the route refusals), fed the
recorded run folders of tests/r6/e32/recorded/ (the step list's recording of the old simulated studio through the M6
harness) on planted roots. Counting rule (FR-003): every `expect(` and `assert` site. Retired ids (kRetired in
test_e32.cpp): chore C35's stripped Python module (old line 342: no module left to strip), the simulated studio's
`check()` recorder (E32-sim-078) and the old file's own `expect()` helper definition (E32-sim-194), neither an assertion of
its own (MG-980 T037). The E32 folds equal the E04 folds (old line 216) is E32-003: the folds of the E32 result against
those of an E04 result of E04's recorded all-found case, both from `entry analyze` (MG-980 T038). Chore C35 (old lines
336-348, `old.RESAMPLES` set on the stripped copy; lead decision 2026-12-08, T039): covered by research.r7_equiv_e32,
which sets the oracle's RESAMPLES to 200 and passes RESAMPLES 200 to the new side as a test override and compares the
results byte for byte (minus `overrides`) on every planted case, support and not_estimable included, and whose describe
census checks RAW_TABLE_NOT_REPRESENTABLE equals the old constant; the live C++ check E32-C35 shows the declared reason
never enters result.json (the C++ constant is used only by the describe table, e32.cpp:35). The route
refusals are graded by stage (`--stage route`, E32-010-<n>, one check per dropped command or enum value).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 78 | `def check(self, *a)` of the simulated studio, which records the route check lines (now: no assertion of its own, fake studio removed; the lines are read from the route stage, E32-010-<n>) | analysis | E32-sim-078 | equivalent |
| 88 | "release (new: simulated studio assert; the recorded calls are release midigenesis_ws)" | analysis | E32-B00 | equivalent |
| 112 | "duplicates (new: simulated studio assert on album duplicates; the recorded calls)" | analysis | E32-B00 | equivalent |
| 210 | "E32 entry hash = Index = frozen (new: `freeze result-p` validates the result against the frozen entry and registry)" | analysis | E32-031 | equivalent |
| 212 | "registry: E32.primary, family C18-R4 (new: `freeze result-p` reads the registry keys of E32)" | analysis | E32-031 | equivalent |
| 194 | `def expect(cond, what)` the old file's own check helper (now: no assertion of its own; Report::check) | analysis | E32-sim-194 | equivalent |
| 216 | "E32 folds equal the E04 folds (new: the E32 result's folds A and B equal the calibration and test folds of an E04 result of E04's recorded all-found case, both from `entry analyze`)" | analysis | E32-003 | equivalent |
| 217 | "pinned types, seeds, mu and MDE (new: describe)" | analysis | E32-001 | equivalent |
| 230 | "refusal names (new: one check per dropped command or enum value at the route stage)" | analysis | E32-010- | equivalent |
| 232 | "no call after the catalog when  is missing (new: the route stage reads the catalog only)" | analysis | E32-010- | equivalent |
| 234 | "missing reuse fixture refuses" | analysis | E32-012 | exact |
| 246 | "support case" | analysis | E32-020 | exact |
| 247 | "k = 0.95 on both folds (5/100 reuse at >= 0.95)" | analysis | E32-021 | exact |
| 252 | "mean per-song recall 0.8875" | analysis | E32-022 | exact |
| 253 | "one-sided t p:  vs" | analysis | E32-023 | exact |
| 254 | "MDE = 0.52 x per-song SD" | analysis | E32-024 | exact |
| 256 | "t interval around the mean" | analysis | E32-025 | exact |
| 258 | "false flags 10/200, Wilson upper <= 0.1" | analysis | E32-026 | exact |
| 261 | "recall by type" | analysis | E32-027 | exact |
| 265 | "sign test reported" | analysis | E32-028 | exact |
| 267 | "reference flags the same copies (score >= 1.5)" | analysis | E32-029 | exact |
| 268 | "fingerprint absent -> not_estimable" | analysis | E32-030 | exact |
| 269 | "runner validation (new: `freeze result-p`)" | analysis | E32-031 | equivalent |
| 270 | "no temporary absolute path in the result (FR-013)" | analysis | E32-032 | exact |
| 271 | "related-by-construction pair never used (FR-009)" | analysis | E32-033 | exact |
| 273 | "RT-C18-1 AUC" | analysis | E32-034 | exact |
| 275 | "240 plants (24 x 5 x 2)" | analysis | E32-035 | exact |
| 280 | "k_A from fold A only; k_B = 0.475 (5/100 at >= 0.475)" | analysis | E32-040 | exact |
| 285 | "all recalls 0.8: null with limit p 1" | analysis | E32-042 | exact |
| 288 | "type missed -> contrary" | analysis | E32-044 | exact |
| 291 | "false-flag 25/200 -> contrary" | analysis | E32-046 | exact |
| 294 | "no reuse pairs in fold B -> not_estimable" | analysis | E32-048 | exact |
| 296 | "not_estimable passes validation" | analysis | E32-049 | exact |
| 304 | "a crashed plant is excluded as timeout and listed" | analysis | E32-050 | exact |
| 306 | "a song with every plant refused leaves the primary: n=" | analysis | E32-052 | exact |
| 308 | "an unmeasured pair is excluded, not scored" | analysis | E32-054 | exact |
| 322 | "4 paired briefs, 1 excluded run" | analysis | E32-060 | exact |
| 323 | "HL -2, Wilcoxon p" | analysis | E32-062 | exact |
| 325 | "24 album-loop runs (4 x 2 x 3), offline provider, guard named" | analysis | E32-064 | exact |
| 333 | "C35 reason declared (new: describe)" | analysis | E32-002 | equivalent |
| 342 | "C35 the stripped copy has no declaration (new: retired: no Python module left to strip)" | analysis | E32-c35-stripped-module | equivalent |
| 348 | "C35 result.json byte-identical (new: the declared reason never enters result.json (E32-C35); the old-vs-new byte comparison with RESAMPLES 200 on both sides is research.r7_equiv_e32's)" | analysis | E32-C35 | equivalent |
| 350 | "C35 manifest raw_tables carries the reason (new: the declared raw-table reason)" | analysis | E32-002 | equivalent |

## Residual sites (docs/lab/round7/residual-python-baseline.md, e32)

Each baseline site of the old test and why it needs no residual Python (governance.r7_residual_python):

site 168: folds unneeded: the folds are describe constants (E32-001 checks the E04 fold seed)
site 199: RESAMPLES unneeded: the RESAMPLES test override (200) is passed to `entry analyze` (E32-R02 shows it refused in registered mode)
site 213: folds unneeded: R-surface as a C++ check: E32-003 compares the folds of the E32 result with those of an E04 result (both `entry analyze`)
site 216: folds unneeded: as site 213 (E32-003)
