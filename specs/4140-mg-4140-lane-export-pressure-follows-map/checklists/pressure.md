# Lane Pressure Requirements Checklist: MG-4140

**Purpose**: Check the pressure-follows-map requirements are complete, clear and testable before tasks
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement-quality item met; it does not mean work is done.

## Clarity

- [ ] CHK001 - Is the map entry that applies to a part's pressure defined the same way as for its notes (word entries first)? [Clarity, Spec §FR-001]
- [ ] CHK002 - Is it stated what is kept of a moved event (time, value)? [Clarity, Spec §FR-001]
- [ ] CHK003 - Is the no-map case defined with a check that can fail (a recorded checksum, not only "unchanged")? [Measurability, Spec §FR-003, Clarifications]

## Coverage

- [ ] CHK004 - Are unmapped keys, word-limited entries and two keys mapped to one covered? [Coverage, Spec §US1, Edge Cases]
- [ ] CHK005 - Are channel pressure, bends and controllers excluded explicitly? [Coverage, Spec §Edge Cases]
- [ ] CHK006 - Are both ways in (command and MCP) and the read-back of the written file required? [Completeness, Spec §US2, FR-004]
- [ ] CHK007 - Is the effect on the lane report and the MCP output schema stated? [Completeness, Spec §Clarifications]
- [ ] CHK008 - Are the song kinds covered stated? [Coverage, Spec §Edge Cases]

## Consistency

- [ ] CHK009 - Do US2 (map, range and key switch together) and the Assumption that range and key switch move nothing agree? [Consistency, Spec §US2, Assumptions]
- [ ] CHK010 - Do the spec's "time order" for merged keys and the plan's per-part remap before joining agree? [Consistency, Spec §Edge Cases, plan.md]

## Acceptance Criteria

- [ ] CHK011 - Is the planted wrong export defined as one precise edit? [Measurability, Spec §FR-005]
- [ ] CHK012 - Are the success criteria countable? [Measurability, Spec §SC-001..SC-003]
