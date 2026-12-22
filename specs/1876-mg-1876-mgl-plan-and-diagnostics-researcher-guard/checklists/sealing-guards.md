# Sealing guards Checklist: method minimums and varied fields (MG-1876)

**Purpose**: Unit tests for the requirements of the sealing guards (AC-3, AC-4)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality item met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is the source of every method minimum named (the methods validation record), with no number fixed in the check? [Completeness, Spec §FR-002]
- [ ] CHK002 - Are the outcomes defined for a method with a minimum, without a minimum, and missing or not validated? [Completeness, Spec §FR-002, US1]
- [ ] CHK003 - Are both arm faults defined (an unregistered difference and identical arms), each with what the message names? [Completeness, Spec §FR-003]
- [ ] CHK004 - Is what the lock records specified (design hash, arm request hashes, method verdicts)? [Completeness, Spec §FR-004]
- [ ] CHK005 - Is the post-seal edit of the design file covered? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK006 - Is the mapping from each recorded minimum kind to the planned number explicit? [Clarity, Spec §Clarifications]
- [ ] CHK007 - Is "request field" defined precisely enough to compare (dotted paths, arrays whole, subtree coverage)? [Clarity, Spec §Clarifications]
- [ ] CHK008 - Is the set of credential field names listed, with case and depth rules? [Clarity, Spec §FR-005]

## Requirement Consistency

- [ ] CHK009 - Do the refusal codes in the clarifications, the contract and the acceptance scenarios agree? [Consistency, Spec §Clarifications]
- [ ] CHK010 - Does "no validated minimum is not passed" agree between AC-3, FR-002 and US1 scenario 3? [Consistency, Spec §FR-002]

## Acceptance Criteria Quality

- [ ] CHK011 - Are the success criteria countable (every planted design refused with its reason, no lock written)? [Measurability, Spec §SC-001]
- [ ] CHK012 - Is the test named, with one planted fault per refusal? [Measurability, Spec §FR-008]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Are the unreadable or ill-typed design file, a single-arm design and a missing planned number covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 - Is the no-design-file path stated as unchanged? [Compatibility, Spec §FR-006, §SC-003]

## Non-Functional, Dependencies and Scope

- [ ] CHK015 - Is it stated that credential values never enter a hash, the lock or a message? [Security, Spec §FR-005, US2]
- [ ] CHK016 - Are offline and 0 USD stated, and are AC-1 and AC-2 named as a split with their reasons? [Scope, Spec §Scope, Assumptions]

## Notes

- `/speckit-implement` reads these markers; it does not change them.
