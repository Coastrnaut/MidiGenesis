# Recording Requirements Quality Checklist: MG-1636

**Purpose**: Unit tests for the requirements of the overdub offset and the one-step take mode
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is the recording offset's unit, range and default stated? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is it stated what happens to a note moved before the take origin? [Edge Case, Spec §FR-002]
- [ ] CHK003 - Are the replace span's start and end defined? [Clarity, Spec §Key Entities, Clarifications]
- [ ] CHK004 - Are the lock kinds that refuse a keep, and the song kinds they cover, named? [Coverage, Spec §FR-006, Plan §Constitution Check]

## Requirement Clarity and Consistency

- [ ] CHK005 - Is "one undo step" defined for both a workspace song and a song without a workspace? [Clarity, Spec §FR-005]
- [ ] CHK006 - Is the order of the offset and the count-in drop rule stated without contradicting MG-1573? [Consistency, Clarifications, Spec §FR-002]
- [ ] CHK007 - Is the out-of-range offset handling consistent between the edge cases and the requirements? [Consistency, Spec §Edge Cases, §FR-008]

## Acceptance Criteria and Replay

- [ ] CHK008 - Are SC-001..SC-004 countable with a planted take and no listening? [Measurability, Spec §Success Criteria]
- [ ] CHK009 - Is it stated that stored songs and projects gain no field and replay unchanged, and that offset 0 + overdub equals today? [Coverage, Spec §FR-003, §SC-004, Assumptions]
- [ ] CHK010 - Are the GUI parts named as a split with their slot? [Scope, Spec §Assumptions, Plan §Project Structure]

## Notes

- Items are judged one by one against spec and plan; each ticked item names the section that meets it.
