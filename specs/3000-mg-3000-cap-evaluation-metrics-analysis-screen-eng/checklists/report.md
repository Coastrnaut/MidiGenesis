# Requirements Quality Checklist: MG-3000 song context report

**Purpose**: Unit tests for the requirements of the accents, local key and metre map report and their coverage
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 Are the fields of each role entry (tracks, notes, accented count and share, bars covered, coverage) all named? [Completeness, Spec §FR-001] (met: FR-001 lists all seven fields)
- [x] CHK002 Is the reason for an unknown key stretch given for every way a key can be unknown? [Completeness, Spec §FR-003] (met: FR-003 now names no notes, tied, no clear key, no section (fixed in review))
- [x] CHK003 Are the fields of a metre run and the metre coverage named? [Completeness, Spec §FR-005] (met: FR-005 and data-model MetreRun)
- [x] CHK004 Is the place where the report appears, and where it must not appear, stated? [Completeness, Spec §FR-006] (met: FR-006: in analyze, not in analyze --all)

## Requirement Clarity

- [x] CHK005 Is "accented" defined with a measurable rule, including the median of an even count? [Clarity, Spec §FR-002] (met: FR-002 median + 10, even count uses the mean of the middle two)
- [x] CHK006 Is "the song's bars", the denominator of every coverage share, defined once? [Clarity, Spec §FR-010] (met: FR-010 defines it once; Clarifications Q1)
- [x] CHK007 Is it stated whether a held note covers a later bar? [Clarity, Spec §FR-001] (met: FR-001 parenthesis and Clarifications Q4)
- [x] CHK008 Is the stretch used for the local key defined both with and without sections? [Clarity, Spec §FR-003] (met: FR-003 sections or 8-bar stretches; Clarifications Q5 for gaps and overlaps)

## Requirement Consistency

- [x] CHK009 Do the edge cases about song length agree with FR-010? [Consistency, Spec §Edge Cases] (met: Edge Cases empty song and late metre change now cite FR-010 (fixed in review))
- [x] CHK010 Is the local key reading consistent with the existing section-cadence key reading? [Consistency, Spec §Assumptions] (met: Assumptions: the MG-2035 notes-only estimate; plan names section_cadence.cpp localKeyOf)
- [x] CHK011 Are drums treated consistently (accents yes, key no) across stories, edge cases and FRs? [Consistency, Spec §FR-003] (met: Edge Cases and FR-003 both: drum accents yes, key no)

## Acceptance Criteria Quality

- [x] CHK012 Does each user story give exact expected numbers for its planted song? [Measurability, Spec §US1-US3] (met: US1-US3 scenarios give 25%, 8 of 32, C/E major, 50%, two runs)
- [x] CHK013 Are the planted wrong reports that must be rejected listed one by one with a count? [Measurability, Spec §SC-002] (met: SC-002 lists 4 planted wrong reports, 4 of 4)
- [x] CHK014 Is "unchanged output" measurable (which parts, byte-identical where)? [Measurability, Spec §SC-003] (met: SC-003 and FR-007: existing parts unchanged, --all byte-identical)

## Scenario and Edge Case Coverage

- [x] CHK015 Are an empty song, a song without sections, gaps or overlaps between sections, and a late metre change covered? [Coverage, Spec §Edge Cases] (met: Edge Cases plus Clarifications Q5 cover all four)
- [x] CHK016 Is the case of several tracks with one role covered? [Coverage, Spec §Edge Cases] (met: Edge Cases: tracks of one role read together and named)

## Non-Functional and Constraints

- [x] CHK017 Is the offline, no-provider, no-spend rule stated? [Non-Functional, Spec §FR-009] (met: FR-009)
- [x] CHK018 Is it stated that no metric value, registry row, stored score or CHART reading changes, and that stored songs replay unchanged? [Constraint, Spec §FR-007] (met: FR-007 and Background (CHART reads nothing new))
- [x] CHK019 Are the conventions (accent rule, 8-bar stretch) declared as conventions without a listening claim? [Honesty, Spec §Assumptions] (met: Assumptions first bullet and FR-002 convention sentence)

## Dependencies and Scope

- [x] CHK020 Is the GUI part marked as a split for the studio window slot, and the AI tools as out of scope? [Scope, Spec §Notes] (met: Notes split MG-3000-gui; Clarifications Q3 AI tools out)
- [x] CHK021 Are dependencies (none open; MG-2035 key reading, MG-3056 model) stated? [Dependency, Spec §Assumptions] (met: Assumptions Dependencies bullet)

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
