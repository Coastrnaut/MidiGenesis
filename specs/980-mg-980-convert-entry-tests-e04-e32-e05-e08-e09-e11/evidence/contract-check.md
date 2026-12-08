# MG-980 T006: entry contracts on main against the converted tests

Merge-base cac9854ca. Constants, overridable flags, methods and deviation counts are the output of the slot's built
`mg_evidence entry describe --entry Exx --json` (build/windows-msvc-ninja/Release, read-only). Steps, stages and keys
come from the entry code (tools/evidence/entries/eNN.cpp: `e.steps`, `e.stages`, `need*()` = required, `.get`/`find`/
`contains`/`isNull` reads = optional) and the contracts named per entry. "Used by the converted test" is a grep of
tests/r6/eNN/test_eNN*.cpp for the constant name (`"NAME`, `NAME/` or `\"NAME\"`), the step or stage name, or the key.

How the programs feed keys: the r7e programs (E04, E32, E08, E11) replay recorded studio replies
(tests/r6/eNN/recorded/, sha256 per blob), so every required and optional key is read by the analysis from the recorded
bodies; the programs name keys only in their condition-10 block (`Entry::missingKey`, a reply without `result` keys,
exit 5 `entry.validation.missing_key` naming the file). The he programs (E05, E09) build the planted replies in the test
and run a missing-key case of their own.

## E04 (MG-943; contract specs/943-mg-943-migrate-e50-e04-to-cli/contracts/entry-e04.md, keys research.md S7)

| constant | value | overridable | used by the converted test |
|---|---|---|---|
| ALL_SONGS | `["main-01", "main-02", "main-03", "main-04", "main-05", "main-06", ...` | no | test_e04.cpp:43 |
| BRIEFS | `["main-01", "main-02", "main-03", "main-04", "main-05", "main-06", ...` | yes | test_e04_dry_run.cpp:33, test_e04_dry_run.cpp:48 |
| DETECTORS | `["motif", "development", "screen"]` | no | not used |
| D_MDE | `0.52` | no | not used |
| FOLD_SEED | `20261203` | no | not used |
| GENRES | `"tests/fixtures/mgl/genres"` | no | not used |
| LEVELS | `[1, 2, 3, 4]` | yes | test_e04.cpp:44, test_e04_dry_run.cpp:33, test_e04_dry_run.cpp:48 |
| MU | `0.8` | no | test_e04.cpp:44 |
| RAW_TABLE_NOT_REPRESENTABLE | `"mean per-song recall tested against the fixed value 0.8 with a one...` | no | not used |
| RELATED_BY_CONSTRUCTION | `[["main-02", "main-03"], ["main-13", "main-15"]]` | no | test_e04.cpp:46, test_e04.cpp:47, test_e04.cpp:48 (+2) |
| RELATED_SOURCE | `"research/paper 2f4ad7b85, docs/lab/paper/v2/deviation-log.md"` | no | test_e04.cpp:50 |
| RESAMPLES | `10000` | yes | test_e04.cpp:199, test_e04.cpp:202, test_e04.cpp:210 (+1) |
| SEEDS | `"tests/fixtures/r6/main/planted-transform-seeds.json"` | no | not used |
| SONGS | `"tests/fixtures/r6/main/songs"` | no | not used |
| TRANSFORMS | `["transpose", "re_rhythm", "ornament", "inner_voice", "reharmonise"...` | no | test_e04.cpp:43 |
| USE_TRANSFORMS | `["transpose", "re_rhythm", "ornament", "inner_voice", "reharmonise"...` | yes | test_e04_dry_run.cpp:33, test_e04_dry_run.cpp:48 |

methods: cluster_mean_t, wilson, cluster_bootstrap_ci, auc_mann_whitney, holm (R6-090); deviations: 0

- Stages besides `full` (e04.cpp:810): `catalog` used (test_e04.cpp:210, `--stage catalog`); `plan` not used by any
  program (the plan-stage negatives are checked through the full result, E04-013). `needsRoot` (e04.cpp:809): the
  programs pass `--root` through `r7e::rootedEntry`. No `entry step` steps.
