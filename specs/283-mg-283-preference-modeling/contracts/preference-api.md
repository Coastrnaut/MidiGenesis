# Contract: preference API (mg::pref)

- `Result<PreferenceFit> fitBradleyTerry(comparisons, FitOptions)` — `pref.bad_options`, `pref.bad_comparison`, `pref.too_large`.
- `double preferenceProbability(fit, a, b)` (0.5 for unknown items); `Json fitToJson(fit)`.
- `PreferenceStore`: `addComparison`, `setGenrePreference` (`pref.bad_genre`), `importListeningSession`, `genrePreferences`, `genreRating`, `reset`, `resetGenre`, `exportJson`, `importJson` (`pref.bad_store`), `saveLocal`, `loadLocal`.
- `CandidateRanking rankCandidates(fit, idAndGenre, store, genreWeight = 0.25)`.
- `std::vector<Comparison> syntheticComparisons(trueStrengths, n, seed, genre)` (provenance always synthetic).
