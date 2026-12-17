# Research: MG-3613 · F06 profile revalidation

## R1. Lanes
- Decision: four synthetic lanes from fixed generators (lead contour_arch, the first bass_ style, the first comp_ style,
  the first drums_ style) in the D minor fixture context.
- Rationale: covers pitched monophonic, bass, polyphonic and percussion roles without private material.
- Alternatives considered: private song lanes (rejected: not reproducible in CI, private data).

## R2. No-op kinds
- Decision: "no matching event or pulse" and two "role or instrument mismatch" kinds; field lock and rounded-away
  change recorded as not exercised.
- Rationale: locks are applied by the chart layer (chart_writer.cpp), not the editor; no editor reports a rounded-away
  change, so claiming either would be unsupported.

## R3. MG-3605 comparison
- Decision: count-level (175 / 47); per-profile differences declared not comparable.
- Rationale: no per-profile MG-3605 table exists.

## R4. Contract
- Decision: changed fields must be inside declared fields; attack identity preserved (no added, removed, duplicated);
  each run repeated and compared by output SHA-256.
