# Promotion Preview Requirements Checklist (MG-3025)

**Purpose**: Unit tests for the requirements of the promotion preview timing and conflicts
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it says nothing about implementation.

## Timing

- [ ] CHK001 - Is "timing" defined by named units (bar, beat, tick within the beat, length) with their numbering base? [Clarity, Spec §FR-002]
- [ ] CHK002 - Is it defined which version's meter places each side of a note? [Clarity, Clarifications]
- [ ] CHK003 - Is the side where a note is absent (added, removed) defined? [Edge Case, Spec §FR-002]
- [ ] CHK004 - Is it stated whether tempo enters timing? [Clarity, Clarifications]

## Conflicts

- [ ] CHK005 - Is a "conflicting edit" defined by a comparison (base to target head, base to candidate, same note id)? [Clarity, Spec §FR-003]
- [ ] CHK006 - Is it defined which kinds of target changes count (notes only)? [Completeness, Clarifications]
- [ ] CHK007 - Are one-sided changes, removals and added notes addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK008 - Is the no-target and target-at-base case defined, including whether a target was compared? [Coverage, Spec §US2]

## Invariance

- [ ] CHK009 - Is it required that existing fields, states, errors and text stay unchanged? [Completeness, Spec §FR-004]
- [ ] CHK010 - Is it required that the preview never promotes, merges or stores? [Completeness, Spec §FR-005]
- [ ] CHK011 - Is the stale-preview case addressed for the new lists? [Edge Case, Spec §Edge Cases]

## Acceptance criteria

- [ ] CHK012 - Does each part of the sentence (changed notes, timing, conflicting edits) have a planted false preview the oracle must reject? [Measurability, Spec §SC-003]
- [ ] CHK013 - Are the list orders defined so results are deterministic? [Clarity, Spec §FR-001, FR-003]
- [ ] CHK014 - Is the GUI part marked as a split? [Scope, Spec §FR-005]
