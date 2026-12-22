# Credit Retry Requirements Quality Checklist: MG-1321

**Purpose**: Unit tests for the requirements of the same-cell retry after a confirmed credit rejection (classification, authorization, eligibility, same cell, bound, ledger entries, ambiguous outcomes, person-only actions, old route, operator boundary)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 Is "confirmed credit rejection before processing" defined by observable signals (credit refusal, error status, no tokens used)? [Completeness, Spec §FR-001, §Assumptions]
- [ ] CHK002 Are all eligibility conditions of the retry key listed? [Completeness, Spec §FR-002]
- [ ] CHK003 Are all fields of a cell attempt entry listed, including the mock flag? [Completeness, Spec §FR-005]
- [ ] CHK004 Is the resolution path for an uncertain attempt (who, which outcomes) specified? [Completeness, Spec §FR-006, §Clarifications]

## Requirement Clarity

- [ ] CHK005 Is the bound stated as a number with what counts toward it? [Clarity, Spec §FR-004, §Clarifications]
- [ ] CHK006 Is "same cell" defined so a changed request can be detected (content hash)? [Clarity, Spec §FR-003, §Clarifications]
- [ ] CHK007 Is "explicitly authorized" defined (person action, explicit flag, recorded time)? [Clarity, Spec §FR-008, §Clarifications]

## Requirement Consistency

- [ ] CHK008 Is the retry rule consistent with the existing "one send, one call" decorator rule (the retry is a separate opt-in step)? [Consistency, Spec §Clarifications, Plan research R2]
- [ ] CHK009 Is the retry key the same key the ring's announced rollover chose, so there is one rotation rule? [Consistency, Spec §FR-002]
- [ ] CHK010 Are the owner's paid-lane rules (rate limit never switches, refused cell reruns as the same cell) consistent with FR-006/FR-007? [Consistency, Spec §Background, §FR-007]

## Acceptance Criteria Quality

- [ ] CHK011 Are the success criteria countable (one retry, identical hash, two entries; zero retries in planted cases)? [Measurability, Spec §SC-001..SC-003]
- [ ] CHK012 Is the old-route criterion tied to named existing tests? [Measurability, Spec §SC-005, Plan §Technical Context]

## Scenario Coverage

- [ ] CHK013 Are unauthorized, no-terms and too-little-cap next keys each covered by a scenario? [Coverage, Spec §User Story 2]
- [ ] CHK014 Are disconnect, timeout, overload and rate limit each covered as no-retry cases? [Coverage, Spec §User Story 3]
- [ ] CHK015 Is the case of the authorized key also rejecting for credit (attempt 3 or stop) covered? [Coverage, Spec §User Story 1 scenario 2]

## Edge Case Coverage

- [ ] CHK016 Are local key-ring refusals before sending distinguished from provider rejections? [Edge Case, Spec §Edge Cases]
- [ ] CHK017 Are a rejection with tokens used, a cancellation and a revoked authorization mid-flight addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional Requirements

- [ ] CHK018 Are privacy limits on entries and outputs (labels, hashes, codes, times only) stated? [Privacy, Spec §FR-010]
- [ ] CHK019 Is it stated that every retry and stop is announced (no silent switch)? [Safety, Spec §FR-011]

## Dependencies & Assumptions

- [ ] CHK020 Is the operator-run part (authorizing real keys, paid lanes, real resolution) separated from the agent part? [Scope, Spec §Operator and agent parts]
- [ ] CHK021 Are the GUI panel and lane-driver adoption assigned to splits? [Dependency, Plan §Splits]
- [ ] CHK022 Is the mismatch between the ledger name and the acceptance recorded? [Assumption, Spec §Input name note]

## Notes

- Items are reviewed against spec.md, plan.md, research.md and contracts/cell-retry.md before `/speckit-analyze`.
