# Roundtrip Fidelity Checklist: MG-2628

**Purpose**: Requirements-quality review of losslessness, byte-identity, planted faults and scope limits
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text to meet the criterion; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 - Are all conditions that make a score pickup-shaped listed in one place? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the plan text for a pickup score specified line by line (PICKUP, meters, sections, patches)? [Completeness, Spec §FR-002, contracts/decompile-pickup.md]
- [x] CHK003 - Are the compared properties of a lossless roundtrip named (note events, meter map, tempo map)? [Completeness, Spec §FR-003]
- [x] CHK004 - Is the MIDI route for overflow lanes specified step by step (decompile, compile, export, re-import, fold)? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK005 - Is "note event" defined with its fields? [Clarity, Spec §Key Entities]
- [x] CHK006 - Is the folding rule for overflow lanes (by track name) stated? [Clarity, Spec §US2]
- [x] CHK007 - Is the bar numbering of a pickup plan stated unambiguously (bar 0 pickup, bar 1 first full bar)? [Clarity, Spec §FR-002]

## Requirement Consistency

- [x] CHK008 - Is the byte-identity rule for non-pickup scores consistent with the edge cases that fall back to the old path? [Consistency, Spec §FR-004, §Edge Cases]
- [x] CHK009 - Is the report change (loss of the gap section_fill note) consistent with "no new diagnostic code"? [Consistency, Spec §Clarifications, §FR-008]
- [x] CHK010 - Is the overlap behaviour in pickup scores consistent with MG-665 and MG-3764? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [x] CHK011 - Does each acceptance criterion name its ctest? [Measurability, Spec §FR-006, §FR-007]
- [x] CHK012 - Is a planted fault defined for AC-2 (pickup reading off) and for AC-1 (lost and added note)? [Measurability, Spec §SC-002, §SC-003]
- [x] CHK013 - Are the success criteria counted (0 differences, 0 filler sections)? [Measurability, Spec §SC-001]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are both inputs (project and MIDI file) covered for the pickup reading? [Coverage, Spec §US1 scenario 3]
- [x] CHK015 - Are genuine short first bars, bar-0 chords, one-bar pieces and non-rebuildable meters addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK016 - Are tempo changes and overlaps inside the pickup bar addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional, Dependencies and Assumptions

- [x] CHK017 - Are offline, 0 USD, Qt-free and deterministic constraints stated? [Non-Functional, Spec §FR-008, §Assumptions]
- [x] CHK018 - Is the absence of a new option, exit code or MGL construct stated? [Scope, Spec §FR-008]
- [x] CHK019 - Are AC-3..AC-5 named with the evidence that covers them? [Traceability, Spec §FR-009]
- [x] CHK020 - Is the assumption that a genuine short first bar may come back as PICKUP justified by equal compile output? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state; it does not change the markers.
