# Research: Rhythm guide, swing and kick/bass accents (MG-1063)

1. **Seam location.** Decision: composition-level branch in composeSong behind an explicit flag. Rationale: only the
   role loop holds drum and bass notes; a registry adapter would need every registry caller to supply a guide.
   Alternatives: extend StrategyInput with other-role events (rejected: changes a struct used by 300+ strategies and
   every registry path; risks default bytes); feed kicks to contraryBass (rejected by the master plan: pitch algorithm).
2. **Guide representation.** Decision: value type (span + sorted onsets), built and consumed in one call. Rationale:
   no dangling views; trivially immutable. Alternative: pointer/view into the drum track (rejected: lifetime).
3. **Accent rule.** Decision: onset on a beat of the time map, or velocity >= 100. Rationale: the drum generator's
   main kicks land on beats with high velocity; ghost kicks are off-beat and softer. Alternative: velocity only
   (rejected: velocities are energy-scaled per section).
4. **Swing.** Decision: off-beat eighth (beat/2 into a beat) moves to round(beat x ratio), ratio 0.5..0.75
   (0.5 straight, 2/3 triplet swing, 0.75 dotted). Rationale: standard swing-ratio definition (Friberg and
   Sundström 2002 describe swing ratios on this scale); simple hand tables. Alternative: reuse the groove template
   "swing_8th" (kept unchanged; it is a percentage of a grid step, not an exact ratio, and its outputs are pinned).
5. **Humanization in the coordinated route.** Decision: bass timing humanization off (velocity/gate kept); groove
   kept for both tracks. Rationale: equal onsets move equally under the position-only groove; random timing offsets
   would defeat the lock. Alternative: snap back after humanize (rejected: index mapping after re-sort is fragile).
6. **Registry.** Decision: `bi_kick_guided` is a versioned operation id, not a registry strategy in this slice.
   Rationale: registry runs have no guide; adding a strategy changes catalog counts and pinned listings. MG-1068
   recipes reach it through the coordinated flag.
7. **Default parity evidence.** Decision: SHA-256 of `writeSmf(compositionToSmf(c))` for 5 presets x 2 seeds, captured
   with the test's `--print-baseline` mode on this branch before song.cpp is edited, pinned in the test source.
