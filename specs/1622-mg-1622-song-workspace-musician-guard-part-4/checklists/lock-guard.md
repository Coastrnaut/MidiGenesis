# Lock Guard Requirements Checklist: MG-1622

**Purpose**: Unit tests for the requirements on callers, lock changes, song kinds and the MG-1226 narrowing
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 Is every caller kind (studio person, CLI person, script, agent session, agent through tools) given a defined outcome? [Completeness, Spec §FR-001, §FR-003]
- [ ] CHK002 Are all lock kinds (track, chord, note, section, region) and both directions (set and clear) named? [Completeness, Spec §FR-001]
- [ ] CHK003 Are the song kinds covered named, with the classic .mgproj boundary to MG-3928? [Completeness, Assumption]

## Requirement Clarity

- [ ] CHK004 Is "agent session" defined by how it is recognised? [Clarity, Spec §Key Entities]
- [ ] CHK005 Is "the person's confirmation" defined in a testable way? [Clarity, Ambiguity]

## Requirement Consistency

- [ ] CHK006 Is the narrowing of MG-1226's recorded behaviour stated, with old records still readable? [Consistency, Spec §FR-005, Conflict]
- [ ] CHK007 Is the refusal code consistent between agents through tools and agent sessions? [Consistency]

## Scenario and Edge Coverage

- [ ] CHK008 Are undo, redo and restore of a lock change covered? [Coverage, Edge Case]
- [ ] CHK009 Is the hidden-marker limit stated as a limit, not a guarantee? [Coverage, Edge Case]

## Dependencies and Constraints

- [ ] CHK010 Are the ruling needed, offline, no spend, no metric rows and no GUI change stated? [Assumption]

## Notes

- `/speckit-implement` reads this state; it never changes the markers.
