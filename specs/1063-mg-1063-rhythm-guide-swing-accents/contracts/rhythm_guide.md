# Contract: rhythm guide, guided bass, swing, relationship (MG-1063)

All functions are pure, deterministic and Qt-free; they return `Result<T>` with the named error codes.

| Function (mg::gen / mg::analysis) | Input | Output / errors |
|---|---|---|
| `makeRhythmGuide(notes, timeMap, spanStart, spanEnd)` | any notes (kick pitches 35/36 used) | RhythmGuide / `rhythm_guide.bad_span`, `.bad_tick`, `.empty` |
| `guidedBass(guide, StrategyInput, controls, rng)` | guide over the input span | notes / `rhythm_guide.bad_control`, `rhythm_guide.span_mismatch`, `bass_interaction.infeasible` (bars < 2 or register < 15) |
| `swingNotes(notes, timeMap, ratio)` | notes, ratio 0.5..0.75 | notes / `rhythm.swing_ratio`, `rhythm.bad_tick` |
| `kickBassRelationship(c, kickTrack, bassTrack, spanStart, spanEnd)` | composition | KickBassRelationship (never fails; empty tracks give zero counts) |
| `composeSong(req)` with `coordinatedKickBass` | request | as today; flag off = exact old route |

Finding codes: `rhythm.accent_displaced` (hard, violated; extra: `distance_ticks`), `rhythm.identical_rhythm`
(advisory; extra: `onsets`). Locations use MG-1054 `locateNotes`.
