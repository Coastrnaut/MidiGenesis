# Reprise Marks Checklist: Mark an intended reprise in the album near-duplicate guard (MG-3338)

**Purpose**: Unit tests for the requirements of MG-3338 (mark fields, the check against the notes, statuses,
unchanged output, who writes, tests)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

`[x]` means an independent reviewer judged the requirement written well enough; it says nothing about the code. Every
box is left open for that reader (resume-2100 rule).

## Requirement Completeness

- [ ] CHK001 Are every field of a mark and its limits stated (tracks, parts, bars range, note length, count)? [Completeness, Spec §FR-001, data-model.md]
- [ ] CHK002 Are the add, remove and list actions each specified with their refusals? [Completeness, Spec §FR-003, contracts/album-reprise.md]
- [ ] CHK003 Is every mark status (honoured, not_in_notes, unused, stale) defined with the condition that gives it? [Completeness, Spec §FR-004..FR-006]
- [ ] CHK004 Is the located span required for not_in_notes, and is it said what happens when the guard located none? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK005 Is "the passages really share the material" defined by a measurable rule (span threshold of the flagging representation)? [Clarity, Spec §FR-004, Clarifications]
- [ ] CHK006 Is "a mark covers a flag" defined for span flags and for whole-song flags? [Clarity, Spec §Clarifications, §Edge Cases]
- [ ] CHK007 Are bar numbers stated as 1-based and inclusive, matching the guard's span references? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [ ] CHK008 Do FR-004's two conditions agree with the Edge Case rule for whole-song flags? [Consistency, Spec §FR-004, §Edge Cases]
- [ ] CHK009 Do the contract's refusal codes agree with the spec's (duplicate, count, stale base, assistant)? [Consistency, contracts/album-reprise.md, Spec §Edge Cases]
- [ ] CHK010 Is the album findings view (MG-1419) consistent with the guard's statuses as the Assumptions describe? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [ ] CHK011 Does each source ask map to at least one scenario and one success criterion? [Traceability, Spec §source table]
- [ ] CHK012 Is byte identity for albums without marks stated against named existing tests? [Measurability, Spec §SC-003]
- [ ] CHK013 Is the planted fault (clear from the mark alone) named with the fixture that catches it? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [ ] CHK014 Are removal, stale track ids, songs changed after the mark and unflagged pairs each given an outcome? [Coverage, Spec §US1 scenario 3, §Edge Cases]
- [ ] CHK015 Is a mark naming bars or a part the song does not have covered? [Coverage, Spec §US2 scenario 3]

## Non-Functional and Dependencies

- [ ] CHK016 Are the writer rules (person or system only, stale base refused) stated? [Security, Spec §Clarifications, §FR-003]
- [ ] CHK017 Is the album size cap's effect on marks stated? [Gap, Plan §Technical Context]
- [ ] CHK018 Is the GUI left out with a named split? [Scope, Spec §Notes]

## Notes

- /speckit-implement reads these boxes but does not change them.
- Author's review (2026-12-22, boxes left open for the independent reader): CHK004, CHK009 and CHK017 were not met;
  FR-005 now says what happens when nothing was located, and FR-001 names the count, field and size refusals. The
  other items are met by the sections named.
