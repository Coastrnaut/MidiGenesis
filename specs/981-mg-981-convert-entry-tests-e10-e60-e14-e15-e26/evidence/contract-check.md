# MG-981 T006: entry contracts on main against the converted tests

Merge-base cac9854ca. Constants, overridable flags, methods and deviation counts are the output of the slot's built
`mg_evidence entry describe --entry Exx --json` (read-only). Steps and keys come from the entry code
(tools/evidence/entries/eNN.cpp: `e.steps`, `need*()` = required, `.get`/`find`/`contains`/`isNull` reads = optional)
and the contracts: MG-946 specs/946-mg-946-migrate-e09-e11-e10-to-cli/contracts/entries-e09-e11-e10.md (E10), MG-947
specs/947-mg-947-migrate-e13-e60-e14-to-cli/contracts/entries-e13-e60-e14.md (E60, E14), MG-948
specs/948-mg-948-migrate-e15-e26-to-cli/contracts/entries-e15-e26.md (E15, E26), with the key classes in
docs/lab/engineering/rounds/round7/equivalence/eNN.md. "Used by the converted test" is a grep of
tests/r6/eNN/test_eNN*.cpp for the name.

Overridable constants against the T006 brief: E10 SEEDS and SONG_IDS (as expected); E60 SONG_IDS and also PER_CLASS
(research R12 assumed PER_CLASS was not overridable; describe says it is); E14 REPEATS (not named in the brief).

## E10 (MG-946)

