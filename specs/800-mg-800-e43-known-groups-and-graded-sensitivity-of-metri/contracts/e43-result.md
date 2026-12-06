# Contract: E43 result (result.json via the runner)

- `outcome`: support | null | contrary | not_estimable (FR-005); `reason` when not support.
- `primary`: metric, stratum "H", estimate (Hodges-Lehmann shift), interval (bootstrap 95%), p_raw (one-sided,
  values above 0), method (wilcoxon_signed_rank_exact | sign_test), n_units, zeros, mde, mde_unit, song_values.
- `secondary`: strata {H, M: {status, songs, metrics_holding, failing, undetermined}}, controls, agreement,
  level_set {frozen_sha256, regenerated_matches, differing}, h_manifest_sha256, construct_map, redteam {RT-C15-2,
  RT-C16-1}, excluded.
- `coverage`: one row per (stratum, song) {id, status}.
