# Research: MG-1066

1. **Caller audit of the song engine.** The role loop computes a register lane (instrument range narrowed by the
   orchestration lane), builds the strategy input (energy, energy_velocity, density, role parameters), runs the engine
   with fallback on `<track>#<si>`, scales velocity by 0.75 + 0.35 x energy, then applies tension, theme recurrence,
   orchestration, template filtering, groove, humanize, clamp, channels and ids. Decision: share the lane, input and
   velocity steps (pure functions); keep tension/theme/orchestration/groove/humanize in the engine only (they would
   move protected notes or invent material). The F18 coordinated branch stays in the engine loop.
2. **Harmony.** Decision: the source's chords tiled every 8 bars. Alternative: the engine's grammar step (rejected: it
   would replace the source harmony, the thing the person wrote).
3. **Transitions.** Decision: reuse `generateTransition` (fill into Drums, pickup into a Transitions track), window of
   4 beats before the boundary. Alternative: riser/bridge kinds (deferred; same mechanism).
4. **Baseline.** Decision: three arms (repeat_only, existing, proposed) with SMF hash, bars, roles per section and
   diagnosis count; no winner and one seed (R8F17-AC06). The comparison kit (MG-1044) consumes the MIDI later.
5. **Repeat-only detection.** Decision: note-for-note equality with the repeat_only arm (ids and locks ignored) and no
   generated notes; cheap and exact.
