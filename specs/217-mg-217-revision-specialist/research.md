# Research: MG-217 Revision specialist

## Decision 1: The minimal patch is a window regeneration with the planned engine

- **Decision**: one `regenerate_phrase` of one track over the finding's bars, engine unchanged, new seed.
- **Rationale**: smallest typed change the MGL transaction model offers (MG-159); keeps the plan, the generator choice
  and every other note; the lock invariant and the transaction's own lock refusal protect locked material.
- **Alternatives**: engine swaps (larger intent change; the specialists own those), note-level edits (no typed
  transaction; would bypass generator provenance), plan revisions (recompile risk).

## Decision 2: Accept only measured improvement without guarded regression

- **Decision**: the finding's own deviation must shrink on re-measurement, and no guarded objective may drop beyond
  the tolerance; both reasons are recorded for every rejection.
- **Rationale**: "reject score regressions per constraints"; the objectives are the user's constraints on the MG-274
  scale, so the check is explicit and reproducible.

## Decision 3: Compare variants by Pareto fronts

- **Decision**: MG-274 ranking (non-dominated fronts, preference inside a front) over the guarded objectives.
- **Rationale**: variants trade objectives off; a front avoids hiding a trade-off behind a single weighted score
  (S111 as cited by MG-274).

## Decision 4: Skip rather than force

- **Decision**: track-wide findings, locked or protected material, section-crossing windows and tracks without an
  engine are skipped with reasons.
- **Rationale**: protecting user intent outranks coverage; skipped findings remain visible.
