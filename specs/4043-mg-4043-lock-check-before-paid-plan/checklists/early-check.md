# Early Check Checklist: A locked song refuses the AI song request before the planning request is sent

**Purpose**: Requirements quality of the two refusals: before the payment and before the approval
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that the reviewer found the requirement well written, not that the code is done.

## Requirement Completeness

- [ ] CHK001 Is everything that must not happen after the first refusal listed (request, record, budget, consent)? [Completeness, Spec FR-002]
- [ ] CHK002 Is everything that must not be stored after the second refusal listed? [Completeness, Spec FR-004]
- [ ] CHK003 Is it specified what stays on the page after each refusal? [Completeness, Spec FR-003, FR-005]
- [ ] CHK004 Are the texts of both refusals written down? [Completeness, Contract refusals]

## Requirement Clarity

- [ ] CHK005 Is it clear which plan is tried before a plan exists? [Clarity, Spec Clarifications]
- [ ] CHK006 Is it clear which locks refuse and which let the request through? [Clarity, Spec Clarifications, FR-001]
- [ ] CHK007 Is the order of saving the brief, the lock question and the connection defined? [Clarity, Plan D4]

## Requirement Consistency

- [ ] CHK008 Do FR-001 and FR-004 name one deciding rule, the one of the session start? [Consistency, Spec FR-001, FR-004]
- [ ] CHK009 Does the repair question fit the statement that a refused song is not paid for? [Consistency, Spec Clarifications]

## Acceptance Criteria Quality

- [ ] CHK010 Can "no request, no budget" be counted? [Measurability, Spec SC-001]
- [ ] CHK011 Is there a planted failure for each ledger criterion? [Acceptance Criteria, Spec SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK012 Are a lock during the request and a lock during the review both covered? [Coverage, Spec Story 2]
- [ ] CHK013 Is the case that the page cannot foresee stated openly? [Edge Case, Spec Edge Cases]
- [ ] CHK014 Are unreadable locks, a missing connection and a classic song covered? [Edge Case, Spec Edge Cases]
- [ ] CHK015 Is the way back after each refusal specified? [Recovery, Spec 1.3, 2.3]

## Non-Functional Requirements

- [ ] CHK016 Is it required that songs without locks send the same bytes? [Coverage, Spec FR-006]
- [ ] CHK017 Is it required that the check itself never contacts an AI? [Privacy, Spec FR-007]

## Dependencies and Assumptions

- [ ] CHK018 Is the dependency on MG-3947 stated? [Dependency, Spec Assumptions]

## Notes

- Custom checklist; `/speckit-implement` reads its state and does not change it.
