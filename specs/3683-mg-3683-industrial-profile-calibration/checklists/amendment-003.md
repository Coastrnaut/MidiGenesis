# Requirements checklist: MG-3683 amendment 003 (O-anchored industrial-v2)

**Purpose**: review the requirements quality of [amendments/003.md](../amendments/003.md) before tasks and implement.
**Created**: 2026-12-18. `[x]` means the reviewer judged the requirement written well enough; it says nothing about the
code.

## Anchor rule

- [x] CHK001 Is the per-term credit rule stated as one formula, reusing FR-010's fit? [Clarity, 003 §FR-024]
- [x] CHK002 Are all three term states defined: known in both, known in O only (lost), unknown in O (excluded)? [Completeness, §FR-024]
- [x] CHK003 Is the denominator of the value (O's known weight) and the coverage (O's) stated? [Clarity, §FR-024]
- [x] CHK004 Is the edge case of an O with no known term defined? [Edge Case, §Edge cases]
- [x] CHK005 Are the `anchor` fields, their order and the original_sha256 source defined? [Clarity, §FR-026]

## Refusal and scope

- [x] CHK006 Are the refusal code and exact message given, with its order after the FR-020 check? [Clarity, §FR-025, SC-016]
- [x] CHK007 Is the unchanged scope stated: v1 and funk outputs, profile bytes and sha, profile_version? [Completeness, §FR-027]
- [x] CHK008 Is the byte-identity claim provable by named tests plus a recorded output-hash comparison? [Measurability, §SC-015, Plan]
- [x] CHK009 Are the internal callers named, with the headroom per-term diagnostic left unanchored on purpose? [Consistency, §FR-028]

## Gameability test

- [x] CHK010 Are C1, C2 and C8 defined to match research's operators, with every deviation stated? [Consistency, §FR-029, Plan]
- [x] CHK011 Is the pass condition quantified (0 rises; value and each term at most O's)? [Measurability, §SC-013]
- [x] CHK012 Does the test report what attempt 1 would have scored, so its strength is visible? [Coverage, Plan]

## Limitations, privacy

- [x] CHK013 Is "passed on reused check titles, not held-out validation" recorded? [Assumption, §Assumptions]
- [x] CHK014 Is the cost stated: v2 can no longer reward a real improvement? [Assumption, §Assumptions]
- [x] CHK015 Is the choice among anchoring, one-sided bands, a cap and term removal recorded with reasons? [Traceability, §Clarifications]
- [x] CHK016 Are only research's numbers quoted, with no private chart, MIDI or title content? [Non-Functional, §Why]

## Notes

- Fixed during review: CHK004 (no-known-term case added), CHK005 (original_sha256 source), CHK009 (headroom diagnostic
  stated), CHK010 (C1 lane pool now includes the lead; the C8 section-level class set recorded as a deviation).
