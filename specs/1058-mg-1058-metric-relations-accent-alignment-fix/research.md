# Research: MG-1058

## R1 Correct relation
- **Decision**: known-change "does not move away from 0.5": with d' = rounding(0.82 v_on) - rounding(0.82 v_off) the
  value is 0.5 + d'/64 clamped; |d'| <= |d| for both roundings on integer velocities, so |value - 0.5| never increases.
- **Rationale**: holds on A1 (0.875 → 0.796875 / 0.8125), A3 (1.0 → 1.0), A4 (0.5 → 0.5).
- **Alternatives**: equivariant map 0.5 + 0.82 (x - 0.5) (fails on rounding and clamping; rejected); widening the
  tolerance (hides the effect; rejected).

## R2 Rows using mg287_vel_acc
- **Decision**: only the accent_alignment row uses it (grep: dictionary entry plus one row); the key stays in the
  dictionary only if another row uses it, else it is removed and the new key replaces it.

## R3 Zero-weight targets
- **Decision**: check every profile of `genreWeightProfiles()` and `presetWeightProfiles()`: each target key must have
  weight > 0; remove progressive_trance's `rhythm.syncopation` target. A planted profile (built in the test) with a
  zero-weight target must be refused by the same check function.
- **Rationale**: targets apply only inside the weight loop (R12 §3.4), so removal changes no value.

## R4 Table hash
- **Decision**: the check prints the old and new table sha256 once (`relation_table_sha256 old=... new=...`) for the
  lead's E41 deviation note.
