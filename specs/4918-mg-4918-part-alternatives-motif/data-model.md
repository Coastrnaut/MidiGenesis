# Data model: MG-4918

- **AlternativesRequest** (library request): gains `motif` (yes/no, default no), `registerLow` and `registerHigh`
  (optional whole numbers; unset = no register). Passed unchanged to the region regeneration's spec.
- **Version row** (CLI output): unchanged (seed, notes removed and added, event hash, candidate ids).
- Validation: done by the library (context arm required; 0 <= low <= high <= 127, both or neither).
