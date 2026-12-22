# Recording Requirements Quality Checklist: MG-1636

**Purpose**: Unit tests for the requirements of the overdub offset and the one-step take mode
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is the recording offset's unit, range and default stated? [Completeness, Spec §FR-001] — Met: FR-001 states whole ms, 0..500, default 0.
- [x] CHK002 - Is it stated what happens to a note moved before the take origin? [Edge Case, Spec §FR-002] — Met: FR-002 clamps at the take origin and keeps length >= 1 tick.
- [x] CHK003 - Are the replace span's start and end defined? [Clarity, Spec §Key Entities, Clarifications] — Met: Key Entities and the first clarification: start tick to stop tick.
- [x] CHK004 - Are the lock kinds that refuse a keep, and the song kinds they cover, named? [Coverage, Spec §FR-006, Plan §Constitution Check] — Met: FR-006 (fixed in review) names track, note and region locks for workspace and classic .mgproj songs.

## Requirement Clarity and Consistency

- [x] CHK005 - Is "one undo step" defined for both a workspace song and a song without a workspace? [Clarity, Spec §FR-005] — Met: FR-005: one workspace version, or one undo entry, and one undo restores the track.
- [x] CHK006 - Is the order of the offset and the count-in drop rule stated without contradicting MG-1573? [Consistency, Clarifications, Spec §FR-002] — Met: Clarification 2 and FR-002: drop rule reads raw arrival, offset applied after.
- [x] CHK007 - Is the out-of-range offset handling consistent between the edge cases and the requirements? [Consistency, Spec §Edge Cases, §FR-008] — Met: Edge Cases and FR-008 both refuse with record.offset_range and never clamp.

## Acceptance Criteria and Replay

- [x] CHK008 - Are SC-001..SC-004 countable with a planted take and no listening? [Measurability, Spec §Success Criteria] — Met: SC-001..SC-004 are note, tick and step counts on a planted take.
- [x] CHK009 - Is it stated that stored songs and projects gain no field and replay unchanged, and that offset 0 + overdub equals today? [Coverage, Spec §FR-003, §SC-004, Assumptions] — Met: FR-003, SC-004 and Assumptions (no stored field).
- [x] CHK010 - Are the GUI parts named as a split with their slot? [Scope, Spec §Assumptions, Plan §Project Structure] — Met: Assumptions and Plan Project Structure name MG-1636-gui in the studio window slot.

## Notes

- Items are judged one by one against spec and plan; each ticked item names the section that meets it.
