# Data model: RP-174

Chosen layout: files below `docs/lab/engineering/research/register/` (UTF-8, LF, final newline, indent 2).

- **Header** `header.json`: `{"schema_version": 2, "access_date", "description"}`; exactly one.
- **Source** `sources/S<3-4 digits>.json`: legacy fields in legacy order; `id` equals the file name; normalized DOI unique; version-free arXiv id unique; normalized title plus year unique (warning).
- **Feature-map entry** `feature-map/MG-<3 digits>.json`: `{"sources": [...], "rationale"}`; the key is the file name.
- **Excluded** `excluded.json`: list of `{"candidate", "reason"}`.
- JSON Lines alternative (replay only): one `{"kind": header|source|feature_map|excluded, ...}` record per line.
- **Finding**: `{"severity": "ERROR"|"WARNING", "rule": "<area>.<code>", "detail": str}`; text form `<severity> <rule>: <detail>`.
- **Replay row**: `{commit, bases, sources: {S0..S3: {conflict, paths, add_add?, new_findings?, new_errors?, ids_equal_resolution?, dup_ids?}}, md: {M0, M1: {conflict, new_errors?, new_findings?, crlf_mixed?}}}`; summary counts in `replay.json`.
