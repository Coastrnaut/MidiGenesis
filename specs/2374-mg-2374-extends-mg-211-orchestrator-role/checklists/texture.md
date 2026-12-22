# Texture Requirements Quality Checklist: MG-2374

**Purpose**: Requirements quality for the texture style rules, the old route and the candidate ranking
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Note: `[x]` means the reviewer judged the requirement text adequate, not that code is done. `/speckit-implement` reads
checklist state but does not change markers.

## Texture style

- [ ] CHK001 - Is "voiced pair" defined measurably (two notes per onset, 3..12 semitones, at most two sounding)? [Clarity, Spec §Input terms, Clarifications]
- [ ] CHK002 - Are the accepted style values and the refusal of others stated? [Completeness, Spec §FR-001, US1-5]
- [ ] CHK003 - Is the one-voice instrument refusal stated with its error code? [Exception Flow, Spec §FR-003, US1-6]
- [ ] CHK004 - Is the dropped-reason text for a non-pair stated? [Clarity, Spec §FR-002]
- [ ] CHK005 - Is the attempt budget with a style quantified? [Clarity, Spec §FR-004]
- [ ] CHK006 - Is the infeasible outcome defined? [Exception Flow, Spec §US1-7]
- [ ] CHK007 - Is an explicit strategy list's interaction with the style defined? [Edge Case, Spec §Edge Cases]
- [ ] CHK008 - Is it stated that the other MG-211 checks still apply to pair candidates? [Consistency, Spec §FR-005]
- [ ] CHK009 - Is where the choice is recorded (engine in the plan, style not stored) stated? [Completeness, Spec §Clarifications, US1-4]

## Old route

- [ ] CHK010 - Is "identical to before" itemised (ids, strategies, seeds, notes, scores, rationale, dropped)? [Measurability, Spec §US2-1, FR-006]
- [ ] CHK011 - Is the rationale change limited to the style case? [Consistency, Spec §FR-005, FR-006]

## Ranking

- [ ] CHK012 - Are separation, centrality and score defined with their formulas? [Clarity, Spec §Input terms]
- [ ] CHK013 - Is the tie order stated? [Clarity, Spec §FR-007]
- [ ] CHK014 - Is the no-foreground case of separation defined? [Edge Case, Spec §Input terms]
- [ ] CHK015 - Is it stated which notes count for the median (both voices)? [Clarity, Spec §Clarifications]
- [ ] CHK016 - Is the ranking check measurable from candidate notes alone plus the instrument range? [Measurability, Spec §US3-1, SC-003]

## Planted faults and scope

- [ ] CHK017 - Are the four planted behaviours named? [Measurability, Spec §US4-1, FR-008]
- [ ] CHK018 - Is at least one returned voiced-pair candidate required on the fixture? [Measurability, Spec §SC-001]
- [ ] CHK019 - Is the MCP, CLI and studio exposure stated as out of scope? [Scope, Spec §Assumptions]
- [ ] CHK020 - Is the onset grouping rule (exact start tick) stated? [Clarity, Spec §Clarifications, Edge Cases]
