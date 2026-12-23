# Consent Checklist: A changed consent text asks again (MG-4374)

**Purpose**: is it written clearly when an old yes counts, when the person is asked again and what a refusal does?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reader approved how the requirement is written, not that it is built. The boxes are open; a reader who did not write
the specification judges them.

## Requirement Completeness

- [ ] CHK001 Are all conditions named under which a stored consent counts? [Completeness, Spec §FR-001, §FR-002, §FR-007]
- [ ] CHK002 Is it specified what a refusal starts, sends and stores? [Completeness, Spec §FR-004]
- [ ] CHK003 Is every place named that checks the consent before a send? [Completeness, Spec §FR-003, §FR-006]
- [ ] CHK004 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-009, §Assumptions]

## Requirement Clarity

- [ ] CHK005 Is "today's text" defined, with the version and model that fill it? [Clarity, Spec §FR-001, §Clarifications]
- [ ] CHK006 Is it clear that the question comes before any program start, the usage report included? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK007 Do "asks again" and "doesn't ask again" leave no case in between? [Consistency, Spec §FR-001, §FR-005]
- [ ] CHK008 Do the rule of the window and the rule of the send agree? [Consistency, Spec §FR-003, §FR-006]

## Acceptance Criteria Quality

- [ ] CHK009 Can each criterion be counted with a stand-in program? [Measurability, Spec §SC-001..003, §FR-011]
- [ ] CHK010 Does each requirement have a scenario, a criterion or a named document? [Measurability, Spec §FR-001..012]

## Scenario and Edge Case Coverage

- [ ] CHK011 Are a missing, a damaged and a withdrawn entry covered? [Coverage, Spec §Edge Cases]
- [ ] CHK012 Is it stated what happens when the text returns to an earlier wording? [Coverage, Spec §Clarifications]
- [ ] CHK013 Are several songs with their own entries covered? [Coverage, Spec §Edge Cases]

## Dependencies and Assumptions

- [ ] CHK014 Is the scope over the other stored consents clear, and where the findings go? [Assumption, Spec §FR-010]
- [ ] CHK015 Is it stated why the approval of a song batch is not part of this? [Assumption, Spec §Assumptions]
- [ ] CHK016 Is it stated that the person isn't told why the question returns, and why? [Assumption, Spec §Assumptions]
