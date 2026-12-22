# Research: MG-3849

## R1 Reuse the harmonize command's key stretches
- Decision: call `keyStretches(played, firstBar, lastBar)` and `harmonizeStretches(...)`.
- Rationale: one rule for both features; `harmonizeStretches` returns `harmonizeMelody`'s exact result for one stretch, so
  single-key output is byte-identical; `keyStretches` gives the same key at the first played bar as the old loop
  (the last change at or before that bar, listed order kept by a stable sort).
- Alternatives: per-bar key lookup inside one harmonizer pass (rejected: chords could cross the change, and it would
  diverge from the harmonize command).

## R2 Byte-identity proof
- Decision: the new check recomputes the old path (`harmonizeMelody` in the key at the first played bar) for the
  single-key fixtures and compares the chords and the whole result JSON with the accompaniment.
- Alternatives: a stored golden (rejected: no golden exists for this function; recomputation is independent of the change).

## R3 Planted fault
- Decision: the check builds a single-key accompaniment over the two-key fixture (the old reading) and asserts the
  key-conformance check fails on it.
