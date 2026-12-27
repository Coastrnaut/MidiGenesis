# Data model: mg.album.continuity/1

- ContinuityRow: metric (one of pitch_jump, density_step, harmonic_continuity, cadence_at_boundary, closing_long_note,
  closing_tonic, key_distance_fifths, key_profile_distance, tempo_ratio), value (number or null; mean over the album
  order's joins), joins (joins with a value), percentile (number or null), controls (controls with a defined value).
- ContinuityReport: schema, method (exhaustive | sampled | none), orders (controls walked), seed (sampled only), order
  (album order of the measured track ids), metrics (rows in the order above), not_measured (track ids), statement.
- Rules: method none and null percentiles with fewer than two measured tracks.
