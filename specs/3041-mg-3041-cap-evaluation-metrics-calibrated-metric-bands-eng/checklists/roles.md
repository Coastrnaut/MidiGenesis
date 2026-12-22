# Per-Role Metrics Requirements Checklist: MG-3041

**Purpose**: Check that the per-role metric view requirements are complete, clear and testable before tasks
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement-quality item met; it does not mean work is done.

## Requirement Completeness

- [ ] CHK001 - Is the role-only song defined field by field (which parts are kept, which song-level elements are copied)? [Completeness, Spec §FR-003]
- [ ] CHK002 - Is the metric set each role lists named (and the same as an existing listing)? [Completeness, Spec §FR-003, Clarifications]
- [ ] CHK003 - Is the reference for equality a product-visible value a reader can reproduce (not an internal number)? [Measurability, Spec §FR-004]
- [ ] CHK004 - Is the role order fully listed? [Clarity, Spec §FR-002]
- [ ] CHK005 - Is it stated which analysis options do and do not apply to the per-role songs? [Completeness, Spec §FR-003, Clarifications]

## Edge Cases

- [ ] CHK006 - Are roles with several parts, roles whose parts have no notes, and muted parts each defined? [Coverage, Spec §Edge Cases]
- [ ] CHK007 - Is an unknown value required to stay unknown with its reason in every role? [Clarity, Spec §US1, FR-003]
- [ ] CHK008 - Is a song with one role, and a song with no parts, given a defined result? [Edge Case, Spec §Edge Cases]

## Consistency and Non-Regression

- [ ] CHK009 - Is it stated that the output without the option is byte-identical, with and without the full listing? [Completeness, Spec §FR-001, SC-004]
- [ ] CHK010 - Is it stated that per-role values feed no CHART, range, stored score, revision or gate? [Completeness, Spec §FR-005]
- [ ] CHK011 - Is the boundary to per-role calibrated bands (a ruling item) explicit, with its reason? [Assumption, Spec §Assumptions]
- [ ] CHK012 - Do FR-004 and the plan agree on how the four legacy baseline entries of the full listing are treated? [Consistency, Spec §FR-004, plan.md]

## Acceptance Criteria Quality

- [ ] CHK013 - Is the planted song described well enough to build (roles, part contents)? [Measurability, Spec §US1]
- [ ] CHK014 - Is each planted wrong report of FR-006 defined by one precise edit? [Measurability, Spec §FR-006]
- [ ] CHK015 - Is the cost of the opt-in view stated (passes per role) so a reviewer can judge it? [Non-Functional, Spec §Clarifications]
- [ ] CHK016 - Are the song kinds the view covers stated? [Coverage, Spec §Edge Cases]
