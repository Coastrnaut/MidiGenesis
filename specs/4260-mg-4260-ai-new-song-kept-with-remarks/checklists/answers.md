# Answers Checklist: An AI's new song with only remarks is kept, and a paid answer is never lost

**Purpose**: check the quality of the requirements on refusing, showing, saving and dropping a paid answer, and on privacy
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Ownership**: A ticked box means that a reviewer found the requirement well written. It says nothing about the code. The boxes stay open
until an independent reader has gone through them.

## Requirement Completeness

- [ ] CHK001 Is every reason that may refuse a new song listed? [Completeness, Spec §FR-001]
- [ ] CHK002 Is it said what the text of a filled drum row must contain? [Completeness, Spec §FR-002]
- [ ] CHK003 Are all ways of dropping an answer listed for which the question is required? [Completeness, Spec §FR-009]
- [ ] CHK004 Is it said for each route where an answer is stored and what the panel says about it? [Completeness, Spec §FR-010, FR-011, FR-012]
- [ ] CHK005 Is it said what happens when a save fails? [Completeness, Spec §FR-008]

## Requirement Clarity

- [ ] CHK006 Is the difference between an error and a remark defined? [Clarity, Spec §Key Entities]
- [ ] CHK007 Is "paid" defined, also for a subscription and for a stand-in? [Clarity, Spec §Assumptions, §Edge Cases]
- [ ] CHK008 Is "new" remark defined for a song that already had remarks? [Clarity, Spec §FR-005]
- [ ] CHK009 Is it clear which choice of the question is the default and what Escape means? [Clarity, Spec §FR-009]
- [ ] CHK010 Is it clear which of the two transcript stores is meant? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK011 Do the rules for a kept candidate agree between the clarification and the requirement? [Consistency, Spec §Clarifications, §FR-009]
- [ ] CHK012 Do the storage rules agree with the lead's ruling that nothing is stored by itself on the API route? [Consistency, Spec §FR-010, §FR-011]
- [ ] CHK013 Does the overlap with MG-3939 have a clear border? [Consistency, Spec §Assumptions]
- [ ] CHK014 Does the changed result for a cut-off song agree with the demand to keep the present outcome codes? [Conflict, Spec §FR-004, §FR-013]

## Acceptance Criteria Quality

- [ ] CHK015 Can "the whole answer" be measured, on the screen and in the file? [Measurability, Spec §SC-002]
- [ ] CHK016 Can "nothing of its text is stored" be measured? [Measurability, Spec §SC-004]
- [ ] CHK017 Does every acceptance point of the ledger have scenarios and a planted fault? [Traceability, Spec §Coverage of the ledger's acceptance]

## Scenario and Edge Case Coverage

- [ ] CHK018 Is a refused Apply after a good answer covered? [Coverage, Spec §US2]
- [ ] CHK019 Is an answer that came only in part covered? [Edge Case, Spec §FR-007]
- [ ] CHK020 Is a request that still runs while the person closes covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK021 Is an applied new song whose folder can't be made covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK022 Are failures of the encryption covered? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [ ] CHK023 Are the rules for secrets, expiry, deletion and the portable archive named for the encrypted copy? [Privacy, Spec §FR-011]
- [ ] CHK024 Are keyboard and screen reader requirements given for the new controls? [Accessibility, Spec §FR-015]
- [ ] CHK025 Is it excluded that any of this sends a request? [Cost, Spec §FR-013]
- [ ] CHK026 - Which public page names this behaviour, and does it change with this feature? [Completeness, Gap]

## Notes

- `/speckit-implement` reads the boxes but doesn't change them.
