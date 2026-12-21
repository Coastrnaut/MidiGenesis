# Research: MG-1130

## R1. Algorithm source

- Decision: the rules are MG-1102 FR-008/FR-009 and the oracle's written protocol (PROTOCOL.md), implemented again in
  the product on the product's own tuples; the oracle's code is read for nothing (independence, MG-1102 R1-R7).
- Rationale: S11-8 asks for agreement between two independent computations; copying the oracle would defeat it.

## R2. Key method

- Decision: `mg::analysis::estimateKeyWith` with KK profile, `NotesOnly`, `Count` input, bass weight 1, on a
  composition holding only the scope notes; pass iff defined, not tied, and equal to (tonic, mode).
- Rationale: MG-1049's oracle computes the KK Pearson correlation on pitch-class counts; the product estimate with
  these options is the same definition (definitions section 12.1, D7 ties). G21a-d give the check.
- Alternatives: the shipped mode (reads the chord map; wrong input), duration input (G21 goldens are counts).

## R3. Bars

- Decision: bar length from the base's first time signature (4/4 when none), N bars = (end - start) / bar length; a
  remainder refuses the file (the oracle refuses such a case).

## R4. Inputs refused

- Decision: `N_base`, `N_scope` at the top level and `pass` in a check are refused with `locks_invalid`, naming the
  field and MG-1130.
- Rationale: "kit check stops taking them as inputs"; silently ignoring them could hide a stale writer.

## R5. Kit fixtures

- Decision: the S-2 fixtures get the scope track and three checks whose targets the hand table's outputs meet (the
  table says all three pass); the S-1 T-tables have no scope. Values typed from the tables stay.
