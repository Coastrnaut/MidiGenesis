# Research: MG-1062

## R1 Where the motif comes from
- Decision: the hook is the track's own notes of MG-1061's before window (the bar before the region).
- Rationale: reuses the read-only context; no new reading outside the declared window.
- Alternatives: a user-picked motif id (rejected: needs UI and motif registry, F21 scope).

## R2 Variation, not copy
- Decision: keep rhythm and pitch steps, anchor at the generator's first pitch (so the seed changes the transposition).
- Alternatives: exact copy (rejected: AC03 asks for changed authorized notes).

## R3 Conflict policy
- Decision: whole-motif octave shift is the only allowed adjustment (keeps the relation); anything else is a typed
  refusal `regen.context_conflict`; register folding of non-motif notes is compliance, not relaxation.
- Alternatives: drop out-of-register motif notes (rejected: silent relaxation of the motif).

## R4 Fair arms in the kit
- Decision: two registry rows sharing one function with a context flag; same fixture, region, track, strategy, seed.
- Rationale: MG-1043 registry rows are fixed native functions; pairing by brief seed is already the kit's design unit.
