# Data model: MG-786

## Registry (`midigenesis.r6.evidence_registry.v1`)
`experiments_sha256` (LF sha256 of experiments-r6.md at generation), `entries[]`:
| Field | Rule |
|---|---|
| id | `Exx`, preregistered, unique |
| r6, feature | owning R6 id and MG id (id-map.json) |
| cost | Index cost column (`offline` for every Round 6 entry) |
| entry_sha256 | Index sha256 |
| runner | runner arguments, `["Exx"]` |
| studio_steps | `Studio steps (owning feature)` of the feature's prompt, else [] |
| inputs, outputs | repository paths (fixture manifest; holdout for E43/E63; results/E-NN/) |
| depends_on, depends_reason | curated; acyclic; known ids |
No key `arm`/`arms`: optional-extension arms are never registry content.

## Plan (`midigenesis.r6.evidence_plan.v1`)
`registry_sha256`, `order[]`, `entries[]` {id, decision (`run`|`reuse`|`not_run`|`blocked`|`entry_hash_mismatch`),
reason, depends_on, reuse (matched key values or the first differing field)}. No timestamp, no absolute path.

## Summary (`midigenesis.r6.evidence_summary.v1`)
`run_id`, `outcome`, `mode` (`dry`|`dev`|`registered`), `entries[]` {id, status (`reused`|`ran`|`not_run`|`failed`|
`blocked_by`|`entry_hash_mismatch`), reason, blocked_by[], runner_exit, result_outcome, manifest_sha256, songs}.
Status transitions: planned -> one terminal status; exactly one per registered entry.
