# Research: MG-213 Transition specialist

## Decision 1: devices and detectors

- **Decision**: detect four devices at each boundary: a pickup, a fill, a general pause, and a harmonic connection
  (dominant, common tone or none). Each is an exact symbolic rule over the last bar before the boundary and the first
  beat after it.
- **Rationale**: in classical form theory (S017, Caplin), transitions and boundaries are marked by formal functions
  that create continuity or articulation across the seam. These include anacrustic pickups, liquidation and pauses,
  and dominant arrival. S060 (McAdams, Goodchild and Soden) treats boundary grouping as a matter of texture and
  timbre, and the catalog transition strategies already cite it. The thresholds are original defaults: one beat,
  1.5 x density, an energy jump of 0.3.
- **Alternatives**: audio novelty curves (rejected: out of scope for symbolic data; `form.boundary_novelty` from the
  metric registry is reported for context only).

## Decision 2: window regeneration that keeps the plan

- **Decision**: one transaction sets the transition engine, regenerates only the window bar, and restores the
  planned engine.
- **Rationale**: the `tr_*` strategies render a whole span whose last `window_bars` form the transition. Regenerating
  only the last bar takes the window part and leaves the body of the section untouched. Restoring the engine keeps the
  plan describing the rest of the part. A transaction cannot set `window_bars`, so the window is the catalog default
  of one bar.
- **Alternatives**: a plan revision with a section override (rejected: it would regenerate the whole section from the
  transition strategy's own body rule).

## Decision 3: out-of-range definition

- **Decision**: the plan REGISTER (when set), else the MG-211 instrument range; GM percussion keys 35..81 for rhythm
  tracks; no note may end after the score's end; window notes must stay inside the window.
- **Rationale**: these are the constraints the project already defines. The acceptance requires "no out-of-range
  events" to be measurable.

## Sources

S017, S060 (register). No copied fills, patterns or songs.
