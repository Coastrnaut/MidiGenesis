# Data model: MG-3385

- ConstraintSet.meterSource: "" (no metre), "explicit" (digits), "inherited" (genre word).
- ConstraintSet.proseDurationSeconds / proseDurationText: the first number-word length ("two-minute").
- SongPlan.sources: map control -> source; controls "meter", "length"; sources "explicit", "inherited", "default". JSON "sources" object, written only when non-empty; on load every key must be a control and every value a source, else `plan.sources`.
