# MG-980 T002: re-scan of the old tests at the merge-base (cac9854ca)

Files scanned: `tests/r6/e04/test_e04.py`, `e32`, `e05`, `e08`, `e09`, `e11` (`test_eNN.py`) as committed at cac9854ca
(the branch tree equals it). Every one changed since the baseline commit caac7aaba of
`docs/lab/round7/residual-python-baseline.md`, so baseline lines (B) and current lines (now) differ; both are given.

## Rule used

Round 7 plan section 8.5 (`docs/lab/engineering/rounds/round7/round7-plan.md`, "8.5 Residual Python per entry"): every
`mod.<name>` occurrence, with the `MOD`, `mod2` and `self.mod` aliases, that sets a module attribute, calls an
`analysis.py` function other than `analyze`, or reads a module attribute. The counts of the 8.5 table (for example e04:
15 set or call, 14 reads) show that reads in setup code are counted as well as reads inside an assertion, so this scan
lists both and marks each read `assert` (inside a `c.expect`/`expect` call) or `setup`. Method: a Python `ast` walk of
each file (Attribute nodes on an alias name; Store context = set, call target = call, otherwise read; `mod.stats.<f>`
reported as `stats.<f>`), one row per (line, name). By reading the files, three further patterns were checked: `getattr`/
`hasattr` on an alias, a module loaded under another name (`old` in e32), and `analysis.py` text reads or edits. Those are
outside the mechanical rule; the alias ones are added below, the text edits are listed for information.

