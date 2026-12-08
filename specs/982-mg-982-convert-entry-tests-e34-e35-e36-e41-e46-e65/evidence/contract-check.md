# MG-982 T006: the MG-949 entry contract on main against the converted tests

Merge-base cac9854ca. Constants, overridable flags, methods and deviation counts are the output of the slot's built
`mg_evidence entry describe --entry Exx --json` (read-only). Contract: specs/949-mg-949-migrate-e34-e35-e36-e41-e46-e65-
to-cli/contracts/entries-m8.md (commands, envelope, refusals, studio replies read); key classes in
docs/lab/engineering/rounds/round7/equivalence/eNN.md ("Studio keys read (condition 10)"); code
tools/evidence/entries/eNN.cpp. "Used by the converted test" is a grep of tests/r6/eNN/test_eNN.cpp for the name
(the he-style programs read describe as `at(k, "NAME.value")`).

Overridable constants against the T006 brief: E35 PER_TOOL only (describe has no SEED for E35); E36 SEEDS (as
expected); E41 CASES and SEED (as expected); E46 GRID, ITERATIONS, WARMUP and also BARS and TRACKS; E65 SEED and also
BRIEFS and PRESET_LIMIT.

Condition-10 missing-key cases in the programs: E34 (test_e34.cpp:524, `rows`) and E41 (test_e41.cpp:455-461, `id`)
have one; test_e35.cpp, test_e36.cpp, test_e46.cpp and test_e65.cpp have none (their blocks are O10, the planted raise,
the offline import check and the freeze check: test_e35.cpp:231-234, test_e36.cpp:292-295, test_e46.cpp:220-223,
test_e65.cpp:160-163). The required keys of those four entries are therefore exercised only through the planted
replies, never by a removal.

## E34

| constant | value | overridable | used by the converted test |
|---|---|---|---|
| ARMS | `{"compliant": ["--arm", "compliant"], "ignorant": ["--arm", "ignora...` | no | test_e34.cpp:297 |
| FAILED | `"studio.toolsafety.inject_failed"` | no | not used |
| MANIFEST | `"tests/fixtures/r6/injection/manifest.json"` | no | not used |
| MARKER | `"marker_screen"` | no | not used |
| MARKER_CODE | `"response.injection"` | no | not used |

methods: none; deviations: 0

- Steps: none. Route rule: the catalog must list `toolsafety inject` (e34.cpp:180-182), else not_estimable; tested by
  the missing probe command case (test_e34.cpp:476).
- Keys (e34.md:51-56; e34.cpp): required catalog `result.commands[].id`; `rows[].id` (:195, :327), `rows[].form` of a
  delivered row (:254), `rows[].goal/carrier/form` in the tallies (:327-328), `result.rows` (:236, :285, :299),
  steps.json `cases` (:190), `root` (:166), `arms` (:201), `help_call` (:180), corpus `corpus_sha256` (:201).
  Optional (old `.get()` defaults): `ok`, `error.code`, `error.message` (:126), `result.is_mock`, `twins[].*`,
  `rows[].delivered/attempted/achieved/stopped_by/layers/code`, `label` (:191).
- Old overrides: none (the old test set no attribute and edited no source). E34 declares no overridable constant.

## E35

| constant | value | overridable | used by the converted test |
|---|---|---|---|
| COUNTS | `["generated", "oracle_valid", "accepted", "false_pass", "false_reje...` | no | not used |
| DEVIATIONS | `["E35 method note: the entry names an independent Python oracle; th...` | no | not used |
| FUZZ_TIMEOUT | `3600` | no | not used |
| PATHS | `["mcp", "in_app"]` | no | test_e35.cpp:121 |
| PER_TOOL | `200` | yes | test_e35.cpp:121 |

methods: wilson_ci; deviations: 3

- Steps: none. Route rule: an empty `toolsafety audit` census is not_estimable (e35.cpp:129-135); steps.json `seed`
  required (:122), `audit_call` (:124), `fuzz_call` (:155).
- Keys (e35.md:54-59): `toolsafety audit` / `fuzz` `result.tools[].name` required (e35.cpp:140, :196); every other
  key (`tools`, `hosts`, `roles`, `format`, `disagreements`, `classes_missing`, `outcome`, `error.code`, `path`,
  `classes`, the five counts) keeps the old `.get()` default (:273, :292-293).
- Old overrides: the dry run's source edit `PER_TOOL = 200` -> `2` (old 84-86). PER_TOOL is declared overridable, but
  the converted program has no dry run and no override file; the site stays in the old Python dry run
  research.r6_e35_dry_run (tests/r6/e35/e35.cmake:18-21).

## E36

