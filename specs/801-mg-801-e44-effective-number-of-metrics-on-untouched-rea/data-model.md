# Data model: E44 (MG-801)

- **Realisation**: `song` (file stem), `seed`, `piece_sha256`, `values` {metric: float or null}, `status`
  (`observed` | `excluded`), `reason` (exclusion only: timeout or crash exit code).
- **Matrix block**: `metrics` (kept, sorted), `excluded` [{metric, reason, unknown_share}], `n_realisations`,
  `n_songs`, `eigenvalues` (largest first), `participation_ratio`, `kaiser`, `components_80`, `components_90`,
  `clusters` (lists at |rho| >= 0.8), `partners` {metric: [metrics with |rho| >= 0.8]}.
- **Control**: `metric`, `rho`, `clustered` (bool), `holds` (bool).
- **Null**: `shuffles`, `median`, `p2_5`, `p97_5`, `seed`.
- **Stability**: per seed {`seed`, `n`, `clusters`, `rand_index`}.
- **Stratum**: `status` (`observed` | `not_estimable`), `missing_sources`, `n_plans`, `label` ("recorded LLM plans,
  re-realised once; plans X8 already analysed"), matrix block (no interval).

Validation: a realisation is excluded only for a technical failure; values are never imputed; a metric with unknown
share above 0.2 or constant is excluded from the matrix and listed.
