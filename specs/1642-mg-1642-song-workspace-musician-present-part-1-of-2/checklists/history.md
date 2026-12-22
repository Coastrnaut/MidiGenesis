# History Requirements Quality Checklist: MG-1642

**Purpose**: Unit tests for the requirements of change source, restored label, merge bases and compare by id
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Clarity

- [ ] CHK001 - Is "came from a merged branch" defined by a rule that can be checked on a history? [Clarity, Spec §FR-001, Clarifications]
- [ ] CHK002 - Is "candidate base" defined so that a criss-cross gives a known count? [Clarity, Spec §Input, FR-004]
- [ ] CHK003 - Are the label texts for an original and a restored copy specified exactly? [Clarity, Spec §FR-002]
- [ ] CHK004 - Is it stated how versions are matched when two histories are compared? [Clarity, Clarifications]

## Coverage

- [ ] CHK005 - Are refusals specified for unrelated sides (merge report, history comparison) and unknown references? [Coverage, Spec §FR-003, FR-004, FR-005]
- [ ] CHK006 - Is "no fallback to the newest version" stated as a requirement? [Coverage, Spec §FR-005, Story 4]
- [ ] CHK007 - Are archived and removed branches, re-restores and many bases addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK008 - Is the song-kind scope and the read-only nature of all four actions stated? [Coverage, Spec §Edge Cases, FR-007]

## Acceptance and Scope

- [ ] CHK009 - Are SC-001..SC-004 countable on planted songs, one per acceptance test? [Measurability, Spec §Success Criteria]
- [ ] CHK010 - Are the GUI split and the proposed split stated with which acceptance items each holds? [Scope, Spec §Assumptions]

## Notes

- Items are judged one by one; each ticked item names the section that meets it.
