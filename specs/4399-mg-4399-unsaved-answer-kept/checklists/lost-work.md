# Lost Work Checklist: An unsaved AI answer is tried again and never lost without a question (MG-4399)

**Purpose**: Unit tests for the requirements' wording: what is unsaved, when it is tried again, what the closing asks, what stays as it is
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: These items test the written requirements. `[x]` means that an independent reader found the item met; the agent that wrote the
feature leaves every box open.

## Requirement Completeness

- [ ] CHK001 - Is "unsaved answer" defined so that two readers count the same changes? [Completeness, Spec §Key Entities, data-model.md]
- [ ] CHK002 - Is every moment named at which the answer is tried again, and every moment at which it isn't? [Completeness, Spec §FR-001, §Assumptions]
- [ ] CHK003 - Are both ways out of the closing question stated with what they keep and lose? [Completeness, Spec §FR-004, §US2]
- [ ] CHK004 - Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-010]

## Requirement Clarity

- [ ] CHK005 - Is "a save of the song" defined without room for "only some saves"? [Clarity, Spec §Assumptions]
- [ ] CHK006 - Is it clear on which version the answer is stored after an edit, and what an approval does then? [Clarity, Spec §FR-002, §Edge Cases]
- [ ] CHK007 - Are the question's title, buttons, default and Escape given word for word? [Clarity, contracts/unsaved-answer.md]

## Requirement Consistency

- [ ] CHK008 - Does the closing question agree with that of the other AI windows, and is the one difference (no file) explained? [Consistency, Spec §FR-005, §Assumptions]
- [ ] CHK009 - Do FR-006 (a start is refused) and the edge case "a song without a song folder" agree? [Consistency, Spec §FR-006, §Edge Cases]
- [ ] CHK010 - Does the feature leave MG-4103's rules (stop sending, listed for approval) unchanged? [Consistency, Spec §FR-009]

## Scenario and Edge Case Coverage

- [ ] CHK011 - Are the cases another branch, read-only song, no song folder and offline session each given an outcome? [Coverage, Spec §Edge Cases]
- [ ] CHK012 - Is the order given when both the answer and the song can't be saved? [Coverage, Spec §Edge Cases]
- [ ] CHK013 - Is a run still under way at the close covered? [Coverage, Spec §Edge Cases]
- [ ] CHK014 - Is an answer that brought no change covered? [Coverage, Spec §FR-008]
- [ ] CHK015 - Is opening another song in the same window named as inside or outside the scope? [Coverage, Spec §Assumptions]

## Acceptance Criteria Quality

- [ ] CHK016 - Can each success criterion be counted? [Measurability, Spec §SC-001 to §SC-004]
- [ ] CHK017 - Does every functional requirement have a scenario or a planted fault? [Traceability, quickstart.md]

## Non-Functional Requirements

- [ ] CHK018 - Is it stated that nothing is sent or paid by a retry, the question or a refused start? [Privacy and cost, Spec §FR-007, §SC-003]
- [ ] CHK019 - Is the waiting time of a try with a locked file limited in the plan? [Performance, plan.md §Constraints]
- [ ] CHK020 - Can the question be read and answered with the keyboard alone? [Accessibility, contracts/unsaved-answer.md]

## Dependencies

- [ ] CHK021 - Are MG-4103, MG-3939, MG-4260 and MG-4349 named with what each one owns? [Dependency, Spec §Assumptions]
