# Data model: MG-664

## Record (yielded by the loader)

| Field | Type | Notes |
|---|---|---|
| id | str | unique identity: `cell:MG-286:<arm>:<prompt>:<seed>`, `call:<wire id>`, `stage:MG-642:<campaign>:<stem>`, `session:<session id>` |
| kind | str | cell, call, stage, session |
| source | str | source id from sources.json (the primary) |
| file | str | repo-relative path of the primary file |
| provider | str or null | claude, local |
| model | str or null | recorded model id |
| date | str or null | YYYY-MM-DD recording date |
| label | str | `recorded <model> <date>`; the model token is `offline` for an offline stage and `unrecorded-model` when the source recorded none (an empty recorded model id is stored as null) |
| arm | str or null | cell arm, MG-375 variant folder, MG-642 lane |
| prompt, seed | str/int or null | cells only |
| status | str | cell status, `ok`/`failed` for calls, `no_result`, `uncertain_not_resent`, stage status |
| mgl_sha256, midi_sha256 | str or null | as recorded |
| plan_file, plan_sha256_ok | str/bool or null | LLM-arm cells |
| requests, repairs | int or null | |
| input_tokens, output_tokens, reasoning_tokens | int or null | |
| millis | number or null | cell millis, call wall_ms, session duration_ms |
| stop_reasons | list[str] | |
| max_tokens | int or null | calls (from dispatch) |
| usd | number or null | as recorded |
| grade | str | bindable, unbindable |
| reason | str or null | unbindable reason code |
| shares_plan_with | str or null | A4 cells: identity of the claude-direct-mgl cell with the same mgl_sha256 |
| duplicate_files | list[str] | files where a collapsed copy was seen |

Unbindable reasons: `status_<status>`, `plan_missing`, `mgl_sha256_mismatch`, `a4_refinement_not_replayable`,
`no_result`, `stage_refused`, `stage_unusable`, `stage_file_mismatch`.

## Census (`midigenesis.r6.corpus_census.v1`)

- `loader`: rule and schema versions; `sources`: per source id, kind, path, file count, aggregate sha256 over sorted
  `path sha256` lines of every file it read, records per kind, duplicates collapsed.
- `metadata_files`: path and sha256 of metadata-only files.
- `records`: total and counts by kind, provider, arm, prompt, seed, source.
- `accepted_plans`: per LLM arm and total.
- `hash_mismatches`: sorted list of plan or song files whose hash differs.
- `grades`: bindable count, unbindable by reason.
- `a4`: cells, sharing count, not-sharing identities.
- `report_offline_cells`: count and prompt ids of A0..A3 report cells.
- `prompt_checks`: MG-286 prompts used, holdout prompts used (must be empty), holdout file LF sha256, preregistered
  holdout_sha256, `holdout_hash_ok`.
- `output_caps`: per provider (see plan Design 6) and the RT-C12-1 verdict.
- `unlisted_recorded_dirs`: `real-*` folders under the scan roots not covered by a source.
- `sidecars`: per sidecar, sha256 (LF) and pin, `pin_ok`.

## Attribute sidecar (`midigenesis.r6.prompt_attributes.v1`)

`{schema, rule_version, rule, prompt_set, source_file, source_sha256_lf, note, prompts: [{id, tempo, key_tonic,
mode, metre, genre}]}`; each attribute is null or `{value, source}` (key_tonic also `pc`); source is `text` or `hint`.
