# Request identity and evidence checklist: MG-3836

**Purpose**: are the requirements about unchanged requests and the X3/X4 record complete and clear?
**Created**: 2026-12-21
**Note**: a tick means that the reviewer found the requirement well written; it says nothing about the code.

## Requirement Completeness

- [ ] CHK001 Is every request of the arms named that must stay unchanged? [Completeness, Spec FR-001]
- [ ] CHK002 Is it said what a factory batch takes from the plan prompt? [Completeness, Spec Clarifications, FR-003]
- [ ] CHK003 Are the other callers of the shared default listed with a decision for each? [Coverage, research R1, R4]

## Requirement Clarity

- [ ] CHK004 Is "before this change" tied to a fixed state? [Clarity, Spec Assumptions]
- [ ] CHK005 Is the difference between the ledger's "version 2" and the version 1 text of the first requests resolved? [Conflict, Spec Clarifications]
- [ ] CHK006 Is it stated who may move the shared default? [Clarity, contract rule 5]

## Acceptance Criteria Quality

- [ ] CHK007 Can "unchanged" be measured? [Measurability, SC-001]
- [ ] CHK008 Is the planted fault named? [Measurability, FR-005, SC-002]
- [ ] CHK009 Does the X3/X4 requirement ask for the source of each statement and for every row? [Traceability, FR-006, SC-003]

## Edge Cases and Constraints

- [ ] CHK010 Is an unknown default value covered? [Edge Case, Spec Edge Cases]
- [ ] CHK011 Are "nothing sent" and "no sealed material" written as requirements? [Security, FR-006]

## Notes
