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

- Decision: the S-2 hand table states a base of N_base 40 and N_scope 10, but the planted `g/base.hex` held 12 tuples
  (lead 8, pad 4) and the old lock files supplied 40 and 10 as inputs. The base's pad track now holds 32 notes (22 before
  the scope region, 10 in it), so the file itself gives 40 and 10; the outputs and fault files that copied the old pad
  carry the same new pad (the scope fault files keep their one planted note). Every typed expected value stays; the
  pinned fixture hashes in `verify/midi.sha256` change for the 18 rebuilt files. The lock files state the scope track
  `pad` and three checks the outputs meet (program 48, pitch range 48-60, 2 bars); G19's planted failing check is now a
  real one (pitch range 48-59 against the output's key 60), not a typed `pass: false`.
- Alternatives: retyping G17/G19/G20 E and the invalid row from the 12-tuple file (rejected: it changes research's
  table values).
