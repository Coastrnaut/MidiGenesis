# Contract: `mg_evidence entry` for E09, E11 and E10 (MG-946)

Command shape, envelope and exits as the shared M1 contract (specs/930-mg-930-migrate-e02-to-cli/contracts/entry-e02.md):
MG-906 envelope (`--json`, schema `mg.evidence.cli/1`); exits 0 done, 2 usage, 3 io, 5 validation, 7 refused.

| command | arguments | result | exits |
|---|---|---|---|
| `entry describe` | `--entry E09\|E11\|E10` | mg.entry.describe/1 | 0, 2 |
| `entry analyze` | `--entry Exx --run DIR [--test-overrides FILE]` | the entry's result object (as result.json) plus its run files | 0 (any outcome), 2, 3, 5 (malformed steps.json, unknown override, missing required key incl. the C29 `objectives` key, E11 unknown sense), 7 (recorded-input refusal, overrides in registered mode) |
| `entry step` | `--entry E11 --step pools --run DIR [--test-overrides FILE]` | `<run>/pools-plan.json` [{id, song, seeds}] | as analyze |
| `entry step` | `--entry E10 --step campaigns --root DIR --run DIR [--test-overrides FILE]` | `<run>/campaigns/<arm>.json` for start, random, unguarded, guarded; sidecar sha256 list | as analyze; 5 on a sidecar missing a read field (old KeyError, condition 5) |

Refusal codes: `recorded.no_manifest`, `recorded.unlisted`, `recorded.other_run`, `recorded.missing`,
`recorded.hash_mismatch` (in that order), `entry.refused.overrides_registered`. A missing required key gives exit 5
with `entry.validation.missing_key` naming the key and the recorded file.

## Run files written (byte-identical to the old scripts)

