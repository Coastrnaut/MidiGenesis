# Contract Quality Checklist: Hook checks on actual notes

**Purpose**: Unit tests for the MG-1056 requirements (generation request, declared range, hard vs advisory checks,
identity rule, measure definitions, no-score rule)
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

**Review Ownership**: This checklist is a reviewer-owned requirements-quality review artifact. Mark an item `[x]` only when the reviewer determines the requirements-quality criterion is satisfied.
**Marker Semantics**: `[x]` means the criterion has been reviewed and satisfied for requirements quality. It does not mean implementation work is complete.

Depth: standard. Audience: reviewer before implement.

## Requirement Completeness

- [ ] CHK001 Are all request fields and every refusal code for an invalid request (count, bars, start, range, keep) listed? [Completeness, Spec §FR-001, §FR-002, Gap]
- [ ] CHK002 Is the fixed engine list and its order named? [Completeness, Spec §FR-001, §Assumptions]
- [ ] CHK003 Are the fields of the result (counts, candidates, kept index) specified? [Completeness, Spec §Key Entities]

## Requirement Clarity

- [ ] CHK004 Is the identity rule (exact and transposed copies) defined precisely in a functional requirement? [Clarity, Spec §US3, Gap]
- [ ] CHK005 Is each advisory measure (phrase, rhythm, contour, repetition) defined with its exact quantity? [Clarity, Spec §US2, Gap]
- [ ] CHK006 Is "centred in the lead role window" given with numbers? [Clarity, Spec §FR-002]
- [ ] CHK007 Is the seed derivation for each slot and retry stated exactly? [Clarity, Spec §FR-001, §Clarifications]

## Requirement Consistency

- [ ] CHK008 Do hard and advisory classes agree between the stories, FR-003 and the success criteria? [Consistency, Spec §FR-003, §SC-002]
- [ ] CHK009 Is the unusual-but-valid case (single pitch) consistent with the too-few and contour rules? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK010 Does R8F18-AC05 (POP-01) map to stories and success criteria? [Traceability, Spec §SC-001..SC-003]
- [ ] CHK011 Are the test and log that show each success criterion named? [Measurability, Gap]

## Coverage and Non-Functional

- [ ] CHK012 Are cases with fewer valid candidates than requested after retries specified? [Coverage, Spec §FR-005]
- [ ] CHK013 Is the no-score rule stated so that no field or text can carry a quality judgement? [Non-Functional, Spec §FR-006]
- [ ] CHK014 Are determinism, offline and Qt-free constraints stated? [Non-Functional, Spec §FR-008]
- [ ] CHK015 Is the dependency on MG-1054's finding record stated? [Dependency, Spec §FR-003]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
