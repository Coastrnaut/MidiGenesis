# Contract Quality Checklist: Repair inside protected scope refused

**Purpose**: Unit tests for the MG-1057 requirements (lock checks, scope check, refusal codes, hashes, no mutation)
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

**Review Ownership**: This checklist is a reviewer-owned requirements-quality review artifact. Mark an item `[x]` only when the reviewer determines the requirements-quality criterion is satisfied.
**Marker Semantics**: `[x]` means the criterion has been reviewed and satisfied for requirements quality. It does not mean implementation work is complete.

Depth: standard. Audience: reviewer before implement.

## Requirement Completeness

- [ ] CHK001 Is every refusal code listed with the condition that produces it? [Completeness, Spec §FR-004]
- [ ] CHK002 Is the order in which refusal conditions are tested stated in the requirements? [Completeness, Gap]
- [ ] CHK003 Is the canonical hash defined (input bytes and algorithm)? [Completeness, Spec §FR-004, §Clarifications]
- [ ] CHK004 Are all lock kinds (note, track, chord, region, malformed region) named? [Completeness, Spec §FR-002, §SC-001]

## Requirement Clarity

- [ ] CHK005 Is "scope change needed" given a defined content? [Clarity, Spec §FR-002]
- [ ] CHK006 Is "inside the finding's scope" defined for note fields and other items? [Clarity, Spec §FR-003]
- [ ] CHK007 Is the diff text format given exactly? [Clarity, Spec §FR-005]
- [ ] CHK008 Is the module that owns the request consistent between spec and plan? [Consistency, Spec §FR-001, Plan]

## Acceptance Criteria Quality

- [ ] CHK009 Does R8F13-AC04 map to scenarios and success criteria? [Traceability, Spec §SC-001..SC-003]
- [ ] CHK010 Are the test and log for each success criterion named? [Measurability, Gap]

## Coverage and Non-Functional

- [ ] CHK011 Are the no-preview, no-target and no-change cases specified? [Coverage, Spec §FR-004]
- [ ] CHK012 Is non-mutation of the input stated for every outcome? [Non-Functional, Spec §FR-001]
- [ ] CHK013 Is committing the repair left to the caller with no automatic write stated? [Scope, Spec §FR-005]
- [ ] CHK014 Are determinism, offline and Qt-free constraints stated? [Non-Functional, Spec §FR-006]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
