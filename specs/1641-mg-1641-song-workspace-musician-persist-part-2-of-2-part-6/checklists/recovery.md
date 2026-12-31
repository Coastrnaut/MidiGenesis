# Recovery Requirements Quality Checklist: MG-1641

**Purpose**: Unit tests for the requirements of strict and salvage restore
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is "intact" (and therefore "damaged") defined in checkable terms? [Clarity, Clarifications] — Met: Clarifications Q1 (reads, decodes and hashes match; else lost with its error code). (opened on 2026-12-31: a version whose row is gone now counts as lost too; the tick is older than that text)
- [ ] CHK002 - Is every field of the lost-version list specified? [Completeness, Spec §FR-005] — Met: FR-005 (sequence, branch, time, damage code; fingerprint mismatch added in this review) and Key Entities. (opened on 2026-12-31: the list now also has versions of which only a part is known; the tick is older than that text)
- [x] CHK003 - Is the rule for a branch forked at a damaged version specified? [Completeness, Spec §FR-004] — Met: FR-004 and Story 2 scenario 2 (nearest intact version on the parent's line, reported).
- [x] CHK004 - Are the parts salvage does not carry named? [Completeness, Spec §FR-005, Story 2 scenario 3] — Met: FR-005 and Story 2 scenario 3 (sessions, proposals, named versions, checkpoints).

## Consistency and Coverage

- [x] CHK005 - Is strict restore kept the default with unchanged behaviour? [Consistency, Spec §FR-001, Story 1] — Met: FR-001 and Story 1 scenarios 1-2.
- [ ] CHK006 - Is "nothing hidden" stated as a countable rule? [Measurability, Spec §FR-005, SC-002] — Met: FR-005 (saved + lost = total) and SC-002. (opened on 2026-12-31: the source total now also counts versions whose row is gone; the tick is older than that text)
- [x] CHK007 - Are failure cases (nothing intact, unopenable, target exists) specified with nothing created? [Coverage, Spec §FR-006, Edge Cases] — Met: FR-006 and Edge Cases (all damaged, unopenable, target exists).
- [x] CHK008 - Are the song kinds and locks in kept versions addressed? [Coverage, Spec §Edge Cases] — Met: Edge Cases (workspace songs only; locks travel inside each kept version).

## Acceptance and Replay

- [x] CHK009 - Are SC-001..SC-004 countable on a planted damaged song? [Measurability, Spec §Success Criteria] — Met: SC-001..SC-004 are folder counts, version counts, hash equality and byte equality on the planted song.
- [x] CHK010 - Is it stated that the source is only read and its stored versions are not changed? [Coverage, Spec §FR-002, SC-004, Story 2 scenario 4] — Met: FR-002, SC-004 and Story 2 scenario 4.

## Notes

- Items are judged one by one; each ticked item names the section that meets it.
