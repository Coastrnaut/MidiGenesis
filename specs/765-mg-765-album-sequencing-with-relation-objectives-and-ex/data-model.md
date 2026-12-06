# Data model: Album sequencing (MG-765)

- **SeqTrack**: id, song (nullptr = not measured), energy (planned, optional).
- **OrderObjective**: violations (relation, seam, profile parts), seam_distance (>= 0), order (track ids).
- **SeqReport**: schema `mg.album.sequence/1`, method (`exhaustive`|`sampled`|`none`), orders, seed (sampled only),
  profile (`none` or id), plan_source, chosen (OrderObjective + percentile), current (OrderObjective + percentile),
  distribution (violations -> count), curves (position, track, energy|null, tempo|null, density, register|null),
  not_measured, statement.
- Validation: percentile in [0, 100] or null when orders <= 1; deterministic order of every list.
