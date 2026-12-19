# Data model: MG-1888

| Entity | Fields / rules |
|--------|----------------|
| Rich reference | id `<style>_<v>` (original) or `<style>_<v>_<edit>`; style; split = source split; provenance names MG-1888 and the edit |
| StyleFit | fit (TargetFit), source ("calibrated" or "advisory"), degenerate (bool), target (optional band) |

Degenerate: `sufficient && high - low <= 2 * kCalibrationBandMargin + 1e-9` (MG-627 rule, unchanged).
