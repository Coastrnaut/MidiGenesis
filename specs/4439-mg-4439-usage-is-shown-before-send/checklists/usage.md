# Usage Checklist: The usage is shown before a send (MG-4439)

**Purpose**: is it specified so that the consent's promise is kept before every send, and so that nothing else gets weaker?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reader approved how the requirement is written, not that it is built. The boxes are open; a reader who did not write
the specification judges them.

## Requirement Completeness

- [ ] CHK001 Is the text of the window given for every state of the usage? [Completeness, Spec §The gap today, §FR-001..004, §FR-008]
- [ ] CHK002 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-010, §Assumptions]
- [ ] CHK003 Is it said that the owner's consent text does not change? [Completeness, Spec §FR-009]
- [ ] CHK004 Is it said which rules of the guard stay as they are? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK005 Is it clear what one press does when the usage has to be read first? [Clarity, Spec §FR-003, §US1/AC3, §US1/AC5]
- [ ] CHK006 Is it clear why nothing is read before the consent, and what the person is told instead? [Clarity, Spec §FR-002, §Clarifications]
- [ ] CHK007 Is the time for stopping a reading given as a number? [Clarity, Spec §US3/AC1, §SC-003]

## Requirement Consistency

- [ ] CHK008 Do the order for the first send of a song and "Send stays off until it is shown" fit together? [Consistency, Spec §FR-001, §FR-002]
- [ ] CHK009 Is the changed rule of MG-3662 (when a reading is taken) named? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [ ] CHK010 Can every criterion be counted without judgement? [Measurability, Spec §SC-001..004]
- [ ] CHK011 Does each requirement have a scenario, a criterion or a named document? [Measurability, Spec §FR-001..011]

## Scenario and Edge Case Coverage

- [ ] CHK012 Are a failed, a slow, a stopped, an old and an incomplete reading covered? [Coverage, Spec §US1..US3, §FR-008]
- [ ] CHK013 Is it said what happens with figures entered before the consent and while the usage is read? [Edge Case, Spec §US3/AC2, §Edge Cases]
- [ ] CHK014 Are Offline and Local only during a reading covered? [Edge Case, Spec §Edge Cases]

## Dependencies & Assumptions

- [ ] CHK015 Is it said what opening the window now starts, and what that can cost? [Assumption, Spec §Assumptions]
- [ ] CHK016 Is it said that song batches and the command line are not part of this? [Scope, Spec §Assumptions]