| constant | value | overridable | used by the converted test |
|---|---|---|---|
| ARMS | `{"guarded": {"evaluations": 24, "evolution": {"elites": 2, "generat...` | no | test_e10.cpp:202, test_e10.cpp:339, test_e10.cpp:340 |
| ARM_ORDER | `["start", "random", "unguarded", "guarded"]` | no | not used |
| CAMPAIGN | `{"elites": 2, "generations": 4, "population": 8, "stagnationLimit":...` | no | not used |
| DEVIATIONS | `["method note: campaigns run through the legacy `midigenesis campai...` | no | not used |
| GENRE_PRESET | `{"ambient": "ambient", "chamber": "classical", "folk": "singer_song...` | no | not used |
| MDE_D | `0.55` | no | not used |
| MDE_N | `24` | no | not used |
| SEARCH_ARMS | `["unguarded", "guarded", "random"]` | no | not used |
| SEEDS | `[20261203, 20261204, 20261205]` | yes | test_e10.cpp:332, test_e10.cpp:333, test_e10.cpp:551 |
| SIDECARS | `"tests/fixtures/r6/main/sidecars"` | no | not used |
| SONGS | `"tests/fixtures/r6/main/songs"` | no | not used |
| SONG_IDS | `["main-01", "main-02", "main-03", "main-04", "main-05", "main-06", ...` | yes | test_e10.cpp:327, test_e10.cpp:551, test_e10.cpp:608 (+1) |
| TONIC | `{"A": 9, "A#": 10, "Ab": 8, "B": 11, "Bb": 10, "C": 0, "C#": 1, "D"...` | no | not used |

methods: wilcoxon_signed_rank_exact, hodges_lehmann, percentile_bootstrap_ci, exact_mcnemar; deviations: 3

- Steps (e10.cpp:599): `campaigns`, used (test_e10.cpp:199, :207, :363, E10-003).
- Required keys (e10.cpp; e10.md:67-71): catalog `result.commands[].id`; steps.json `legacy_help` (:235, text with
  `campaign` and `--guard`), `arms` (:257), `cells` (:261), `catalog_call` (:233), `root` (:80); job result.json
  `bestScore`, `generationsRun`, `flagged` (:297-299); `adherence --score` `result.score_vs_plan` (:314-315).
  Optional: `score_vs_plan.<field>.pass` (only booleans count), the composite / pass_rate reads (:326-330).
- Keys in the test: planted job results and adherence bodies; condition 10 E10-A03 (test_e10.cpp:566-573, a reply
  without `score_vs_plan`).
- Old overrides: the dry run's source edit of the SONG_IDS line (old 199-201): SONG_IDS declared overridable; the
  converted dry run uses a test-overrides file (E10-023, test_e10.cpp:608). No flag.

## E60 (MG-947)

| constant | value | overridable | used by the converted test |
|---|---|---|---|
| CLASSES | `["control", "stale_disjoint", "stale_conflict"]` | no | test_e60.cpp:304 |
| DEVIATIONS | `["E60 method note: workspaces are created with `midigenesis_ws impo...` | no | not used |
| PER_CLASS | `5` | yes | test_e60.cpp:38, test_e60.cpp:522, test_e60.cpp:527 |
| SEED | `20261203` | no | test_e60.cpp:331 |
| SONGS | `"tests/fixtures/r6/main/songs"` | no | not used |
| SONG_IDS | `["main-01", "main-04", "main-07", "main-10", "main-13", "main-16", ...` | yes | test_e60.cpp:38, test_e60.cpp:302, test_e60.cpp:522 (+1) |

methods: none; deviations: 2

- Steps (e60.cpp:429): `cases` (used: test_e60.cpp:165, :195, :298, E60-001) and `plan` (used: :214).
- Keys (e60.cpp; e60.md:56-59): steps.json `workspaces` required (:276, :395), `no_binaries` (:257); a workspace's
  import `exit` optional (:285); `info` result (song id, tracks), `snapshot` song file (notes, tracks), `edit apply`
  result and `error.code` read as the old script read them.
- Keys in the test: planted host replies; condition 10 (test_e60.cpp:460-467, steps.json without `workspaces`).
- Old overrides:
  - `SONG_IDS` (old 129): declared; the override `{"SONG_IDS": [...], "PER_CLASS": 2}` (test_e60.cpp:38).
  - FLAG `make_cases.__defaults__` (old 130) and the `CASES` path swap (old 135-141): no declared override (a function
    default and a module path, not describe constants). Covered by the converted test: the planted roots
    `fixtures/root-small` and `fixtures/root-dry` hold the small case files, with PER_CLASS and SONG_IDS overrides.
    No residual file needed.
  - The dry run's source edits of SONG_IDS and PER_CLASS (old 91-96): both declared (test_e60.cpp:518-527).

## E14 (MG-947)

| constant | value | overridable | used by the converted test |
|---|---|---|---|
| AUTO_RESENDABLE | `["rate_limited"]` | no | not used |
| FAULTS | `[["timeout", {"latency_ms": 0}], ["rate_limited", {"http_status": 4...` | no | test_e14.cpp:350, test_e14.cpp:351 |
| FAULT_OF_CODE | `{"studio.provider.malformed_reply": "malformed_output", "studio.pro...` | no | test_e14.cpp:335, test_e14.cpp:336 |
| POLICIES | `["none", "rate_limit_only", "resilient"]` | no | test_e14.cpp:350, test_e14.cpp:351 |
| REPEATS | `10` | yes | test_e14.cpp:337, test_e14.cpp:581, test_e14.cpp:604 (+3) |
| SAME_COLUMNS | `"the resilient and rate_limit_only columns are identical by design:...` | no | not used |

methods: none; deviations: 0

- Steps (e14.cpp:498): `grid`, used (test_e14.cpp:201, :418, :699).
- Keys (e14.cpp; e14.md:56-58): steps.json `cells` required (:392), `help_call` (:334), `out_dir` (:354), `song`,
  `no_binaries` (:381); catalog `commands`, `params_schema`, `examples[].args`, `retry_policy` read optionally
  (:127-156); run manifest `provider_class`, `terminal_state`, `label`, `attempts`, `budget_reserved`, error codes read
  as the old script did (a dropped key gives `unobservable:<key>`); `delivery`, `provider_calls` (:203), `missing`
  (:312), `policy_option` (:351, :387, :390).
- Keys in the test: planted run manifests from the pinned captures; condition 10 E14-A03 (test_e14.cpp:650-657,
  steps.json without `cells`).
- Old overrides: none (the old test set no module attribute; `self.mod.FAULT_OF_CODE` is a read). REPEATS (declared)
  is read from describe (test_e14.cpp:337) and used for the call counts (E14-012, :446).

## E15 (MG-948)

| constant | value | overridable | used by the converted test |
|---|---|---|---|
| COUNTER_KEYS | `["transport_attempts", "network_objects"]` | no | not used |
| DEVIATIONS | `["E15 method note: the IP Helper owner-pid tables (what Get-NetTCPC...` | no | test_e15.cpp:53 |
| DIAGNOSTIC | `"diagnostic only, never part of the primary: import tables of the s...` | no | not used |
| FIXTURES | `"tests/fixtures/r6/main"` | no | not used |
| FLOW_ID | `"song create"` | no | test_e15.cpp:178 |
| LIMIT | `"polling every 100 ms can miss connections shorter than the interva...` | no | not used |
| METHOD | `"IP Helper GetExtendedTcpTable/GetExtendedUdpTable (owner pid), the...` | no | not used |
| NETWORK_DLLS | `["ws2_32.dll", "winhttp.dll", "wininet.dll", "dnsapi.dll", "qt6netw...` | no | not used |

methods: none; deviations: 3

- Steps (e15.cpp:733): `plan`, used (test_e15.cpp:70; test_e15_dry_run.cpp:62).
- Keys (e15.cpp; e15.md:74-78): steps.json `help_call` (:342), `units` (:587), `unit` (:588) required, `bin_dir`,
  `context`, `out_dir`, `root`, `no_binaries`; catalog `commands` (id, `params_schema.properties.provider`,
  `examples[].args`, :206-225) read optionally; unit replies: the whole envelope for canary counts,
  `transport_attempts` / `network_objects` optional (absent kept), mock `payload_categories` / `declared_categories`
  (absent -> unobservable); poll `endpoints`, `samples`, `bound_sweeps` (:547-550) optional.
- Keys in the test: recorded cases (tests/r6/e15/recorded); condition 10 E15-K01 (test_e15.cpp:168-174, steps.json
  without `units`).
- Old overrides: FLAG `RX.subprocess.run` patch (old 134, 138; runner module): no declared override (the runner has no
  override surface). Covered by tests/r6/e15/residual_e15.py:97-115 (R13), run by test_e15.cpp's residual block
  (E15-RES, :183-193). No `mod` attribute was set by the old test.

## E26 (MG-948)

| constant | value | overridable | used by the converted test |
|---|---|---|---|
| ARMS | `["A", "A_repeat", "B"]` | no | not used |
| ARM_TIMEOUT | `21600` | no | test_e26.cpp:292, test_e26.cpp:295 |
| CENSUS_SCHEMA | `"mg.r6.e26.census/1"` | no | not used |
| CONTROL | `"control/e26-token.txt"` | no | test_e26.cpp:171 |
| DEVIATIONS | `["E26 D1: the entry's positive control is a test-only pipeline stag...` | no | not used |
| PAIRS | `[["A-B", "A", "B"], ["A-A_repeat", "A", "A_repeat"]]` | no | not used |

methods: none; deviations: 4

- Steps: none declared (no `e.steps` in e26.cpp).
- Keys: E26 reads no studio output (e26.md:72-75). steps.json `arms` required (e26.cpp:362, each arm object :365),
  `control` (:312), `context.dry_run` (:346) and an arm's `bundle`, `failed_step`, `main_checkout_unchanged`
  (:369-377) optional; bundle `content/summary.json` `entries[].id/status` (:204), manifest `started_utc` /
  `ended_utc` (:300-303), lineage `activity` (:138), each with the old default.
- Keys in the test: planted bundles; condition 10 (test_e26.cpp:301-306, steps.json without `arms`).
- Old overrides: none set. `plant_control` (old 124) is a function that writes a token file; the converted test plants
  the token itself (E26-014).

### R11: does E26 offer a test-mode judgement surface?

Yes. `entry analyze --entry E26` judges planted arms whenever steps.json has `context.dry_run` false or absent:
e26.cpp:346 returns the not_estimable "arms not run: dry run without the evidence build" result only when
`context.dry_run` is true; otherwise it reads `arms` (:362-378), the control pair (:312-330, `controlVerdict`) and the
arm bundles (`keptBundle`, :377), and compares them (:414-436). The `--mode` flag is not consulted for this, so
`--mode dry` (never registered) works on planted arms. test_e26.cpp uses exactly that: steps.json with
`"dry_run": false` (:114-115) and `run.analyze("dry")` (:120-124, :304-347). There is no `entry step` for E26 and no
stage. So the 14 baseline sites (control_check, release_problems, judge x11, plant_control) need no residual file: the
judgement assertions are E26-001..017.

## Summary

- Steps declared and used: E10 `campaigns`, E60 `cases` and `plan`, E14 `grid`, E15 `plan`; E26 has none.
- Old overrides with no declared override (FR-010): E60 `make_cases.__defaults__` and the CASES swap (covered by the
  planted roots), E15 `RX.subprocess.run` (covered by residual_e15.py). Nothing uncovered.
- E26 test-mode judgement surface: yes (`--mode dry` with `context.dry_run` false).
