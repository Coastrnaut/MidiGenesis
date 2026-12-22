# Claims Honesty and Test Coverage Checklist: MG-2220

**Purpose**: Unit tests for the requirements of the MG-375 claim correction and its check
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean code is done.

## Requirement Completeness

- [ ] CHK001 - Does the spec state exactly which measured facts the corrected sentence may contain? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are the folders searched by the check named explicitly? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is the public documentation sweep's scope (which folders, which are excluded) defined? [Completeness, Spec §FR-005]
- [ ] CHK004 - Are the evidence sources for the MG-375 numbers named? [Traceability, Spec §Assumptions]

## Requirement Clarity

- [ ] CHK005 - Is the forbidden phrase given literally, with its letter-case rule? [Clarity, Spec §FR-002]
- [ ] CHK006 - Is "no new benefit claim" bounded to a checkable statement? [Clarity, Spec §FR-006, §SC-004]
- [ ] CHK007 - Is the check's failure output (file and line) specified? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK008 - Is keeping the generated document's "motivates the sets" sentence consistent with FR-006 and FR-007? [Consistency, Spec §Clarifications]
- [ ] CHK009 - Do the spec's numbers match the cited evidence (520 and 391 tool calls, 140 windows)? [Consistency, Spec §FR-001]

## Acceptance Criteria Quality

- [ ] CHK010 - Is each success criterion a count that a check can produce? [Measurability, Spec §SC-001..SC-004]
- [ ] CHK011 - Is the planted fault defined so that it fails when the check is removed or broken? [Acceptance Criteria, Spec §FR-004]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Are correct "no benefit is claimed" sentences excluded from the forbidden phrase? [Edge Case, Spec §Edge Cases]
- [ ] CHK013 - Is the treatment of lab records that quote the ledger row stated? [Coverage, Spec §Edge Cases]

## Dependencies and Assumptions

- [ ] CHK014 - Is the relation to MG-3126 (same grep oracle) recorded without merging the ids? [Assumption, Spec §Assumptions]
- [ ] CHK015 - Is it stated that no build, provider or person is needed? [Dependency, Spec §Clarifications]
