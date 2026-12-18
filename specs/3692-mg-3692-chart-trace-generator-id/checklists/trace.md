# Trace Contract Requirements Checklist: MG-3692 generator ids in the edit trace

**Purpose**: Unit tests for the requirements of the trace format change (byte identity, refusals, MG-3691
compatibility, declared versus ran basis)
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text satisfies the item; it does not mean code is done.

## Requirement Completeness

- [x] CHK001 Are all four fields of the generator object, and the two extra declared-basis counts, named with types? [Completeness, Spec §Key Entities, data-model]
- [x] CHK002 Is the set of occurrence kinds that carry the generator id stated for both morph and write? [Completeness, Spec §FR-004, §FR-006]
- [x] CHK003 Are the exact refusal codes for chart-write and chart-replace declarations specified? [Completeness, Spec §FR-002]
- [x] CHK004 Is a limit on the number of declaration entries stated in the spec, not only the data model? [Gap, data-model]
- [x] CHK005 Are the MCP input schemas and CLI docs named as surfaces that must describe the declaration? [Completeness, Spec §FR-010]

## Requirement Clarity

- [x] CHK006 Is "catalogue version" defined precisely enough to recompute the digest independently? [Clarity, Spec §FR-009]
- [x] CHK007 Is "generated note span" defined in terms of directives, lanes and sections? [Clarity, Spec §Clarifications]
- [x] CHK008 Is the position basis of replace indices (before sorting or splitting) stated? [Clarity, Spec §Clarifications]
- [x] CHK009 Is the meaning of `basis: declared` versus `basis: ran` stated, including that declared spans are not regenerated? [Clarity, Spec §Clarifications, §Assumptions]

## Requirement Consistency

- [x] CHK010 Is the ownership of removed parent notes consistent between the fully declared and partly declared cases across FR-004, the contract and the edge cases? [Consistency, Spec §FR-004]
- [x] CHK011 Do FR-005 and the contract agree on when the scope trace keeps its `replace` directive? [Consistency, Spec §FR-005, contract]
- [x] CHK012 Are the refused ids in FR-002 the same list as the non-generator ops in FR-007 and MG-3691's rule? [Consistency, Spec §FR-002, §FR-007]

## Acceptance Criteria Quality

- [x] CHK013 Is byte identity measurable (same request, same trace digest) for traces with no generator? [Measurability, Spec §SC-002, §FR-008]
- [x] CHK014 Is "no Music number moves" turned into a checkable statement about stored traces and steps? [Measurability, Spec §SC-005]
- [x] CHK015 Is the MG-3691 compatibility outcome stated with an expected label for both a declared and an undeclared trace? [Measurability, Spec §SC-004, US4]

## Scenario and Edge Case Coverage

- [x] CHK016 Are declared notes that the writer changes or does not write (crossing notes, boundary policy) covered? [Edge Case, Spec §Edge Cases]
- [x] CHK017 Are disabled strategies, duplicate positions, empty lists and two entries with one strategy covered? [Coverage, Spec §Edge Cases, §FR-001]
- [x] CHK018 Is a morph that combines a catalogue strategy with explicit changes or a policy covered (only the strategy directive carries the generator)? [Coverage, Spec §US3, §FR-007]

## Dependencies and Assumptions

- [x] CHK019 Is the dependency on MG-3691's reader stated with the revision and how compatibility is shown without it on proto? [Dependency, Spec §Assumptions]
- [x] CHK020 Is the trust limit of a declaration (the writer's claim) stated so no reader mistakes it for a rerun? [Assumption, Spec §Assumptions]
