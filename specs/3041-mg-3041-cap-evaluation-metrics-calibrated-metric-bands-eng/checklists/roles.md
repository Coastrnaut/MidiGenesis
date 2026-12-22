# Per-Role Metrics Requirements Checklist: MG-3041

**Purpose**: Check that the per-role metric view requirements are complete, clear and testable before tasks
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement-quality item met; it does not mean work is done.

## Requirement Completeness

- [x] CHK001 - Is the role-only song defined field by field (which parts are kept, which song-level elements are copied)? [Completeness, Spec §FR-003] (met: FR-003: that role's parts plus chords, sections, key, tempo, metre; data-model lists every field)
- [x] CHK002 - Is the metric set each role lists named (and the same as an existing listing)? [Completeness, Spec §FR-003, Clarifications] (met: Clarifications Q2 and FR-003: every registered metric, the set --all lists)
- [x] CHK003 - Is the reference for equality a product-visible value a reader can reproduce (not an internal number)? [Measurability, Spec §FR-004] (met: FR-004 rewritten: the --all entry of a role-only file)
- [x] CHK004 - Is the role order fully listed? [Clarity, Spec §FR-002] (met: FR-002: thirteen roles listed in order)
- [x] CHK005 - Is it stated which analysis options do and do not apply to the per-role songs? [Completeness, Spec §FR-003, Clarifications] (met: FR-003 and Clarifications Q4: --melody-track, --weights, --brief do not apply)

## Edge Cases

- [x] CHK006 - Are roles with several parts, roles whose parts have no notes, and muted parts each defined? [Coverage, Spec §Edge Cases] (met: Edge Cases: several parts, parts without notes (fixed), muted parts)
- [x] CHK007 - Is an unknown value required to stay unknown with its reason in every role? [Clarity, Spec §US1, FR-003] (met: US1 scenario 3 and FR-003: unknown with reason, never 0)
- [x] CHK008 - Is a song with one role, and a song with no parts, given a defined result? [Edge Case, Spec §Edge Cases] (met: Edge Cases fixed: one role equals the listing; no parts gives empty byRole)

## Consistency and Non-Regression

- [x] CHK009 - Is it stated that the output without the option is byte-identical, with and without the full listing? [Completeness, Spec §FR-001, SC-004] (met: FR-001, US1 scenario 4, SC-004)
- [x] CHK010 - Is it stated that per-role values feed no CHART, range, stored score, revision or gate? [Completeness, Spec §FR-005] (met: FR-005)
- [x] CHK011 - Is the boundary to per-role calibrated bands (a ruling item) explicit, with its reason? [Assumption, Spec §Assumptions] (met: Assumptions: bands need per-role reference statistics, ruling)
- [x] CHK012 - Do FR-004 and the plan agree on how the four legacy baseline entries of the full listing are treated? [Consistency, Spec §FR-004, plan.md] (met: FR-004 now names the four baseline entries, matching plan.md listedMetricValues)

## Acceptance Criteria Quality

- [x] CHK013 - Is the planted song described well enough to build (roles, part contents)? [Measurability, Spec §US1] (met: US1 Independent Test rewritten with key, chords, sections and parts)
- [x] CHK014 - Is each planted wrong report of FR-006 defined by one precise edit? [Measurability, Spec §FR-006] (met: FR-006 rewritten: three one-edit wrong reports)
- [x] CHK015 - Is the cost of the opt-in view stated (passes per role) so a reviewer can judge it? [Non-Functional, Spec §Clarifications] (met: Clarifications Q5: one registry pass per role, at most 13)
- [x] CHK016 - Are the song kinds the view covers stated? [Coverage, Spec §Edge Cases] (met: Edge Cases: project, MGL or MIDI)
