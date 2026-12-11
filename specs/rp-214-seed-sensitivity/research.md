# Research: RP-214

## D1. Fixed plans, varied compile seed
- Decision: Spread measures the offline compile only, so the plan text is held fixed and only the seed changes.
- Alternatives: Regenerating plans with the provider (rejected: paid, and that is E09/T-lane territory).

## D2. SD with median and P90 summary
- Decision: Simple, unit-preserving, robust summary across plans; at least 5 values per plan.
- Alternatives: ICC (rejected: E09 already reports ICC; this feature is the residue).

## D3. Strata never pooled
- Decision: Dev, MIDI frozen, MIDI optimised each have their own table and binary.
- Alternatives: One pooled table (rejected: steer12-6 §2 item 6).

