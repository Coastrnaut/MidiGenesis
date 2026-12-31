# Recipient and Privacy Checklist: The model a window names is the model that is asked

**Purpose**: Check whether the requirements about the recipient of music and money, the words in the window and the records are complete, clear and testable
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the reviewer finds the requirement well written. It says nothing about the code. The boxes belong to the reviewer.

## Requirement Completeness

- [ ] CHK001 Is it stated for every kind of change (other model, other address, other provider, switched off) what the first press leads to? [Completeness, Spec §FR-002, §FR-004, Edge Cases]
- [ ] CHK002 Are all windows that name a model before a send covered, with a reason or a repair for each? [Completeness, Spec §FR-009]
- [ ] CHK003 Is it stated what is kept when the connection itself refuses after the action was recorded? [Completeness, Spec §Clarifications, §FR-005]
- [ ] CHK004 Is it stated which name the record of the second press holds? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK005 Is it defined which values are compared, so that "differ" has one meaning? [Clarity, Spec §FR-001, Key Entities]
- [ ] CHK006 Is the moment of the comparison given relative to the question about an imported song, the consent question and the request? [Clarity, Spec §FR-003, §FR-005]
- [ ] CHK007 Is it clear what the message has to say: that the AI changed, that nothing was sent, and what to press? [Clarity, Spec §FR-002]
- [ ] CHK008 Is it clear when the Write panel counts the AI as changed? [Clarity, Spec §Clarifications, §FR-008]

## Requirement Consistency

- [ ] CHK009 Do the requirements on stored records agree between the window (nothing stored) and the connection (ends as failed)? [Consistency, Spec §FR-002, §FR-005]
- [ ] CHK010 Does the exception for an accepted cloud offer agree with the rule that a request goes only to the named model? [Consistency, Spec §FR-006, Assumptions]
- [ ] CHK011 Do the requirements keep the project's rule of no silent switch and no second send by itself? [Consistency, Spec §FR-010]

## Acceptance Criteria Quality

- [ ] CHK012 Can the outcome of the first and of the second press be counted in requests? [Measurability, Spec §SC-001, §SC-002]
- [ ] CHK013 Is there a criterion that shows that nothing changes for a person who changed nothing? [Measurability, Spec §SC-003]
- [ ] CHK014 Is it stated how the tests prove that they catch the fault? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK015 Is a change during the question about an imported song covered? [Coverage, Spec §Edge Cases, §FR-003]
- [ ] CHK016 Is a change while a request is running covered, also for the remaining alternatives? [Coverage, Spec §Edge Cases]
- [ ] CHK017 Is a change made by another window or program covered? [Coverage, Spec §User Story 2]

## Dependencies & Assumptions

- [ ] CHK018 Are the neighbouring features named, with what each already refuses? [Dependency, Spec §Background]
