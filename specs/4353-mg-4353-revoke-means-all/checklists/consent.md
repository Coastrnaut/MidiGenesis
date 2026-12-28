# Consent Checklist: Revoke withdraws every consent, and a new yes works again (MG-4353)

**Purpose**: is it specified so that a person can rely on Revoke, hears when it failed, and is not locked out afterwards?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reader approved how the requirement is written, not that it is built. The boxes are open; a reader who did not write the
specification judges them.

## Requirement Completeness

- [ ] CHK001 Is every kind of consent named that lets something go to an AI, and is each one covered or excluded with a reason? [Completeness, Spec §FR-001, §Clarifications]
- [ ] CHK002 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-012, §Assumptions]
- [ ] CHK003 Is it said for each of the three buttons exactly what it takes back? [Completeness, Spec §FR-001, §FR-002]
- [ ] CHK004 Is it said what the message holds in each case: stored, not stored, nothing there, leftovers, stopped request, open batch? [Completeness, Spec §FR-003, §FR-004, §FR-014, contracts/revoke-messages.md]
- [ ] CHK005 Are the paths named on which a new yes must work? [Completeness, Spec §FR-008, §SC-003]

## Requirement Clarity

- [ ] CHK006 Is "not taken back for good" explained so that the person knows what is safe now and what is not? [Clarity, Spec §FR-004, §FR-005]
- [ ] CHK007 Is it clear what "stopped at once" means for a single request and for a song batch, and why they differ? [Clarity, Spec §FR-007, §Assumptions]
- [ ] CHK008 Is it clear what happens to a preview that was open during the withdrawal? [Clarity, Spec §US3]

## Requirement Consistency

- [ ] CHK009 Do FR-005 (nothing goes out here) and FR-004 (it may elsewhere) stand beside each other without contradiction? [Consistency, Spec §FR-004, §FR-005]
- [ ] CHK010 Does the treatment of a write-protected consent file agree with AC-2 of the ledger and with MG-4365? [Consistency, Spec §Assumptions]
- [ ] CHK011 Do FR-008 and the rule that a refused connection never sends again go together? [Consistency, Spec §FR-008, §FR-009]

## Acceptance Criteria Quality

- [ ] CHK012 Can each criterion be counted without judgement? [Measurability, Spec §SC-001..006]
- [ ] CHK013 Does each requirement have a scenario, a criterion or a named document? [Traceability, Spec §FR-001..014]

## Scenario and Edge Case Coverage

- [ ] CHK014 Are paid answers protected in every case: running request, whole answer that arrived, open batch? [Coverage, Spec §FR-007, §FR-014, §SC-005]
- [ ] CHK015 Are Offline, no consent, and pressing twice covered? [Coverage, Spec §Edge Cases]
- [ ] CHK016 Is it said that the counts and limits of the session go on? [Coverage, Spec §FR-010, §SC-004]

## Non-Functional Requirements

- [ ] CHK017 Are the messages required to be reachable by a screen reader and to stay visible? [Coverage, Spec §FR-003]
- [ ] CHK018 Is it said what no message may show? [Privacy, Spec §FR-006]

## Dependencies & Assumptions

- [ ] CHK019 Is the order of the three consent features stated with its reason? [Dependency, Spec §Assumptions]
