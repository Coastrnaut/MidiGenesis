# Data model: MG-283

- **Comparison**: a, b (1..128 chars, a != b), outcome (1 | 0 | -1), genre (0..64 chars), provenance (user | synthetic).
- **GenrePreference**: genre (1..64 chars), rating (-2..2; 0 = unset).
- **PreferenceStore**: comparisons (<= 100 000), genre ratings; export schema `midigenesis.preferences` v1 with keys schema, version, upload ("never"), note, comparisons, genres.
- **FitOptions**: l2 > 0 (default 0.1), maxIterations 1..1000 (100), tolerance > 0 (1e-10), minComparisons (20), minPerItem (2), genre filter.
- **PreferenceFit**: ranking [id, strength, standardError, low, high, comparisons], counts by provenance, iterations, converged, connected, sufficiency (none | insufficient | sufficient), reasons, dataLabel, logLikelihood.
- **CandidateRanking**: order [id, genre, strength, genreBonus, score], sufficiency, dataLabel, provisional.