- Required keys (e04.cpp): catalog `result.commands[].id` (:191-192); `corpus read` `result.records` / `entries`
  (:243, :267); steps.json `mg286_missing` (:232, :600); `lab detect` `result.matches[].bar`, `.source`, report
  `occurrences` (:338-340); `screen` `result.outcome` (:366). Optional: detect `score` (:356, old default 0.0), screen
  `max_overlap` (old `or 0.0`), the `mgl` diagnostics keys listed optional in research.md S7.
- Keys in the test: all through the recorded cases; condition 10: E04-K01 (test_e04.cpp:197, call 3 without result keys).
- Old overrides and their declared overrides:
  - `RESAMPLES` (old 127), `BRIEFS`, `USE_TRANSFORMS`, `LEVELS` (old 236, 248): declared overridable; used as
    `{"RESAMPLES":200}` (test_e04.cpp:199-210) and in recorded cases `no-accepted-plan.json`, `one-song.json`.
  - FLAG `mod.stats.cluster_mean_t` patch (old 40): no declared override (not a constant). Unneeded: the C++
    statistics module provides `cluster_mean_t` (describe methods). No residual file needed.
  - FLAG `mod.mg286_plans` loader replaced by a lambda (old 218-221, reading `GENRES`): no declared override.
    Covered by the converted test: the MG-286 plans are recorded in the run folder of `source-c.json` (E04-040,
    E04-042). No residual file.

## E32 (MG-942; contract specs/942-mg-942-migrate-e39-e32-to-cli/contracts/entry-e32.md)

| constant | value | overridable | used by the converted test |
|---|---|---|---|
| ALBUM_BRIEFS | `"tests/fixtures/r6/album-briefs"` | no | not used |
| ALBUM_SEEDS | `[20261203, 20261204, 20261205]` | no | not used |
| AUC_LIMIT | `0.6` | no | not used |
| D_MDE | `0.52` | no | test_e32.cpp:86 |
| FALSE_FLAG_UPPER | `0.1` | no | not used |
| FOLD_SEED | `20261203` | no | test_e32.cpp:86 |
| MU | `0.8` | no | test_e32.cpp:85 |
| PLANT_SEEDS | `[20261203, 20261204]` | no | test_e32.cpp:85 |
| POSITIVE_ALBUM | `"tests/r6/autonomy/album_duplicates/fixtures/album-dup.json"` | no | not used |
| RAW_TABLE_NOT_REPRESENTABLE | `"the registered primary (mean per-song recall against 0.8, one-side...` | no | test_e32.cpp:88, test_e32.cpp:89 |
| RELATED | `[["main-02", "main-03"], ["main-13", "main-15"]]` | no | not used |
| RESAMPLES | `10000` | yes | test_e32.cpp:112, test_e32.cpp:119, test_e32.cpp:125 (+2) |
| REUSE_PAIRS | `"tests/fixtures/r6/album-reuse/pairs.json"` | no | not used |
| REUSE_RATE | `0.05` | no | not used |
| SONGS | `["main-01", "main-02", "main-03", "main-04", "main-05", "main-06", ...` | no | not used |
| SONG_DIR | `"tests/fixtures/r6/main/songs"` | no | not used |
| TYPES | `["exact", "transpose", "re_rhythm", "inner_voice", "section_transpl...` | no | test_e32.cpp:84 |

methods: cluster_mean_t, wilson, exact_mcnemar, wilcoxon_signed_rank_exact, hodges_lehmann, auc_mann_whitney, sign_test; deviations: 0

- Stages (e32.cpp:846): `route` used (test_e32.cpp:112-125, the route refusals). `needsRoot` (e32.cpp:845). No steps.
- Keys (contract entry-e32.md table, lines 31-45; code e32.cpp): required catalog `result.commands`, `commands[].id`,
  `params_schema` (:294-298); duplicates `result.report` (:223, :473), `report.pairs`, `thresholds`, `not_measured`
  (:232, :240, :252), pair `a`, `b`, `verdict`, `whole`, `span_max` (:233-266), `reference.*.outcome` (:272-275),
  threshold `representation`, `whole`, `span` (may be null). Optional: `params_schema.properties`, `lab plant`
  `transform.enum`, `error.code`, `whole[].resemblance`, pair `fingerprint` (never emitted), `flagged` (:281-283).
