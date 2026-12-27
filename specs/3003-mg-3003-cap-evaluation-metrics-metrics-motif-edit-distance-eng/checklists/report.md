# Requirements Quality Checklist: MG-3003 motif reference report

**Purpose**: Unit tests for the requirements of the intro-aware theme reading
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 Are all fields of the report (reference bar, intro flag, theme bar, later cells, mean distance, exact repeats, note) required? [Completeness, Spec §FR-001, §FR-004, §FR-006] (met: FR-001, FR-004, FR-006 require all seven)
- [x] CHK002 Is every unknown state given a named reason? [Completeness, Spec §FR-005] (met: FR-005 names no full cell and no full cell after the intro)
- [x] CHK003 Is the boundary between what is planned and what needs a ruling stated? [Completeness, Spec §Notes] (met: Notes: the @2 metric needs a ruling; FR-007 keeps the metric)

## Requirement Clarity

- [x] CHK004 Is "intro" defined by a rule that a reader can apply to a stored song (fields, case, position)? [Clarity, Spec §FR-002] (met: FR-002 type or label, case ignored, before the first non-intro)
- [x] CHK005 Is the cutting of the theme and its later cells defined so that two readers get the same cells? [Clarity, Spec §FR-003] (met: FR-003 re-cut from the first note at or after the stored intro end; Clarifications Q5)
- [x] CHK006 Is the edit distance defined (unit costs) and its rounding stated? [Clarity, Spec §FR-004, §FR-011] (met: FR-004 unit costs; FR-011 4 decimals)
- [x] CHK007 Is the melody line the report reads fixed, including when a track is named? [Clarity, Spec §FR-011] (met: FR-011 and Clarifications Q1)

## Requirement Consistency

- [x] CHK008 Do the user-story numbers (theme at bar 5, 3 later cells, distance 0, 3 repeats) follow from FR-003 and the planted song described? [Consistency, Spec §US2] (met: US1/US2 now state 17 notes and four full cells from bar 5, giving 3 later cells (fixed in review))
- [x] CHK009 Is "the metric is unchanged" stated the same way in Background, FR-007, US2 and SC-003? [Consistency] (open again 2026-12-26 for the outside reader's second look: US2 scenario 2 (line 58) now says the raw value equals the mean edit distance and the listed value is it divided by 4, as the closeout read of 2026-12-26 asked; was: met: Background, FR-007, US2 scenario 2 (reworded in review to a computable value) and SC-003 agree) (ticked 2026-12-26: met, outside reader's second look at 00ae157e28, closeout-gate8-reader.md section "Second look": spec.md:58)

## Acceptance Criteria Quality

- [x] CHK010 Are the planted wrong reports listed with a count? [Measurability, Spec §SC-002] (met: SC-002 two wrong reports, 2 of 2)
- [x] CHK011 Is "metric unchanged" measurable by an existing recorded comparison? [Measurability, Spec §SC-003] (met: SC-003 uses the existing recorded metric identity comparison)

## Scenario and Edge Case Coverage

- [x] CHK012 Are several leading intros, a later intro-like section, no sections, no cell after the intro and a too-short line all covered? [Coverage, Spec §Edge Cases] (met: Edge Cases list all five)
- [x] CHK013 Is the song without an intro (theme = reference) covered by a scenario? [Coverage, Spec §US1] (met: US1 scenario 2)

## Non-Functional and Constraints

- [x] CHK014 Is the offline, no-provider rule stated? [Non-Functional, Spec §FR-010] (met: FR-010)
- [x] CHK015 Is it stated that the report is not read by the CHART, never a target, and that stored songs replay unchanged? [Constraint, Spec §Assumptions, §FR-007] (met: Assumptions third bullet and FR-007)
- [x] CHK016 Is the intro convention stated as a convention with its limit (no sections, imported files)? [Honesty, Spec §Assumptions] (met: Assumptions second bullet)

## Dependencies

- [x] CHK017 Is the dependence on the development metrics' cells and melody line (MG-267) stated? [Dependency, Spec §Assumptions] (met: Assumptions first bullet)

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
