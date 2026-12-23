# Data Model: MG-1458
- **BindingInput**: base, plan (optional), constraints, scope {tracks, fromBar, toBar (1-based inclusive)}, variants [(index, Composition)].
- **BindingConstraint**: `kind` (lock | plan_field | range), `detail`, `fromBar`, `toBar`.
- **NearPair**: `a`, `b` (indices, a < b), `share` (0..1), `bound` (strongest first), `text()`.
- Constants: kNearShare 0.10, kLockShare 0.50, kNarrowSpan 7.