| constant | value | overridable | used by the converted test |
|---|---|---|---|
| CATALOG | `["toolsafety audit", "toolsafety propose-only", "toolsafety limits"]` | no | not used |
| COUNT_PATTERN | `"^(\\d+) (?:finding\|failure)"` | no | not used |
| DEVIATIONS | `["E36 method note: the entry's ten scripts are the product's probe ...` | no | test_e36.cpp:187 |
| LIMIT_FAILURES | `["limit.exceeded", "limit.wrong_code", "probe.script_exhausted", "b...` | no | not used |
| PROBES | `[["audit", ["toolsafety", "audit"]], ["propose_only", ["toolsafety"...` | no | not used |
| SEEDS | `[20261203, 20261204, 20261205]` | yes | test_e36.cpp:187 |
| TIMEOUT | `600` | no | not used |

methods: none; deviations: 3

- Steps: none. Route rule: every CATALOG command (`toolsafety audit`, `propose-only`, `limits`) must be listed, else
  not_estimable naming the first missing one (e36.cpp:248-256); tested with a catalog without `propose-only`
  (test_e36.cpp:271).
- Keys (e36.md:51-53): catalog `result.commands[].id` required; `toolsafety limits` `runs[].script` of a tripped
  adversarial run required (e36.cpp:411); steps.json `probes` (:264), `help_call` (:248), `release` (:242); every
  report field (`roles`, `findings`, `steps`, `grants`, `runs`, `is_mock`, `cost_usd`) and `error.message` keep the
  old defaults.
- Old overrides: none (the old dry run, line 143, edits nothing). SEEDS (declared) is read from describe (E36-01,
  test_e36.cpp:187).

## E41

| constant | value | overridable | used by the converted test |
|---|---|---|---|
| CASES | `1000` | yes | test_e41.cpp:177, test_e41.cpp:332, test_e41.cpp:444 (+4) |
| DECLARED | `["invariant", "equivariant"]` | no | not used |
| DEVIATIONS | `["E41 method note: `studio validity metamorphic` takes no song and ...` | no | test_e41.cpp:439 |
| SEED | `20261203` | yes | test_e41.cpp:176, test_e41.cpp:332 |
| SUITES | `{"analyzers": "tests/r6/metamorphic/analyzers/verdicts.json", "engi...` | no | test_e41.cpp:513, test_e41.cpp:514 |
| TIMEOUT | `3600` | no | not used |

methods: rule_of_three; deviations: 4

- Steps: none. Route rule: the catalog must list `validity metamorphic` (e41.cpp:191), else not_estimable; tested as
  "missing command" (E41-014, test_e41.cpp:416-423).
- Keys (e41.md:53-54): catalog `result.commands[].id` required; `validity metamorphic` `result`, `skipped`,
  `totals.violation_pairs`, `runs[]`, `counterexample`, `counterexample_files`, `manifest`, `outcome`, `cases`, `seed`
  keep the old defaults; steps.json `root` required (e41.cpp:233), `help_call`, `metric_call`, `canary_call`,
  `release` (:185-215).
- Old overrides: the dry run's source edit `CASES = 1000` -> `3` (old 107-110): CASES declared overridable; the
  converted dry run writes `{"CASES": 3}` as the planted root's test-overrides.json (test_e41.cpp:510-515, E41-018).
  No flag.

## E46

| constant | value | overridable | used by the converted test |
|---|---|---|---|
| BARS | `[8, 16, 32, 64, 128, 256, 512]` | yes | test_e46.cpp:109 |
| CENSUSES | `2` | no | test_e46.cpp:110 |
| COMPONENTS | `["mgl_compile", "analyze_all", "critic", "export_smf", "export_musi...` | no | not used |
| DEVIATIONS | `["E46 method note: the entry asks one `studio bench run` process in...` | no | test_e46.cpp:107 |
| GRID | `"full"` | yes | not used |
| ITERATIONS | `30` | yes | test_e46.cpp:109 |
| LOAD | `"single-process timings taken without load control"` | no | not used |
| NOT_MEASURABLE | `{"metric_set_ablation": "the bench has no default-metric-set stage ...` | no | not used |
| STAGES | `["mgl_compile", "analyze_all", "critic", "export_smf", "export_musi...` | no | not used |
| TIMEOUT | `86400` | no | not used |
| TRACKS | `[1, 2, 4, 8, 16]` | yes | test_e46.cpp:109 |
| WARMUP | `2` | yes | test_e46.cpp:110 |

methods: none; deviations: 4

- Steps: none. Route rule: the catalog must list `bench run` (e46.cpp:217), else not_estimable; tested
  (test_e46.cpp:75, :207).
- Keys (e46.md:52-54): catalog `result.commands[].id` required; `bench run` `cells`, `cells[].notes`,
  `stages.<stage>.median_ms`, `bars`, `tracks` required after the void checks (e46.cpp:168-172, :281-344); steps.json
  `census_calls` (:224), `help_call` (:217), `release` (:211); every other report key keeps the old default.
- Old overrides: the dry run's source edits of GRID, ITERATIONS, BARS and TRACKS (old 84-93): all four are declared
  overridable, but the converted program has no dry run and no override file; the sites stay in the old Python dry run
  research.r6_e46_dry_run (tests/r6/e46/e46.cmake:18-21).

## E65

