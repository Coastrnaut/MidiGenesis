# Research: MG-766

## R1 Where the boundary step runs
- Decision: a generator function in the transition family's source, called by the MGL compiler per transition ENGINE
  cell after MG-673's cadence step, at MG-760's call site.
- Rationale: the compiler owns the FormCue and the cell span; a new engine parameter would change the catalog and
  every transition engine's hash (same reasoning as MG-760 R1).
- Alternatives: new engine ids (rejected: the mode must apply to the plan's own engines, selected by flag); a
  `boundary` parameter on each tr_* strategy (rejected: catalog change, not opt-in by one flag).

## R2 Pickup and fill
- Decision: pickup = last note of the last bar moved to a scale step next to the arrival root and held to the
  boundary; fill = non-decreasing velocity in the last bar.
- Rationale: approach tones by step into the next downbeat and crescendo fills are general transition devices
  (McAdams, Goodchild and Soden 2022, already cited by the MG-249 strategies); both use plan data only and add no
  onset, so no RNG and no density change.
- Alternatives: adding fill notes (rejected: changes density by definition, seam contract limit m5, and needs RNG);
  aiming at a cadence target (rejected: a cadence span ending at the boundary already shapes that bar; the pickup is
  skipped there).

## R3 Interaction with MG-760
- Decision: transition cells get only the pickup; MG-760's close applies to the other lead cells.
- Rationale: a tonic held to the boundary and an approach tone into the boundary contradict each other; one family
  per feature (Clarifications Q2, Q4).

## R4 Held-out check and rule set
- Decision: a CMake script (two tiers, include isolation, one planted self-test per pattern, existence check); the
  rule set compared with `e29HeldOutGuardIds()` in the core test.
- Rationale: C++/CMake tooling rule; MG-756 red team M1-M3; the guard set comes from the product API, so it cannot
  drift from MG-758's definition.

## R5 Engine path, cue reads
- Decision: read `FormCue.sectionIndex/sectionCount/cadences`, `ctx.chordAt(cellEnd)`, `ctx.scale()`, `ctx.key`.
- Rationale: all plan data; none is a held-out measure (the declared chord map is not the realised-notes labeller).
