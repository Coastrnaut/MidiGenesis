# Requirements Quality Checklist: MG-3349 difference split

**Purpose**: Check that the requirements for showing timing, contour and accompaniment changes apart are complete, clear and testable before implementation.
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

`[x]` means a reviewer judged the requirement-quality item met. It says nothing about implementation. `/speckit-implement` reads these markers but never changes them.

## Requirement Completeness

- [ ] CHK001 Are melody and accompaniment defined by a stored fact (the track role) rather than a guess per song? [Completeness, Spec §Clarifications]
- [ ] CHK002 Are timing and contour defined by which note values changed (start or length; pitch)? [Completeness, Spec §Clarifications]
- [ ] CHK003 Is the place of velocity-only changes stated (neither timing nor contour, only in the changed total)? [Completeness, Spec §Clarifications]
- [ ] CHK004 Is it stated which notes the accompaniment number counts (added, removed and changed)? [Completeness, Spec §FR-001]
- [ ] CHK005 Is the view that shows the split named, and are the views that keep their text named? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [ ] CHK006 Is the exact text form of the split given for the cell and for the spoken description? [Clarity, Spec §US1, §FR-002]
- [ ] CHK007 Is the remark for a note that counts in both given word for word, with when it appears? [Clarity, Spec §US1 scenario 4]
- [ ] CHK008 Is "no melody track" given word for word, with what the accompaniment number then covers? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK009 Is it consistent between the Clarifications, US1 and FR-002 that the existing text stays word for word at the start of the cell? [Consistency]
- [ ] CHK010 Do the Edge Cases (added and removed melody notes not split) agree with FR-001's counts? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK011 Does each of US1 scenarios 1-5 name one planted variant and one expected text? [Measurability, Spec §US1]
- [ ] CHK012 Does the planted copy name which scenarios must fail, so a test that reads only the total is caught? [Measurability, Spec §SC-002]

## Edge Case Coverage

- [ ] CHK013 Are an empty patch, an unreadable candidate or base, and a track whose role changed covered? [Coverage, Spec §Edge Cases]
- [ ] CHK014 Is a provider-made patch that repeats an unchanged value addressed (value compared, not field presence)? [Gap, Plan §Design 1]

## Non-Functional and Constraints

- [ ] CHK015 Is it stated that no stored record, evaluation count or MG-1072 key changes? [Completeness, Spec §FR-005]
- [ ] CHK016 Is the test on the user's way named (the studio panel offscreen), not only a core call? [Coverage, Spec §FR-004]

## Dependencies and Assumptions

- [ ] CHK017 Is the reading of melody and accompaniment marked as a lead default, with what changes if the lead rules otherwise? [Assumption, Spec §Assumptions]
- [ ] CHK018 Is it recorded that the source unit CX012-0242 is not in the repository and the AC text is the only source? [Assumption, Spec §Input]

## Notes

- Items stay open for the reviewer.
