# Schema and Ingestion Checklist: MG-2216

**Purpose**: Requirements-quality review of the role result /2 schema and claim ingestion
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned; `[x]` means the reviewer judged the requirement text satisfies the item.

## Requirement Completeness

- [x] CHK001 - Are all claim fields named with required/optional status and type? [Completeness, Spec §FR-001, data-model.md]
- [x] CHK002 - Are the bounds for count, text, evidence and track stated with numbers? [Completeness, Spec §FR-003]
- [x] CHK003 - Is the issue code and path for every claim refusal specified? [Completeness, Spec §FR-003, contract]

## Requirement Clarity

- [x] CHK004 - Is "cleaned like findings" defined by reference to an existing rule rather than left open? [Clarity, Spec §FR-004, research.md R2]
- [x] CHK005 - Is the schema selection rule (by the result's schema value) unambiguous, including unknown ids? [Clarity, Spec §FR-003, §Edge Cases]

## Requirement Consistency

- [x] CHK006 - Do the byte-identity promises for /1 agree across spec, plan and contract? [Consistency, Spec §FR-002]
- [x] CHK007 - Is the result-hash rule consistent between FR-005, the clarification and the contract? [Consistency]

## Acceptance Criteria Quality

- [x] CHK008 - Are success criteria countable and tied to named cases? [Measurability, Spec §SC-001..SC-004]

## Scenario and Edge Case Coverage

- [x] CHK009 - Is the behaviour of an empty `claims` array defined? [Edge Case, Gap]
- [x] CHK010 - Are claims without bar and track covered? [Edge Case, Spec §Edge Cases]
- [x] CHK011 - Is the quarantined case defined to return no claims? [Coverage, Spec §FR-004]

## Non-Functional, Dependencies and Assumptions

- [x] CHK012 - Is the Qt-free, offline constraint stated? [Non-Functional, Spec §FR-006]
- [x] CHK013 - Are the out-of-scope adoptions (prompts, GUI, journal, claim truth checking) recorded? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
