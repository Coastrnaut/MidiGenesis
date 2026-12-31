# Rescue Note Requirements Checklist: MG-1624

**Purpose**: Unit tests for the requirements on the rescue note counts, formats, wording and outputs
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 Are all one-version export formats that carry the note named? [Completeness, Spec §FR-001] (met: FR-001: project file, MIDI and score text of `midigenesis_ws export`, `studio snapshot --out`, `studio export --format mgproj`, the window)
- [x] CHK002 Are the counts defined, including how shared versions are counted once? [Completeness, Spec §FR-001, Clarifications] (met: FR-001 names four counts, shared versions counted once; Clarifications define each count)
- [ ] CHK003 Are all entry points that rescue a song named (workspace command line, studio command family, studio window)? [Completeness, Spec §FR-001, §FR-007] (opened 2026-12-31: the reason named neither `studio export --format mgproj` nor Save Recovery Copy, and FR-007 named a way that no person has; finding 2)

## Requirement Clarity

- [x] CHK004 Is the empty case's wording defined so the note is never silent? [Clarity, Spec §FR-003] (met: FR-003 and Scenario 3: says what was looked for and not found, never that nothing else is there)
- [x] CHK005 Is where the note appears (error stream, machine-readable field) defined? [Clarity, Clarifications] (met: Clarifications: error stream text, not_kept in JSON)

## Requirement Consistency

- [x] CHK006 Are the archive's exclusion and the note's pointer to the archive consistent? [Consistency, Spec §FR-002, §FR-004] (met: FR-002 points to the archive; FR-004 archive carries no note)
- [x] CHK007 Is "exported bytes unchanged" consistent with adding a note? [Consistency, Spec §FR-005] (met: FR-005: only the report changes, bytes unchanged)

## Scenario and Edge Coverage

- [x] CHK008 Are refused exports and exports of an earlier version covered? [Coverage, Edge Case] (met: Edge Cases: a refused export shows no note; an earlier version counts the versions after it too)
- [x] CHK009 Is the read-only workspace case covered? [Coverage, Edge Case] (met: Edge Cases: read-only still exports with the note)

## Dependencies and Constraints

- [ ] CHK010 Are song kinds, the studio window, offline, no spend and no metric rows stated? [Assumption] (opened 2026-12-31: the reason was the studio window as a split, but the window is part of this feature; finding 8)

## Added 2026-12-31 (open for the reader)

- [ ] CHK011 Are saved song texts and drafts that can't be read defined as counts, and told apart from an applied plan? [Completeness, Spec §FR-001, §FR-006, Clarifications]
- [ ] CHK012 Is it stated what the note says when a count may be too low or the note itself can't be made? [Clarity, Spec §FR-003, §FR-006, contracts]
- [ ] CHK013 Are both ways a person has in the studio window to write a one-version copy named (Export in the recovery question, Edit > Save Recovery Copy), and the cases that show no note? [Coverage, Spec §FR-007]
- [ ] CHK014 Is "nothing found" worded consistently in the scenarios, FR-003 and the contract, without saying that nothing else is there? [Consistency, Spec §FR-003]

- [ ] CHK015 Is it stated what counts when the copy holds a change that could not be stored, and when only the empty first version is beside it? [Completeness, Spec §FR-003, §FR-007, Clarifications, Scenario 10]

## Notes

- `/speckit-implement` reads this state; it never changes the markers.
