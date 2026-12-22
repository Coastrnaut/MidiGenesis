# Merge Approval Requirements Checklist: MG-1621

**Purpose**: Unit tests for the requirements on listing findings, refusal, approval and the record limit
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 Is "theory finding" defined by its kinds and stable key? [Completeness, Spec §Key Entities]
- [ ] CHK002 Is it stated where the findings are listed (before applying and in the refusal)? [Completeness, Spec §FR-001, §FR-002]
- [ ] CHK003 Is what the approval record must contain stated? [Completeness, Spec §FR-003]

## Requirement Clarity

- [ ] CHK004 Is the record's size limit stated with a number and the cut rule (whole keys, "+<m> more") defined? [Clarity, Spec §FR-004]
- [ ] CHK005 Is "the person approves" defined as an explicit approval, not a prompt or an inference? [Clarity, Ambiguity]

## Requirement Consistency

- [ ] CHK006 Is the already-on-main behaviour consistent with the new requirements (records unchanged when everything fits)? [Consistency, Spec §FR-005]
- [ ] CHK007 Are merge findings kept distinct from promotion's advisory interference? [Consistency, Assumption]

## Scenario and Edge Coverage

- [ ] CHK008 Are conflicts plus findings, and the clean merge, covered? [Coverage, Edge Case]
- [ ] CHK009 Is the refusal message's own size limit covered? [Coverage, Edge Case]

## Dependencies and Constraints

- [ ] CHK010 Are the song kinds, entry points, offline, no spend and no metric rows stated? [Assumption]

## Notes

- `/speckit-implement` reads this state; it never changes the markers.
