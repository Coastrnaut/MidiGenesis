old: tests/r6/e58/test_e58.py assertions: 25 new: tests/r6/e58/test_e58.cpp
guard: old=if(Python3_EXECUTABLE) new=if(TARGET mg_evidence) (dry run: if(TARGET midigenesis_ws))

Subject: `mg_evidence entry describe|analyze --entry E58` (subprocess), fed the recorded run folders of
tests/r6/e58/recorded/ (the step list's recording of the old simulated studio through the M6 harness), and the bounded
real dry run in tests/r6/e58/test_e58_dry_run.cpp. New source for map-lint:
`tests/r6/e58/test_e58.cpp;tests/r6/e58/test_e58_dry_run.cpp`. New ids carry the old line number. Counting rule (FR-003):
every `c.expect(` and `assert` site. Retired ids (kRetired in test_e58.cpp): the simulated studio's stub and call-shape
asserts (fake studio removed; the recorded calls are the step list's plan).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 81 | `def check(self, *a)` stub of the simulated studio (now: no assertion, fake studio removed) | analysis | E58-081 | equivalent |
| 88 | "midigenesis_ws (new: retired: simulated studio assert, fake studio removed)" | analysis | E58-088 | equivalent |
| 111 | "bounded dry run: the planted analysis has the line to bound (new: N_SEEDS is fixed; the bound is the one-seed runner list)" | analysis | E58-111 | equivalent |
| 120 | "(multi-line condition)" | analysis | E58-120 | exact |
| 124 | "bounded dry run: one accepted plan, recorded hash planted different" | analysis | E58-124 | exact |
| 127 | "bounded dry run:  written" | analysis | E58-127 | exact |
| 129 | "bounded dry run: funnel from the cells" | analysis | E58-129 | exact |
| 132 | "never of record: mode" | analysis | E58-132 | exact |
| 139 | "E58 sizes: five engine seeds, causes a/b tested, c/d not testable (new: describe)" | analysis | E58-139 | equivalent |
| 150 | "(multi-line condition)" | analysis | E58-150 | exact |
| 153 | "evidence files written" | analysis | E58-153 | exact |
| 155 | "census: no p, no interval" | analysis | E58-155 | exact |
| 158 | "sha256-mismatched plan excluded and listed" | analysis | E58-158 | exact |
| 161 | "US2-2 funnel over every cell, failed counted" | analysis | E58-161 | exact |
| 166 | "US2-1 every grammar keyword counted per arm; unused listed" | analysis | E58-166 | exact |
| 172 | "US2-3 variance split per provider: prompt metric , seed metric" | analysis | E58-172 | exact |
| 175 | "US2-3 one local plan: not_estimable; adherence share scored; providers never pooled" | analysis | E58-175 | exact |
| 177 | "a metric null for every seed is left out" | analysis | E58-177 | exact |
| 179 | "a metric null for one seed leaves that plan out; shares sum to 1" | analysis | E58-179 | exact |
| 185 | "US1-2 CADENCE plan drift -> cause (a), support" | analysis | E58-185 | exact |
| 189 | "ENERGY drift -> cause (b)" | analysis | E58-189 | exact |
| 191 | "US1-3 unexplained drift -> contrary" | analysis | E58-191 | exact |
| 195 | "US1-4 recorded sources absent -> not_estimable with the sources, no studio call" | analysis | E58-195 | exact |
| 198 | "crash excluded, listed, incomplete census" | analysis | E58-198 | exact |
| 204 | "no network or process module imported (new: the step list's import lines as text)" | analysis | E58-204 | equivalent |

## Residual sites (docs/lab/round7/residual-python-baseline.md, e58)

Each baseline site of the old test and why it needs no residual Python (governance.r7_residual_python):

site 177: variance_split unneeded: the default run with a metric planted null reads variance.json (varianceBlock, E58-177, E58-179)

New checks without an old site: E58-FRZ (block 8: `mg_evidence freeze check` on the repository, the frozen.json pins, T029).
