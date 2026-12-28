# Correction Storing Checklist: A correction and its link are stored together

**Purpose**: Review the quality of the requirements, not the code
**Created**: 2026-12-28
**Feature**: [spec.md](../spec.md)

**Ownership**: a reviewer ticks these boxes. `[x]` means that the requirement is written well enough, not that the work is done.

## Whole or not at all

- [ ] CHK001 Is it stated which writes belong into one commit? [Clarity, Spec §FR-001]
- [ ] CHK002 Is the state after a failure at every write specified, not only at the last? [Coverage, Spec §FR-002, §SC-001]
- [ ] CHK003 Is the case addressed where the write succeeds but a failure is reported? [Edge Case, Spec §Edge Cases]
- [ ] CHK004 Is the leftover draft version addressed? [Edge Case, Spec §Edge Cases]

## Repeats and requests

- [ ] CHK005 Is "open request" defined so that it can be decided from the stored records? [Clarity, Spec §Clarifications]
- [ ] CHK006 Is it stated when a new request is stored in spite of an earlier one? [Completeness, Spec §US3]
- [ ] CHK007 Are saved revisions kept apart from corrections? [Consistency, Spec §FR-005]

## Older unlinked corrections

- [ ] CHK008 Is it stated what happens to them with and without a repeat? [Completeness, Spec §What happens]
- [ ] CHK009 Can an unlinked correction be told from another candidate with the same notes, and is the remaining doubt named? [Measurability, Spec §Clarifications, §Limits]
- [ ] CHK010 Is it clear which request the repaired link names? [Clarity, Spec §Clarifications]

## Scope

- [ ] CHK011 Is it required that the normal case stores the same as before? [Consistency, Spec §FR-007]
- [ ] CHK012 Are the other items of MG-4691 excluded? [Completeness, Spec §FR-008]
- [ ] CHK013 Is a second paid question to a provider excluded? [Coverage, Spec §Limits]
- [ ] CHK014 Can each success criterion be counted? [Acceptance Criteria, Spec §SC-001 to SC-004]

## Notes

- The boxes stay open; the lead has them ticked from outside.
- The author's reading: all 14 met.