- Keys in the test: through the recorded cases; the planted catalog of the route cases names `params_schema` /
  `properties` (test_e32.cpp:57); `fingerprint` absent -> not_estimable (E32-030, :171); condition 10 E32-K01 (:197).
- Old overrides:
  - `RESAMPLES` (old 202): declared overridable; in the 8 recorded cases.
  - FLAG the stripped `analysis.py` copy loaded as `old` with `old.RESAMPLES = 200` (old 336-348, chore C35 byte
    comparison): a source edit with no declared override. Not in the converted test (retired `E32-c35-stripped-module`,
    test_e32.cpp:32) and not in a residual file; the C++ constant is used only by the describe table (e32.cpp:43, :69),
    and research.r7_equiv_e32 compares old and new result bytes. FR-010 would keep it residual if the property still
    needed the old module; recorded here as a retired check (rescan.md).

## E05 (MG-945; contract specs/945-mg-945-migrate-e05-e08-to-cli/contracts/entries-e05-e08.md)

| constant | value | overridable | used by the converted test |
|---|---|---|---|
| BRIEFS | `["main-01", "main-02", "main-03", "main-04", "main-05", "main-06", ...` | no | not used |
| CLASSES | `[["unknown_keyword", "invalid"], ["bad_note", "invalid"], ["rhythm_...` | no | test_e05.cpp:276, test_e05.cpp:277 |
| P0 | `0.05` | no | test_e05.cpp:286 |
| PER_CLASS | `50` | yes | test_e05.cpp:30, test_e05.cpp:285, test_e05.cpp:410 |
| RAW_TABLE_NOT_REPRESENTABLE | `"binomial false-pass rate over the invalid items against 0.05 (exac...` | no | not used |
| SEED_BASE | `20261203` | no | not used |
| SEED_SHIFT | `0` | yes | test_e05.cpp:30, test_e05.cpp:409 |
| SEED_STRIDE | `1000` | no | not used |
| SONGS | `"tests/fixtures/r6/main/songs"` | no | not used |

methods: wilson_ci, exact_binomial, binomial_mde; deviations: 0

- Steps (e05.cpp:816): `items` used (test_e05.cpp:79, :160, :191 and later; E05-002 twice byte-identical).
- Required keys: steps.json `items` (e05.cpp:607), `root` (:458), `catalog_call` (:586); catalog
  `result.commands[].id` on an exit-0 reply (equivalence record e05.md:68). Optional: `plan lint` / `plan apply`
  `error.code` (e05.md:70-71), steps.json `apply_call` (:633).
- Keys in the test: planted bodies with `commands` (test_e05.cpp:44, :231), `apply_call` (:109, :175),
  `catalog_call` (:56); condition 10 E05-A04 (test_e05.cpp:430-437, a catalog without `commands`).
- Old overrides:
  - `PER_CLASS` (old 153): declared overridable; with `SEED_SHIFT` (declared) in the override of test_e05.cpp:30,
    :409-411.
  - FLAG `mod.stats.binomial_exact` patch (old 33): no declared override; unneeded (C++ `exact_binomial`).
  - `MOD.VALID` read in the fake studio (old 57): not an override; the item plan fixture carries validity.

## E08 (MG-945; contract entries-e05-e08.md)

