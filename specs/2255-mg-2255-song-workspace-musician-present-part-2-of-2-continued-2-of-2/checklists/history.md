# Version List Requirements Quality Checklist: MG-2255 AC-1

**Purpose**: Unit tests for the requirements on listing every version, paging bounds, reopen and restore
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement quality met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Is "every version" defined (which branch, which line of versions, order)? [Completeness, Spec §FR-001, Clarifications]
- [ ] CHK002 Is the behaviour for an explicit limit stated, including its upper bound? [Completeness, Spec §FR-002]
- [ ] CHK003 Is the per-read bound of the service stated? [Completeness, Spec §FR-006, Clarifications]
- [ ] CHK004 Is "reopen" defined? [Completeness, Spec §Clarifications]
- [ ] CHK005 Is restore defined as appending exactly one version and removing none? [Completeness, Spec §FR-004, SC-002]

## Requirement Clarity and Consistency

- [ ] CHK006 Are the requirement ids in order and unique? [Consistency, Spec §Requirements]
- [ ] CHK007 Do the contract and FR-002 agree on the limit cap? [Consistency, contracts/history-list.md]
- [ ] CHK008 Is the scope split (AC-2..AC-5 not in this pass) stated without contradicting the ledger AC? [Clarity, Spec §Scope]

## Scenario and Edge Case Coverage

- [ ] CHK009 Are short histories (1 and 3 versions) covered? [Edge Case, Spec §Edge Cases, US1 scenario 3]
- [ ] CHK010 Is a history longer than one page (over 1,000) covered? [Coverage, Spec §US1]
- [ ] CHK011 Are other branches' versions excluded explicitly? [Edge Case, Spec §Edge Cases]

## Acceptance Criteria and Non-Functional

- [ ] CHK012 Are the success criteria countable? [Measurability, Spec §SC-001..003]
- [ ] CHK013 Is a time bound for listing a long history stated? [Non-Functional, plan.md]

## Dependencies and Assumptions

- [ ] CHK014 Is the no-schema-change / no-migration assumption stated? [Assumption, plan.md, data-model.md]

## Notes

- Reviewed by the feature agent before analyze; see below.
