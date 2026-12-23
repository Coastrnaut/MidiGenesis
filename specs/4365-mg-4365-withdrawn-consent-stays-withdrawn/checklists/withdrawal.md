# Withdrawal Checklist: A withdrawn consent never comes back by itself (MG-4365)

**Purpose**: is it specified so that a withdrawal holds against every other program, and doubt always leads to a question?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reader approved how the requirement is written, not that it is built. The boxes are open; a reader who did not write
the specification judges them.

## Requirement Completeness

- [ ] CHK001 Are all kinds of consent named that a withdrawal must reach, with the place where each is stored? [Completeness, Spec §FR-002, data-model.md]
- [ ] CHK002 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-013, §Assumptions]
- [ ] CHK003 Is it said for each button what its withdrawal covers? [Completeness, contracts/consent-rule.md]
- [ ] CHK004 Is it said what happens when the withdrawal itself can't be stored? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK005 Is "came after" defined without a clock? [Clarity, Spec §FR-003]
- [ ] CHK006 Is each case of doubt named, with what it does and how the person gets out of it? [Clarity, Spec §FR-005, contracts/withdrawal-record.md]
- [ ] CHK007 Is it clear that a request already on its way in another program is not stopped? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [ ] CHK008 Is there exactly one rule for when a consent counts, and do MG-4353 and MG-4337 point to it? [Consistency, contracts/consent-rule.md]
- [ ] CHK009 Do FR-001 (never changed) and FR-005 (a closed gap) go together? [Consistency, Spec §FR-001, §FR-005]
- [ ] CHK010 Does "the number of the last withdrawal known" agree between the specification, the data model and the contract? [Consistency, Spec §FR-003, data-model.md]

## Acceptance Criteria Quality

- [ ] CHK011 Can each criterion be counted without judgement? [Measurability, Spec §SC-001..006]
- [ ] CHK012 Does each acceptance criterion of the ledger have a criterion here? [Traceability, Spec §SC-001, §SC-003, §SC-005]

## Scenario and Edge Case Coverage

- [ ] CHK013 Are a sleeping program, two open windows, two withdrawals at once and a loss of power covered? [Coverage, Spec §US1, §Edge Cases]
- [ ] CHK014 Is the way of older program versions described in both directions? [Coverage, Spec §Edge Cases, §FR-007]
- [ ] CHK015 Is it said what a new yes does in both programs? [Coverage, Spec §US1]

## Non-Functional Requirements

- [ ] CHK016 Is it said what an entry may not hold? [Privacy, Spec §FR-011]
- [ ] CHK017 Is it required that nothing changes for a person who never withdraws? [Compatibility, Spec §FR-009]

## Dependencies & Assumptions

- [ ] CHK018 Are the limits that stay named for the person, and not only here? [Assumption, Spec §FR-013, §Assumptions]
