old: tests/r6/e50/test_e50.py assertions: 30 new: tests/r6/e50/test_e50.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND AND TARGET mg_evidence) (dry run: AND TARGET midigenesis_ws AND TARGET midigenesis_studio_core)

Subject: `mg_evidence entry analyze --entry E50` on recorded runs (tests/r6/e50/recorded/cases: the old simulated
studio's planted scenarios as the step list recorded them in research.r7_equiv_e50) inside a planted root
(recorded/roots/support.json: three development songs from tests/fixtures/mgl/genres as the SONGS folder, the taxonomy
and the repairer files, read in place), constants through `entry describe`; the dry run is
tests/r6/e50/test_e50_dry_run.cpp (map-lint NEW_SOURCE lists both files). Counting rule (MG-966): every line of the old
file with `expect(`, `assert ` or `check(` is one site, 30 on main 1b2de14e7. Old line numbers are those of main.
Expected values are hand-written constants for the three dev songs of the recording: items per code are the example and
three re-seeded songs (old: 24 R6-004 songs, 25 per code), so 30 x 4 items, 4 x 120 repairs, 120 discordant pairs, 29 x 4 -
1 items after the drop, 119 paired items after the crash and a new-error rate of 4/120 for arm A. The old run stopped
in the catalog and items stages for the missing-command and 24-code cases; those cases are analysed with `--stage
catalog` and `--stage items` on the recorded folder as the step list left it.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 52 | `def check(self, *a)` stub of the simulated studio (now: no assertion, fake studio removed) | sim | E50-052 | equivalent |
| 62 | `assert config == "release" and program == "midigenesis_ws"` call shape (now: no assertion, the recorded argv) | sim | E50-062 | equivalent |
| 79 | `assert text.endswith(...)` item file shape (now: no assertion, recorded item files) | sim | E50-079 | equivalent |
| 85 | `assert args[:2] == ["mgl", "repair"]` with the mock provider (now: E50-163 counts mock repairs in the listing) | sim | E50-085 | equivalent |
| 105 | bounded dry run: the planted analysis has the MAX_CODES line (now: MAX_CODES is an overridable constant) | dry | E50-105 | equivalent |
| 114 | the repository's frozen.json records E50 with its entry hash (now: the planted freeze keeps the repository's record) | dry | E50-114 | equivalent |
| 124 | bounded dry run: three codes -> not_estimable (fewer than 25) | dry | E50-124 | exact |
| 127 | bounded dry run: three reachable codes with the repairer pin | dry | E50-127 | exact |
| 130 | bounded dry run: registry and validate calls made | dry | E50-130 | exact |
| 132 | never of record: mode dry | dry | E50-132 | exact |
| 141 | E50 frozen settings: 25 codes, MDE 0.51, arms A..D = code, locator, hint, fix (now: from `entry describe`) | settings | E50-141 | exact |
| 151 | the registered interval uses 10,000 cluster bootstrap resamples (now: from `entry describe`) | settings | E50-151 | exact |
| 155 | US1-1 C always repairs, B never: support, estimate 1, interval [1, 1], raw p < 0.05, n 30, sign test | support | E50-155 | exact |
| 158 | result passes the runner's validation (now: `mg_evidence freeze result-p`, the result-time p checks) | support | E50-158 | equivalent |
| 159 | US3 items, reachable codes, not seedable, item-set sha, repairer pins (now: 30 x 4 items for three songs) | support | E50-159 | equivalent |
| 163 | one repair turn per item and arm, mock only (now: 4 x 120 recorded repair calls, each --provider mock) | support | E50-163 | equivalent |
| 164 | US2 success by arm and the collateral proxy | support | E50-164 | exact |
| 167 | US2 secondaries with ids and raw p, discordant_hi (now: 120) | support | E50-167 | equivalent |
| 170 | per-code.json written, 30 rows, first c_minus_b 1 | support | E50-170 | exact |
| 173 | varying code means: validated cluster_mean_t, support | planted | E50-173 | exact |
| 177 | US1-2 identical B and C: null, estimate 0, p 1 | planted | E50-177 | exact |
| 180 | US1-3 C below B: contrary, 30 negative codes named | planted | E50-180 | exact |
| 183 | US1-4 24 reachable codes -> not_estimable (now: the items stage's stop result) | planted | E50-183 | equivalent |
| 185 | missing command named (now: the catalog stage's stop result) | planted | E50-185 | equivalent |
| 189 | US3-1 drops counted, a code without its example unreachable (now: 29 x 4 - 1 items) | planted | E50-189 | equivalent |
| 192 | excluded attempt leaves the pairing; planted worse is a new error (now: 119 items, rate 4/120, the envelope's exclusions) | planted | E50-192 | equivalent |
| 206 | the runner's fallback switches the primary to the sign test | planted | E50-206 | exact |
| 209 | mined codes read from the taxonomy (now: the planted root's taxonomy lists codes) | settings | E50-209 | equivalent |
| 214 | no network or process module imported (now: a text scan of the step list; the analysis is C++ under the T1 allow-list) | settings | E50-214 | equivalent |
| 216 | DEVIATIONS lists the four method notes (now: `entry describe` deviations) | settings | E50-216 | exact |

New checks without an old site: E50-FRZ (block 8: `mg_evidence freeze check` on the repository, the frozen.json pins, T029), E50-F (fixture manifest), E50-D01 (TAXONOMY from `entry describe`), E50-F.root (root rows), E50-S01 (MAX_CODES and RESAMPLES
overridable), E50-B00, E50-RT1 (the C13 raw table of the raw-table case, old EP.raw_table_checks), E50-OV1 (test-mode
overrides recorded in result.json), E50-O10.* (five refusals, call log), E50-K00/K01 (condition 10: a repair reply
without errors_after), E50-R01 (condition 5 ruling: the planted raising statistic, exit 1 ZeroDivisionError), E50-R02 and
E50-R03 (registered mode refuses test overrides, RESAMPLES and the input bound MAX_CODES).

Residual baseline (docs/lab/round7/residual-python-baseline.md, e50, lines at the baseline's revision):
site 152: RESAMPLES unneeded: override file (each recorded case's test overrides set RESAMPLES 400)

Annex extras (not in the residual baseline; evidence/residual-census.md E50):
site 201: EP.raw_table_checks unneeded: planted case raw-table.json checks the raw table and the kept crashed attempt in C++ (E50-RT1, test_e50.cpp:189-198); the annex's "run without the raw table" wording differs, the mechanism (a planted run instead of the stats helper) is the same
site 208: mod.TAXONOMY unneeded: E50-209 (test_e50.cpp:236-238) reads tests/r6/mgl/taxonomy/taxonomy.json, the path the TAXONOMY constant names (tools/evidence/entries/e50.cpp:83); the constant itself is compared through `entry describe --entry E50` with the hand-written path of the old analysis text (92e93de18 line 31) in E50-D01 (test_e50.cpp settingsBlock)
