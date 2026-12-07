# Contract: `studio lab check-set` and `studio validity levels --summary rho`

## studio lab check-set
`studio lab check-set --manifest M (--regenerate-from levels:DIR|e06-cases|e60-cases | --recorded LIST) [--frozen F] --json`

- `--regenerate-from e06-cases|e60-cases`: M is the frozen cases.json; compared with the in-core make_cases().
- `--regenerate-from levels:DIR` or `--recorded LIST`: M is the level manifest; F defaults to `frozen.json` beside M.
- Result schema `mg.studio.check_set/1`: {kind, outcome, matches, expected_sha256, actual_sha256, regenerated_sha256,
  compared, differing, differing_entries, reason?}.
- Outcomes (exit 0): `matches`, `differs` (cases), `level_set_mismatch` (levels), `manifest_not_frozen` (levels).
- Exits: 2 `studio.usage.check_set` (no manifest, unknown source, both or neither of --regenerate-from/--recorded,
  --recorded with a case kind, levels:DIR without a folder); 3 `studio.io.check_set` (a file or folder missing or
  unreadable); 4 `studio.parse.check_set` (not JSON); 5 `studio.validation.check_set` (an MGL song that does not
  compile, a wrong list shape).
- No song; side effect read; no absolute path in the result (entries are song/construct or case ids).

## studio validity levels --summary rho
`studio validity levels --summary rho --recorded LIST [--stratum S] [--min-clusters N] --json`

- Result schema `mg.studio.levels_summary/1`: {stratum, threshold 0.8, min_clusters, songs, metrics, controls,
  verdicts, void, outcome `summarised`|`void`}.
- Exits: 2 `studio.usage.levels_summary` (summary other than rho, no --recorded, N not an integer >= 2); 3
  `studio.io.levels_summary`; 4 `studio.parse.levels_summary`; 5 `studio.validation.levels_summary` (list shape).
- Without `--summary`, `validity levels` is unchanged and still needs a song (`studio.usage.song`).
