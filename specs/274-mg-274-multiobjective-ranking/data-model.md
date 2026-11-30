# Data model: MG-274

- **ObjectiveSense**: More, Less, Target.
- **Objective**: metricId (registered), sense, weight (>= 0, finite; default 1), low, high (Target only; 0 <= low <= high <= 1).
- **UnknownPolicy**: Incomparable (default), Pessimistic.
- **RankCandidate**: id (unique), metrics (MetricValue list; a missing id counts as unknown).
- **RankingOptions**: objectives (non-empty, unique metric ids), unknownPolicy, archiveSize (>= 1, default 5), archiveMinDistance (>= 0, default 0.05).
- **RankedCandidate**: index (input position), id, front (0-based), objectiveValues (optional per objective), unknownObjectives (metric ids), crowding (>= 0, infinity for boundary), preferenceScore (optional), knownWeightShare (0..1), rank (0-based position in the order), dominatedBy (count of candidates dominating it).
- **RankingResult**: ranked (rank order), fronts (input indices per front, each ascending), archive (input indices, rank order), policy name, note.

Errors: `ranking.no_objectives`, `ranking.unknown_metric`, `ranking.bad_options`.
