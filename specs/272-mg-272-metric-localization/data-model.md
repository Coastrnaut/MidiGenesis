# Data model: MG-272

- **SliceKind**: Bar, Track, Phrase (ranking order).
- **MetricSlice**: kind, index (bar number, track index or phrase number), label ("bar 5", track name, "phrase 2"), startBar, endBar (exclusive), startTick, endTick, track (-1 unless kind Track), unknown, value (normalized), raw, confidence, explanation, deviation (value - typical of its kind; 0 when unknown or no typical), noteIds (track order, then onset order).
- **LocalizationOptions**: kinds (default all three, non-empty), flagThreshold (default 0.15, > 0).
- **FlaggedSlice**: index into slices, confidence (= slice confidence x min(1, |deviation| / (2 x threshold))), suggestion text.
- **MetricLocalization**: metricId, global (MetricValue of the whole piece from the registry), typical value per kind (optional), slices (kind order, then index), flagged (rank order), note ("advisory; nothing was changed").

Errors: `localization.unknown_metric`, `localization.unsupported_family`, `localization.bad_options`.
