# Data Model: MG-3478

## Result (RUN/<folder>/result.json, read only)
- `weight`: string; `census`, `check`, `by_construction` exempt; anything else, or absent, not exempt.
- `outcome`: `not_run` / `not_estimable` need `reason` (unchanged); any other outcome is a ran result.
- `primary.interval`, `primary.mde`: required for a ran, non-exempt result (unchanged messages
  "<entry>: result without interval", "<entry>: result without MDE").

## Self-check line `results_complete` (unchanged shape)
- `status` pass/fail, `detail` "<n> entries complete" or the joined problems.
