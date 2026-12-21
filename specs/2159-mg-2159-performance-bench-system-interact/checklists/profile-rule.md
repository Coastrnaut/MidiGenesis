# Profile-Rule Requirements Quality Checklist: Declared style picks the analysis profile

**Purpose**: Unit tests for the requirements of the composite profile-choice rule (order, matching, CHART boundary, notes, surfaces)
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirements-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 - Is the full precedence order of profile sources stated in one place, including the two new steps? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the set of profiles a declaration may select defined, and the excluded profiles named? [Completeness, Spec §FR-001a]
- [x] CHK003 - Are the reported source values enumerated, including the new one? [Completeness, Spec §Key Entities]
- [x] CHK004 - Are the surfaces that share the rule listed? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK005 - Is "declared style" defined as a specific record the song carries, not a free interpretation of the brief? [Clarity, Spec §Assumptions]
- [x] CHK006 - Is the matching rule (exact, trimmed, no case folding) stated? [Clarity, Spec §Edge Cases]
- [x] CHK007 - Is the content of the note specified for each outcome (chosen from style, chosen from genre, unmatched)? [Clarity, Spec §FR-002, §FR-003]

## Requirement Consistency

- [x] CHK008 - Is the order in FR-001 consistent with acceptance scenarios 2-4 and the clarification on style vs genre? [Consistency]
- [x] CHK009 - Is the "explicit and project unchanged" statement consistent across FR-001, SC-002 and the plan? [Consistency]

## Acceptance Criteria Quality

- [x] CHK010 - Does SC-001 state the failing behaviour the AC test must detect (default used without --weights)? [Measurability, Spec §SC-001]
- [x] CHK011 - Is "0 silent fallbacks" measurable from the report fields? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are empty, whitespace-only, case-different and CHART-profile declarations each addressed? [Coverage, Spec §Edge Cases]
- [x] CHK013 - Is the case "style has no profile but genre has one" addressed, including what the note says? [Coverage, Gap]
- [x] CHK014 - Is behaviour for songs with no declarations stated as unchanged? [Coverage, Spec §Edge Cases]

## Non-Functional and Boundaries

- [x] CHK015 - Is the CHART boundary (decision 325) stated as a requirement, not only an assumption? [Non-Functional, Spec §FR-005]
- [x] CHK016 - Is the report-only status of the composite stated? [Non-Functional, Spec §FR-005]
- [x] CHK017 - Is the Qt-free core constraint stated? [Non-Functional, Spec §FR-006]
- [x] CHK018 - Is the use of planted synthetic songs only (no dataset, no names) stated? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
