# Data model: MG-227

- **HarmonySpan**: `start`, `end` (ticks, end > start, contiguous with the next span), `roman` (label, e.g. "V7", "bVI", "V7/V"), `root` (pitch class), `pcs` (pitch classes, root first), `bass` (pitch class: root, or the pedal), `borrowed` (modal interchange only).
- **HarmonicMap**: `std::vector<HarmonySpan>` covering [span start, span end).
- **Errors**: `harmony.no_harmony`, `harmony.infeasible`, `harmony.unknown_strategy` (map API with an unknown id).
