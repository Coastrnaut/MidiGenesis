# Label Material Sharing Requirements Quality Checklist: MG-2024

**Purpose**: Validate the sharing conditions, ordering against later generation steps, off-path identity and reporting
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality item met; it does not mean implementation is done.

## Requirement Completeness

- [ ] CHK001 - Is "label" defined for both form-derived and explicitly declared sections? [Completeness, Spec §FR-002]
- [ ] CHK002 - Are all conditions under which two same-label sections share listed exhaustively? [Completeness, Spec §FR-003]
- [ ] CHK003 - Is "material" defined (which parts of the song are shared and which stay song-wide)? [Completeness, Assumptions]
- [ ] CHK004 - Is it stated whether a saved song package keeps the setting so the song can be regenerated identically? [Gap]

## Requirement Clarity

- [ ] CHK005 - Is the point in generation at which sharing is applied stated relative to theme recurrence, groove, humanization, lyric and the final-chorus lift? [Clarity, Spec §FR-005, Clarifications]
- [ ] CHK006 - Is "same notes" made exact (pitch, velocity, length, offset within the section)? [Clarity, US1 scenario 1]
- [ ] CHK007 - Is the section a later section shares with unambiguous when several earlier sections match? [Clarity, Edge Cases]

## Requirement Consistency

- [ ] CHK008 - Is the last-section cadence rule consistent between the clarification and FR-004? [Consistency]
- [ ] CHK009 - Is the final-chorus lift ordering consistent between US2 scenario 2 and FR-005? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK010 - Does a success criterion make the named failure (two chorus sections with different material) measurable on named seeds and form? [Measurability, Spec §SC-001]
- [ ] CHK011 - Is the off-path byte-identity measurable and is the test guarded against being vacuous? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Are unshareable same-label sections (length, energy, tension, part list differences) given a reported outcome? [Coverage, Spec §FR-003, §FR-007, §SC-003]
- [ ] CHK013 - Are notes ringing past the first section's end addressed? [Edge Case, Edge Cases]
- [ ] CHK014 - Is it stated that sections with different labels never share? [Edge Case, Edge Cases]

## Dependencies & Assumptions

- [ ] CHK015 - Is the scope boundary to the MGL compiler and to user-facing controls documented? [Assumption, Assumptions, Clarifications]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
