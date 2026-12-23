# Research: MG-2396

## R1 Collision rule
- Decision: copy the rule of `arrangement.register_collisions` (analysis.cpp: pitched = role not Drums and not Percussion;
  |pitch difference| <= 2 and time overlap `x.start < y.end && y.start < x.end`).
- Rationale: FR-001/FR-004 need the old route to match the metric's involved-note count; the test compares with
  `computeMetrics` detail text so drift is caught.
- Alternatives: call into analysis internals (not exported; would need an analysis.cpp edit, slot 4's area).

## R2 Bar of a collision
- Decision: the bar where the later of the two notes starts (`tickToBar(max(start)) + 1`).
- Rationale: the point where the clash begins; deterministic.

## R3 Where the declarations come from
- Decision: caller input (JSON list). MG-246 strategies are not changed.
- Rationale: stored projects and fixtures replay unchanged; the texture or person supplies the list.

## R4 CLI
- Decision: no CLI command in this feature; the text lines are the diagnose output, and wiring them into a command is a
  later split (reported to the lead).
