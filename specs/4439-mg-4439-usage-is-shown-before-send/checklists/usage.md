# Usage Checklist: The usage is shown before a send (MG-4439)

**Purpose**: is it specified so that the consent's promise is kept before every send, and so that nothing else gets weaker?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reader approved how the requirement is written, not that it is built. The boxes are open; a reader who did not write
the specification judges them.

## Requirement Completeness

- [x] CHK001 Is the text of the window given for every state of the usage? [Completeness, Spec §The gap today, §FR-001..004, §FR-008] (reader tick00, 2026-12-24: right)
- [x] CHK002 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-010, §Assumptions] (reader tick00, 2026-12-24: right)
- [x] CHK003 Is it said that the owner's consent text does not change? [Completeness, Spec §FR-009] (reader tick00, 2026-12-24: right)
- [x] CHK004 Is it said which rules of the guard stay as they are? [Completeness, Spec §FR-007] (reader tick00, 2026-12-24: right)

## Requirement Clarity

- [x] CHK005 Is it clear what one press does when the usage has to be read first? [Clarity, Spec §FR-003, §US1/AC3, §US1/AC5] (reader tick00, 2026-12-24: right)
- [x] CHK006 Is it clear why nothing is read before the consent, and what the person is told instead? [Clarity, Spec §FR-002, §Clarifications] (reader tick00, 2026-12-24: right)
- [x] CHK007 Is the time for stopping a reading given as a number? [Clarity, Spec §US3/AC1, §SC-003] (reader tick00, 2026-12-24: right)

## Requirement Consistency

- [x] CHK008 Do the order for the first send of a song and "Send stays off until it is shown" fit together? [Consistency, Spec §FR-001, §FR-002] (reader tick00, 2026-12-24: right)
- [x] CHK009 Is the changed rule of MG-3662 (when a reading is taken) named? [Consistency, Spec §Assumptions] (reader tick00, 2026-12-24: right)

## Acceptance Criteria Quality

- [x] CHK010 Can every criterion be counted without judgement? [Measurability, Spec §SC-001..004] (reader tick00, 2026-12-24: right)
- [x] CHK011 Does each requirement have a scenario, a criterion or a named document? [Measurability, Spec §FR-001..011] (gate 4c review 2026-12-25: met, FR-001..FR-008 have US1..US3 scenarios and SC-001..SC-004; FR-010 names docs/guides/privacy-security.md 'What is sent' (spec.md:145); FR-009 and FR-011 are no-change and no-provider constraints checked by diff and the stand-in)

## Scenario and Edge Case Coverage

- [x] CHK012 Are a failed, a slow, a stopped, an old and an incomplete reading covered? [Coverage, Spec §US1..US3, §FR-008] (reader tick00, 2026-12-24: right)
- [x] CHK013 Is it said what happens with figures entered before the consent and while the usage is read? [Edge Case, Spec §US3/AC2, §Edge Cases] (reader tick00, 2026-12-24: right)
- [x] CHK014 Are Offline and Local only during a reading covered? [Edge Case, Spec §Edge Cases] (reader tick00, 2026-12-24: right)

## Dependencies & Assumptions

- [x] CHK015 Is it said what opening the window now starts, and what that can cost? [Assumption, Spec §Assumptions] (reader tick00, 2026-12-24: right)
- [x] CHK016 Is it said that song batches and the command line are not part of this? [Scope, Spec §Assumptions] (reader tick00, 2026-12-24: right)
