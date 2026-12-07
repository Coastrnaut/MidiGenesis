# Data model: E29 migration (MG-933)

## steps.json (`mg.entry.steps/1`)

| field | type | rule |
|---|---|---|
| schema, run_id, entry | string | as MG-930; entry `E29` |
| context | object | `seeds`, `fallback_active`, `dry_run`, `song_ids` (the brief list in force) |
| runs | array | per run: brief, seed, arm (`L`,`R`,`G`,`S`), tag (`main`, `o1`..`o11`, `trace`, `rerun`, `recorded`), status (`ok`, `excluded`, `refused: <code>`), outcome, branch, calls {run, log, trace, curve, export} (MG-909 call numbers or null) |
| early | object or null | `{reason, coverage}` when the step list stopped early (`no_binaries`, `no_command`) |
| recorded | object | `absent` (count or null), `records` [{id, provider, label, status, run refs}] |

## Run record (internal, from recorded files)
status, outcome, evals (evaluation summaries), faults (locate fault code counts), curve_points, trace (mg.auto_trace/1).

## Evaluation summary
revision, note_share (number or null), note_failed[], failed[], plan_ok, objective [satisfied_hard, -failed_distance],
guard_flagged, seam_ids[], seams {seam.id: number}.

## Cell
brief, seed, arms {L, R, G, S, O (best_of_12 trace or the first failing status), L24}.

## Run files written by `entry analyze`
traces.jsonl, anytime-curves.json, stop-rules.json (rows, d_minus_fixed8, first_full_after_iteration_3,
rerun_census), objective-seam-ids.json, repair-vs-resample.json, the C13 raw table, result.json (outcome, primary,
secondary, secondaries, coverage, reason); with test overrides, `overrides` in result.json and manifest.json.
