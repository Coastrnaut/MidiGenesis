# Contract: `mg_evidence entry` for E32 (MG-942)

| command | arguments | result | exits |
|---|---|---|---|
| `entry describe` | `--entry E32` | mg.entry.describe/1 | 0, 2 |
| `entry analyze` | `--entry E32 --run DIR --mode dry\|registered --root DIR --stage route` | `{route: "passed"}` or the not_run result `{outcome: not_run, reason: "route_missing: ..."}` (route items in the old order) | 0, 2, 3, 5, 7 |
| `entry analyze` | `--entry E32 --run DIR --mode dry\|registered --root DIR [--test-overrides FILE]` | the E32 result object; envelope also carries exclusions, technical_failures, cluster_bootstraps (empty for E32) | 0 (any outcome), 2, 3, 5 (missing required key, malformed steps.json), 7 (recorded-input refusal, overrides in registered mode) |

Refusals (exit 7, MG-909 order): recorded.no_manifest, recorded.unlisted, recorded.other_run, recorded.missing,
recorded.hash_mismatch; entry.refused.overrides_registered. Exception in a statistic: entry.analysis_error with the
Python type name; runner record not_run "analysis_error: <type>" (R8).

## Describe (E32)

constants: SONG_DIR, SONGS (main-01..main-24), TYPES [exact, transpose, re_rhythm, inner_voice, section_transplant],
PLANT_SEEDS [20261203, 20261204], ALBUM_SEEDS [20261203, 20261204, 20261205], POSITIVE_ALBUM, REUSE_PAIRS,
ALBUM_BRIEFS, RELATED [[main-02, main-03], [main-13, main-15]], MU 0.8, D_MDE 0.52, FOLD_SEED 20261203, REUSE_RATE 0.05,
FALSE_FLAG_UPPER 0.1, AUC_LIMIT 0.6, RESAMPLES 10000 (stats BOOTSTRAP_RESAMPLES; overridable); methods:
cluster_mean_t, wilson, exact_mcnemar, wilcoxon_signed_rank_exact, hodges_lehmann, auc_mann_whitney, sign_test;
deviations: none (the old script declares none).

## Recorded calls (old argv, order and count)

catalog `--help`; per song: `lab plant --song S --transform T --level 1 --seed N --out F` (10), `album create
--project P --file POSITIVE_ALBUM`, `album add-track --project P --song F --id ID` (orig + kept copies), `album
duplicates --project P`; per fixture pair: create, 2 add-track, duplicates; per brief x guard x seed: `auto album
--project P --album-brief B --provider offline --seed N --guard G`, then `album duplicates --project P` when it
succeeded.

## Keys read from studio output (R7, condition 10)

| step | key | class | emitter |
|---|---|---|---|
| catalog | result.commands, commands[].id, commands[].params_schema | required | src/cli/studio_catalog.cpp:172, :95, :102 |
| catalog | params_schema.properties, lab plant transform.enum | optional (a schema may declare no properties), old default {} / [] kept | studio_catalog.cpp:102 (the command's own schema) |
| any refusal | error.code | optional, old default null | envelope |
| duplicates | result.report | required | src/cli/studio_album_duplicates.cpp:55 |
| | report.pairs, report.thresholds, report.not_measured | required | src/analysis/album_duplicates.cpp:401, :311, :338 |
| | pair a, b, verdict, whole, span_max | required | album_duplicates.cpp:359-361, :364, :371 |
| | pair reference.a_vs_b.outcome, reference.b_vs_a.outcome | required | album_duplicates.cpp:396-397 (sideJson :349) |
| | threshold representation, whole | required | album_duplicates.cpp:301, :304 |
| | threshold span | required, may be null (null skipped as before) | album_duplicates.cpp:305 |
| | whole[].representation | required | similarity_representations.cpp:167 |
| | whole[].resemblance | optional (omitted when not known), skipped as before | similarity_representations.cpp:176 |
| | pair fingerprint | optional (never emitted on this build), old None kept | none |
| plant, create, add-track, auto album | exit code only | n/a | |

Re-verified on 19d282eb1 (MG-942 T002). Implementation note (reversible lead decision 2026-12-07): a refused recorded
read (MG-909 unlisted, missing, hash mismatch) refuses the E32 analysis with exit 7 `entry.refused.recorded.<reason>`
instead of excluding one unit, because E32's call plan depends on every call (a failed plant drops its add-track).
