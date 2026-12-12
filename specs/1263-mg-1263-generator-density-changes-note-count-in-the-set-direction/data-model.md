# Data model: MG-1263

- `density_level` (strategy parameter): number 0..1, default -1 (below 0 = off), opt-in (never sampled by the discovery lab), declared
  by contour_ascending, contour_descending, contour_arch, contour_inverted_arch, contour_wave, contour_flat.
- PhraseSpec gains `densityLevel` (double, default -1 = off); `notesPerBeat` unchanged.
