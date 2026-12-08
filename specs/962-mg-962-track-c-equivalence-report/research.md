# Research: MG-962

## R1. Row facts copied, logs untouched
- Decision: the report row copies counts, inputs, failure paths and the log commit; the check validates rows.
- Rationale: 20 features wrote logs; normalising them would edit gated features' outputs; research compares at merge.
- Alternatives: parse every log (fragile across layouts).

## R2. Gate to MG-963
- Decision: `Report status: complete` requires the `Path-map commit:` line; MG-963's removal starts once the report has
  every row, a hex path-map commit and a passing check; `complete` gates the group's recording.
- Rationale: plan acceptance "path-map commit is named in the report before MG-963 starts"; oracles are git exports
  (`mg_evidence equiv export --old-rev`), so removing head files loses no proof.
- Alternatives: wait for research's deviation-log rows before any removal (stalls the group on a research-owned file).

## R5. Path-map rows committed by engineering
- Decision: append an MG-962 section to docs/lab/round6/experiments-path-map.md (precedent: MG-950..955 commits).
- Alternatives: hand the table to research only (leaves the `Path-map commit:` line empty and the removal blocked).

## R3. Unmigrated entries
- Decision: `deviation` row and MG-965 keeps the helpers the entry imports.
- Rationale: M-4: unproven means deviation; removal must never break an entry.

## R4. Shared proofs cited once
- Decision: stats parity and draw order (MG-898..MG-905), generator independence (I1, I3), pinned paths (MG-930,
  MG-947), condition (a) pinned behaviours; rows point to them.
