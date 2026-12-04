# Contract: holdout-authoring.json

Path: `.autonomy/evidence/MG-649/holdout-authoring.json`.

| Key | Type | Rule |
|---|---|---|
| format | string | `midigenesis.r6.holdout_authoring.v1` |
| feature | string | `MG-649` |
| r6 | string | `R6-245` |
| model_id | string | non-empty; the authoring model id |
| date | string | ISO date `YYYY-MM-DD` |
| files_read | array of strings | non-empty; repository-relative posix paths (a prompts.md entry is annotated with the parts read); none matches an instrument path |
| instrument_paths_rule | string | the FR-007 definition |
| holdout_root | string | `out/r6-holdout` (relative to the main checkout) |
| counts | object | `{briefs: 30, sidecars: 30, songs: 12}` |
| sealed_sha256_file | string | `tests/fixtures/r6/holdout/sealed.sha256` |
| set_sha256 | string | equals the set line of the hash file |
| git_blob_ids | array of strings | 72 git blob ids (40 lowercase hex) of the holdout files, sorted; used by the repository scan; must equal the files' blob ids when the shared directory exists |
| verification | object | `{files_hashed: 72, mismatches: 0, sidecars_valid: 30}` |
| provenance | string | written for the project by the feature agent; no copied music; no artist imitation |
| network | object | `{outbound_connections: 0, cost_usd: 0}` |

Instrument path (spec FR-007): starts with `scripts/r6/`, `src/analysis/`, `src/evolution/`, or `tests/fixtures/r6/` (except `tests/fixtures/r6/holdout/` and `tests/fixtures/r6/brief-targets.schema.json`); equals `docs/lab/round6/experiments-r6.md`; or starts with `src/` and contains `metric`, `adherence` or `theory`.