Counts (per line and name): e04 15 set/call + 14 reads (8.5 table: 15 + 14); e32 4 + 4 (4 + 4) plus 4 sites beyond
the rule; e05 5 + 7 (4 + 7; the `stats.binomial_exact` patch is counted here as a set); e08 9 + 6 (8 + 8; the plan counts
per occurrence); e09 2 + 6 (3 + 5); e11 10 + 3 (7 + 0, the file moved with chore C21.5 after the plan's scan).

Dispositions: `contracts/residual-dispositions.md` (rows by entry; "new" = appended by this re-scan). Maps:
`evidence/test_eNN.assertion-map.md` (map line = line number in that file of its `site <B>: ... unneeded` line).

## e04

| now | name | kind | disposition row | map line | replacement found | verdict |
|---|---|---|---|---|---|---|
| 29 | `stats` (hasattr) | read setup | `stats.cluster_mean_t` patch, U-stats | - | describe methods list `cluster_mean_t` (C++ stats) | justified |
| 40 | `stats.cluster_mean_t` | set | same row | - | as line 29 | justified |
| 127 | `RESAMPLES` | set | B 123, U-override | 46 | `{"RESAMPLES":200}` overrides: test_e04.cpp:199, 202, 210; 11 recorded cases; describe RESAMPLES overridable | justified |
| 128 | `ALL_SONGS`, `LEVELS`, `MU`, `TRANSFORMS` | read assert | S 124, R-describe | - | E04-001, test_e04.cpp:41-45 (describe) | justified |
| 130 | `RELATED_BY_CONSTRUCTION` | read assert | S 126/127, R-describe | - | E04-002, test_e04.cpp:46-50 | justified |
| 131 | `RELATED_SOURCE` | read assert | same row | - | E04-002, test_e04.cpp:50 | justified |
| 132, 133 | `folds` | call | B 128, 129, R-surface | 47, 48 | E04-021 (test_e04.cpp:110-112: 12 + 12 disjoint folds, reproducible) | justified |
| 135 | `negative_targets`, `ALL_SONGS` | call, read setup | B 131, U-step | 49 | retired `E04-negative-targets` (test_e04.cpp:32); E04-013 (test_e04.cpp:80) checks source (a) is never the song itself on the recorded negatives. Stage `plan` itself is not called by the test | justified (the property is checked on the result, not on the plan stage) |
| 136 | `ALL_SONGS` | read assert | S 132 read of `ALL_SONGS` | - | as line 135 | justified |
| 153 | `RELATED_SOURCE` | read assert | S 149, R-describe | - | E04-002 | justified |
| 212 | `auc_row` | call | B 184, R-oracle | 50 | retired `E04-auc-helper` (test_e04.cpp:32); only E04-015 (test_e04.cpp:84, AUC > 0.97) | not justified (see below) |
| 214 | `stats.auc_mann_whitney` | call assert | S 186, R-oracle | - | none in the converted test | not justified (see below) |
| 218 | `mg286_plans` | read setup | B 191/193, U-fixture | 51 | recorded case `tests/r6/e04/recorded/cases/source-c.json`; E04-040 (test_e04.cpp:151), E04-042 (:158) | justified |
| 219 | `mg286_plans` | set | same row | 51 | as line 218 | justified |
| 219 | `GENRES` | read setup | **new** (appended) | - | the same recorded case (the patched loader's corpus is recorded in the run folder); describe GENRES `tests/fixtures/mgl/genres` | justified |
| 221 | `mg286_plans` | set (restore) | same row | 52 | nothing to restore | justified |
| 236 | `BRIEFS`, `USE_TRANSFORMS`, `LEVELS` | set | B 208, U-override | 53 | overrides in recorded cases `no-accepted-plan.json`, `one-song.json`; E04-017 (test_e04.cpp:93); describe: all three overridable | justified |
| 248 | same, `ALL_SONGS`, `TRANSFORMS` reads | set (restore), read setup | B 220, U-restore | 54 | each run is a fresh process; E04-001 reads the registered sizes | justified |

Not justified, e04 `auc_row` / `stats.auc_mann_whitney` (old lines 212-216, "mid-rank AUC equals
stats.auc_mann_whitney with ties"): the row is R-oracle (a residual check against the retained `stats.py` oracle), but
no `residual_e04.py` exists and the map retires the site. The mid-rank AUC of the C++ analysis is a local helper
(tools/evidence/entries/e04.cpp:444 `auc`, :463 `aucRow`), not the shared C++ statistics module, so the stats parity
tests do not cover it. The tie case is compared with the old Python only by `research.r7_equiv_e04`
(tests/r6/e04/test_e04_entry.py, old and new results byte-identical), which needs the oracle export of the old
analysis. As a standalone conversion the oracle check is lost.

Informational (outside the rule): line 226 parses `analysis.py` text for imports (now E04-180, test_e04.cpp:52-56).

## e32

| now | name | kind | disposition row | map line | replacement found | verdict |
|---|---|---|---|---|---|---|
| 171 | `folds` (in `run()`) | call setup | B 168, R-surface | 59 | describe FOLD_SEED (E32-001, test_e32.cpp:86); the recorded cases carry the fold of each song | justified (setup) |
| 202 | `RESAMPLES` | set | B 199, U-override | 60 | RESAMPLES override in 8 recorded cases; E32-R02 (test_e32.cpp:203) registered refusal | justified |
| 216 | `folds` | call assert | B 213, R-surface (compare E32 and E04 surfaces) | 61 | retired `E32-folds-e04-module` (test_e32.cpp:32); E32-001 checks FOLD_SEED == 20261203 only | not justified (see below) |
| 217 | `TYPES`, `PLANT_SEEDS`, `MU`, `D_MDE` | read assert | S 214, R-describe | - | E32-001, test_e32.cpp:84-87 | justified |
| 219 | `folds` | call setup | B 216, R-surface | 62 | as line 216 | as line 216 |
| 332 | `getattr(mod, "RAW_TABLE_NOT_REPRESENTABLE")` | read setup (beyond the mechanical rule) | **new** (appended) | - | E32-002, test_e32.cpp:88-89 (describe) | justified |
| 336-340 | `analysis.py` text read, declaration stripped, loaded as `old` | source edit (beyond the rule) | **new** (appended) | - | retired `E32-c35-stripped-module` (test_e32.cpp:32); the C++ constant `kRawNotRepresentable` is referenced only by the describe table (tools/evidence/entries/e32.cpp:43, :69), so result.json cannot depend on it; old and new result bytes compared by `research.r7_equiv_e32` | justified |
| 341 | `old.RESAMPLES` | set (alias `old`) | **new** (appended, with 336-340) | - | as above | justified |
| 342 | `hasattr(old, "RAW_TABLE_NOT_REPRESENTABLE")` | read assert (alias `old`) | **new** (appended, with 336-340) | - | as above | justified |

Not justified, e32 `folds` (old line 216, "E32 folds equal the E04 folds"): the row asks for a comparison of the two
entries' surfaces. The converted test only checks that E32's describe FOLD_SEED is 20261203 (E32-001). Both entries
derive the folds the same way (`random.Random(20261203).shuffle`, e32.cpp:121-123; e04.cpp:536 `folds`), but no test
compares the E32 fold lists with the E04 ones; only `research.r7_equiv_e32` (old analysis imported E04's folds) covers
it while the oracle export exists.

Informational: `oracle_runner.load()` (runner module, not `analysis.py`) at lines 269, 296, 350: now `freeze result-p`
(E32-031, E32-049) and E32-002.

## e05

| now | name | kind | disposition row | map line | replacement found | verdict |
|---|---|---|---|---|---|---|
| 29 | `stats` (hasattr) | read setup | S 27/31, U-stats | 46 | describe methods `exact_binomial` | justified |
| 33 | `stats.binomial_exact` | set | same row | 46 | as above | justified |
| 57 | `MOD.VALID` | read setup | S 55, U-fixture | - | item validity from the recorded item plan (tests/r6/e05/fixtures/recorded) | justified |
| 94 | `INVALID`, `VALID`, `PER_CLASS`, `P0` | read assert | S 92, R-describe | - | E05-001, test_e05.cpp:273-286; describe has no INVALID/VALID: the 12 invalid / 6 valid split is counted from describe CLASSES (:276-277) | justified |
| 97, 98 | `make_items` | call | B 95, 96, U-step | 42, 43 | `entry step --step items` twice, byte-identical (E05-002, test_e05.cpp:311; step calls :79, :160, :191) | justified |
| 101 | `BRIEFS` | read setup | S 99, R-describe | - | BRIEFS is not read by test_e05.cpp; the read only fed the fake studio's song bytes, now the recorded base fixture | justified as setup; the R-describe kind is not met |
| 153 | `PER_CLASS` | set | B 151, U-override | 44 | overrides `{"PER_CLASS": 2, "SEED_SHIFT": ...}` test_e05.cpp:30, :409-411 (E05-019/020, E05-A01) | justified |
| 166 | `PER_CLASS` | set (restore) | B 164, U-restore | 45 | each run is a fresh process | justified |

Informational: line 143 parses `analysis.py` text for imports (E05-018, test_e05.cpp:386-390).

## e08

| now | name | kind | disposition row | map line | replacement found | verdict |
|---|---|---|---|---|---|---|
| 27 | `stats` (hasattr) | read setup | S 25/34, U-stats | - | describe methods `exact_binomial`, `rule_of_three` | justified |
| 36 | `stats.binomial_exact`, `stats.rule_of_three` | set | same row | - | as above | justified |
| 146 | `RETRY_WAIT` | set | B 144, U-fixture | 44 | `RETRY_WAIT: 0.0` override in all 8 recorded cases and test_e08.cpp:180 (describe RETRY_WAIT overridable) | justified |
| 147 | `N_HISTORIES`, `N_CALIBRATION`, `P0`, `SEED` | read assert | S 145, R-describe | - | E08-001, test_e08.cpp:44-48 | justified |
| 149 | `script` (two calls) | call | B 147, 147, U-step | 45 | E08-010 (test_e08.cpp:98) checks ops and merge order on the recorded steps.json of `no-loss` (30 histories) | not justified (partial, see below) |
| 150 | `script` | call | B 148, U-step | 46 | as line 149 | as line 149 |
| 151 | `OPS` | read assert | S 149, U-step | - | describe OPS, test_e08.cpp:60-61 | justified |
| 204 | `N_HISTORIES`, `N_CALIBRATION` | set | B 202, U-override | 47 | test_e08_dry_run.cpp:27-31 (E08-190) and the recorded cases' overrides | justified |
| 216 | same | set (restore) | B 214, U-restore | 48 | fresh process; E08-001 | justified |

Not justified (partial), e08 `script` (old assertion line 151 "history script: reproducible; a merge only after a draft
commit"): the row is U-step "`step history-scripts` twice". `entry step --step history-scripts` exists
(tools/evidence/entries/e08.cpp:671) but test_e08.cpp never calls it; E08-010 checks the ops and the merge rule on
recorded steps.json only, so the "reproducible" half (`s1 == s2`) is not checked, and over 30 histories instead of 200.

Informational: line 194 parses `analysis.py` text for imports (E08-180, test_e08.cpp:49-53).

## e09

| now | name | kind | disposition row | map line | replacement found | verdict |
|---|---|---|---|---|---|---|
| 107 | `BRIEFS`, `SEEDS`, `THRESHOLD` | read assert | S 105, R-describe | - | E09-006, test_e09.cpp:242-247 | justified |
| 109 | `RELATED_DROP` | read assert | S 107, R-describe | - | E09-007, test_e09.cpp:249-250 | justified |
| 110 | `BRIEFS`, `SEEDS` (set), `SEEDS` (read) | set, read setup | B 108, U-override | 35 | `tests/r6/e09/fixtures/overrides/six-seeds.json` (E09-A01, test_e09.cpp:352) | justified |
| 129 | `SEEDS` | read assert | S 127, U-override | - | the hand-written seed list of six-seeds.json, test_e09.cpp:257 | justified |

Informational (outside the rule): lines 82-86 edit a planted copy of `analysis.py` (BRIEFS, SEEDS bounds) for the dry
run; the converted dry run writes `scripts/experiments/e09/test-overrides.json` instead (test_e09.cpp:401; both
constants overridable); line 151 import parse (E09-020, test_e09.cpp:340-344).

## e11

| now | name | kind | disposition row | map line | replacement found | verdict |
|---|---|---|---|---|---|---|
| 85 | `RANKERS` | read setup | S 77, R-describe | - | E11-003, test_e11.cpp:61 | justified |
| 101 | `RANKERS` | read setup | S 93, R-describe | - | as above | justified |
| 102 | `rank_cell` | call | S 94, U-fixture | - | the C21 captures planted as one pool's replies, E11-C21-observed (test_e11.cpp:272) | justified |
| 105 | `census_pool` | call | S 97, U-fixture | - | census row in result.json, recorded case `census.json` (E11-010..018) | justified |
| 111 | `non_dominated`, `objectives_of` | call | S 103, R-surface | - | E11-C21-front (test_e11.cpp:277) | justified |
| 122 | `RANKERS` | read setup | **new** (appended) | - | E11-003 describe; the C28 pool captures are planted per ranker | justified |
| 139 | `rank_cell` | call | **new** (appended) | - | E11-C28-keys / E11-C28-observed (test_e11.cpp:263, 272) | justified |
| 158 | `pools` (two calls) | call assert | S 124 (B 83, 83), U-step | 50 | E11-002 (test_e11.cpp:56-60, describe SONGS x BLOCKS, POOL_SIZE) | justified for the sizes |
| 159 | `pools` | call setup | S 125 (B 84), U-step | 51 | E11-004 (12 distinct seeds of 2 planted pools of 6); `entry step --step pools` (e11.cpp:409) is never called | not justified (partial, see below) |
| 161 | `tau` (two calls) | call assert | S 127 (B 86, 86), R-oracle | 52 | E11-046 (test_e11.cpp:192-209): reversed orders -1, a missing value dropped, hand-written expected values as the old assertion | justified |
| 210 | `FIGURES` | set | S 165 (B 124), U-fixture | 53 | steps.json `figures` (e11.cpp:341) in cases `paper-differs.json`, `paper-agrees.json` (E11-038, E11-039) | justified |
| 214 | `FIGURES` | set (restore) | S 169 (B 128), U-restore | 54 | nothing to restore | justified |

Not justified (partial), e11 `pools` (old line 160, "blocks a and b of one song use 64 distinct seeds"): the row is
U-step "`step pools`: 48 pools of 32, main-01 seeds". The converted test never calls `entry step --step pools`; the
registered seed design (64 distinct seeds for main-01) is not checked, only 12 distinct seeds on a planted 2 x 6 design.

## Baseline sites (docs/lab/round7/residual-python-baseline.md, 31 sites)

| entry | baseline line -> now | name | map line | named replacement exists |
|---|---|---|---|---|
| e04 | 123 -> 127 | RESAMPLES set | 46 | yes: override in recorded cases; E04-R02 test_e04.cpp:203 |
| e04 | 128 -> 132, 129 -> 133 | folds | 47, 48 | yes: E04-021 test_e04.cpp:112 |
| e04 | 131 -> 135 | negative_targets | 49 | yes: E04-013 test_e04.cpp:80, kRetired :32 |
| e04 | 184 -> 212 | auc_row | 50 | E04-036 exists (test_e04.cpp:136) but checks the crash exclusion, not the AUC; see "not justified" |
| e04 | 191 -> 219, 193 -> 221 | mg286_plans | 51, 52 | yes: E04-040 :151, E04-042 :158, case source-c.json |
| e04 | 208 -> 236 | BRIEFS, USE_TRANSFORMS, LEVELS | 53 | yes: E04-017 :93, cases no-accepted-plan.json, one-song.json |
| e04 | 220 -> 248 | restore | 54 | yes: E04-001 :45, E04-050 :185 |
| e32 | 168 -> 171 | folds | 59 | yes: E32-001 test_e32.cpp:87 (FOLD_SEED) |
| e32 | 199 -> 202 | RESAMPLES | 60 | yes: E32-R02 :203, override in recorded cases |
| e32 | 213 -> 216, 216 -> 219 | folds | 61, 62 | E32-001 only; see "not justified" |
| e05 | 95 -> 97, 96 -> 98 | make_items | 42, 43 | yes: E05-002 test_e05.cpp:311 |
| e05 | 151 -> 153 | PER_CLASS | 44 | yes: E05-019 :399, E05-A01 :411 |
| e05 | 164 -> 166 | PER_CLASS restore | 45 | yes (no restore needed) |
| e08 | 144 -> 146 | RETRY_WAIT | 44 | yes: override in the 8 cases, test_e08.cpp:180 |
| e08 | 147, 147 -> 149; 148 -> 150 | script | 45, 46 | E08-010 :98 exists; reproducibility not checked (see above) |
| e08 | 202 -> 204 | N_HISTORIES, N_CALIBRATION | 47 | yes: E08-190 test_e08_dry_run.cpp:31 |
| e08 | 214 -> 216 | restore | 48 | yes: E08-001 test_e08.cpp:48 |
| e09 | 108 -> 110 | SEEDS (and BRIEFS) | 35 | yes: E09-A01 test_e09.cpp:352, fixtures/overrides/six-seeds.json |
| e11 | 83, 83 -> 158 | pools | 50 | yes: E11-002 test_e11.cpp:60 |
| e11 | 84 -> 159 | pools | 51 | E11-004 :84 exists (planted pools); see above |
| e11 | 86, 86 -> 161 | tau | 52 | yes: E11-046 :209 |
| e11 | 124 -> 210 | FIGURES | 53 | yes: cases paper-differs.json / paper-agrees.json, E11-038 :157 |
| e11 | 128 -> 214 | FIGURES restore | 54 | yes |

Every baseline site has a map line; every check id named in the maps exists in the programs (grep of `"E0x-NNN"`).

## Summary

New sites appended to contracts/residual-dispositions.md ("added by the T002 re-scan at cac9854ca"):
- e04 line 219: `GENRES` read inside the planted `mg286_plans` loader (U-fixture).
- e32 line 332: `getattr(mod, "RAW_TABLE_NOT_REPRESENTABLE")` (R-describe, E32-002).
- e32 lines 336-342: the stripped `analysis.py` copy loaded as `old`, `old.RESAMPLES` set, `hasattr(old, ...)` read
  (U-retired: retired check `E32-c35-stripped-module`, see the row).
- e11 line 122: `RANKERS` read in the C28 pool fixture (R-describe).
- e11 line 139: `rank_cell` call in the C28 pool fixture (U-fixture).

Not justified:
- e04 212/214 `auc_row`, `stats.auc_mann_whitney` (R-oracle with no residual check; only research.r7_equiv_e04 covers it).
- e32 216/219 `folds` (R-surface comparison with E04 not done; only FOLD_SEED checked).
- e08 149/150 `script` (partial: reproducibility through `step history-scripts` not checked).
- e11 159 `pools` (partial: `step pools` not called; the registered 64-seed design not checked).

Kind not met but the property is checked: e04 135 (U-step on the plan stage, checked on the result instead), e05 101
(R-describe on a setup read).

## Resolution 2026-12-08 (T038; lead's ruling, conservative where an oracle is involved)

Each not-justified site now has a check (prepared by reading, not yet built or run: owner rule 2026-12-08, the
post-merge combined gate round runs them):
- e04 212/214 `auc_row`, `stats.auc_mann_whitney`: residual oracle check E04-RES, tests/r6/e04/residual_e04.py
  (`# site 184: auc_row`): the motif AUC rows of the recorded found-noisy run (both views) against
  stats.auc_mann_whitney on the scores of its cases.json, ties present; run by test_e04.cpp as `python -I`. Map row 214
  -> E04-RES; `E04-auc-helper` leaves kRetired.
- e32 216/219 `folds`: E32-003 (test_e32.cpp foldsBlock): the E32 result's folds A/B equal the calibration/test folds of
  an E04 result (E04's recorded all-found case, tests/r6/e04/recorded), both from `entry analyze`. Map row 216 -> E32-003;
  `E32-folds-e04-module` leaves kRetired.
- e08 149/150 `script`: E08-011 (test_e08.cpp scriptBlock): `entry step --step history-scripts` twice on the no-loss run
  folder (its non-registered seeds, N_HISTORIES 200 as in the old test): byte-identical, ops in describe OPS, a merge only
  after a draft commit. Map row 151 -> E08-011.
- e11 159 `pools`: E11-005 (test_e11.cpp censusBlock): `entry step --step pools` with the registered constants (no
  overrides): 48 pools of 32, main-01's two pools 64 distinct seeds. Map row 160 -> E11-005.
- e32 336-342 (C35, T039): recorded as covered by research.r7_equiv_e32 (tests/r6/e32/test_e32_entry.py: `old.RESAMPLES =
  200` on the oracle, RESAMPLES 200 as the new side's test override, results compared minus `overrides` on every planted
  case; describe census of RAW_TABLE_NOT_REPRESENTABLE), with the live check E32-C35 (the declared reason never enters
  result.json) for old line 348; old line 342 stays retired (`E32-c35-stripped-module`).
