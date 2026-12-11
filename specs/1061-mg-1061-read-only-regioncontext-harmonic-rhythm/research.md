# Research: MG-1061

## R1 Window size
- Decision: one bar each side, clamped to the song.
- Rationale: R8F15 "minimal neighboring"; enough for a pickup and a cadence; bounded read.
- Alternatives: a phrase-length window (needs phrase detection, out of scope).

## R2 How the context changes notes
- Decision: post-process the basic fresh notes (entry delay/drop, last-note retarget) instead of passing context into
  engines.
- Rationale: "use current generator family, no elaborate search"; engines stay unchanged, so the two arms differ only
  by the context step (fair comparison in MG-1062).
- Alternatives: per-engine context inputs (touches every engine; not a minimal read).

## R3 Diagnostic as a separate function
- Decision: `joinDiagnostic(song, scope, track)` independent of regeneration.
- Rationale: clarified; MG-1062 measures any arm or a hand-made edit the same way.

## R4 Beat length
- Decision: 4 * PPQ / denominator of the signature at the scope end.
- Rationale: clarified; matches the time map's beat definition (MG-1054 positions use the same rule).
