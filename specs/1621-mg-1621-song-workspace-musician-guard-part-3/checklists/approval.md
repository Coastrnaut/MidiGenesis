# Merge Approval Requirements Checklist: MG-1621

**Purpose**: Unit tests for the requirements on listing findings, refusal, approval and the record limit
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 Is "theory finding" defined by its kinds and stable key? [Completeness, Spec §Key Entities] (met: Key Entities: four kinds, stable key)
- [x] CHK002 Is it stated where the findings are listed (before applying and in the refusal)? [Completeness, Spec §FR-001, §FR-002] (met: FR-001 (before applying), FR-002 and Scenario 2 (refusal lists every key))
- [x] CHK003 Is what the approval record must contain stated? [Completeness, Spec §FR-003] (met: FR-003: count and keys)

## Requirement Clarity

- [x] CHK004 Is the record's size limit stated with a number and the cut rule (whole keys, "+<m> more") defined? [Clarity, Spec §FR-004] (met: FR-004 fixed in review to name 2000 bytes; whole keys and +<m> more)
- [x] CHK005 Is "the person approves" defined as an explicit approval, not a prompt or an inference? [Clarity, Ambiguity] (met: Clarifications: explicit parameter of the person's merge, never prompted or inferred)

## Requirement Consistency

- [x] CHK006 Is the already-on-main behaviour consistent with the new requirements (records unchanged when everything fits)? [Consistency, Spec §FR-005] (met: FR-004 now says unchanged when everything fits; FR-005 old records as written)
- [x] CHK007 Are merge findings kept distinct from promotion's advisory interference? [Consistency, Assumption] (met: Assumptions: MG-1240 interference stays advisory)

## Scenario and Edge Coverage

- [x] CHK008 Are conflicts plus findings, and the clean merge, covered? [Coverage, Edge Case] (met: Edge Cases (conflicts first) and Scenario 5 (clean merge))
- [x] CHK009 Is the refusal message's own size limit covered? [Coverage, Edge Case] (met: Edge Cases: message limit with +<m> more)

## Dependencies and Constraints

- [x] CHK010 Are the song kinds, entry points, offline, no spend and no metric rows stated? [Assumption] (met: Assumptions: workspace songs only, one merge action, offline, no spend, no metric rows)

## Notes

- `/speckit-implement` reads this state; it never changes the markers.
