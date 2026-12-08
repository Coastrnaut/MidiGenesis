old: tests/r6/e44/test_e44.py assertions: 45 new: tests/r6/e44/test_e44.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND AND TARGET mg_evidence) (dry run: AND TARGET midigenesis_ws AND TARGET midigenesis_studio_core)

Subject: `mg_evidence entry analyze --entry E44` on recorded runs (tests/r6/e44/recorded: the old simulated studio's
scenarios run through the repository's E44 step list, including its `entry step --step gate`, and recorded as the
runner records calls; the real-fixture scenario replays the four real C19 captures of tests/r6/e44/fixtures, read only,
for main-01 and a varied copy for main-02), constants through `entry describe`; the chore C29 cells without a required
key and the "kept declared" family are planted by the test on a copy of the built `planted` run. The dry run is
tests/r6/e44/test_e44_dry_run.cpp (map-lint NEW_SOURCE lists both files). Counting rule (MG-966): every line of the old
file with `expect(`, `assert ` or `check(` is one site, 45 on main 1b2de14e7 (spec.md says 42; the three simulated-studio
lines 122, 132 and 136 are counted here). Old line numbers are those of main. Expected values are hand-written constants.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 122 | `def check(self, *a)` of the simulated studio (now: no assertion, fake studio removed) | sim | E44-122 | equivalent |
| 132 | `assert` release config, midigenesis_ws, no request (now: no assertion, fake studio removed) | sim | E44-132 | equivalent |
| 136 | `assert` the call is `validity matrix --input <file>` (now: no assertion, the call options are the step list's) | sim | E44-136 | equivalent |
| 162 | fast ratio equals the toolkit on a planted table (ties, unknowns, a constant, incomplete copies, duplicated rows) (now: the analysis's fast_minus_toolkit within 1e-9 on the independent run; E44-B62 on the collapsed run with duplicated realisations, E44-351 on the planted table) | independent | E44-162 | equivalent |
| 178 | condition 9: each real validity matrix capture carries every key the census reads (now: the four fixture files read by the test, keys from `entry describe` FAMILY_COUNTS) | fixture | E44-178 | exact |
| 192 | chore C19 acceptance: 01_ignition contrast 5 of 33 fallback cells, refusing engines and diagnostics, declared own engine 33, nothing collapsed, 4 distinct (now: per_song main-01 of a two-song run, 8 distinct) | fixture | E44-192 | equivalent |
| 220 | chore C29: a planted cell without notes_sha256, own_engine or fallbacks is a runner failure (now: exit 5 naming the key, planted on main-03 seed 20261205 alternate) | strict | E44-220 | equivalent |
| 234 | chore C29: no own-engine pick without fallback rows -> 'kept declared (no own-engine pick)' | strict | E44-234 | exact |
| 244 | chore C29: fallback rows account for the picks -> 'collapsed to fallback' | collapse | E44-244 | exact |
| 254 | bounded dry run: the planted analysis has each line to bound (now: each bound is an overridable constant) | dry | E44-254 | equivalent |
| 264 | dry run: the real E44 entry completes with support | dry | E44-264 | exact |
| 269 | dry run: 3 songs x 2 seeds x 4 families, metrics kept and registry size | dry | E44-269 | exact |
| 276 | dry run (MG-897): four families, 6 distinct realisations each, declared untouched | dry | E44-276 | exact |
| 282 | dry run (chore C19): census on the real binary, 01_ignition contrast 10 fallback cells (5 per seed) | dry | E44-282 | exact |
| 287 | dry run: ratio in range, control holds, fast ratio equals the toolkit | dry | E44-287 | exact |
| 289 | dry run: recorded sources absent -> stratum not_estimable with the sources | dry | E44-289 | exact |
| 292 | dry run: realisations.json and matrix.json written (one site in a loop; now one check of both files) | dry | E44-292 | exact |
| 294 | only the release studio host is called | dry | E44-294 | exact |
| 296 | never of record: manifest mode dry | dry | E44-296 | exact |
| 305 | MG-897: the four engine families in contract order (now: from `entry describe`) | settings | E44-305 | exact |
| 307 | E44 settings: five seeds, 10,000 resamples at seed 20261203, 1,000 shuffles, not confirmatory (now: describe, and the entry's Index row weight `census`) | settings | E44-307 | exact |
| 310 | the 24 R6-004 songs (now: SONGS from `entry describe`, files counted under --src) | settings | E44-310 | exact |
| 322 | US1-1 five independent columns: ratio near 5 with an interval in [3, 5], 10,000 resamples, 480 rows, 24 songs, valid result (now: `entry check-result`) | independent | E44-322 | equivalent |
| 326 | one call per song, seed and family: 1 + 480 (now: the recorded listing) | independent | E44-326 | exact |
| 329 | MG-897: 480 rows in 24 clusters, distinct realisations and cell counts per family | independent | E44-329 | exact |
| 335 | MG-897: every song and seed realised once per family (now: the recorded listing's --engine-family values) | independent | E44-335 | exact |
| 341 | US1 planted table: 8 metrics kept of 10 columns, registry 124, valid result | planted | E44-341 | equivalent |
| 343 | US1-2 copies form one cluster, partners, ratio near 64/14 | planted | E44-343 | exact |
| 346 | US1-4 unknown and constant metrics excluded and listed | planted | E44-346 | exact |
| 348 | duplicated-metric control holds (copy.x, rho 1) | planted | E44-348 | exact |
| 351 | US2 eigenvalue profile, components at 80/90%, Kaiser, fast ratio equals the toolkit | planted | E44-351 | exact |
| 355 | US2 column-shuffle null above the planted structure (40 shuffles) | planted | E44-355 | exact |
| 358 | US2 per-seed stability with Rand index | planted | E44-358 | exact |
| 360 | realisations.json (480) and matrix.json (the eight kept metrics) written | planted | E44-360 | exact |
| 363 | US3 missing corpus source: stratum not_estimable with the source | planted | E44-363 | exact |
| 368 | US3 recorded plans: own block, 5 local plans, never pooled, 480 rows, valid result | recorded | E44-368 | equivalent |
| 373 | US3 each accepted plan realised once at seed 20261203 (now: the recorded listing) | recorded | E44-373 | exact |
| 377 | chore C19: no duplicates -> 480 distinct, nothing collapsed, dedup equals the primary | recorded | E44-377 | exact |
| 390 | chore C19: a planted collapsed family: duplicates, 'collapsed to fallback', 360 of 480 distinct, dedup sensitivity on 360 at 300 resamples | collapse | E44-390 | exact |
| 406 | US1-3 a broken control path (replaced control_column) -> void (now: the control's inputs asserted on the planted run, the first kept metric entered again, clustered, rho 1; the void branch of tools/evidence/entries/e44.cpp cannot be reached through recorded inputs) | planted | E44-406 | equivalent |
| 410 | excluded calls are counted and listed, never resent: 456 rows, 23 songs, 24 exclusions | exclusion | E44-410 | equivalent |
| 415 | every call excluded: not_estimable, 480 exclusions | exclusion | E44-415 | equivalent |
| 418 | missing command: not_estimable | exclusion | E44-418 | exact |
| 423 | no network or process module imported by the analysis (now: T1 allow-list, governance.r7_test_oracle_allowlist; the analysis is C++ in mg_evidence; the describe check of its methods stands in) | settings | E44-D01 | equivalent |
| 425 | DEVIATIONS lists the five method notes (the fast ratio of a two-row table is defined: internal to e44.cpp, residual site 265) | settings | E44-425 | equivalent |

New checks without an old site: E44-F (fixture manifest), E44-B00, E44-B62, E44-O10.* (five refusals, call log), E44-K01
(condition 10), E44-R01 (condition 5, __raise), E44-R02 (registered mode refuses test overrides).

Residual baseline (docs/lab/round7/residual-python-baseline.md, e44, lines at the baseline's revision). Lead decision
(reversible): no tests/r6/e44/residual_e44.py is needed; every site is unneeded (the old table_of and fast_ratio are now
the moved logic's own C++ code, which the analysis checks against the toolkit on every run as fast_minus_toolkit):
site 138: table_of unneeded: moved logic's own C++ code (tools/evidence/entries/e44.cpp), the fast ratio checked against the toolkit through the written fast_minus_toolkit (E44-162, E44-351, E44-B62)
site 140: fast_ratio unneeded: moved logic's own C++ code, as site 138
site 141: fast_ratio unneeded: moved logic's own C++ code, as site 138
site 204: NULL_SHUFFLES unneeded: override file (RESAMPLES and NULL_SHUFFLES in each recorded case's test overrides)
site 244: control_column unneeded: moved logic's own C++ code (the control is built inside e44.cpp; no planted input reaches the void branch, E44-406)
site 246: control_column unneeded: restore of the replaced function; no module state in the new test
site 265: fast_ratio unneeded: moved logic's own C++ code (the two-row case is internal to e44.cpp)
