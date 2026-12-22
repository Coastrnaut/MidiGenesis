# Contracts Requirements Quality Checklist: MG-2664

**Purpose**: Validate the requirements for the album, export, analyze and metrics contracts
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement-quality criterion met, not that work is built.
`/speckit-implement` reads these markers and never changes them.

## Requirement Completeness

- [x] CHK001 - Is the source of the exact metric ids named, and is it independent of the command under test? [Completeness, Spec §FR-002]
- [x] CHK002 - Are all refused audio formats listed with exit code, error code and the no-file outcome? [Completeness, Spec §FR-003]
- [x] CHK003 - Is the evidence for the offline wav and package preview stated (render record, preview file, no SoundFont record)? [Completeness, Spec §FR-004]
- [x] CHK004 - Are the fixture songs, their keys and the two expected key-flow values stated? [Completeness, Clarifications Q1]
- [x] CHK005 - Are all export formats covered by the read-only requirement named? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK006 - Is the key-flow distance rule stated well enough to compute by hand? [Clarity, Spec §Assumptions, research R3]
- [x] CHK007 - Is "energy order values" defined (position 1..N, energy 0..1, energy per track)? [Clarity, Clarifications Q2]
- [x] CHK008 - Is the workspace state record defined (head, branches, album head)? [Clarity, Clarifications Q3]

## Requirement Consistency

- [x] CHK009 - Is the AC-1 proof consistent with the passed MG-691 test name? [Consistency, Spec §FR-001]
- [x] CHK010 - Is the "no product change" scope consistent across spec, clarifications and plan? [Consistency, Spec §FR-008, Clarifications Q5]

## Acceptance Criteria Quality

- [x] CHK011 - Are the success criteria countable (ids, formats, orders, export runs, planted faults)? [Measurability, Spec §SC-001..SC-005]
- [x] CHK012 - Is each planted fault paired with the comparison that must reject it? [Acceptance Criteria, Spec §FR-007]

## Scenario and Edge Case Coverage

- [x] CHK013 - Are unknown metric values, unreadable keys and refused exports writing no manifest addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Is the reorder done only by the person's explicit order command, never by the check? [Coverage, Spec §FR-008]

## Non-Functional and Dependencies

- [x] CHK015 - Are offline operation, 0 USD and no metric registry row stated? [Non-Functional, Spec §FR-008]
- [x] CHK016 - Is the dependency on the generated catalogue being fresh (kept by its own check) stated? [Dependency, research R1]
