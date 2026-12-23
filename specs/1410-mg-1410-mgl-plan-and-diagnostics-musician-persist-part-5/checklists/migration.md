# Migration Requirements Checklist: MGL loader version migration (MG-1410)

**Purpose**: Requirements-quality review of identity, note keeping, refusals, planted faults and byte-identity
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 Is the identity outcome for a version 1 plan stated for both text and JSON forms? [Completeness, Spec §FR-001]
- [x] CHK002 Is "every note kept" defined by the exact note fields compared and their order? [Completeness, Spec §FR-002, Clarifications]
- [x] CHK003 Are all refused version classes listed (newer, 0, non-integer, missing step)? [Completeness, Spec §FR-003, §FR-004, Edge Cases]
- [x] CHK004 Is the test plan named, and is it stated that it is read unchanged? [Completeness, Clarifications]

## Requirement Clarity

- [x] CHK005 Is the identity proof method (canonical text equality) stated, with the reason compiling is not used? [Clarity, Clarifications]
- [x] CHK006 Does each refusal name its stable code and the supported version text the message must contain? [Clarity, Spec §US2, contracts/version-refusals.md]
- [x] CHK007 Is the synthetic version 2 step described as synthetic, not a real MGL 2? [Clarity, Assumptions]

## Requirement Consistency

- [x] CHK008 Are FR-001, the US1 independent test and the clarification consistent on the identity proof? [Consistency]
- [x] CHK009 Do the codes in the spec match the plan's refusal contract? [Consistency, contracts/version-refusals.md]

## Acceptance Criteria Quality

- [x] CHK010 Are SC-001..SC-003 measurable as counts (notes kept, refusals, faults caught)? [Measurability, Spec §SC]
- [x] CHK011 Does the acceptance name the test and both failure conditions of AC-5? [Traceability, Spec Input]

## Scenario and Edge Coverage

- [x] CHK012 Is "no down-conversion" stated for a newer version? [Coverage, Spec §FR-003]
- [x] CHK013 Is it stated that a refused input returns no partial document? [Edge Case, Edge Cases]
- [x] CHK014 Are both planted faults specified with what must catch them? [Coverage, Spec §FR-005]

## Non-Functional and Constraints

- [x] CHK015 Is byte-identity of codes, messages, MGL files and corpus stated as a requirement? [Spec §FR-006]
- [x] CHK016 Are Qt-free and offline constraints recorded? [Constitution, plan.md]

## Notes

- `/speckit-implement` reads these markers and does not change them.
