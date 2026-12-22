# Proof Requirements Quality Checklist: MusicXML export, part 2 of 2 (MG-2320)

**Purpose**: Unit tests for the requirements of the provenance mark, dynamics and chord symbol proofs
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; not that code is done.

## Requirement Completeness
- [x] CHK001 - Is the place of the mark in the score (the identification block) stated? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the unmarked case (no mark given) stated as holding no mark? [Completeness, Spec §FR-001]
- [x] CHK003 - Is the read-back of the mark from the package's score specified? [Completeness, Spec §FR-002]
- [x] CHK004 - Is the report disposition for velocities (changed, never dropped) specified? [Completeness, Spec §FR-003]
- [x] CHK005 - Is the off case for chord symbols (no option, no symbol) specified? [Completeness, Spec §FR-004]

## Requirement Clarity
- [x] CHK006 - Is "identification fields" defined, given the ledger repeats AC-1 in AC-2? [Clarity, Assumptions]
- [x] CHK007 - Is the comparison of the read-back mark exact (byte for byte)? [Clarity, Clarifications]
- [x] CHK008 - Are the planted velocities and their expected levels named? [Clarity, Story 3]

## Consistency and Acceptance
- [x] CHK009 - Is each ledger AC mapped to exactly one named test with a planted fault? [Acceptance, Spec §FR-005, Clarifications]
- [x] CHK010 - Is the "no product change" rule consistent with what happens when a gap is found? [Consistency, Spec §FR-006]
- [x] CHK011 - Are the success criteria countable? [Measurability, Spec §SC-001..SC-004]

## Coverage and Dependencies
- [x] CHK012 - Are the edge cases (drums-only song, chord after the last measure) addressed? [Edge Case, Spec Edge Cases]
- [x] CHK013 - Are the features proved (MG-1225, MG-1266, MG-2246) named as dependencies? [Dependency, Spec Current state]
- [x] CHK014 - Is the privacy content of the mark (no prompt, path or person) referenced? [NFR, Plan Constitution VII]
