# Lock Guard Requirements Checklist: MG-1622

**Purpose**: Unit tests for the requirements on callers, lock changes, song kinds and the MG-1226 narrowing
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 Is every caller kind (studio person, CLI person, script, agent session, agent through tools) given a defined outcome? [Completeness, Spec §FR-001, §FR-003] (met: FR-001 agent session, FR-003 person and script, Scenario 3 agent through tools)
- [x] CHK002 Are all lock kinds (track, chord, note, section, region) and both directions (set and clear) named? [Completeness, Spec §FR-001] (met: FR-001 lists five lock kinds, setting and clearing)
- [x] CHK003 Are the song kinds covered named, with the classic .mgproj boundary to MG-3928? [Completeness, Assumption] (met: Assumptions: Song kinds (workspace; classic .mgproj after MG-3928))

## Requirement Clarity

- [x] CHK004 Is "agent session" defined by how it is recognised? [Clarity, Spec §Key Entities] (met: Key Entities: environment agent marker (MG-1226))
- [x] CHK005 Is "the person's confirmation" defined in a testable way? [Clarity, Ambiguity] (met: Clarifications: the person acts themselves in the studio or their own terminal)

## Requirement Consistency

- [x] CHK006 Is the narrowing of MG-1226's recorded behaviour stated, with old records still readable? [Consistency, Spec §FR-005, Conflict] (met: Assumptions (narrows MG-1226) and FR-005 (old records replay))
- [x] CHK007 Is the refusal code consistent between agents through tools and agent sessions? [Consistency] (met: Clarifications: ws.service.not_permitted for both)

## Scenario and Edge Coverage

- [x] CHK008 Are undo, redo and restore of a lock change covered? [Coverage, Edge Case] (met: Edge Cases: undo, redo, restore refused)
- [x] CHK009 Is the hidden-marker limit stated as a limit, not a guarantee? [Coverage, Edge Case] (met: Edge Cases and Assumptions: hidden markers fall back to script rules, stated as a limit)

## Dependencies and Constraints

- [x] CHK010 Are the ruling needed, offline, no spend, no metric rows and no GUI change stated? [Assumption] (met: Assumptions: ruling to confirm; offline, no spend, no metric rows, no GUI)

## Notes

- `/speckit-implement` reads this state; it never changes the markers.
