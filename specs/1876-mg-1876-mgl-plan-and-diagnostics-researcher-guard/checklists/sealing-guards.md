# Sealing guards Checklist: method minimums and varied fields (MG-1876)

**Purpose**: Unit tests for the requirements of the sealing guards (AC-3, AC-4)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality item met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is the source of every method minimum named (the methods validation record), with no number fixed in the check? [Completeness, Spec §FR-002]
- [x] CHK002 - Are the outcomes defined for a method with a minimum, without a minimum, and missing or not validated? [Completeness, Spec §FR-002, US1]
- [x] CHK003 - Are both arm faults defined (an unregistered difference and identical arms), each with what the message names? [Completeness, Spec §FR-003]
- [x] CHK004 - Is what the lock records specified (design hash, arm request hashes, method verdicts)? [Completeness, Spec §FR-004]
- [x] CHK005 - Is the post-seal edit of the design file covered? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK006 - Is the mapping from each recorded minimum kind to the planned number explicit? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is "request field" defined precisely enough to compare (dotted paths, arrays whole, subtree coverage)? [Clarity, Spec §Clarifications]
- [x] CHK008 - Is the set of credential field names listed, with case and depth rules? [Clarity, Spec §FR-005]

## Requirement Consistency

- [x] CHK009 - Do the refusal codes in the clarifications, the contract and the acceptance scenarios agree? [Consistency, Spec §Clarifications]
- [x] CHK010 - Does "no validated minimum is not passed" agree between AC-3, FR-002 and US1 scenario 3? [Consistency, Spec §FR-002]

## Acceptance Criteria Quality

- [x] CHK011 - Are the success criteria countable (every planted design refused with its reason, no lock written)? [Measurability, Spec §SC-001]
- [x] CHK012 - Is the test named, with one planted fault per refusal? [Measurability, Spec §FR-008]

## Scenario and Edge Case Coverage

- [x] CHK013 - Are the unreadable or ill-typed design file, a single-arm design and a missing planned number covered? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Is the no-design-file path stated as unchanged? [Compatibility, Spec §FR-006, §SC-003]

## Non-Functional, Dependencies and Scope

- [x] CHK015 - Is it stated that credential values never enter a hash, the lock or a message? [Security, Spec §FR-005, US2]
- [x] CHK016 - Are offline and 0 USD stated, and are AC-1 and AC-2 named as a split with their reasons? [Scope, Spec §Scope, Assumptions]

## Notes

- `/speckit-implement` reads these markers; it does not change them.
