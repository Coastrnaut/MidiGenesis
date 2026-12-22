# Requirements Quality Checklist: MG-3003 motif reference report

**Purpose**: Unit tests for the requirements of the intro-aware theme reading
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 Are all fields of the report (reference bar, intro flag, theme bar, later cells, mean distance, exact repeats, note) required? [Completeness, Spec §FR-001, §FR-004, §FR-006]
- [ ] CHK002 Is every unknown state given a named reason? [Completeness, Spec §FR-005]
- [ ] CHK003 Is the boundary between what is planned and what needs a ruling stated? [Completeness, Spec §Notes]

## Requirement Clarity

- [ ] CHK004 Is "intro" defined by a rule that a reader can apply to a stored song (fields, case, position)? [Clarity, Spec §FR-002]
- [ ] CHK005 Is the cutting of the theme and its later cells defined so that two readers get the same cells? [Clarity, Spec §FR-003]
- [ ] CHK006 Is the edit distance defined (unit costs) and its rounding stated? [Clarity, Spec §FR-004, §FR-011]
- [ ] CHK007 Is the melody line the report reads fixed, including when a track is named? [Clarity, Spec §FR-011]

## Requirement Consistency

- [ ] CHK008 Do the user-story numbers (theme at bar 5, 3 later cells, distance 0, 3 repeats) follow from FR-003 and the planted song described? [Consistency, Spec §US2]
- [ ] CHK009 Is "the metric is unchanged" stated the same way in Background, FR-007, US2 and SC-003? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK010 Are the planted wrong reports listed with a count? [Measurability, Spec §SC-002]
- [ ] CHK011 Is "metric unchanged" measurable by an existing recorded comparison? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK012 Are several leading intros, a later intro-like section, no sections, no cell after the intro and a too-short line all covered? [Coverage, Spec §Edge Cases]
- [ ] CHK013 Is the song without an intro (theme = reference) covered by a scenario? [Coverage, Spec §US1]

## Non-Functional and Constraints

- [ ] CHK014 Is the offline, no-provider rule stated? [Non-Functional, Spec §FR-010]
- [ ] CHK015 Is it stated that the report is not read by the CHART, never a target, and that stored songs replay unchanged? [Constraint, Spec §Assumptions, §FR-007]
- [ ] CHK016 Is the intro convention stated as a convention with its limit (no sections, imported files)? [Honesty, Spec §Assumptions]

## Dependencies

- [ ] CHK017 Is the dependence on the development metrics' cells and melody line (MG-267) stated? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
