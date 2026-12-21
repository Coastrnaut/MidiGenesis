# Studio Page Checklist: Originality screen in the studio

**Purpose**: Check the quality of the requirements on the page and the export before implementation
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement good enough. It does not mean that code exists.

## Requirement Completeness

- [x] CHK001 Are all facts that a person states about a reference listed? [Completeness, Spec §FR-001]
- [x] CHK002 Is it stated what a result shows for a hit? [Completeness, Spec §FR-003]
- [x] CHK003 Is it stated what the record of a reference shows? [Completeness, Spec §FR-004]
- [x] CHK004 Are the states "no reference", "running" and "old result" covered? [Completeness, Spec §US1, §FR-007, §FR-008]

## Requirement Clarity

- [x] CHK005 Is it clear when the name of an approver is needed? [Clarity, Spec §FR-002]
- [x] CHK006 Is it clear which mode the exported file uses? [Clarity, Spec §FR-006]
- [x] CHK007 Is it clear how long references are kept? [Clarity, Spec §FR-009]

## Requirement Consistency

- [x] CHK008 Do the page and the command read a file by the same rules? [Consistency, Spec §FR-010]
- [x] CHK009 Is the wording on rates the same as in MG-3807? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [x] CHK010 Is "the same content" of the export measurable? [Measurability, Spec §SC-003]
- [x] CHK011 Is there a failure named for each acceptance point of the ledger that a planted case can show? [Measurability, Spec §User Stories]

## Scenario and Edge Case Coverage

- [x] CHK012 Are unreadable files, unknown kinds and names used twice addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK013 Is opening another song addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK014 Are names for a screen reader and keyboard use required for every control? [Accessibility, Spec §FR-008]
- [x] CHK015 Is it required that the song does not change and no connection is opened? [Non-Functional, Spec §FR-009]
- [x] CHK016 Is the privacy of file names addressed? [Privacy, Spec §Clarifications]

## Notes

- `/speckit-implement` reads the state of this list and does not change it.
- Review 2026-12-21, item by item: CHK001 FR-001; CHK002 FR-003; CHK003 FR-004; CHK004 scenario 3 of story 1, FR-008 and
  FR-007; CHK005 FR-002; CHK006 FR-006 and clarification 2; CHK007 FR-009 and clarification 3; CHK008 FR-010; CHK009
  FR-005; CHK010 0 bytes; CHK011 one planted failure per story; CHK012 and CHK013 edge cases; CHK014 FR-008; CHK015
  FR-009; CHK016 clarification 3 and the data model (file name without its folder).
