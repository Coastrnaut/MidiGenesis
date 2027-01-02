# Cost Requirements Checklist: The cost that is shown and booked is the true one

**Purpose**: Review of the requirements about booked and shown amounts, for an outside judge before the feature joins
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the reviewer found the requirement well written. It says nothing about the code. The builder ticks nothing here.

## Requirement Completeness

- [ ] CHK001 Is a booked amount specified for every way in which an answer of the AI verbs can end? [Completeness, Spec §FR-001, §FR-002, §FR-008, Contract]
- [ ] CHK002 Are all four cases of the plan step (price, no price, another reason, model on this computer) specified? [Completeness, Spec §FR-004]
- [ ] CHK003 Is every place that must agree on the cost of one request named? [Completeness, Spec §FR-006, §SC-004]
- [ ] CHK004 Is it specified what happens before a send when a long Haiku 5.5 request has no known cost? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK005 Is "begun answer" defined so that two readers classify the same failure alike? [Clarity, Spec §Key Entities, §Edge Cases]
- [ ] CHK006 Is "dated version" defined without room for a name that only resembles the chosen one? [Clarity, Spec §Key Entities, §Clarifications]
- [ ] CHK007 Is it clear which tokens count towards the limit of 100,000? [Clarity, Spec §FR-005]
- [ ] CHK008 Is the shown amount described as an estimate, never as a maximum? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK009 Do the rules for a begun billing error (amount kept, AI verbs stopped) agree between the stories, the requirements and the contract? [Consistency, Spec §US1, §FR-002]
- [ ] CHK010 Is the treatment of a clearly different served model consistent between the clarifications, FR-006 and the assumptions? [Consistency, Spec §FR-006]
- [ ] CHK011 Does FR-010 agree with FR-005, the only requirement that can block a request? [Consistency, Spec §FR-010]

## Acceptance Criteria Quality

- [ ] CHK012 Is every success criterion a figure that can be measured with stand-in models? [Measurability, Spec §SC-001 to §SC-006]
- [ ] CHK013 Do the example amounts follow from the stated tokens and prices? [Measurability, Spec §US1, §US4, §US5]

## Scenario and Edge Case Coverage

- [ ] CHK014 Are a declined answer without a reported use, a cancelled begun answer and an empty brief covered? [Coverage, Spec §Edge Cases]
- [ ] CHK015 Is it stated what happens to a stored consent when the currency stays or changes? [Coverage, Spec §FR-009, §Edge Cases]

## Dependencies and Assumptions

- [ ] CHK016 Are the source and the date of the Haiku 5.5 prices given, and is the unknown billing of a broken-off answer stated as an assumption? [Assumption, Spec §Background, §Assumptions]
- [ ] CHK017 Is it clear what this feature leaves out, and which new sentences wait for the owner? [Dependency, Spec §Assumptions, Contract §Wording]
