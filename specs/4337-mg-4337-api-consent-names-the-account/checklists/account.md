# Account Checklist: The consent for the Claude API names the account and ends with it (MG-4337)

**Purpose**: is it specified so that no account pays that the person did not agree to, and nothing about it leaks?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reader approved how the requirement is written, not that it is built. The boxes are open; a reader who did not write the
specification judges them.

## Requirement Completeness

- [ ] CHK001 Are all ways named on which a person can change the account or key? [Completeness, Spec §US1, §SC-001]
- [ ] CHK002 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-010, §Assumptions]
- [ ] CHK003 Is it said which consents are covered and which are not, with the reason? [Completeness, Spec §Clarifications, §Assumptions]

## Requirement Clarity

- [ ] CHK004 Is "the same account" defined for a changed key and for a changed name? [Clarity, Spec §FR-003, §FR-004]
- [ ] CHK005 Is the account's name fixed for each kind of account? [Clarity, Spec §FR-001, contracts/account-in-consent.md]

## Requirement Consistency

- [ ] CHK006 Do FR-001 (a new value) and FR-002 (no other word) go together with the owner's words and with MG-4437? [Consistency, Spec §FR-001, §FR-002]
- [ ] CHK007 Does the head of the tab, which stays "studio", contradict the question? [Consistency, Spec §Clarifications]
- [ ] CHK008 Does the check agree with the one consent rule of MG-4365? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [ ] CHK009 Can each criterion be counted without judgement? [Measurability, Spec §SC-001..005]

## Scenario and Edge Case Coverage

- [ ] CHK010 Is a change during the open question, and between question and send, covered? [Coverage, Spec §Edge Cases, §FR-005]
- [ ] CHK011 Is the way back to the first account covered? [Coverage, Spec §US3]
- [ ] CHK012 Is it said what happens with a yes from before this version? [Coverage, Spec §FR-008]

## Non-Functional Requirements

- [ ] CHK013 Is it said what may be stored about the account and what not? [Privacy, Spec §FR-006, §FR-007]

## Dependencies & Assumptions

- [ ] CHK014 Is the open question for the owner put so that it can be answered with yes or no? [Assumption, Spec §Assumptions]
