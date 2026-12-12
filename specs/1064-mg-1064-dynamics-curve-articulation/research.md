# Research: MG-1064

1. **Curve form.** Decision: breakpoints (tick, factor 0.25..2.0), linear interpolation, held outside. Rationale:
   simplest exact hand values; a multiplicative factor keeps the existing accent pattern (relative dynamics) inside a
   contour. Alternative: absolute target velocities (rejected: flattens accents).
2. **Zero velocity.** Decision: refuse. Rationale: velocity 0 note-on is a note-off in SMF; scaling it would hide
   the misuse. Alternative: clamp to 1 silently (rejected: no silent rewrite).
3. **Legato overlap policy.** Decision: extend to the next distinct onset + overlap (0..60 ticks), but never past the
   next same-pitch onset and never past the span end. Rationale: overlapping equal pitches produce a note-on before
   the previous note-off on one key (hanging note risk in many receivers); a small overlap between different pitches
   is the usual legato rendering. Alternative: no overlap at all (kept as overlap 0).
4. **Staccato.** Decision: duration x ratio, ratio (0, 1], at least 1 tick. Alternative: fixed length (rejected).
5. **Oracle placement.** Decision: analysis layer, separate code path (sorted sweep per pitch). Rationale: reusable by
   MG-1066/1067 and independent of the transform code.
