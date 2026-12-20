# Section Activity Requirements Checklist: MG-1967

**Purpose**: Unit tests for the requirements of the section-activity guard
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Are all three override kinds named in AC-1 (mute, entry, density) mapped to planned states? [Completeness, Spec §FR-001]
- [x] CHK002 - Are both ways a track can enter late (SECTIONS, energy_entry) defined? [Completeness, Assumptions]
- [x] CHK003 - Are the realised counts (notes, onsets, carried, unthinned) defined per cell? [Completeness, Spec §FR-002, §FR-003]

## Requirement Clarity

- [x] CHK004 - Is "sounds" defined (a note starting inside the section, held notes carried)? [Clarity, Spec §Edge Cases]
- [x] CHK005 - Is "thinned" defined measurably against a named reference compile? [Clarity, Spec §FR-004, Clarifications]
- [x] CHK006 - Is the default entry for roles under ARRANGE ENERGY stated? [Clarity, Plan]

## Requirement Consistency

- [x] CHK007 - Do the violation codes match between spec, data model and contract? [Consistency]
- [x] CHK008 - Is "no output change" consistent with the report being library-only? [Consistency, Spec §FR-005, Assumptions]

## Acceptance Criteria Quality

- [x] CHK009 - Does the test's fail case (a muted track still sounds) map to one violation code? [Traceability, Spec §US1 scenario 5]
- [x] CHK010 - Are SC-001..SC-003 checkable on planted plans without listening? [Measurability]

## Edge Case Coverage

- [x] CHK011 - Are non-compiling plans, theme cells with density, repeated section names and resting playing cells addressed? [Edge Case, Spec §Edge Cases, Clarifications]

## Non-Functional

- [x] CHK012 - Are determinism and Qt-free requirements stated? [Spec §FR-005]
