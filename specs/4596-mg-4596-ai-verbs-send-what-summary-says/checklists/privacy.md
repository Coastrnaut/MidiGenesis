# Privacy Requirements Checklist: The AI verbs send what the privacy summary says

**Purpose**: Unit tests for the requirements of MG-4596 (privacy, outbound text, shown text, owner gates)
**Created**: 2026-12-24
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means an outside reader judged the requirement text good enough; it says nothing about the code. The writer left
every box open (group brief, rules 5 and 8).

## Requirement Completeness

- [ ] CHK001 - Are all places in a verb request where the title can appear named (song text, plain event lines, locks, maps, critique)? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are all places where a track name can appear named, including the locks text and the maps? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is every verb that sends a song covered, and is the Create verb's exclusion stated with its reason? [Coverage, Spec §Clarifications]
- [ ] CHK004 - Are both routes (Claude API and Claude Code) named in each outbound-text requirement? [Completeness, Spec §FR-001, §FR-002]
- [ ] CHK005 - Is what the call record and an opted-in transcript keep after renaming specified? [Completeness, Spec §FR-009]

## Requirement Clarity

- [ ] CHK006 - Is the withheld title form given exactly, and does it match the form the summary already promises? [Clarity, Spec §Words]
- [ ] CHK007 - Is the role-name form (role and number, order of numbering) defined so that a test can predict it? [Clarity, Spec §Edge Cases]
- [ ] CHK008 - Is "the whole song" defined (which parts of the song are in the request)? [Clarity, Spec §FR-004, §FR-005]

## Requirement Consistency

- [ ] CHK009 - Do the proposed summary sentence (FR-005) and the pages (FR-007) say the same thing? [Consistency]
- [ ] CHK010 - Is FR-004 (whole song stays) consistent with the "Not sent" statements that remain? [Consistency, Spec §FR-004, §FR-005]
- [ ] CHK011 - Is the decision that chart text and its comments are sent as they are reflected in the summary text? [Consistency, Spec §Clarifications]

## Owner Gates

- [ ] CHK012 - Is every change to text sent to an AI marked as waiting for the owner, with what happens until the yes? [Completeness, Spec §FR-003]
- [ ] CHK013 - Is every changed shown sentence written out in full for the owner, with a fallback if FR-003 is declined? [Clarity, Spec §FR-005]
- [ ] CHK014 - Is it stated where and how the owner's yes is recorded? [Traceability, Spec §FR-003]

## Acceptance Criteria Quality

- [ ] CHK015 - Can SC-001 and SC-002 be measured from captured outbound text without a network or a `claude` process? [Measurability, Spec §Assumptions]
- [ ] CHK016 - Does the planted fault of SC-003 turn exactly one named check red? [Measurability, Spec §SC-003, §FR-008]
- [ ] CHK017 - Are the acceptance scenarios written with concrete inputs (title, track names) and outcomes? [Acceptance Criteria, Spec §User Story 1]

## Scenario and Edge Case Coverage

- [ ] CHK018 - Are the settings-on cases (title shared, names shared, one of each) covered? [Coverage, Spec §User Story 1]
- [ ] CHK019 - Is a reply that uses the person's real track name (not the role name) addressed? [Edge Case, Gap]
- [ ] CHK020 - Are a song without a title, duplicate roles and a name equal to a role name addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK021 - Is a redaction secret that is also a track name addressed (which runs first)? [Edge Case, Gap]

## Dependencies and Assumptions

- [ ] CHK022 - Is the dependency on MG-2356's summary and MG-611's role names stated? [Dependency, Spec §Input]
- [ ] CHK023 - Is the assumption that the stand-in providers capture both routes' text stated and checkable? [Assumption]

## Notes

- `/speckit-implement` reads these boxes; it does not change them.