| constant | value | overridable | used by the converted test |
|---|---|---|---|
| ALL_SONGS | `["main-01", "main-02", "main-03", "main-04", "main-05", "main-06", ...` | no | not used |
| CALL_TIMEOUT | `120` | no | not used |
| CAL_SEED | `20262203` | yes | test_e08.cpp:180 |
| NEEDED | `["info", "plan apply", "branch create", "branch merge", "revision s...` | no | not used |
| NOT_SCRIPTED | `["autosave (GUI timer)", "promote (needs an assistant candidate)"]` | no | not used |
| N_CALIBRATION | `20` | yes | test_e08.cpp:46, test_e08.cpp:180, test_e08_dry_run.cpp:29 (+1) |
| N_HISTORIES | `1000` | yes | test_e08.cpp:46, test_e08.cpp:180, test_e08_dry_run.cpp:29 (+1) |
| OPS | `["commit", "branch_commit", "merge"]` | no | test_e08.cpp:61 |
| P0 | `0.01` | no | test_e08.cpp:47 |
| RAW_TABLE_NOT_REPRESENTABLE | `"binomial rate of histories with a lost or corrupted revision again...` | no | not used |
| RETRIES | `3` | no | not used |
| RETRY_WAIT | `1.0` | yes | test_e08.cpp:180 |
| SEED | `20261203` | yes | test_e08.cpp:47, test_e08.cpp:180, test_e08_dry_run.cpp:29 |
| SONGS | `"tests/fixtures/r6/main/songs"` | no | not used |
| STEPS | `4` | no | not used |

methods: wilson_ci, exact_binomial, binomial_mde, rule_of_three; deviations: 0

- Steps (e08.cpp:670-671): `calibration-scripts`, `history-scripts`. Neither is called by test_e08.cpp or
  test_e08_dry_run.cpp (tasks.md T015 says `step history-scripts` twice; not done: E08-010 reads the recorded steps.json).
- Required keys (e08.cpp; equivalence record e08.md:70-74): catalog `result.commands[].id`; envelope `revision` on an
  accepted reply (:164, :176); `revision show` `result.revision`, `content_hash`, `score_hash`, `parents` (:173-177);
  steps.json `histories` (:498), `calibration` (:232), `import_exit` (:212), `clock` (:128), `recover_clock` (:309),
  `reopen_clock` (:316). Optional: `error.code`, `excluded` (:423, :516), `reopen_s` (:526).
- Keys in the test: through the recorded cases; condition 10 E08-K01 (test_e08.cpp:179).
- Old overrides: `RETRY_WAIT` (old 146), `N_HISTORIES`, `N_CALIBRATION` (old 204): declared overridable; in all 8
  recorded cases (with `SEED`, `CAL_SEED`) and test_e08.cpp:180, test_e08_dry_run.cpp:27-31. FLAG the
  `mod.stats.binomial_exact` / `rule_of_three` patch (old 36): no declared override; unneeded (C++ methods).

## E09 (MG-946; contract specs/946-mg-946-migrate-e09-e11-e10-to-cli/contracts/entries-e09-e11-e10.md)

| constant | value | overridable | used by the converted test |
|---|---|---|---|
| BRIEFS | `["main-01", "main-02", "main-03", "main-04", "main-05", "main-06", ...` | yes | test_e09.cpp:245, test_e09.cpp:259, test_e09.cpp:351 (+2) |
| RELATED_DROP | `["main-03", "main-15"]` | no | test_e09.cpp:249, test_e09.cpp:250 |
| SEEDS | `[20261203, 20261204, 20261205, 20261206, 20261207, 20261208, 202612...` | yes | test_e09.cpp:245, test_e09.cpp:246, test_e09.cpp:257 (+3) |
| SONGS | `"tests/fixtures/r6/main/songs"` | no | not used |
| THRESHOLD | `0.5` | no | test_e09.cpp:246, test_e09.cpp:247 |

methods: icc1; deviations: 0

- No steps or stages.
- Required keys (e09.cpp; e09.md:55-58): catalog `result.commands[].id`; `lab rank` `result.objectives` (:189),
  `ranking.order[].id`, `.score` (:182-187, a null score kept); `metrics` `result.values` (:206-207); steps.json
  `seeds` (:161), `catalog_call` (:136). Optional: `icc` (:223).
- Keys in the test: planted bodies with `objectives`, `ranking`, `order`, `score`, `values` (test_e09.cpp:93-145);
  condition 10 E09-A04 (:365-373, a rank reply without `objectives`).
