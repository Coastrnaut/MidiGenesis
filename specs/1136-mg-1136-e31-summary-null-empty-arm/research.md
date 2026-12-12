# Research: MG-1136

## R1 Where 0 is written for an empty arm
- Decision: the five `meanOr0` calls at e31.cpp (conformance relations_pass and duplicate_flags_per_album per arm;
  order_percentile B, C, A; evaluations_used A) are the only sites (b63 P3 evidence, `git grep meanOr0`).
- Rationale: b63 lists them at 3190b5597; the same lines exist at a83bbcbd9.

## R2 Byte identity
- Decision: the non-empty path calls the same `xs::mean` and wraps the double the same way; the canonical writer sorts
  keys, so an absent `no_source` key leaves the bytes unchanged.
- Alternatives: `n` beside every mean (b63) - rejected, changes bytes of arms with values (spec Clarifications).

## R3 Missing `evaluations`
- Decision: unchanged (counted 0) in this feature; moves with MG-1138.

## R4 Migration equivalence test (research.r7_equiv_e31)
- Decision: the old Python oracle writes 0 for an empty arm; where its comparison sees old 0 against new null for a
  field listed in the new `no_source`, that is the MG-1136 documented difference. The test is skipped unless the pinned
  CPython is present ("Not Run"); if it runs in the slot, its comparison is adapted to accept exactly that difference.
