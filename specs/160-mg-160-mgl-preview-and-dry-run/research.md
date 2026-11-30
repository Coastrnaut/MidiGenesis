# Research: MG-160 MGL preview and dry run

## R-160-1 Dry run shares the real code path
- **Decision**: the transaction dry run executes the MG-159 operation functions with a flag that replaces generation by
  bookkeeping, instead of a second rule implementation.
- **Rationale**: "plan/apply" tools (e.g. infrastructure-as-code planners, `make -n`) are trusted only when the plan is derived
  from the same logic as the apply; separate re-implementations drift.

## R-160-2 Static compile stages only
- **Decision**: the plan preview runs validation, timeline, arrangement, harmony and motif resolution (all generator-free)
  and estimates generation with an explicit upper bound.
- **Rationale**: these stages are cheap and linear in plan size; generator cost depends on the engines.

## R-160-3 Upper bound of generated notes
- **Decision**: 32 notes per notated beat per engine cell, verified empirically against fixtures and random plans; labelled as a
  heuristic bound.
- **Rationale**: the registry confines engine output to the cell bars (MG-051) but does not bound density; a fixed generous
  bound keeps the estimate deterministic and cheap.

Provenance: standard techniques; nothing novel claimed; no external code or data.
