# Harmony Requirements Checklist: MG-2592

**Purpose**: Unit tests for the requirements of the chord-beat and section-scale fit fields and the RELATIVE mode
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Completeness

- [x] CHK001 - Are all new chord-fit fields named with their null cases and reasons? [Completeness, Spec §FR-001..002, data-model]
- [x] CHK002 - Is a "chord change" defined so repeated identical chord events do not count? [Clarity, Clarifications]
- [x] CHK003 - Is the note judged at a chord change defined (starting or still sounding)? [Clarity, Clarifications]
- [x] CHK004 - Is the key of each section and its source defined, including songs without sections? [Completeness, US2, Clarifications]
- [x] CHK005 - Is the RELATIVE reading (reference chord, roles, steps, chromatic steps) fully defined? [Completeness, US3, Edge Cases, Plan]

## Clarity and Consistency

- [x] CHK006 - Do the spec, plan and contract agree that the mode word follows an explicit harmony name? [Consistency, FR-004, Contract]
- [x] CHK007 - Does the RELATIVE test case distinguish RELATIVE from TRANSPOSE with exact pitches? [Measurability, US3]
- [x] CHK008 - Is the seventh-over-triad rule stated? [Clarity, US3 scenario 2]
- [x] CHK009 - Is "fields stay byte-identical" stated for every existing per-track field and the registry metrics? [Consistency, Spec §FR-003]

## Coverage and Rules

- [x] CHK010 - Are locked notes, octave folding and notes over no chord covered for RELATIVE? [Coverage, Edge Cases, US3 scenario 4]
- [x] CHK011 - Is byte-identical compile output required for plans without RELATIVE? [Compatibility, Spec §FR-005, US3 scenario 3]
- [x] CHK012 - Are the grammar, JSON form, formatter and guide text named as carrying the new word? [Completeness, Spec §FR-005, Plan]
- [x] CHK013 - Is the reason the new fields sit beside (not inside) the registry-fed fit recorded? [Dependency, research]
- [x] CHK014 - Are no-registry-row, no-CHART-input and descriptive-only rules stated? [Dependency, Spec §FR-006]
- [x] CHK015 - Is a split with sizes proposed for the over-3-hour scope? [Scope, Assumptions, Plan]
