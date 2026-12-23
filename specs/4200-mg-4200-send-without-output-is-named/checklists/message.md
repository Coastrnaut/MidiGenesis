# Message Checklist: A send without any output is named (MG-4200)

**Purpose**: is it written clearly when the message appears, what it says, when it goes away, and that it never acts?
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reader approved how the requirement is written, not that it is built. The boxes are open; a reader who did not write
the specification judges them.

## Requirement Completeness

- [ ] CHK001 Are all places named where the message appears? [Completeness, Spec §FR-001..003]
- [ ] CHK002 Is it specified what the message must say and what it must not hold? [Completeness, Spec §FR-007, §FR-009]
- [ ] CHK003 Is it stated what a person can do, and what the `STOP` file does not do? [Completeness, Spec §FR-007, §FR-011]

## Requirement Clarity

- [ ] CHK004 Is the start of the 5 minutes fixed to one moment? [Clarity, Spec §FR-001, §Clarifications]
- [ ] CHK005 Is "output" defined, with the error channel named? [Clarity, Spec §FR-004]
- [ ] CHK006 Is it clear how often each line is printed? [Clarity, Spec §FR-003, §FR-006]

## Requirement Consistency

- [ ] CHK007 Does "only a message" agree in the story, the requirement and the criteria? [Consistency, Spec §Story 3, §FR-005, §SC-003]
- [ ] CHK008 Is the border to the stall alarm of `factory watch` clear? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK009 Can each criterion be measured without a wait of minutes? [Measurability, Spec §FR-012, §SC-001..004]
- [ ] CHK010 Does each requirement have a scenario or a criterion? [Measurability, Spec §FR-001..013]

## Scenario and Edge Case Coverage

- [ ] CHK011 Are a short time limit, a runner that is gone and an ended send covered? [Coverage, Spec §Edge Cases]
- [ ] CHK012 Is it clear what happens on routes that do not store their output while it arrives? [Coverage, Spec §FR-008]
- [ ] CHK013 Are several sends at once and a clock that is set back covered? [Coverage, Spec §Edge Cases]
- [ ] CHK014 Is it stated what the status shows when the run's own notes cannot be written or read? [Coverage, Spec §Edge Cases]

## Dependencies and Assumptions

- [ ] CHK015 Is it stated what was not measured about the real program's first line? [Assumption, Spec §Assumptions]
- [ ] CHK016 Is the unknown cause named and left out of the scope? [Assumption, Spec §Assumptions]

## Public page

- [ ] CHK017 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-011]
