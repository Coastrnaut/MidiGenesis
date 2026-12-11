# Contract: additive drum unit and accents (MG-1065)

| Function | Result | Errors |
|---|---|---|
| `additiveDrumPattern(AdditiveDrumSpec, TimeMap)` | notes sorted by start then pitch | gen.bad_meter, rhythm.meter_mismatch, rhythm.bad_span |
| `applyAdditiveAccents(notes, groups, unit, TimeMap, accent = 24)` | notes (same order) | gen.bad_meter, rhythm.meter_mismatch, rhythm.bad_accent, rhythm.bad_tick (a note before tick 0) |
