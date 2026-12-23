# Data Model: MG-2420

- **DirectionReading**: metric, perturbation, stated (up|down|unchanged|none stated), observed (up|down|unchanged), agree (bool; false when stated is "none stated").
- **StratifiedRanking**: outcome, strata (prompt ids used), excluded (prompt ids with < 2 valued arms), arms[{arm, meanRank, strata}], order (arm ids), pooledOrder (copy of the MG-287 ranking).
- **PerTrackReading**: metric, combined (registry value), tracks[{track, name, value | unknown, reason}].
- **ValidityExtension**: directions[], stratified[], perTrack[].
