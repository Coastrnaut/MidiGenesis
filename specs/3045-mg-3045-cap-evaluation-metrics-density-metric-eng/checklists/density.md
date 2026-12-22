# Density Report Requirements Checklist: MG-3045

**Purpose**: Check the density report requirements are complete, clear and testable before tasks
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement-quality item met; it does not mean work is done.

## Requirement Clarity

- [ ] CHK001 - Are note count, notes per bar, sounding time and sounding share each defined with what is counted and divided by what? [Clarity, Spec §FR-002, FR-003]
- [ ] CHK002 - Is the overlap rule for sounding time (counted once) stated, and the sum of lengths ruled out? [Clarity, Spec §Clarifications, Assumptions]
- [ ] CHK003 - Is the unit of time and the rounding stated? [Clarity, Spec §FR-004]
- [ ] CHK004 - Is the song's end and bar count defined the same way as the song analysis? [Clarity, Spec §FR-004]

## Consistency

- [ ] CHK005 - Do the numbers of User Story 1 scenarios 1-3 follow from the stated rules? [Consistency, Spec §US1]
- [ ] CHK006 - Do the spec, data model and contract agree on how a note crossing a section boundary counts? [Consistency, Spec §Edge Cases, data-model.md]

## Coverage and Edge Cases

- [ ] CHK007 - Are zero-length notes, notes past the end and songs without sections each given a result? [Coverage, Spec §Edge Cases]
- [ ] CHK008 - Are drum parts, muted parts and metre or tempo changes addressed? [Coverage, Spec §Edge Cases]
- [ ] CHK009 - Are the song kinds covered stated? [Coverage, Spec §Edge Cases]
- [ ] CHK010 - Is it stated where the report is shown and that the full listing is unchanged? [Completeness, Spec §FR-001]

## Non-Regression and Dependencies

- [ ] CHK011 - Are the CHART-read density metrics named and kept, with a changed meaning sent to a ruling? [Dependency, Spec §Background, Assumptions]
- [ ] CHK012 - Is the relation to the existing playing report (which already gives a sounding share for pitched parts) stated? [Gap, plan.md]

## Acceptance Criteria Quality

- [ ] CHK013 - Is each planted wrong report of FR-005 defined as one precise edit? [Measurability, Spec §FR-005]
- [ ] CHK014 - Are the success criteria countable? [Measurability, Spec §SC-001..SC-003]