| entry | files |
|---|---|
| E09 | result.json, per-metric.json |
| E11 | result.json |
| E10 | campaigns/*.json (from `step campaigns`), cells.json, raw.json (mg.multiverse.raw/1), result.json |

## steps.json additions (schema mg.entry.steps/1)

- E09: `pool` [{brief, sha256}], `rank` [{seed, call}], `metrics` [{brief, seed, call}].
- E11: `inputs.pools_plan_sha256`, `pools` [{id, adherence_call, rank: [{ranker, call}]}], `figures` (object or null).
- E10: `inputs.sidecars` [{song, sha256}], `help_call`, `catalog_call`, `arms` [{arm, call}], `jobs` [{arm, song, seed,
  result_path, result_sha256 or null, best_mid: bool, adherence_call or null}].

## Keys read from tool output (condition 9 list; condition 10 class from the emitter)

The implementing agent confirms each src file:line at the merge-base (E11 at the C28/C29 revision) and fills the census
in the report. R = required (exit 5 when missing), O = optional (old default kept).

| entry | call | keys | class |
|---|---|---|---|
| all | `--help` | `result.commands[].id` | R (src/cli/studio_catalog.cpp:172) |
| E09, E11 | `lab rank` | `result.objectives`, `result.ranking`, `result.missing_objectives` | R (src/evolution/lab_commands.cpp:466-473); E11 `objectives` R per C29, empty list kept |
| E09, E11 | `lab rank` | `ranking.order[].id`, `.score`, `.values` | R per candidate (src/analysis/ranking.cpp:557-571); null `score` or value entries kept as unknown |
| E11 | `lab rank` | `ranking.order[].candidate`, `.seed` | O: present only if C28 adds them (cite the C28 emitter line at the oracle); old default: fall back to `seed`, then `id` (`cand_id`) |
| E09 | `metrics` | `result.values` | R (src/cli/studio_album_export.cpp:434); null values kept |
| E11, E10 | `adherence` | `result.outcome`, `result.score_vs_plan` | R (output schema src/cli/studio_adherence.cpp:85-93; src/analysis/brief_adherence.cpp:813, 843) |
| E10 | `adherence` | `score_vs_plan.<field>.pass` | O: null when the verdict is unknown (brief_adherence.cpp:378); old rule: only booleans count |
| E10 | legacy job result.json | `bestScore`, `generationsRun`, `flagged` | R (src/evolution/campaign.cpp:48-50) |
| E10 | legacy `--help` | help text | R (src/cli/main.cpp:97 usage line); substring test as today |

## Describe output

- E09 `constants`: BRIEFS main-01..24 (overridable), SEEDS 20261203..20261222 (overridable), SONGS, RELATED_DROP
  [main-03, main-15], THRESHOLD 0.5; `methods`: icc1 (cluster bootstrap at stats.py defaults).
- E11 `constants`: RANKERS (4, in order), SONGS main-01..24 (overridable), BLOCKS {a: 1, b: 33}, POOL_SIZE 32
  (overridable), SEED_BASE 20261203 (overridable), SENSE_DIRECTION; `methods`: kendall_tau_b; `rules`: the C29
  missing-objectives rule text and the C28 pool form.
- E10 `constants`: SONG_IDS main-01..24 (overridable), SEEDS [20261203, 20261204, 20261205] (overridable), SONGS,
  SIDECARS, GENRE_PRESET, TONIC, CAMPAIGN, ARMS with expected evaluations and generations, SEARCH_ARMS, MDE_D 0.55,
  MDE_N 24, DEVIATIONS (verbatim); `methods`: wilcoxon_signed_rank_exact, hodges_lehmann, percentile_bootstrap_ci,
  exact_mcnemar.

## Implementation wording notes (implement, 2026-12-07; no FR or SC id changes)

Reversible lead decisions taken while implementing. The FRs are unchanged; where a row above names a different shape,
the implementation is as below.

- `entry step` uses M1's shared step mode: `--entry --step --run --mode [--test-overrides]`. It loads steps.json
  first; the root is steps.json `root` (the path from the run folder to the repository root), not an argument.
- E09 steps.json holds `seeds` [{seed, rank_call, metrics: {brief: call}}]; the pool copies are the BRIEFS songs (no
  `pool` sha256 list).
- E11 `step pools` returns the pools in its result (no pools-plan.json file). steps.json holds `pools` [{id,
  adherence_call, rank_calls: {ranker: call}}] and `figures`.
- E10 steps.json holds `root`, `legacy_help` {exit, text} (the runner does not record `ctx.legacy`, so the help text
  sits in steps.json) and `arms` {arm: {exit, cells: {"<song>-s<seed>": adherence_call or null}}}. The job
  result.json files are read from the run folder (runs/<arm>/jobs/...); there is no sidecar sha256 list. The analysis
  reads the sidecars for the requests from the root.
- E11 `ranking.order[].candidate` and `.seed`: optional, read with the old `cand_id` fallback (candidate, then seed,
  then id). The real build prints `id` and `values` only (tests/evidence/entries/m6/real/lab_rank_*.json).
- An unknown sense or another old KeyError gives exit 1 `entry.analysis_error` (a run technical failure, as before).
  A missing required key gives exit 5.
- The equivalence harness is Python (tests/evidence/entries/m6/equiv_m6.py, shared with MG-945), like M3.
- Key table lines confirmed at the merge-base (T005; it already contains C28 and C29). lab_commands.cpp:470-473
  (objectives, ranking, missing_objectives) and ranking.cpp:560-568 (order id, score, values) are unchanged.
  studio_album_export.cpp:434 (values) and campaign.cpp:48-50 are unchanged. brief_adherence.cpp writes
  `score_vs_plan` at 816 and `outcome` at 846. `result.ranking` and its `order` key are required on an exit-0 reply
  (exit 5); an empty order stays `missing_output` as before.
- The E11 oracle is the same export as E09 and E10 (main e1684be90 already holds C28 and C29).
