# Research: MG-962

## R1. Row facts copied, logs untouched
- Decision: the report row copies counts, inputs, failure paths and the log commit; the check validates rows.
- Rationale: 20 features wrote logs; normalising them would edit gated features' outputs; research compares at merge.
- Alternatives: parse every log (fragile across layouts).

## R2. Gate to MG-963
- Decision: `Report status: complete` requires the `Path-map commit:` line; MG-963's tasks start by checking it.
- Rationale: plan acceptance "research's path-map commit is named in the report before MG-963 starts".

## R3. Unmigrated entries
- Decision: `deviation` row and MG-965 keeps the helpers the entry imports.
- Rationale: M-4: unproven means deviation; removal must never break an entry.

## R4. Shared proofs cited once
- Decision: stats parity and draw order (MG-898..MG-905), generator independence (I1, I3), pinned paths (MG-930,
  MG-947), condition (a) pinned behaviours; rows point to them.
