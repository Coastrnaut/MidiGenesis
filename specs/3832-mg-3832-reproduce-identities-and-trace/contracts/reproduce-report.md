# Contract: `studio reproduce` (additions of MG-3832)

Existing options, entries, outcomes and exit codes stay as in `specs/670-mg-670-plan-replay-and-reproduce-for-mgl-songs/contracts/replay.md`.

## New options

| Option | Meaning |
|---|---|
| `--seeds N` | number of seeds of the distribution, 1 to 64, default 8 |
| `--other-plan FILE` | another recorded plan (may be given up to 16 times, at most 1 MiB each) |
| `--archive FILE` | the archive of this song (`.mgarchive`) to check the lineage against |

Errors: `studio.usage.seeds` (2), `studio.usage.other_plan` (2, too many or too large), `studio.io.other_plan` (3), `studio.usage.archive` (2, given without a song), and the archive's own `ws.archive.*` and `ws.backup.*` errors with their existing exit codes. Messages name files without their folders.

## New entries of `result`

- `identities`: `output` {state: identical | different | not_compared, recorded_sha256, replayed_sha256}, `replay` {state: valid | limited | invalid, checks: [{check: plan | seed | settings | build | lineage, state: met | failed | unknown, reason}]}, `invocation` {state: repeated | not_repeated, runs: 2, sha256: [two values], note}.
- `build_differences`: [{value: compiler | fpMode | buildType | engineVersion | voicing, recorded, this_build}]; empty when equal or unknown.
- `transform_trace`: {steps: [TraceStep], notes}.
- `seed_scope`: {seed, source: stored | given | default, governs: [text], does_not_govern: [text]}.
- `model_request`: {state: recorded | not_recorded, model, audit_id, revision}. `plan_record`: {sha256, revision, saved_by}.
- `recorded_plan_reproduction`: {label: "recorded plan reproduction", held_equal, varies, output}. `hosted_variability`: {label: "hosted variability", state, held_equal, varies, plans, distinct_plans, distinct_results, note}.
- `seed_distribution`: {conditioned_on_plan_sha256, seeds, distinct_results, notes_min, notes_max, tracks, failed, sampling_spread: "not estimated", note}.
- `lineage`: see [data-model.md](../data-model.md).

The state of `identities.output` follows the existing `outcome`: reproduced = identical, not_reproduced = different, not_compared = not_compared. The existing `mismatches` list is not repeated.

## Export manifest (`generation_settings.json`)

Three more entries: `seedScope` {seed or null, governs, doesNotGovern}, `modelRequest` {state, models, auditId when known}, `plan` {state: recorded | none, sha256, seed}. The entry `request` (the compose request) keeps its meaning.
