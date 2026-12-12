# Contract: velocity curve, articulation, oracle (MG-1064)

| Function | Result | Errors |
|---|---|---|
| `applyVelocityCurve(Composition, VelocityCurve, ExpressionReport*)` | new Composition | dynamics.bad_curve, dynamics.bad_track, dynamics.locked_track, dynamics.zero_velocity |
| `applyArticulation(Composition, ArticulationRequest, ExpressionReport*)` | new Composition | articulation.bad_track, articulation.locked_track, articulation.bad_ratio, articulation.bad_overlap, articulation.bad_span |
| `articulationOracle(before notes, after notes, spanStart, spanEnd)` | vector of violations | none |

Notes are matched by id in the oracle (before/after of one track); unmatched ids are boundary drift.
