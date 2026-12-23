# Data model: MG-1875

- VariedRepeatRequest: songId (string), variedFraction (double, 0..1), seed (uint64).
- Label (planted-labels schema, class copy): transform `varied_repeat`; params.varied_fraction (requested), params.repeat_notes N, params.varied_notes V, params.achieved_fraction V/N (number); changes.varied_notes: list of {before, after} notes (track, start, duration, pitch, velocity); the transplant fields (source, occurrences, removed/added notes, chords) kept.
