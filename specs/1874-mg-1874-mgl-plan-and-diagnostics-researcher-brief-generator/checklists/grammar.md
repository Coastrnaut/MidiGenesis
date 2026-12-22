# Grammar Requirements Checklist: Seeded brief generation (MG-1874)

**Purpose**: Review the requirements quality of the brief generator and checker before tasks
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Is the seed rule stated step by step (input bytes, digest, byte order, modulo, list lengths)? [Completeness, Spec §FR-001]
- [ ] CHK002 Is the exact text of every field line specified? [Completeness, Spec §Clarifications]
- [ ] CHK003 Is the accepted grammar hash stated as one value, and the source document and revision named? [Completeness, Spec §Input, §FR-003]
- [ ] CHK004 Are all eight automatic rules V1-V8 referenced to their source definitions? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK005 Is the V8 counting of sentences and words defined? [Clarity, Spec §Clarifications]
- [ ] CHK006 Is the input for V7 (seed and k) defined, with its not-applicable case? [Clarity, Spec §US2-3]
- [ ] CHK007 Is it stated that the generator writes no description? [Clarity, Spec §FR-002, §Assumptions]

## Requirement Consistency

- [ ] CHK008 Do the scenarios and FR-005 agree that V9, copying and artist imitation are never run? [Consistency, Spec §US2-1, §FR-005]
- [ ] CHK009 Is the zero-seed test vector consistent with the seed rule as stated? [Consistency, Spec §US1-1, §SC-001]

## Scenario and Edge Case Coverage

- [ ] CHK010 Are refusals defined for an unknown grammar hash, a malformed seed and k outside 1..8? [Coverage, Spec §US1-3, §US1-4]
- [ ] CHK011 Is one planted defect per rule named as required coverage? [Coverage, Spec §FR-007, §SC-002]
- [ ] CHK012 Are CR line ends and extra lines covered? [Edge Case, Spec §Edge Cases]

## Non-Functional

- [ ] CHK013 Is byte-identical output stated as a measurable outcome? [Spec §SC-003]
- [ ] CHK014 Are offline operation and no provider call stated? [Security, Spec §FR-006]
- [ ] CHK015 Is the scope limited to the dev stream, with the other streams excluded? [Scope, Spec §Assumptions]
- [ ] CHK016 Is it stated that briefs carry no notes, so no music is copied? [Spec §Input (grammar F9)]

## Notes

- `/speckit-implement` reads checklist state; it does not change the markers.
