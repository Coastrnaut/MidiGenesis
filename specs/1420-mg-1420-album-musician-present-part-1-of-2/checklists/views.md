# Requirements Quality Checklist: boundary labels and join view (MG-1420)

**Purpose**: Unit tests for the requirements (labels, today comparison, panel selection, punch joins, accessibility)
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the item met. Reviewed by the feature agent on request (autonomous run).

## Requirement Completeness

- [x] CHK001 - Are the three labels and the subtypes each maps from defined? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the reference reading for "today" named and the set of compared boundaries defined? [Completeness, Spec §FR-002, Clarifications]
- [x] CHK003 - Is "the fixture set" defined (which songs, where)? [Completeness, Clarifications]
- [x] CHK004 - Are both joins and both sides of each required in the join view? [Completeness, Spec §FR-004, §FR-005]

## Requirement Clarity

- [x] CHK005 - Is the boundary bar numbering (1-based, bar after the section) stated? [Clarity, Spec §FR-001]
- [x] CHK006 - Is "neighbour pitch" defined for chords and for each side of each join? [Clarity, Clarifications]
- [x] CHK007 - Is the sign of each leap defined? [Clarity, Spec §FR-004]
- [x] CHK008 - Is "punch edit" and its scope defined? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK009 - Is the cadence rule set the same as MG-1985's (no second reading)? [Consistency, Spec §Assumptions]
- [x] CHK010 - Do the undefined reasons match between FR-004 and the acceptance scenarios (empty scope, no neighbour)? [Consistency, Spec §FR-004, US3]

## Acceptance Criteria Quality

- [x] CHK011 - Is "fewer unknown than today" measurable (strictly fewer over compared boundaries)? [Measurability, Spec §SC-001]
- [x] CHK012 - Is a planted all-unknown reading named as a rejected case? [Measurability, Spec §US1 scenario 3]
- [x] CHK013 - Is "shown as 0" named as the failure for an empty scope? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are a song without sections, the song-end row and an invalid scope addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Is a scope at the song start (no outside neighbour) addressed? [Edge Case, Spec §US3 scenario 3]
- [x] CHK016 - Is re-reading after an edit required? [Coverage, Spec §FR-005]

## Non-Functional Requirements

- [x] CHK017 - Are accessible names and keyboard selection required? [Accessibility, Spec §FR-007]
- [x] CHK018 - Is the Qt-free, deterministic core stated and are the views read-only? [Constraint, Spec §FR-006]

## Dependencies & Assumptions

- [x] CHK019 - Is the dependency on MG-1985 and the decision not to dock the views now documented? [Dependency, Spec §Assumptions, Clarifications]
