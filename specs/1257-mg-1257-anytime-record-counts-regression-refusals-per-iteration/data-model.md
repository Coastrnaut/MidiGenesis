# Data Model: MG-1257

## AnytimeRecord (autonomy_loop.h)
- `regressionsRefused` (int >= 0): re-check steps of the record's iteration with code `orch.recheck.broken`; 0 for iteration 0.
- JSON key `regressions_refused` (integer), in `AnytimeRecord::toJson` and in each studio curve point.