- Old overrides: `BRIEFS`, `SEEDS` (old 110): declared overridable; `fixtures/overrides/six-seeds.json` (E09-A01).
  The old dry run's source edit of the BRIEFS and SEEDS lines (old 82-86): both declared overridable; the converted dry
  run writes `scripts/experiments/e09/test-overrides.json` (test_e09.cpp:401). No flag.

## E11 (MG-946; contract entries-e09-e11-e10.md)

| constant | value | overridable | used by the converted test |
|---|---|---|---|
| BLOCKS | `{"a": 1, "b": 33}` | no | test_e11.cpp:58 |
| BLOCK_ORDER | `["a", "b"]` | no | not used |
| POOL_SIZE | `32` | yes | test_e11.cpp:59, test_e11.cpp:297 |
| RANKERS | `["pareto", "composite", "chebyshev", "sweep"]` | no | test_e11.cpp:61 |
| SEED_BASE | `20261203` | yes | test_e11.cpp:297 |
| SENSE_DIRECTION | `{"less": "max", "more": "max", "target": "max"}` | no | not used |
| SIDECAR_DIR | `"tests/fixtures/r6/main/sidecars"` | no | not used |
| SONGS | `["main-01", "main-02", "main-03", "main-04", "main-05", "main-06", ...` | yes | test_e11.cpp:58, test_e11.cpp:297 |
| SONG_DIR | `"tests/fixtures/r6/main/songs"` | no | not used |

methods: kendall_tau_b; deviations: 0

- Steps (e11.cpp:409): `pools`. Not called by test_e11.cpp (tasks.md T011 names `step pools`; the program checks the
  sizes through describe, E11-002, and the seeds on planted pool.json files, E11-004).
- Required keys (e11.cpp; e11.md:63-69): catalog `result.commands[].id`; `lab rank` `objectives[].metric`, `.sense`,
  `missing_objectives`, `ranking.order`, `order[].values` (:165, :252, :276-277); `adherence` `result.outcome` (:254);
  steps.json `pools` (:232), `catalog_call` (:216). Optional: `order[].candidate`, `.seed` (:128-129, the old
  `cand_id` fallback), steps.json `figures` (:341).
- Keys in the test: recorded cases; `objectives` / `missing_objectives` named in E11-040/041 (test_e11.cpp:164-172);
  condition 10 E11-K01 (:296).
- Old overrides: FLAG `mod.FIGURES` (old 210, 214): FIGURES is not a describe constant and has no declared override.
  It is an input (steps.json `figures`, e11.cpp:341), and the converted test covers it with the recorded cases
  `paper-differs.json` / `paper-agrees.json` (E11-038, E11-039). No residual file needed.

## Summary

- Every describe constant the old tests read in an assertion is read through `entry describe` by the programs, except
  the ones the rescan lists (E05 `BRIEFS` setup read).
- Steps and stages not exercised: E04 stage `plan`, E08 steps `calibration-scripts` and `history-scripts`, E11 step
  `pools`.
- Old overrides with no declared override (FR-010): E04 `stats.cluster_mean_t` and `mg286_plans`; E32 the stripped
  module copy (C35); E05 and E08 stats patches; E11 `FIGURES`. All are covered by a converted check, a recorded case or
  the C++ statistics module; none has a residual file, and none is left uncovered except as noted in rescan.md (the E32
  C35 comparison is retired, covered only by research.r7_equiv_e32).

## Update 2026-12-08 (T038, T039)

- E08 step `history-scripts` is now called by test_e08.cpp (E08-011); E11 step `pools` by test_e11.cpp (E11-005). E04
  stage `plan` stays unused (its property is checked on the result, rescan.md e04 135).
- E32 FLAG (C35 stripped module): lead decision 2026-12-08 (reversible), covered by research.r7_equiv_e32 (RESAMPLES 200
  on both sides, results compared on every planted case, RAW_TABLE_NOT_REPRESENTABLE in its describe census); live check
  E32-C35 in test_e32.cpp. No residual file.
- E04: residual file tests/r6/e04/residual_e04.py (R-oracle, E04-RES); it reads E04 constants only through `entry
  describe` and the statistic only through scripts/experiments/stats.py.
