# Research: MG-2382

## R1 Range
- Decision: the union of `ws::changedRange(base, on)` and `ws::changedRange(base, off)` (ticks), reported as bars of 4/4 at
  the song's PPQ when the song has one meter, else as ticks. Rationale: the same range rule the studio's harmony warning
  uses. Alternative: whole song (rejected: a change elsewhere would mask the target region).

## R2 Identity
- Decision: notes inside the range (start in [begin, end)) as tuples (track name, pitch, start, duration, velocity), sorted;
  equal lists = identical. Added/removed per arm = multiset difference against the base's notes in the range.

## R3 Arms
- Decision: two ComposerSessionPanel runs over fresh documents, StartParams useTools true/false via the service's
  startFromPlanText; approve row of the first Staged proposal; compare `state()->current()->project.score`.
- Note: offline, the native coordinator sends no tool definitions either way, so the fixture is expected to give
  "identical: yes" - exactly the case where counting tool activity would mislead.

## R4 Planted variants
- AC-1: MG-221's passed report = the panel's tool-call count / log only; an oracle that needs the identical verdict and
  range fails on it.
- AC-2: each of the six contracts planted wrong in a copy of the observed values; the check names it.
- AC-3: a reproduction of a dropping cancel (reject every staged proposal after cancel) fails the pending oracle.
