old: tests/r6/e11/test_e11.py assertions: 27 new: tests/r6/e11/test_e11.cpp
guard: old=if(Python3_EXECUTABLE) new=if(TARGET mg_evidence)

Subject: `mg_evidence entry describe|analyze --entry E11` (subprocess), fed the recorded run folders of
tests/r6/e11/recorded/ (11 cases recorded by the M6 harness tests/r6/r7/equiv_m6.py --entry E11 through the runner's own
Context: 10 on its planted studio over two development songs, 4 pools of 6, and real-dev on the slot's real adherence and
lab rank, 4 pools of 3), and the chore C21/C28 real lab rank captures (tests/r6/e11/fixtures/, byte-unchanged) planted as
the four rank replies of one pool. Counting rule (FR-003): every `c.expect(` call site. planted: 8 (plan_pass fail, hole,
missing, crash, rank=False, objectives drop, objectives [], FIGURES), kept as recorded cases or as plants on the census
case. No residual file. The old planted-root dry run (lines 235, 238) only ran on a build without `studio lab rank`; every
current build has it, so the old file printed a note and stopped there; the same records (not_estimable, every cell
no_rank_command, the catalog the only call) are checked on the recorded no-rank case. Retired ids (kRetired in
test_e11.cpp): the simulated studio's `check()` stub (E11-sim-039) and its call-shape assert (E11-sim-046), no assertion
of the test's own (MG-980 T037).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 39 | `def check(self, *a)` stub of the simulated studio (now: no assertion, fake studio removed) | fixtures | E11-sim-039 | equivalent |
| 46 | `assert program == "midigenesis_ws" and config == "release"` call shape of the simulated studio (now: no assertion, fake studio removed; the recorded calls are release midigenesis_ws) | fixtures | E11-sim-046 | equivalent |
| 89 | "condition 9: real lab rank (r) has ranking.order with id and values, objectives with metric, sense" | fixtures | E11-C21-keys | exact |
| 103 | "chore C21: the real r ranking is observed, not missing_output" (new: the captures planted as one pool's replies) | fixtures | E11-C21-observed | equivalent |
| 112 | "chore C21: non-dominated set from the printed values equals the product's first front" (new: the composite top 3 in the front and the front size through random_expected) | fixtures | E11-C21-front | equivalent |
| 127 | "chore C28 condition 9: real lab rank pool (r) keys present, 32 candidates" | fixtures | E11-C28-keys | exact |
| 140 | "chore C28: the real r pool ranking is observed" | fixtures | E11-C28-observed | equivalent |
| 158 | "FR-002 48 pools of 32" (new: describe SONGS x BLOCKS and POOL_SIZE) | pools | E11-002 | equivalent |
| 160 | "blocks a and b of one song use 64 distinct seeds" (new: `entry step --step pools` with the registered constants: 48 pools of 32, main-01's two pools 64 distinct seeds; E11-004 checks 12 distinct seeds on the planted pool.json files) | pools | E11-005 | equivalent |
| 161 | "Kendall tau-b of reversed and equal orders" (new: planted values on one composite reply) | tau | E11-046 | equivalent |
| 171 | "US1-1 complete census" (new: 4 pools, 16 cells) | census | E11-010 | equivalent |
| 173 | "plan-level pass: 0 discordant pools, every top pick passes" (new: the planted adherence passes main-01 and fails main-02) | census | E11-012 | equivalent |
| 175 | "census: no interval, no p" | census | E11-014 | exact |
| 177 | "opposed objectives flagged as conflict in every pool" | census | E11-016 | exact |
| 178 | "catalog + per pool 1 adherence + 4 rankings" (new: 21 recorded calls in RANKERS order) | calls | E11-020 | equivalent |
| 181 | "chore C21: the top pick's pass is the plan-level adherence value (a failing plan: rate 0)" (new: main-02's pools) | census | E11-012 | equivalent |
| 185 | "missingness = missing / (32 x 2)" (new: 1 of 6 x 3) | census | E11-018 | equivalent |
| 189 | "US1-2 missing ranking named" | coverage | E11-030 | exact |
| 193 | "crash excluded, counted and listed" | coverage | E11-032 | exact |
| 196 | "US1-3 no lab rank -> 192 rows" (new: 16 rows, one call) | coverage | E11-036 | equivalent |
| 201 | "chore C29: a lab rank output without objectives must raise" (new: exit 5 missing_key) | c29 | E11-040 | equivalent |
| 203 | "chore C29: the missing objectives key is named with its cell" (new: named with its file) | c29 | E11-040 | equivalent |
| 207 | "chore C29: an empty objectives list is reported as it is" | c29 | E11-044 | exact |
| 212 | "US1-4 paper figures that differ -> contrary" | paper | E11-038 | exact |
| 222 | "no network or process module imported" (new: the step list's import lines as text) | source | E11-180 | equivalent |
| 235 | "dry run without lab rank -> not_estimable, 192 cells" (unreachable on a build with lab rank; the recorded no-rank case) | coverage | E11-036 | equivalent |
| 238 | "the catalog is the only studio call" (as line 235) | coverage | E11-036 | equivalent |

New checks beyond the old file: E11-003 (rankers in order), E11-022 (prompt_attributes never named), E11-034 (crashed
adherence), E11-039 (paper figures that agree), E11-041/042 (missing_objectives, unknown sense), E11-050 (real-dev run),
E11-O10, E11-K01, E11-R01/R02, E11-F.

## Residual sites (docs/lab/round7/residual-python-baseline.md, e11)

Each baseline site of the old test and why it needs no residual Python (governance.r7_residual_python):

site 83: pools unneeded: the pool design is read from `entry describe` (E11-002, 48 pools of 32)
site 84: pools unneeded: U-step: `entry step --step pools` gives the registered design, 64 distinct seeds for main-01 (E11-005); the recorded pools/*/pool.json of the planted root (E11-004)
site 86: tau unneeded: the rank correlation is computed by `mg_evidence entry analyze --entry E11`, read through the result of the recorded cases
site 124: FIGURES unneeded: the figures are the analysis result read from the recorded cases (discordant_pools)
site 128: FIGURES unneeded: restores site 124; nothing to restore
