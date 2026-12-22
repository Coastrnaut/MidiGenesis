# Requirements Quality Checklist: MG-3000 song context report

**Purpose**: Unit tests for the requirements of the accents, local key and metre map report and their coverage
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 Are the fields of each role entry (tracks, notes, accented count and share, bars covered, coverage) all named? [Completeness, Spec §FR-001]
- [ ] CHK002 Is the reason for an unknown key stretch given for every way a key can be unknown? [Completeness, Spec §FR-003]
- [ ] CHK003 Are the fields of a metre run and the metre coverage named? [Completeness, Spec §FR-005]
- [ ] CHK004 Is the place where the report appears, and where it must not appear, stated? [Completeness, Spec §FR-006]

## Requirement Clarity

- [ ] CHK005 Is "accented" defined with a measurable rule, including the median of an even count? [Clarity, Spec §FR-002]
- [ ] CHK006 Is "the song's bars", the denominator of every coverage share, defined once? [Clarity, Spec §FR-010]
- [ ] CHK007 Is it stated whether a held note covers a later bar? [Clarity, Spec §FR-001]
- [ ] CHK008 Is the stretch used for the local key defined both with and without sections? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK009 Do the edge cases about song length agree with FR-010? [Consistency, Spec §Edge Cases]
- [ ] CHK010 Is the local key reading consistent with the existing section-cadence key reading? [Consistency, Spec §Assumptions]
- [ ] CHK011 Are drums treated consistently (accents yes, key no) across stories, edge cases and FRs? [Consistency, Spec §FR-003]

## Acceptance Criteria Quality

- [ ] CHK012 Does each user story give exact expected numbers for its planted song? [Measurability, Spec §US1-US3]
- [ ] CHK013 Are the planted wrong reports that must be rejected listed one by one with a count? [Measurability, Spec §SC-002]
- [ ] CHK014 Is "unchanged output" measurable (which parts, byte-identical where)? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK015 Are an empty song, a song without sections, gaps or overlaps between sections, and a late metre change covered? [Coverage, Spec §Edge Cases]
- [ ] CHK016 Is the case of several tracks with one role covered? [Coverage, Spec §Edge Cases]

## Non-Functional and Constraints

- [ ] CHK017 Is the offline, no-provider, no-spend rule stated? [Non-Functional, Spec §FR-009]
- [ ] CHK018 Is it stated that no metric value, registry row, stored score or CHART reading changes, and that stored songs replay unchanged? [Constraint, Spec §FR-007]
- [ ] CHK019 Are the conventions (accent rule, 8-bar stretch) declared as conventions without a listening claim? [Honesty, Spec §Assumptions]

## Dependencies and Scope

- [ ] CHK020 Is the GUI part marked as a split for the studio window slot, and the AI tools as out of scope? [Scope, Spec §Notes]
- [ ] CHK021 Are dependencies (none open; MG-2035 key reading, MG-3056 model) stated? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
