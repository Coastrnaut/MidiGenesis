# Data model: E43

- **CONSTRUCT_MAP**: {construct: [(metric id, direction)]} for the nine constructs of the planting library.
- **songs.json**: [{stratum H|M, song, status ok|excluded|inapplicable, pairs: {construct/metric: signed rho},
  value (mean signed rho - 0.8) or null}].
- **metrics.json**: [{stratum, construct, metric, direction, control bool, verdict holds|fails|undetermined|not_estimable,
  rho {estimate, interval}, median_song_rho, permutation_p, bh_p, auc {estimate, interval}, cliffs_delta, violations,
  dead_zones, leakage}].
- **levels-manifest-h.json**: {schema midigenesis.r6.construct_levels.v1, seeds, levels 6, constructs, songs,
  entries [{song_id (file stem), construct, eligible, planted [[per seed] per level], outputs_sha256}]}.