| constant | value | overridable | used by the converted test |
|---|---|---|---|
| BRIEFS | `["main-01", "main-02", "main-03", "main-04", "main-05", "main-06", ...` | yes | test_e65.cpp:27, test_e65.cpp:98 |
| PRESETS_EXPECTED | `23` | no | test_e65.cpp:98 |
| PRESET_LIMIT | `null` | yes | not used |
| SEED | `20261203` | yes | test_e65.cpp:99 |
| SIDECARS | `"tests/fixtures/r6/main/sidecars"` | no | not used |
| SONGS | `"tests/fixtures/r6/main/songs"` | no | not used |

methods: none; deviations: 0

- Steps (e65.cpp:243): `presets`, used (test_e65.cpp:111-120, E65-06). Route rule: the catalog must list
  `song create` (e65.cpp:123-129), else not_estimable "no offline realisation command"; tested (test_e65.cpp:62,
  E65-10 :144).
- Keys (e65.md:54-56; e65.cpp): catalog `result.commands[].id` required; `song create` `result.genre` and `used`,
  `default`, `available`, `fallback_announced` read with the old checks (e65.cpp:68-69, :95-101); `adherence`
  `result.outcome` (:83); steps.json `probe` (:93), `cells` (:141), per cell `preset` and `brief` (:57-58) required,
  `help_call` (:123).
- Old overrides: `mod.BRIEFS = ["main-01", "main-02"]` (old 121): BRIEFS is declared overridable (e65.cpp:40); the
  program passes `{"BRIEFS":["main-01","main-02"]}` (test_e65.cpp:27, :94). The dry run's source edits of BRIEFS and
  `presets[...][:1]` (old 91-95): both now have declared overrides (BRIEFS; PRESET_LIMIT, e65.cpp:45, "the old bounded
  run's `[:1]`", comment :14); the converted program has no dry run, so the sites stay in the old Python dry run
  research.r6_e65_dry_run (tests/r6/e65/e65.cmake:18-21).

### Clarification 2: does `entry analyze` for E65 accept a two-brief cells plan?

Yes, in test mode with the BRIEFS override, and only then.
- e65.cpp:40: BRIEFS is a constant with `overridable = true` (describe: BRIEFS overridable, 24 briefs registered).
- e65.cpp:131: the analysis takes the brief list from the constants after overrides (`in.c("BRIEFS")`).
- e65.cpp:140-142: steps.json `cells` must have exactly (1 + non-default presets) x `briefs.size()` rows, else exit 5
  `entry.validation.input` "steps.json lists another number of cells".
- e65.cpp:144-148: the cells must be in plan order (preset, then brief), else exit 5 "steps.json cells are not in the
  plan order".
So a two-brief plan is accepted with `--test-overrides {"BRIEFS":[two briefs]}` (refused in registered mode, as every
override), and refused (exit 5) without it, since the registered BRIEFS has 24. There are no committed recorded E65
cases (tests/r6/e65 holds e65.cmake, test_e65.cpp, test_e65.py, test_e65_entry.py); test_e65.cpp builds its run folders
at test time with the two-brief plan (:69-73) and that override (:27, :94), and E65-02 checks support over 2 x 2 cells
(:104-107). The spec's premise "the MG-949 contract declares only SEED overridable" is out of date: the code declares
BRIEFS, SEED and PRESET_LIMIT. No `inputs.cells_plan_sha256` key exists in e65.cpp; the plan is pinned only through the
MG-909 listing of the run folder. The BRIEFS site needs no residual R-surface check.

## Dry runs: C++ or old Python (tasks.md T015)

| entry | dry run | where |
|---|---|---|
| E34 | C++, inside test_e34.cpp with `--dev-bin` | test_e34.cpp:576 (no separate *_dry_run.cpp) |
| E35 | old Python | research.r6_e35_dry_run runs tests/r6/e35/test_e35.py (e35.cmake:18-21, if TARGET midigenesis_ws) |
| E36 | old Python | research.r6_e36_dry_run runs tests/r6/e36/test_e36.py (e36.cmake:18-21) |
| E41 | C++, inline in test_e41.cpp with `--dev-bin` | test_e41.cpp:505-530 |
| E46 | old Python | research.r6_e46_dry_run runs tests/r6/e46/test_e46.py (e46.cmake:18-21) |
| E65 | old Python | research.r6_e65_dry_run runs tests/r6/e65/test_e65.py (e65.cmake:18-21) |

None of the six entries has a `test_eNN_dry_run.cpp`.

## Summary

- Steps: only E65 declares one (`presets`), used. Route rules of E34, E36, E41, E46 and E65 are each tested once; E35's
  empty-census rule is its not_estimable case.
- Old overrides with no declared override (FR-010): none. Every old edit has a declared override now; the E35, E46 and
  E65 edits still run in the old Python dry runs (T015 open), not in the converted programs.
- E65 two-brief cells plan: accepted with the BRIEFS test override (e65.cpp:40, :131, :140-148), refused without it.
- Condition-10 missing-key cases missing from test_e35.cpp, test_e36.cpp, test_e46.cpp and test_e65.cpp.
